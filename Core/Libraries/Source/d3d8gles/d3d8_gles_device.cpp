#include "d3d8_gles.h"
#include "gx_format.h"
#include <algorithm>
#include <ctime>

// Кадровые методы GXDevice. Тела G0.4 (контекст уже создан в CreateDevice);
// в каркасе G0.3 недостижимы — CreateDevice ещё возвращает NOTAVAILABLE.

GXDevice::GXDevice(SDL_Window *win, SDL_GLContext ctx, const D3DPRESENT_PARAMETERS *pp)
	: m_win(win), m_ctx(ctx)
{
	int w = 0, h = 0;
	SDL_GetWindowSizeInPixels(win, &w, &h);   // пиксели, не поинты (урок ammaarreshi)
	m_width  = (pp && pp->BackBufferWidth)  ? pp->BackBufferWidth  : (UINT)w;
	m_height = (pp && pp->BackBufferHeight) ? pp->BackBufferHeight : (UINT)h;
	m_backBuffer   = new GXSurface(m_width, m_height, D3DFMT_A8R8G8B8);
	m_depthStencil = new GXSurface(m_width, m_height, D3DFMT_D24S8);
	glViewport(0, 0, (GLsizei)m_width, (GLsizei)m_height);
	m_rtWidth = m_width;
	m_rtHeight = m_height;
	m_vpWidth = m_width;
	m_vpHeight = m_height;
	memset(&m_world, 0, sizeof(m_world)); m_world._11 = m_world._22 = m_world._33 = m_world._44 = 1.0f;
	m_view = m_world;
	m_proj = m_world;
	m_texMat[0] = m_world;
	m_texMat[1] = m_world;
	m_rs[D3DRS_ZENABLE] = 1;
	m_rs[D3DRS_ZWRITEENABLE] = 1;
	// Дефолты renderstates, которые читаются комбинированно (стенсил/маски)
	m_rs[D3DRS_STENCILFUNC] = D3DCMP_ALWAYS;
	m_rs[D3DRS_STENCILMASK] = 0xFFFFFFFFu;
	m_rs[D3DRS_STENCILWRITEMASK] = 0xFFFFFFFFu;
	m_rs[D3DRS_STENCILFAIL] = D3DSTENCILOP_KEEP;
	m_rs[D3DRS_STENCILZFAIL] = D3DSTENCILOP_KEEP;
	m_rs[D3DRS_STENCILPASS] = D3DSTENCILOP_KEEP;
	m_rs[D3DRS_COLORWRITEENABLE] = 0xF;
	m_rs[D3DRS_TEXTUREFACTOR] = 0xFFFFFFFFu;
	// Дефолты D3D8 для источников цветов материала (движок задаёт их явно,
	// но до первого Apply материала работают эти)
	m_rs[D3DRS_COLORVERTEX] = 1;
	m_rs[D3DRS_DIFFUSEMATERIALSOURCE]  = D3DMCS_COLOR1;
	m_rs[D3DRS_AMBIENTMATERIALSOURCE]  = D3DMCS_MATERIAL;
	m_rs[D3DRS_EMISSIVEMATERIALSOURCE] = D3DMCS_MATERIAL;
	// Дефолты texture stage states (D3D8): стейдж 0 модулирует текстуру с diffuse,
	// стейджи выше — выключены; адресация WRAP, фильтры LINEAR.
	for (int st = 0; st < 2; ++st) {
		m_tss[st][D3DTSS_COLOROP]   = (st == 0) ? D3DTOP_MODULATE : D3DTOP_DISABLE;
		m_tss[st][D3DTSS_COLORARG1] = D3DTA_TEXTURE;
		m_tss[st][D3DTSS_COLORARG2] = D3DTA_CURRENT;
		m_tss[st][D3DTSS_ALPHAOP]   = (st == 0) ? D3DTOP_SELECTARG1 : D3DTOP_DISABLE;
		m_tss[st][D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
		m_tss[st][D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
		m_tss[st][D3DTSS_ADDRESSU]  = D3DTADDRESS_WRAP;
		m_tss[st][D3DTSS_ADDRESSV]  = D3DTADDRESS_WRAP;
		m_tss[st][D3DTSS_MAGFILTER] = D3DTEXF_LINEAR;
		m_tss[st][D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
	}
}

HRESULT GXDevice::TestCooperativeLevel() { return D3D_OK; }
HRESULT GXDevice::BeginScene() { return D3D_OK; }
HRESULT GXDevice::EndScene()   { return D3D_OK; }

HRESULT GXDevice::Clear(DWORD count, const D3DRECT *, DWORD flags,
                        D3DCOLOR color, float z, DWORD stencil)
{
	GLbitfield mask = 0;
	if (flags & D3DCLEAR_TARGET) {
		glClearColor(((color >> 16) & 0xFF) / 255.0f, ((color >> 8) & 0xFF) / 255.0f,
		             (color & 0xFF) / 255.0f, ((color >> 24) & 0xFF) / 255.0f);
		mask |= GL_COLOR_BUFFER_BIT;
	}
	if (flags & D3DCLEAR_ZBUFFER) { glClearDepthf(z); mask |= GL_DEPTH_BUFFER_BIT; }
	if (flags & D3DCLEAR_STENCIL) { glClearStencil((GLint)stencil); mask |= GL_STENCIL_BUFFER_BIT; }
	// D3D8 Clear игнорирует write-маски renderstates, GL glClear их уважает —
	// принудительно открываем на время очистки и восстанавливаем из m_rs.
	if (flags & D3DCLEAR_TARGET)  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	if (flags & D3DCLEAR_ZBUFFER) glDepthMask(GL_TRUE);
	if (flags & D3DCLEAR_STENCIL) glStencilMask(0xFFFFFFFFu);
	glClear(mask);
	if (flags & D3DCLEAR_TARGET) {
		m_rsAppliedValid[D3DRS_COLORWRITEENABLE] = false;   // маску трогали мимо SetRenderState
		SetRenderState(D3DRS_COLORWRITEENABLE, m_rs[D3DRS_COLORWRITEENABLE]);
	}
	if (flags & D3DCLEAR_ZBUFFER) glDepthMask(m_rs[D3DRS_ZWRITEENABLE] ? GL_TRUE : GL_FALSE);
	if (flags & D3DCLEAR_STENCIL) glStencilMask(m_rs[D3DRS_STENCILWRITEMASK]);
	return D3D_OK;
}

extern int g_gxDrawCalls, g_gxTexturedDraws;   // статистика кадра (pipeline.cpp)
extern long g_gxTris;

// Форензик-дамп: файл-флаг gx_diag.txt (содержимое = число кадров) включает
// подробный лог каждого draw в gx_drawdump.txt. Снимается на живой игре в
// момент появления бага (пыль/волны/стелс) — состояния говорят сами за себя.
void GXDevice::gx_diag_poll()
{
	++m_frameNo;
	m_drawNo = 0;
	if (m_diagFrames > 0) {
		if (--m_diagFrames == 0 && m_diagFile) {
			fclose(m_diagFile);
			m_diagFile = nullptr;
			GXLOG("diag dump complete (frame %d)", m_frameNo);
		}
		return;
	}
	if (m_frameNo % 30 != 0)
		return;   // не дёргаем ФС каждый кадр
	const char *base = SDL_GetAndroidInternalStoragePath();
	if (!base)
		return;
	char flag[1024];
	snprintf(flag, sizeof(flag), "%s/gx_diag.txt", base);
	FILE *f = fopen(flag, "r");
	if (!f)
		return;
	int frames = 0;
	if (fscanf(f, "%d", &frames) != 1 || frames <= 0)
		frames = 3;
	fclose(f);
	remove(flag);
	char dump[1024];
	snprintf(dump, sizeof(dump), "%s/gx_drawdump.txt", base);
	m_diagFile = fopen(dump, "w");
	if (m_diagFile) {
		m_diagFrames = frames;
		GXLOG("diag dump armed: %d frames -> %s", frames, dump);
	}
}

HRESULT GXDevice::Present(const RECT *, const RECT *, HWND, const RGNDATA *)
{
	static int frames = 0;
	static double lastT = 0.0;
	static float ft[300];
	static int ftN = 0;
	// Телеметрия тяжёлых сцен: время внутри SwapWindow ≈ ожидание GPU/vsync
	// (CPU-часть кадра = ft - swap); объёмы выгрузок и тризы — за окно.
	static float sw[300];
	static int swN = 0;
	static double upBytesWin = 0.0, upCountWin = 0.0, texBytesWin = 0.0, trisWin = 0.0;

	gx_draw_fps_overlay();
	struct timespec s0, s1;
	clock_gettime(CLOCK_MONOTONIC, &s0);
	SDL_GL_SwapWindow(m_win);
	clock_gettime(CLOCK_MONOTONIC, &s1);
	if (swN < 300)
		sw[swN++] = (float)((s1.tv_sec - s0.tv_sec) * 1000.0 + (s1.tv_nsec - s0.tv_nsec) * 1e-6);
	upBytesWin += (double)g_gxUploadBytes;
	upCountWin += (double)g_gxUploadCount;
	texBytesWin += (double)g_gxTexUploadBytes;
	trisWin += (double)g_gxTris;
	g_gxUploadBytes = 0;
	g_gxUploadCount = 0;
	g_gxTexUploadBytes = 0;
	g_gxTris = 0;
	gx_diag_poll();

	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	const double now = (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
	if (lastT != 0.0 && ftN < 300)
		ft[ftN++] = (float)((now - lastT) * 1000.0);
	lastT = now;

	if (++frames == 1 || frames % 300 == 0) {
		float p50 = 0.0f, p95 = 0.0f, sw50 = 0.0f, sw95 = 0.0f;
		if (ftN > 10) {
			std::sort(ft, ft + ftN);
			p50 = ft[ftN / 2];
			p95 = ft[(int)(ftN * 0.95f)];
		}
		if (swN > 10) {
			std::sort(sw, sw + swN);
			sw50 = sw[swN / 2];
			sw95 = sw[(int)(swN * 0.95f)];
		}
		const double inv = (frames == 1) ? 1.0 : 1.0 / 300.0;
		GXLOG("Present frame=%d draws=%d textured=%d ft p50=%.1fms p95=%.1fms "
		      "swap p50=%.1f p95=%.1f up=%.0fKB/f n=%.0f/f tex=%.0fKB/f tris=%.1fk/f",
		      frames, g_gxDrawCalls, g_gxTexturedDraws, p50, p95,
		      sw50, sw95, upBytesWin * inv / 1024.0, upCountWin * inv,
		      texBytesWin * inv / 1024.0, trisWin * inv / 1000.0);
		ftN = 0;
		swN = 0;
		upBytesWin = upCountWin = texBytesWin = trisWin = 0.0;
	}
	g_gxDrawCalls = 0;
	g_gxTexturedDraws = 0;
	return D3D_OK;
}

HRESULT GXDevice::GetBackBuffer(UINT, D3DBACKBUFFER_TYPE, IDirect3DSurface8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	m_backBuffer->AddRef(); *out = m_backBuffer; return D3D_OK;
}

HRESULT GXDevice::GetRenderTarget(IDirect3DSurface8 **out)
{
	return GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, out);
}

HRESULT GXDevice::GetDepthStencilSurface(IDirect3DSurface8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	m_depthStencil->AddRef(); *out = m_depthStencil; return D3D_OK;
}

HRESULT GXDevice::SetViewport(const D3DVIEWPORT8 *vp)
{
	if (!vp) return D3DERR_INVALIDCALL;
	// D3D: Y вниз от верхнего края; GL: от нижнего. НО во FBO мы рендерим с
	// uFlipY=-1 (D3D-верх ложится в строку 0 текстуры), поэтому прямоугольник
	// вьюпорта НЕ инвертируем — иначе двойной переворот: 3D-вью боя (2392x864
	// при Y=0, низ под панель) уезжал вниз, сверху чёрная полоса, тапы мимо.
	const GLint glY = m_curFbo ? (GLint)vp->Y
	                           : (GLint)(m_rtHeight - vp->Y - vp->Height);
	glViewport((GLint)vp->X, glY, (GLsizei)vp->Width, (GLsizei)vp->Height);
	m_vpWidth = vp->Width;
	m_vpHeight = vp->Height;
	glDepthRangef(vp->MinZ, vp->MaxZ);
	return D3D_OK;
}

HRESULT GXDevice::GetDisplayMode(D3DDISPLAYMODE *m)
{
	if (!m) return D3DERR_INVALIDCALL;
	m->Width = m_width; m->Height = m_height; m->RefreshRate = 60; m->Format = D3DFMT_X8R8G8B8;
	return D3D_OK;
}

HRESULT GXDevice::GetDeviceCaps(D3DCAPS8 *caps)
{
	if (!caps) return D3DERR_INVALIDCALL;
	gx_fill_caps(caps);
	return D3D_OK;
}

/*****************************************************************************
 * Создание ресурсов — системная память (GL-выгрузка в G1).
 */

HRESULT GXDevice::CreateTexture(UINT w, UINT h, UINT levels, DWORD, D3DFORMAT fmt, D3DPOOL, IDirect3DTexture8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	*out = new GXTexture(w, h, levels, fmt);
	return D3D_OK;
}

HRESULT GXDevice::CreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	*out = new GXVertexBuffer(length, usage, fvf, pool);
	return D3D_OK;
}

HRESULT GXDevice::CreateIndexBuffer(UINT length, DWORD usage, D3DFORMAT fmt, D3DPOOL pool, IDirect3DIndexBuffer8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	*out = new GXIndexBuffer(length, usage, fmt, pool);
	return D3D_OK;
}

HRESULT GXDevice::CreateRenderTarget(UINT w, UINT h, D3DFORMAT fmt, D3DMULTISAMPLE_TYPE, WINBOOL, IDirect3DSurface8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	*out = new GXSurface(w, h, fmt);
	return D3D_OK;
}

HRESULT GXDevice::CreateDepthStencilSurface(UINT w, UINT h, D3DFORMAT fmt, D3DMULTISAMPLE_TYPE, IDirect3DSurface8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	*out = new GXSurface(w, h, fmt);
	return D3D_OK;
}

HRESULT GXDevice::CreateImageSurface(UINT w, UINT h, D3DFORMAT fmt, IDirect3DSurface8 **out)
{
	if (!out) return D3DERR_INVALIDCALL;
	*out = new GXSurface(w, h, fmt);
	return D3D_OK;
}

// CPU-копия поверхность→поверхность + выгрузка в GL, если приёмник — уровень
// текстуры. Путь текста: Render2DSentence блитит глифы в ImageSurface и копирует
// в текстуру ИМЕННО этим вызовом (render2dsentence.cpp Build_Textures).
HRESULT GXDevice::CopyRects(IDirect3DSurface8 *srcS, const RECT *rects, UINT rectCount,
                            IDirect3DSurface8 *dstS, const POINT *points)
{
	GXSurface *src = static_cast<GXSurface *>(srcS);
	GXSurface *dst = static_cast<GXSurface *>(dstS);
	if (!src || !dst) return D3DERR_INVALIDCALL;
	if (src->m_desc.Format != dst->m_desc.Format) {
		GXWARN("CopyRects format mismatch %d != %d", (int)src->m_desc.Format, (int)dst->m_desc.Format);
		return D3DERR_INVALIDCALL;
	}
	// Захват КАДРА в текстуру (система Smudge — тепловое марево выхлопов и
	// микроволновки — копирует бэкбуфер целиком раз в кадр): GPU-копия текущего
	// FBO в GL-текстуру приёмника без CPU-раундтрипа. Ориентация совпадает:
	// uFlipY=-1 кладёт D3D-верх в строку 0 и там, и там.
	if (src == m_backBuffer && dst->m_owner != nullptr && SDL_GL_GetCurrentContext()) {
		if (dst->m_owner->gx_ensure_rt() != 0) {   // гарантирует GL-текстуру приёмника
			// ensure_rt при первом вызове оставляет забинденным FB 0 — вернуть сценовый
			glBindFramebuffer(GL_FRAMEBUFFER, m_curFbo);
			const UINT w = (dst->m_desc.Width < (UINT)m_rtWidth) ? dst->m_desc.Width : (UINT)m_rtWidth;
			const UINT h = (dst->m_desc.Height < (UINT)m_rtHeight) ? dst->m_desc.Height : (UINT)m_rtHeight;
			glBindTexture(GL_TEXTURE_2D, dst->m_owner->gx_gl());
			glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, (GLsizei)w, (GLsizei)h);
			glBindTexture(GL_TEXTURE_2D, 0);
			g_gxTexBindDirty = true;   // биндили мимо кэша девайса
			GX_GLCHECK();
			return D3D_OK;
		}
	}
	// Источник — render target (тени-проекции вертолётов и т.п.): контент живёт
	// на GPU, CPU-копии нет — читаем FBO. Формат RT всегда A8R8G8B8. RT
	// переиспользуется под каждую тень — копию не кэшируем (сброс в конце).
	bool srcFromReadback = false;
	if (src->m_bits.empty() && src->m_owner != nullptr && SDL_GL_GetCurrentContext()) {
		const GLuint fbo = src->m_owner->gx_ensure_rt();
		if (fbo && src->m_desc.Format == D3DFMT_A8R8G8B8) {
			const UINT w = src->m_desc.Width, h = src->m_desc.Height;
			std::vector<uint8_t> rgba((size_t)w * h * 4);
			GLint prevFbo = 0;
			glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
			glBindFramebuffer(GL_FRAMEBUFFER, fbo);
			glReadPixels(0, 0, (GLsizei)w, (GLsizei)h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
			glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prevFbo);
			// uFlipY=-1 при рендере в FBO кладёт D3D-верх в строку 0 — порядок строк
			// уже D3D-шный; остаётся RGBA → BGRA (память A8R8G8B8).
			src->m_bits.resize((size_t)w * h * 4);
			for (size_t i = 0; i < (size_t)w * h; ++i) {
				src->m_bits[i * 4 + 0] = rgba[i * 4 + 2];
				src->m_bits[i * 4 + 1] = rgba[i * 4 + 1];
				src->m_bits[i * 4 + 2] = rgba[i * 4 + 0];
				src->m_bits[i * 4 + 3] = rgba[i * 4 + 3];
			}
			srcFromReadback = true;
			GX_GLCHECK();
		}
	}
	if (src->m_bits.empty())
		return D3D_OK;   // в источнике ничего не рисовали
	if (dst->m_bits.empty())
		dst->m_bits.resize(dst->m_desc.Size);

	const GXFormatInfo fi = gx_format_info(src->m_desc.Format);
	const UINT bpp = fi.compressed ? 0 : fi.bytesPerPixel;
	const UINT srcPitch = gx_surface_pitch(src->m_desc.Format, src->m_desc.Width);
	const UINT dstPitch = gx_surface_pitch(dst->m_desc.Format, dst->m_desc.Width);

	if (!rects || rectCount == 0) {
		// вся поверхность
		const UINT rows = fi.compressed ? (src->m_desc.Height + 3) / 4 : src->m_desc.Height;
		const UINT rowBytes = srcPitch < dstPitch ? srcPitch : dstPitch;
		const UINT maxRows = fi.compressed ? (dst->m_desc.Height + 3) / 4 : dst->m_desc.Height;
		for (UINT y = 0; y < rows && y < maxRows; ++y)
			memcpy(dst->m_bits.data() + (size_t)y * dstPitch, src->m_bits.data() + (size_t)y * srcPitch, rowBytes);
	} else if (bpp) {
		for (UINT i = 0; i < rectCount; ++i) {
			const RECT &r = rects[i];
			const LONG dx = points ? points[i].x : r.left;
			const LONG dy = points ? points[i].y : r.top;
			const UINT wpx = (UINT)(r.right - r.left), hpx = (UINT)(r.bottom - r.top);
			for (UINT y = 0; y < hpx; ++y)
				memcpy(dst->m_bits.data() + ((size_t)(dy + y) * dstPitch) + (size_t)dx * bpp,
				       src->m_bits.data() + ((size_t)(r.top + y) * srcPitch) + (size_t)r.left * bpp,
				       (size_t)wpx * bpp);
		}
	}
	if (dst->m_owner)
		dst->m_owner->gx_upload_level(dst->m_ownerLevel);
	if (srcFromReadback)
		std::vector<uint8_t>().swap(src->m_bits);
	return D3D_OK;
}
