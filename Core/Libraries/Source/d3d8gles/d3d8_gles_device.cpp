#include "d3d8_gles.h"
#include "gx_format.h"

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
	memset(&m_world, 0, sizeof(m_world)); m_world._11 = m_world._22 = m_world._33 = m_world._44 = 1.0f;
	m_view = m_world;
	m_proj = m_world;
	// Дефолты renderstates, которые читаются комбинированно (стенсил/маски)
	m_rs[D3DRS_STENCILFUNC] = D3DCMP_ALWAYS;
	m_rs[D3DRS_STENCILMASK] = 0xFFFFFFFFu;
	m_rs[D3DRS_STENCILWRITEMASK] = 0xFFFFFFFFu;
	m_rs[D3DRS_STENCILFAIL] = D3DSTENCILOP_KEEP;
	m_rs[D3DRS_STENCILZFAIL] = D3DSTENCILOP_KEEP;
	m_rs[D3DRS_STENCILPASS] = D3DSTENCILOP_KEEP;
	m_rs[D3DRS_COLORWRITEENABLE] = 0xF;
	m_rs[D3DRS_TEXTUREFACTOR] = 0xFFFFFFFFu;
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
		// G0-верификация: форсим magenta, чтобы отличить наш кадр от чего угодно.
		glClearColor(1.0f, 0.0f, 1.0f, 1.0f);
		(void)color;  // G1: раскодировать D3DCOLOR (ARGB) в нормированные компоненты
		mask |= GL_COLOR_BUFFER_BIT;
	}
	if (flags & D3DCLEAR_ZBUFFER) { glClearDepthf(z); mask |= GL_DEPTH_BUFFER_BIT; }
	if (flags & D3DCLEAR_STENCIL) { glClearStencil((GLint)stencil); mask |= GL_STENCIL_BUFFER_BIT; }
	glClear(mask);
	return D3D_OK;
}

extern int g_gxDrawCalls, g_gxTexturedDraws;   // статистика кадра (pipeline.cpp)

HRESULT GXDevice::Present(const RECT *, const RECT *, HWND, const RGNDATA *)
{
	static int frames = 0;
	gx_draw_fps_overlay();
	SDL_GL_SwapWindow(m_win);
	if (++frames == 1 || frames % 300 == 0)
		GXLOG("Present frame=%d draws=%d textured=%d", frames, g_gxDrawCalls, g_gxTexturedDraws);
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
	// D3D: Y вниз от верхнего края; GL: от нижнего. Высота — ТЕКУЩЕГО таргета (FBO может отличаться).
	glViewport((GLint)vp->X, (GLint)(m_rtHeight - vp->Y - vp->Height), (GLsizei)vp->Width, (GLsizei)vp->Height);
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
	return D3D_OK;
}
