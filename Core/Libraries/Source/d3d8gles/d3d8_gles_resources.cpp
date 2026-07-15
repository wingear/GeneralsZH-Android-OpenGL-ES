#include "d3d8_gles.h"
#include "gx_format.h"

// GXSurface: системная память в родном формате поверхности; pitch/размер честные
// (DXT — блочные, как ждёт движок). GL-выгрузку делает владелец (GXTexture).

GXSurface::GXSurface(UINT width, UINT height, D3DFORMAT format)
{
	m_desc.Format = format;
	m_desc.Type   = D3DRTYPE_SURFACE;
	m_desc.Usage  = 0;
	m_desc.Pool   = D3DPOOL_DEFAULT;
	m_desc.MultiSampleType = D3DMULTISAMPLE_NONE;
	m_desc.Width  = width;
	m_desc.Height = height;
	m_desc.Size   = gx_surface_size(format, width, height);
}

HRESULT GXSurface::GetDesc(D3DSURFACE_DESC *desc)
{
	if (!desc) return D3DERR_INVALIDCALL;
	*desc = m_desc;
	return D3D_OK;
}

HRESULT GXSurface::LockRect(D3DLOCKED_RECT *lr, const RECT *rect, DWORD)
{
	if (!lr) return D3DERR_INVALIDCALL;
	if (m_bits.empty()) {
		if (m_released) {
			static bool warned = false;
			if (!warned) {
				GXWARN("re-Lock после освобождения CPU-копии (DXT %ux%u) — данные обнулены", m_desc.Width, m_desc.Height);
				warned = true;
			}
			m_released = false;
		}
		m_bits.resize(m_desc.Size);
	}
	const UINT pitch = gx_surface_pitch(m_desc.Format, m_desc.Width);
	uint8_t *base = m_bits.data();
	if (rect) {
		const GXFormatInfo fi = gx_format_info(m_desc.Format);
		if (fi.compressed) {
			// rect на DXT — смещение в блоках; движок так не лочит, но не падаем.
			base += (size_t)(rect->top / 4) * pitch + (size_t)(rect->left / 4) * fi.blockBytes;
		} else {
			base += (size_t)rect->top * pitch + (size_t)rect->left * fi.bytesPerPixel;
		}
	}
	lr->Pitch = (INT)pitch;
	lr->pBits = base;
	return D3D_OK;
}

HRESULT GXSurface::UnlockRect()
{
	// Поверхность может быть уровнем текстуры (Get_Surface_Level → Lock/Unlock —
	// так пишет тайлы TerrainTex): выгрузить уровень в GL.
	if (m_owner)
		m_owner->gx_upload_level(m_ownerLevel);
	return D3D_OK;
}

/*****************************************************************************
 * GXTexture: цепочка мип-уровней из GXSurface.
 */

GXTexture::GXTexture(UINT width, UINT height, UINT levels, D3DFORMAT format)
{
	if (levels == 0) {   // 0 = полная мип-цепочка до 1x1
		UINT w = width, h = height;
		levels = 1;
		while (w > 1 || h > 1) { w = (w > 1) ? w / 2 : 1; h = (h > 1) ? h / 2 : 1; ++levels; }
	}
	UINT w = width, h = height;
	m_levels.reserve(levels);
	for (UINT i = 0; i < levels; ++i) {
		GXSurface *s = new GXSurface(w, h, format);
		s->m_owner = this;
		s->m_ownerLevel = i;
		m_levels.push_back(s);
		w = (w > 1) ? w / 2 : 1;
		h = (h > 1) ? h / 2 : 1;
	}
}

GXTexture::~GXTexture()
{
	for (GXSurface *s : m_levels)
		s->Release();
	if (SDL_GL_GetCurrentContext()) {
		if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
		if (m_depthRbo) glDeleteRenderbuffers(1, &m_depthRbo);
		if (m_gl) {
			glDeleteTextures(1, &m_gl);
			// имя может быть перевыдано новой текстуре — кэш биндингов девайса
			// счёл бы её «уже привязанной»
			g_gxTexBindDirty = true;
		}
	}
}

// FBO для render-to-texture (Pillarbox рендерит весь кадр в offscreen-текстуру).
GLuint GXTexture::gx_ensure_rt()
{
	if (m_fbo)
		return m_fbo;
	if (m_levels.empty())
		return 0;
	const D3DSURFACE_DESC &d = m_levels[0]->m_desc;
	if (!m_gl) {
		glGenTextures(1, &m_gl);
		glBindTexture(GL_TEXTURE_2D, m_gl);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)d.Width, (GLsizei)d.Height,
		             0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	}
	glGenFramebuffers(1, &m_fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_gl, 0);
	glGenRenderbuffers(1, &m_depthRbo);
	glBindRenderbuffer(GL_RENDERBUFFER, m_depthRbo);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, (GLsizei)d.Width, (GLsizei)d.Height);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_depthRbo);
	const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	g_gxTexBindDirty = true;   // биндили текстуру мимо кэша девайса
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		GXWARN("FBO incomplete: 0x%x (%ux%u)", status, d.Width, d.Height);
		return 0;
	}
	GXLOG("render target FBO %u (%ux%u)", m_fbo, d.Width, d.Height);
	return m_fbo;
}

HRESULT GXTexture::GetLevelDesc(UINT level, D3DSURFACE_DESC *desc)
{
	if (level >= m_levels.size()) return D3DERR_INVALIDCALL;
	return m_levels[level]->GetDesc(desc);
}

HRESULT GXTexture::GetSurfaceLevel(UINT level, IDirect3DSurface8 **surf)
{
	if (!surf) return D3DERR_INVALIDCALL;
	*surf = nullptr;
	if (level >= m_levels.size()) return D3DERR_INVALIDCALL;
	m_levels[level]->AddRef();
	*surf = m_levels[level];
	return D3D_OK;
}

HRESULT GXTexture::LockRect(UINT level, D3DLOCKED_RECT *lr, const RECT *rect, DWORD flags)
{
	if (level >= m_levels.size()) return D3DERR_INVALIDCALL;
	return m_levels[level]->LockRect(lr, rect, flags);
}

HRESULT GXTexture::UnlockRect(UINT level)
{
	if (level >= m_levels.size()) return D3DERR_INVALIDCALL;
	HRESULT hr = m_levels[level]->UnlockRect();
	gx_upload_level(level);
	return hr;
}

void GXTexture::gx_upload_level(UINT level)
{
	GXSurface *s = m_levels[level];
	if (s->m_bits.empty())
		return;
	// TextureLoader движка умеет фоновый поток — GL там недоступен: копим dirty,
	// флаш при bind (G2) с рендер-потока.
	if (!SDL_GL_GetCurrentContext()) {
		m_dirtyMask |= (1u << level);
		return;
	}
	const D3DSURFACE_DESC &d = s->m_desc;
	std::vector<uint8_t> rgba((size_t)d.Width * d.Height * 4);
	gx_convert_to_rgba(d.Format, s->m_bits.data(),
	                   gx_surface_pitch(d.Format, d.Width), d.Width, d.Height, rgba.data());
	// Биндим без save/restore (glGetIntegerv — синхронизация с драйвером в горячем
	// пути шрифтов/террейна); кэш биндингов девайса сбрасывается флагом.
	if (!m_gl) {
		glGenTextures(1, &m_gl);
		glBindTexture(GL_TEXTURE_2D, m_gl);
		// Только уровень 0: движок заполняет не все мипы, а неполная текстура в ES
		// сэмплируется ЧЁРНЫМ (краш-курс G2). Мип-фильтрация вернётся в G4.
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	} else {
		glBindTexture(GL_TEXTURE_2D, m_gl);
	}
	glTexImage2D(GL_TEXTURE_2D, (GLint)level, GL_RGBA, (GLsizei)d.Width, (GLsizei)d.Height,
	             0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	g_gxTexUploadBytes += rgba.size();
	g_gxTexBindDirty = true;
	m_dirtyMask &= ~(1u << level);
	if (level < 32)
		m_uploadedMask |= (1u << level);
	// DXT-ассеты грузятся один раз и не перелочиваются — CPU-копию можно отдать
	// (крупнейший вклад в PSS). Несжатые (шрифты, террейн-страницы) перелочиваются.
	if (gx_format_info(d.Format).compressed) {
		std::vector<uint8_t>().swap(s->m_bits);
		s->m_released = true;
	}
	GX_GLCHECK();
}

/*****************************************************************************
 * Буферы: выгрузка всей системной копии на Unlock/bind. Орфанинг/диапазоны — G4 (перф).
 */

// Сигналы «биндинги менялись мимо кэшей девайса» — gx_apply_state сбрасывает
// свои applied-тени при взведённом флаге (выгрузки биндят буферы/текстуры).
bool g_gxBufBindDirty = false;
bool g_gxTexBindDirty = false;

// Перф-телеметрия кадра (обнуляет Present)
size_t g_gxUploadBytes = 0;
int    g_gxUploadCount = 0;
size_t g_gxTexUploadBytes = 0;

// Полный орфан-аплоад (glBufferData) — единственный путь, стабильный на Mali:
// glBufferSubData в читаемый GPU буфер стопорит драйвер, UNSYNCHRONIZED-маппинг
// рвёт геометрию в полёте (мерцающие тени зданий). Орфанинг переносит
// синхронизацию на драйвер. Заливается только записанный префикс (HWM из Lock):
// динамические пулы движка ёмкостью в сотни КБ гоняли десятки МБ/кадр впустую.
void GXVertexBuffer::gx_upload()
{
	if (!SDL_GL_GetCurrentContext())
		return;   // чужой поток: данные в m_data, выгрузит draw-путь с рендер-потока
	if (!m_gl)
		glGenBuffers(1, &m_gl);
	else if (!m_dirty)
		return;
	const GLenum usage = (m_usage & D3DUSAGE_DYNAMIC) ? GL_STREAM_DRAW : GL_STATIC_DRAW;
	const GLsizeiptr len = (GLsizeiptr)(m_hwm ? m_hwm : m_data.size());
	glBindBuffer(GL_ARRAY_BUFFER, m_gl);
	glBufferData(GL_ARRAY_BUFFER, len, m_data.data(), usage);
	g_gxUploadBytes += (size_t)len;
	++g_gxUploadCount;
	g_gxBufBindDirty = true;
	m_dirty = false;
	GX_GLCHECK();
}

// Динамические буферы: Lock ВСЕГДА отдаёт CPU-зеркало (движок пишет чуть мимо
// диапазона и изредка после Unlock — с прямой мапой это порча памяти драйвера,
// проявлялась хрипами в звуке), Unlock копирует записанный диапазон в GL через
// glMapBufferRange: DISCARD = орфан ёмкости, NOOVERWRITE = UNSYNCHRONIZED
// (движок гарантирует непересечение с читаемым GPU — DynamicVBAccess).
// Это убирает O(N²)-перезаливку растущего префикса: сотни аппендов за кадр ×
// повторный орфан всего записанного давали 23-83МБ glBufferData на шеллмапе.
// Статические буферы остаются на полном орфане: их слоты правятся точечно при
// живых соседях — мапы там рвали тени зданий, glBufferSubData стопорит Mali.
// Redraw-схема теней (DECRSAT) совместима: данные INCR-прохода лежат в GL-
// хранилище, аппенды пишут непересекающиеся диапазоны выше.
HRESULT GXVertexBuffer::Lock(UINT offset, UINT size, BYTE **data, DWORD flags)
{
	if (!data || offset >= m_data.size())
		return D3DERR_INVALIDCALL;
	UINT end = (size == 0) ? (UINT)m_data.size() : offset + size;
	if (end > m_data.size())
		end = (UINT)m_data.size();
	if (flags & D3DLOCK_DISCARD) m_hwm = end;
	else if (end > m_hwm) m_hwm = end;
	if ((m_usage & D3DUSAGE_DYNAMIC) && !(flags & D3DLOCK_READONLY)) {
		if (m_pending) {   // вложенный лок (D3D так не делает) — расширить диапазон
			if (offset < m_pendOfs) m_pendOfs = offset;
			if (end > m_pendEnd) m_pendEnd = end;
			m_pendFlags |= flags;
		} else {
			m_pending = true;
			m_pendOfs = offset;
			m_pendEnd = end;
			m_pendFlags = flags;
		}
	}
	*data = m_data.data() + offset;
	return D3D_OK;
}

HRESULT GXVertexBuffer::Unlock()
{
	if (m_pending && SDL_GL_GetCurrentContext()) {
		m_pending = false;
		if (!m_gl)
			glGenBuffers(1, &m_gl);
		glBindBuffer(GL_ARRAY_BUFFER, m_gl);
		g_gxBufBindDirty = true;
		if (!m_glStorage) {
			// первая выгрузка: посеять весь записанный префикс (включая диапазон)
			glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)m_data.size(),
			             m_hwm ? m_data.data() : nullptr, GL_STREAM_DRAW);
			m_glStorage = true;
			m_dirty = false;
			g_gxUploadBytes += m_data.size();
			++g_gxUploadCount;
			GX_GLCHECK();
			return D3D_OK;
		}
		if (m_pendFlags & D3DLOCK_DISCARD)
			glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)m_data.size(), nullptr, GL_STREAM_DRAW);
		// INVALIDATE_RANGE: диапазон переписывается целиком; без DISCARD/NOOVERWRITE
		// (flags=0) мапа синхронная — семантика обычного D3D-лока.
		const GLbitfield acc = GL_MAP_WRITE_BIT |
			((m_pendFlags & (D3DLOCK_DISCARD | D3DLOCK_NOOVERWRITE)) ? GL_MAP_UNSYNCHRONIZED_BIT : 0);
		void *p = glMapBufferRange(GL_ARRAY_BUFFER, (GLintptr)m_pendOfs,
		                           (GLsizeiptr)(m_pendEnd - m_pendOfs), acc);
		if (p) {
			memcpy(p, m_data.data() + m_pendOfs, m_pendEnd - m_pendOfs);
			glUnmapBuffer(GL_ARRAY_BUFFER);
			g_gxUploadBytes += m_pendEnd - m_pendOfs;
			++g_gxUploadCount;
		} else {
			// мапа не удалась — полный орфан записанного префикса
			GXWARN("VB map failed (ofs=%u len=%u fl=%lX) — орфан", m_pendOfs,
			       m_pendEnd - m_pendOfs, (unsigned long)m_pendFlags);
			const GLsizeiptr len = (GLsizeiptr)(m_hwm ? m_hwm : m_data.size());
			glBufferData(GL_ARRAY_BUFFER, len, m_data.data(), GL_STREAM_DRAW);
			g_gxUploadBytes += (size_t)len;
			++g_gxUploadCount;
		}
		GX_GLCHECK();
		return D3D_OK;
	}
	m_pending = false;
	m_dirty = true;
	gx_upload();
	return D3D_OK;
}

void GXIndexBuffer::gx_upload()
{
	if (!SDL_GL_GetCurrentContext())
		return;
	if (!m_gl)
		glGenBuffers(1, &m_gl);
	else if (!m_dirty)
		return;
	const GLenum usage = (m_usage & D3DUSAGE_DYNAMIC) ? GL_STREAM_DRAW : GL_STATIC_DRAW;
	const GLsizeiptr len = (GLsizeiptr)(m_hwm ? m_hwm : m_data.size());
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_gl);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, len, m_data.data(), usage);
	g_gxUploadBytes += (size_t)len;
	++g_gxUploadCount;
	g_gxBufBindDirty = true;
	m_dirty = false;
	GX_GLCHECK();
}

// Зеркало GXVertexBuffer::Lock/Unlock — см. комментарий там.
HRESULT GXIndexBuffer::Lock(UINT offset, UINT size, BYTE **data, DWORD flags)
{
	if (!data || offset >= m_data.size())
		return D3DERR_INVALIDCALL;
	UINT end = (size == 0) ? (UINT)m_data.size() : offset + size;
	if (end > m_data.size())
		end = (UINT)m_data.size();
	if (flags & D3DLOCK_DISCARD) m_hwm = end;
	else if (end > m_hwm) m_hwm = end;
	if ((m_usage & D3DUSAGE_DYNAMIC) && !(flags & D3DLOCK_READONLY)) {
		if (m_pending) {
			if (offset < m_pendOfs) m_pendOfs = offset;
			if (end > m_pendEnd) m_pendEnd = end;
			m_pendFlags |= flags;
		} else {
			m_pending = true;
			m_pendOfs = offset;
			m_pendEnd = end;
			m_pendFlags = flags;
		}
	}
	*data = m_data.data() + offset;
	return D3D_OK;
}

HRESULT GXIndexBuffer::Unlock()
{
	if (m_pending && SDL_GL_GetCurrentContext()) {
		m_pending = false;
		if (!m_gl)
			glGenBuffers(1, &m_gl);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_gl);
		g_gxBufBindDirty = true;
		if (!m_glStorage) {
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)m_data.size(),
			             m_hwm ? m_data.data() : nullptr, GL_STREAM_DRAW);
			m_glStorage = true;
			m_dirty = false;
			g_gxUploadBytes += m_data.size();
			++g_gxUploadCount;
			GX_GLCHECK();
			return D3D_OK;
		}
		if (m_pendFlags & D3DLOCK_DISCARD)
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)m_data.size(), nullptr, GL_STREAM_DRAW);
		const GLbitfield acc = GL_MAP_WRITE_BIT |
			((m_pendFlags & (D3DLOCK_DISCARD | D3DLOCK_NOOVERWRITE)) ? GL_MAP_UNSYNCHRONIZED_BIT : 0);
		void *p = glMapBufferRange(GL_ELEMENT_ARRAY_BUFFER, (GLintptr)m_pendOfs,
		                           (GLsizeiptr)(m_pendEnd - m_pendOfs), acc);
		if (p) {
			memcpy(p, m_data.data() + m_pendOfs, m_pendEnd - m_pendOfs);
			glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
			g_gxUploadBytes += m_pendEnd - m_pendOfs;
			++g_gxUploadCount;
		} else {
			GXWARN("IB map failed (ofs=%u len=%u fl=%lX) — орфан", m_pendOfs,
			       m_pendEnd - m_pendOfs, (unsigned long)m_pendFlags);
			const GLsizeiptr len = (GLsizeiptr)(m_hwm ? m_hwm : m_data.size());
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, len, m_data.data(), GL_STREAM_DRAW);
			g_gxUploadBytes += (size_t)len;
			++g_gxUploadCount;
		}
		GX_GLCHECK();
		return D3D_OK;
	}
	m_pending = false;
	m_dirty = true;
	gx_upload();
	return D3D_OK;
}

/*****************************************************************************
 * GXTexture::gx_bind — флаш отложенных уровней + bind (зовёт draw-путь).
 */

void GXTexture::gx_bind()
{
	if (m_dirtyMask) {
		const uint32_t mask = m_dirtyMask;
		for (UINT i = 0; i < m_levels.size(); ++i)
			if (mask & (1u << i))
				gx_upload_level(i);
	}
	glBindTexture(GL_TEXTURE_2D, m_gl);
	// Мип-цепочка: непрерывный диапазон загруженных уровней. При texture
	// reduction (GameLOD Medium/Low) движок вовсе НЕ заливает уровень 0 —
	// без BASE_LEVEL текстура в ES неполная и сэмплится чёрным (0,0,0,1):
	// так выглядели «чёрные блоки» пыли.
	GLint base = 0;
	while ((size_t)base < m_levels.size() && !((m_uploadedMask >> base) & 1u))
		++base;
	if ((size_t)base >= m_levels.size())
		base = 0;
	GLint top = base;
	while ((size_t)(top + 1) < m_levels.size() && ((m_uploadedMask >> (top + 1)) & 1u))
		++top;
	if (m_gl && base != m_appliedBaseLevel) {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, base);
		m_appliedBaseLevel = base;
	}
	if (m_gl && top != m_appliedMaxLevel) {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, top);
		m_appliedMaxLevel = top;
	}
}

void GXTexture::gx_sampler(GLint wrapS, GLint wrapT, GLint minF, GLint magF)
{
	if (m_wrapS != wrapS) { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS); m_wrapS = wrapS; }
	if (m_wrapT != wrapT) { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT); m_wrapT = wrapT; }
	if (m_minF != minF)   { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minF); m_minF = minF; }
	if (m_magF != magF)   { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magF); m_magF = magF; }
}
