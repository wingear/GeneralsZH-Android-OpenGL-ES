/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

///////// StdLocalFileSystem.cpp /////////////////////////
// Stephan Vedder, April 2025
////////////////////////////////////////////////////////////

#include "Common/AsciiString.h"
#include "Common/GameMemory.h"
#include "Common/PerfTimer.h"
#include "Common/gx_asan_untag.h"  // GX-ASAN: снять TBI-тег с dirent из readdir
#include "StdDevice/Common/StdLocalFileSystem.h"
#include "StdDevice/Common/StdLocalFile.h"

#include <algorithm>
#include <filesystem>

#ifndef _WIN32
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>
#if defined(__ANDROID__)
#include <fcntl.h>        // open, O_DIRECTORY
#include <sys/syscall.h>  // SYS_getdents64
#include <unistd.h>       // syscall, close
// GX-ASAN: перечисление каталога сырым getdents64 в СВОЙ буфер — обходит и перехватчик
// readdir рантайма ASan (падает на тегированном dirent из буфера DIR), и тег в самом
// dirent. Используется в resolveCaseInsensitivePath и getFileListInDirectory.
struct GxLinuxDirent64 {
	ino64_t        d_ino;
	off64_t        d_off;
	unsigned short d_reclen;
	unsigned char  d_type;
	char           d_name[];
};
#endif
#endif

#ifndef _WIN32
// GeneralsX @bugfix felipebraz 23/03/2026 Asset root fallback path for loose file lookups.
// On Linux/macOS the game binary's cwd and the data directory (asset root, CNC_GENERALS_ZH_PATH) are separate.
// The StdBIGFileSystem sets this after resolving the primary asset directory so that relative paths like
// "Data\Scripts\SkirmishScripts.scb" can be found in the asset root when the cwd lookup fails.
// GX-GLES @bugfix 11/07/2026 Краш #3: хранение в static std::filesystem::path давало
// Scudo heap corruption при первом же использовании (append на копии) — плоский буфер
// без кучи снимает вопрос о владении/инициализации целиком.
static char s_assetFallbackPath[1024] = {0};
#endif

StdLocalFileSystem::StdLocalFileSystem() : LocalFileSystem()
{
}

StdLocalFileSystem::~StdLocalFileSystem() {
}

#ifndef _WIN32
// GX-GLES @bugfix 11/07/2026 Честный фикс краша #3: старый case-insensitive
// траверсал на std::filesystem вызывал heap corruption на bionic (Scudo
// «corrupted chunk header» при первом относительном пути). Переписан на
// POSIX-примитивы (stat/opendir/readdir) без итераторов std::filesystem.
// base — корень поиска ("" = cwd), rel — путь с '/'-разделителями.
static bool resolveCaseInsensitivePath(const std::string &base, const std::string &rel, std::string &out)
{
	std::string cur = base;
	size_t pos = 0;
	while (pos < rel.size()) {
		const size_t next = rel.find('/', pos);
		const std::string comp = rel.substr(pos, (next == std::string::npos ? rel.size() : next) - pos);
		pos = (next == std::string::npos) ? rel.size() : next + 1;
		if (comp.empty() || comp == ".")
			continue;
		const std::string probe = cur.empty() ? comp : cur + "/" + comp;
		struct stat st;
		if (stat(probe.c_str(), &st) == 0) {
			cur = probe;
			continue;
		}
		// GX-ASAN: getdents64 вместо opendir/readdir — перехватчик readdir рантайма ASan
		// роняется на тегированном dirent из буфера DIR. Своим буфером обходим и его, и тег.
		int dfd = open(cur.empty() ? "." : cur.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
		if (dfd < 0)
			return false;
		bool found = false;
		alignas(8) char dbuf[8192];
		while (!found) {
			long nread = syscall(SYS_getdents64, dfd, dbuf, sizeof(dbuf));
			if (nread <= 0)
				break;
			for (long off = 0; off < nread; ) {
				auto *e = reinterpret_cast<GxLinuxDirent64 *>(dbuf + off);
				off += e->d_reclen;
				if (strcasecmp(e->d_name, comp.c_str()) == 0) {
					cur = cur.empty() ? std::string(e->d_name) : cur + "/" + e->d_name;
					found = true;
					break;
				}
			}
		}
		close(dfd);
		if (!found)
			return false;
	}
	out = cur;
	return true;
}
#endif

//DECLARE_PERF_TIMER(StdLocalFileSystem_openFile)
static std::filesystem::path fixFilenameFromWindowsPath(const Char *filename, Int access)
{
	std::string fixedFilename(filename);

#ifndef _WIN32
	// Replace backslashes with forward slashes on unix
	std::replace(fixedFilename.begin(), fixedFilename.end(), '\\', '/');
#endif

	// Convert the filename to a std::filesystem::path and pass that
	std::filesystem::path path(std::move(fixedFilename));

#ifndef _WIN32
	// check if the file exists to see if fixup is required
	// if it's not found try to match disregarding case sensitivity
	// For cases where a write is happening, we should check if the parent path exists, if so, let it through, since the file may not exist yet.
	std::error_code ec;
	if (!std::filesystem::exists(path, ec) &&
		((!(access & File::WRITE)) || ((access & File::WRITE) && !std::filesystem::exists(path.parent_path(), ec))))
	{
		const std::string rel = path.string();
		std::string resolved;

		// 1) asset root (CNC_*_INSTALLPATH): сперва точный, затем без учёта регистра
		if (s_assetFallbackPath[0] != '\0' && path.is_relative()) {
			const std::string assetRoot(s_assetFallbackPath);
			std::filesystem::path assetRootPath = std::filesystem::path(assetRoot + "/" + rel);
			std::error_code ecAsset;
			const bool writeAndParentExists = (access & File::WRITE) && std::filesystem::exists(assetRootPath.parent_path(), ecAsset);
			if (std::filesystem::exists(assetRootPath, ecAsset) || writeAndParentExists) {
				return assetRootPath;
			}
			if (resolveCaseInsensitivePath(assetRoot, rel, resolved)) {
				return std::filesystem::path(resolved);
			}
		}

		// 2) cwd (или корень для абсолютных путей) без учёта регистра
		std::string base;
		std::string tail = rel;
		if (!rel.empty() && rel[0] == '/') {
			base = "/";
			tail = rel.substr(1);
		}
		if (resolveCaseInsensitivePath(base, tail, resolved)) {
			path = std::filesystem::path(base.empty() ? resolved : base + resolved);
		} else if (!(access & File::WRITE)) {
			// файл не найден ни в одном регистре
			return std::filesystem::path();
		}
		// WRITE: оставляем оригинальный путь — openFile создаст каталоги как есть
	}
#endif

	return path;
}

File * StdLocalFileSystem::openFile(const Char *filename, Int access, size_t bufferSize)
{
	//USE_PERF_TIMER(StdLocalFileSystem_openFile)

	// sanity check
	if (strlen(filename) <= 0) {
		return nullptr;
	}

	std::filesystem::path path = fixFilenameFromWindowsPath(filename, access);

	if (path.empty()) {
		return nullptr;
	}

	if (access & File::WRITE) {
		// if opening the file for writing, we need to make sure the directory is there
		// before we try to create the file.
		std::filesystem::path dir = path.parent_path();
		std::error_code ec;
		if (!std::filesystem::exists(dir, ec) || ec) {
			if(!std::filesystem::create_directories(dir, ec) || ec) {
				DEBUG_LOG(("StdLocalFileSystem::openFile - Error creating directory %s", dir.string().c_str()));
				return nullptr;
			}
		}
	}

	StdLocalFile *file = newInstance( StdLocalFile );

	if (file->open(path.string().c_str(), access, bufferSize) == FALSE) {
		deleteInstance(file);
		file = nullptr;
	} else {
		file->deleteOnClose();
	}

// this will also need to play nice with the STREAMING type that I added, if we ever enable this

// srj sez: this speeds up INI loading, but makes BIG files unusable.
// don't enable it without further tweaking.
//
// unless you like running really slowly.
//	if (!(access&File::WRITE)) {
//		// Return a ramfile.
//		RAMFile *ramFile = newInstance( RAMFile );
//		if (ramFile->open(file)) {
//			file->close(); // is deleteonclose, so should delete.
//			ramFile->deleteOnClose();
//			return ramFile;
//		}	else {
//			ramFile->close();
//			deleteInstance(ramFile);
//		}
//	}

	return file;
}

void StdLocalFileSystem::update()
{
}

void StdLocalFileSystem::init()
{
}

void StdLocalFileSystem::reset()
{
}

//DECLARE_PERF_TIMER(StdLocalFileSystem_doesFileExist)
Bool StdLocalFileSystem::doesFileExist(const Char *filename) const
{
	std::filesystem::path path = fixFilenameFromWindowsPath(filename, 0);
	if(path.empty()) {
		return FALSE;
	}

	std::error_code ec;
	return std::filesystem::exists(path, ec);
}

void StdLocalFileSystem::getFileListInDirectory(const AsciiString& currentDirectory, const AsciiString& originalDirectory, const AsciiString& searchName, FilenameList & filenameList, Bool searchSubdirectories) const
{

	AsciiString asciisearch;
	asciisearch = originalDirectory;
	asciisearch.concat(currentDirectory);
	if (asciisearch.isEmpty()) {
		asciisearch = ".";
	}

#if defined(__ANDROID__)
	// GX-ASAN: две несовместимости ASan на Android ловятся в этой функции:
	// (1) std::filesystem::directory_iterator и перехватчик readdir разыменовывают
	//     тегированный (TBI) dirent из буфера DIR → shadow-проверка ASan падает;
	// (2) out-of-line методы std::string/std::filesystem в libc++_shared.so освобождают
	//     asan-буфер через bionic free → "pointer tag truncated" abort (аллокаторы
	//     libmain↔libc++_shared не совпадают).
	// Поэтому Android-ветка НЕ использует ни std::string, ни std::filesystem: каталог
	// читаем сырым getdents64 в свой стековый буфер, пути строим в char[], результаты —
	// в AsciiString (куча движка = asan). Поведение эквивалентно std::filesystem-версии.

	// fixedDir: asciisearch с '\\'->'/' в стековом буфере.
	char fixedDir[2048];
	{
		const char *s = asciisearch.str();
		size_t i = 0;
		for (; s[i] != '\0' && i < sizeof(fixedDir) - 1; ++i)
			fixedDir[i] = (s[i] == '\\') ? '/' : s[i];
		fixedDir[i] = '\0';
	}

	int dfd = open(fixedDir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (dfd < 0) {
		DEBUG_LOG(("StdLocalFileSystem::getFileListInDirectory - Error opening directory %s", fixedDir));
		return;
	}
	// Расширение искомого (регистрозависимо, как ==-сравнение std::filesystem::path).
	const char *searchExtC = strrchr(searchName.str(), '.');
	if (searchExtC == nullptr) searchExtC = "";
	const size_t baseLen = strlen(fixedDir);
	const bool baseHasSlash = (baseLen > 0 && fixedDir[baseLen - 1] == '/');
	const char *baseDir = fixedDir;

	alignas(8) char dbuf[8192];
	for (;;) {
		long n = syscall(SYS_getdents64, dfd, dbuf, sizeof(dbuf));
		if (n <= 0)
			break;
		for (long off = 0; off < n; ) {
			auto *d = reinterpret_cast<GxLinuxDirent64 *>(dbuf + off);
			off += d->d_reclen;
			const char *nm = d->d_name;   // в СВОЁМ буфере, без тега
			if (strcmp(nm, ".") == 0 || strcmp(nm, "..") == 0)
				continue;
			char fullbuf[2048];
			snprintf(fullbuf, sizeof(fullbuf), baseHasSlash ? "%s%s" : "%s/%s", baseDir, nm);
			bool isDir;
			if (d->d_type == DT_DIR)      isDir = true;
			else if (d->d_type == DT_REG) isDir = false;
			else {   // DT_UNKNOWN / DT_LNK — уточняем stat'ом
				struct stat st;
				isDir = (stat(fullbuf, &st) == 0 && S_ISDIR(st.st_mode));
			}
			if (!isDir) {
				const char *nmExt = strrchr(nm, '.');
				if (nmExt == nullptr) nmExt = "";
				if (strcmp(nmExt, searchExtC) == 0) {
					AsciiString newFilename = fullbuf;
					if (filenameList.find(newFilename) == filenameList.end()) {
						filenameList.insert(newFilename);
					}
				}
			} else if (searchSubdirectories) {
				// рекурсия совпадает с оригиналом: leaf-имя подкаталога как currentDirectory.
				AsciiString tempsearchstr(nm);
				getFileListInDirectory(tempsearchstr, originalDirectory, searchName, filenameList, searchSubdirectories);
			}
		}
	}
	close(dfd);
#else
	auto searchExt = std::filesystem::path(searchName.str()).extension();
	std::string fixedDirectory(asciisearch.str());
#ifndef _WIN32
	// Replace backslashes with forward slashes on unix
	std::replace(fixedDirectory.begin(), fixedDirectory.end(), '\\', '/');
#endif
	std::error_code ec;
	Bool done = FALSE;

	auto iter = std::filesystem::directory_iterator(fixedDirectory.c_str(), ec);
	// The default iterator constructor creates an end iterator
	done = iter == std::filesystem::directory_iterator();

	if (ec) {
		DEBUG_LOG(("StdLocalFileSystem::getFileListInDirectory - Error opening directory %s", fixedDirectory.c_str()));
		return;
	}

	while (!done)	{
		std::string filenameStr = iter->path().filename().string();
		if (!iter->is_directory() && iter->path().extension() == searchExt &&
			(strcmp(filenameStr.c_str(), ".") != 0 && strcmp(filenameStr.c_str(), "..") != 0)) {
			// if we haven't already, add this filename to the list.
			// a stl set should only allow one copy of each filename
			AsciiString newFilename = iter->path().string().c_str();
			if (filenameList.find(newFilename) == filenameList.end()) {
				filenameList.insert(newFilename);
			}
		}

		iter++;
		done = iter == std::filesystem::directory_iterator();
	}

	if (searchSubdirectories) {
		auto iter = std::filesystem::directory_iterator(fixedDirectory, ec);

		if (ec) {
			DEBUG_LOG(("StdLocalFileSystem::getFileListInDirectory - Error opening subdirectory %s", fixedDirectory.c_str()));
			return;
		}

		// The default iterator constructor creates an end iterator
		done = iter == std::filesystem::directory_iterator();

		while (!done) {
			std::string filenameStr = iter->path().filename().string();
			if(iter->is_directory() &&
				(strcmp(filenameStr.c_str(), ".") != 0 && strcmp(filenameStr.c_str(), "..") != 0)) {
				AsciiString tempsearchstr(filenameStr.c_str());

				// recursively add files in subdirectories if required.
				getFileListInDirectory(tempsearchstr, originalDirectory, searchName, filenameList, searchSubdirectories);
			}

			iter++;
			done = iter == std::filesystem::directory_iterator();
		}
	}
#endif
}

Bool StdLocalFileSystem::getFileInfo(const AsciiString& filename, FileInfo *fileInfo) const
{
	std::filesystem::path path = fixFilenameFromWindowsPath(filename.str(), 0);

	if(path.empty()) {
		return FALSE;
	}

	std::error_code ec;
	auto file_size = std::filesystem::file_size(path, ec);
	if (ec)
	{
		return FALSE;
	}

	auto write_time = std::filesystem::last_write_time(path, ec);
	if (ec)
	{
		return FALSE;
	}

	// TODO: fix this to be win compatible (time since 1601)
	auto time = write_time.time_since_epoch().count();
	fileInfo->timestampHigh = time >> 32;
	fileInfo->timestampLow = time & UINT32_MAX;
	fileInfo->sizeHigh      = file_size >> 32;
	fileInfo->sizeLow  = file_size & UINT32_MAX;

	return TRUE;
}

Bool StdLocalFileSystem::createDirectory(AsciiString directory)
{
	bool result = FALSE;

	std::string fixedDirectory(directory.str());

#ifndef _WIN32
	// Replace backslashes with forward slashes on unix
	std::replace(fixedDirectory.begin(), fixedDirectory.end(), '\\', '/');
#endif

	if ((!fixedDirectory.empty()) && (fixedDirectory.length() < _MAX_DIR)) {
		// Convert to host path
		std::filesystem::path path(std::move(fixedDirectory));

		std::error_code ec;
		result = std::filesystem::create_directory(path, ec);
		if (ec) {
			result = FALSE;
		}
	}
	return result;
}

AsciiString StdLocalFileSystem::normalizePath(const AsciiString& filePath) const
{
	std::string nonNormalized(filePath.str());
#ifndef _WIN32
	// Replace backslashes with forward slashes on non-Windows platforms
	// GeneralsX @bugfix BenderAI 13/02/2026 Fixed typo: unNormalized → nonNormalized
	std::replace(nonNormalized.begin(), nonNormalized.end(), '\\', '/');
#endif
	std::filesystem::path pathNonNormalized(nonNormalized);
	return AsciiString(pathNonNormalized.lexically_normal().string().c_str());
}

#ifndef _WIN32
// GeneralsX @bugfix felipebraz 23/03/2026 Receive the asset root path from StdBIGFileSystem after it resolves
// CNC_GENERALS_ZH_PATH. Used as a fallback in fixFilenameFromWindowsPath so that loose data files
// (e.g. Data\Scripts\SkirmishScripts.scb) can be found even when cwd != asset root directory.
void StdLocalFileSystem::setAssetRootPath(const AsciiString& path)
{
	std::string p(path.str());
	std::replace(p.begin(), p.end(), '\\', '/');
	snprintf(s_assetFallbackPath, sizeof(s_assetFallbackPath), "%s", p.c_str());
	DEBUG_LOG(("StdLocalFileSystem::setAssetRootPath - asset fallback path set to '%s'", s_assetFallbackPath));
}
#endif
