#include "d3d8_gles.h"

UINT GXDirect3D8::GetAdapterCount() { return 1; }

HRESULT GXDirect3D8::GetAdapterDisplayMode(UINT, D3DDISPLAYMODE *m)
{
	if (!m) return D3DERR_INVALIDCALL;
	const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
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
	GXLOG("CheckDeviceFormat usage=0x%lx fmt=%d", (unsigned long)usage, (int)fmt);  // копит таблицу для G1
	return D3D_OK;  // G0: разрешаем всё; G1 сузит по реальной таблице форматов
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
	caps->VertexShaderVersion = D3DVS_VERSION(1, 1);
	caps->PixelShaderVersion  = D3DPS_VERSION(1, 1);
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
	// G0.4: контекст через SDL3 + GXDevice. Пока каркас — честный отказ.
	GXLOG("CreateDevice hwnd=%p bb=%ux%u fmt=%d (skeleton — G0.4 implements)", (void *)hwnd,
	      pp ? pp->BackBufferWidth : 0, pp ? pp->BackBufferHeight : 0,
	      pp ? (int)pp->BackBufferFormat : -1);
	if (!outDev) return D3DERR_INVALIDCALL;
	*outDev = nullptr;
	return D3DERR_NOTAVAILABLE;
}

extern "C" __attribute__((visibility("default")))
IDirect3D8 *WINAPI Direct3DCreate8(UINT sdkVersion)
{
	GXLOG("Direct3DCreate8(sdk=%u) — GX GLES backend", sdkVersion);
	return new GXDirect3D8();
}
