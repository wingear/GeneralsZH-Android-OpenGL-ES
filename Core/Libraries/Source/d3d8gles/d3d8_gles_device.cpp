#include "d3d8_gles.h"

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
