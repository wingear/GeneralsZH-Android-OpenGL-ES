#include "d3d8_gles.h"

UINT GXDirect3D8::GetAdapterCount() { return 1; }

HRESULT GXDirect3D8::GetAdapterDisplayMode(UINT, D3DDISPLAYMODE *m)
{
	if (!m) return D3DERR_INVALIDCALL;
	// GX-ASAN: SDL_GetCurrentDisplayMode отдаёт тегированный (TBI) указатель — снимаем
	// тег перед чтением полей (dm->w/h) инструментированным кодом.
	const SDL_DisplayMode *dm = (const SDL_DisplayMode *)gx_untag_ptr(SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay()));
	m->Width  = dm ? (UINT)dm->w : 1080;
	m->Height = dm ? (UINT)dm->h : 2392;
	m->RefreshRate = dm ? (UINT)dm->refresh_rate : 60;
	m->Format = D3DFMT_X8R8G8B8;
	return D3D_OK;
}

HRESULT GXDirect3D8::GetAdapterIdentifier(UINT, DWORD, D3DADAPTER_IDENTIFIER8 *id)
{
	if (!id) return D3DERR_INVALIDCALL;
	memset(id, 0, sizeof(*id));
	strncpy(id->Driver, "GX-GLES", sizeof(id->Driver) - 1);
	// Имя двигает автодетект LOD движка: даём узнаваемое GPU-имя высокого класса.
	strncpy(id->Description, "GeForce4 Ti 4600 (GX-GLES)", sizeof(id->Description) - 1);
	id->VendorId = 0x10DE;
	return D3D_OK;
}

UINT GXDirect3D8::GetAdapterModeCount(UINT) { return 1; }

HRESULT GXDirect3D8::EnumAdapterModes(UINT a, UINT, D3DDISPLAYMODE *m)
{
	return GetAdapterDisplayMode(a, m);
}

HRESULT GXDirect3D8::CheckDeviceFormat(UINT, D3DDEVTYPE, D3DFORMAT, DWORD usage, D3DRESOURCETYPE, D3DFORMAT fmt)
{
	// G1: честная таблица — только то, что GL-путь реально умеет (DXT — CPU-декод,
	// у Mali нет s3tc). Таблица запросов движка снята с устройства 2026-07-10.
	bool ok = false;
	if (usage & D3DUSAGE_DEPTHSTENCIL) {
		ok = (fmt == D3DFMT_D24S8 || fmt == D3DFMT_D16);
	} else if (usage & D3DUSAGE_RENDERTARGET) {
		ok = (fmt == D3DFMT_A8R8G8B8 || fmt == D3DFMT_X8R8G8B8 || fmt == D3DFMT_R5G6B5);
	} else {
		switch (fmt) {
		case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: case D3DFMT_R5G6B5:
		case D3DFMT_A1R5G5B5: case D3DFMT_A4R4G4B4:
		case D3DFMT_L8: case D3DFMT_A8:
		case D3DFMT_DXT1: case D3DFMT_DXT2: case D3DFMT_DXT3:
		case D3DFMT_DXT4: case D3DFMT_DXT5:
			ok = true; break;
		default:
			break;
		}
	}
	return ok ? D3D_OK : D3DERR_NOTAVAILABLE;
}

void gx_fill_caps(D3DCAPS8 *caps)
{
	memset(caps, 0, sizeof(*caps));
	caps->DeviceType = D3DDEVTYPE_HAL;
	caps->MaxTextureWidth = 4096;  caps->MaxTextureHeight = 4096;
	caps->MaxSimultaneousTextures = 4;
	caps->MaxTextureBlendStages  = 4;
	caps->MaxStreams = 4;
	caps->MaxActiveLights = 8;
	// Шейдерные версии 0: форсим fixed-function пути движка (у W3DShaderManager/
	// W3DWater есть fallback для GeForce2-класса) — ровно то, что реализует бэкенд.
	caps->VertexShaderVersion = D3DVS_VERSION(0, 0);
	caps->PixelShaderVersion  = D3DPS_VERSION(0, 0);
	caps->DevCaps = D3DDEVCAPS_HWTRANSFORMANDLIGHT | D3DDEVCAPS_HWRASTERIZATION;
	caps->TextureCaps = D3DPTEXTURECAPS_MIPMAP | D3DPTEXTURECAPS_ALPHA | D3DPTEXTURECAPS_CUBEMAP;
	caps->RasterCaps  = D3DPRASTERCAPS_FOGVERTEX | D3DPRASTERCAPS_FOGTABLE | D3DPRASTERCAPS_ZBIAS;
	caps->TextureFilterCaps = D3DPTFILTERCAPS_MAGFLINEAR | D3DPTFILTERCAPS_MINFLINEAR | D3DPTFILTERCAPS_MIPFLINEAR;
	caps->SrcBlendCaps = 0x1FFF; caps->DestBlendCaps = 0x1FFF;  // все blend-факторы
	caps->TextureOpCaps = 0x3FFFFFF;                            // все texture ops
	caps->MaxTextureAspectRatio = 4096;
}

HRESULT GXDirect3D8::GetDeviceCaps(UINT, D3DDEVTYPE, D3DCAPS8 *caps)
{
	if (!caps) return D3DERR_INVALIDCALL;
	gx_fill_caps(caps);
	return D3D_OK;  // если dx8caps.cpp отвергнет — его лог укажет недостающий бит
}

HRESULT GXDirect3D8::CreateDevice(UINT, D3DDEVTYPE, HWND hwnd, DWORD,
                                  D3DPRESENT_PARAMETERS *pp, IDirect3DDevice8 **outDev)
{
	GXLOG("CreateDevice hwnd=%p bb=%ux%u fmt=%d", (void *)hwnd,
	      pp ? pp->BackBufferWidth : 0, pp ? pp->BackBufferHeight : 0,
	      pp ? (int)pp->BackBufferFormat : -1);
	if (!outDev) return D3DERR_INVALIDCALL;
	*outDev = nullptr;

	// HWND == SDL_Window* (движок передаёт ApplicationHWnd = TheSDL3Window).
	SDL_Window *win = (SDL_Window *)hwnd;
	GXLOG("hwnd as SDL_Window: id=%u", (unsigned)SDL_GetWindowID(win));
	SDL_GLContext ctx = SDL_GL_CreateContext(win);
	if (!ctx) {
		GXWARN("SDL_GL_CreateContext failed: %s", SDL_GetError());
		return D3DERR_NOTAVAILABLE;
	}
	SDL_GL_MakeCurrent(win, ctx);
	SDL_GL_SetSwapInterval(1);
	GXLOG("GL_VERSION  = %s", (const char *)glGetString(GL_VERSION));
	GXLOG("GL_RENDERER = %s", (const char *)glGetString(GL_RENDERER));

	GXDevice *dev = new GXDevice(win, ctx, pp);
	*outDev = dev;
	GXLOG("CreateDevice OK");
	return D3D_OK;
}

// Сглаживание — расширение поверх D3D8, его зовёт DX8Wrapper (dlsym; у других
// бэкендов этих символов нет). Основной таргет — оффскрин-текстура кадра
// (пилларбокс): MSAA собирается только для неё, FXAA — в её выводе на экран.
extern "C" __attribute__((visibility("default")))
void GX_SetMainRenderTarget(IDirect3DTexture8 *tex)
{
	g_gxMainRt = static_cast<GXTexture *>(tex);
}

extern "C" __attribute__((visibility("default")))
void GX_SetAntiAliasing(int msaaSamples, int fxaa)
{
	g_gxMsaaSamples = msaaSamples > 1 ? msaaSamples : 0;
	g_gxFxaa = fxaa != 0;
	GXLOG("anti-aliasing: MSAA %d, FXAA %d", g_gxMsaaSamples, (int)g_gxFxaa);
}

extern "C" __attribute__((visibility("default")))
IDirect3D8 *WINAPI Direct3DCreate8(UINT sdkVersion)
{
	GXLOG("Direct3DCreate8(sdk=%u) — GX GLES backend", sdkVersion);
	return new GXDirect3D8();
}
