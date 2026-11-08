#pragma once
// libd3d8_gles: drop-in подмножество Direct3D 8 поверх OpenGL ES 3.0.
// ВАЖНО: те же заголовки, что у движка (ABI!) — include/native{,/windows,/directx}
// из references/fbraz3-dxvk; пути даёт CMake. Никаких настоящих windows.h.
#include <windows.h>   // native-шим DXVK
#include <d3d8.h>
#include <SDL3/SDL.h>
#include <GLES3/gl3.h>
#include <atomic>
#include <cstring>
#include <vector>
#include "gx_log.h"

class GXDevice;
class GXSurface;
class GXTexture;

// Сигналы «GL-биндинги менялись мимо draw-пути» (выгрузки буферов/текстур,
// захват кадра, удаление текстур): gx_apply_state сбрасывает свои applied-тени.
extern bool g_gxBufBindDirty;
extern bool g_gxTexBindDirty;
// Сглаживание (GX_SetAntiAliasing / GX_SetMainRenderTarget, вызывает DX8Wrapper):
// MSAA только у основного оффскрин-таргета кадра (пилларбокс), на Mali — тайловое
// EXT_multisampled_render_to_texture; FXAA — шейдером в композите этого таргета на экран.
class GXTexture;
extern GXTexture *g_gxMainRt;
extern int g_gxMsaaSamples;   // 0/1 = выкл, иначе желаемое число сэмплов
extern bool g_gxFxaa;

// Перф-телеметрия кадра (обнуляет Present): куда уходит время тяжёлых сцен.
extern size_t g_gxUploadBytes;     // байты glBufferData буферов за кадр (вкл. scratch UP)
extern int    g_gxUploadCount;     // число glBufferData за кадр
extern size_t g_gxTexUploadBytes;  // байты glTexImage2D за кадр
extern long   g_gxTris;            // примитивы за кадр

// Общая реализация IUnknown: интрузивный счётчик, delete при 0.
// QueryInterface без разбора IID — движок запрашивает только сам интерфейс.
#define GX_IUNKNOWN_IMPL \
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **out) override { \
		if (!out) return D3DERR_INVALIDCALL; *out = this; AddRef(); return S_OK; } \
	ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)++m_ref; } \
	ULONG STDMETHODCALLTYPE Release() override { \
		LONG r = --m_ref; if (r == 0) delete this; return (ULONG)r; }

// Заполнение возможностей "устройства" — общая точка для IDirect3D8::GetDeviceCaps
// и IDirect3DDevice8::GetDeviceCaps (движок читает оба пути).
void gx_fill_caps(D3DCAPS8 *caps);

/*****************************************************************************
 * GXSurface — системная память + Desc; GL-сторона появляется в G1.
 */
class GXSurface final : public IDirect3DSurface8 {
public:
	GXSurface(UINT width, UINT height, D3DFORMAT format);

	GX_IUNKNOWN_IMPL
	HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **dev) override { if (dev) *dev = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, const void *, DWORD, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, void *, DWORD *) override { GX_STUB(D3DERR_NOTFOUND); }
	HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetContainer(REFIID, void **container) override { if (container) *container = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE GetDesc(D3DSURFACE_DESC *desc) override;
	HRESULT STDMETHODCALLTYPE LockRect(D3DLOCKED_RECT *, const RECT *, DWORD) override;
	HRESULT STDMETHODCALLTYPE UnlockRect() override;

	D3DSURFACE_DESC m_desc = {};
	std::vector<uint8_t> m_bits;   // системная память под LockRect (G1)
	GXTexture *m_owner = nullptr;  // родительская текстура (для SetRenderTarget→FBO)
	UINT m_ownerLevel = 0;
	bool m_released = false;       // CPU-копия отдана после аплоада (DXT)

private:
	std::atomic<LONG> m_ref{1};
};

/*****************************************************************************
 * GXTexture — системная память по мип-уровням (GXSurface на уровень).
 * GL-выгрузка — G1; этого достаточно, чтобы движок дожил до Present.
 */
class GXTexture final : public IDirect3DTexture8 {
public:
	GXTexture(UINT width, UINT height, UINT levels, D3DFORMAT format);
	~GXTexture();

	GX_IUNKNOWN_IMPL
	// IDirect3DResource8
	HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **dev) override { if (dev) *dev = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, const void *, DWORD, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, void *, DWORD *) override { GX_STUB(D3DERR_NOTFOUND); }
	HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { GX_STUB(D3D_OK); }
	DWORD   STDMETHODCALLTYPE SetPriority(DWORD) override { GX_STUB(0); }
	DWORD   STDMETHODCALLTYPE GetPriority() override { GX_STUB(0); }
	void    STDMETHODCALLTYPE PreLoad() override { GX_STUB_VOID(); }
	D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override { return D3DRTYPE_TEXTURE; }
	// IDirect3DBaseTexture8
	DWORD STDMETHODCALLTYPE SetLOD(DWORD) override { return 0; }
	DWORD STDMETHODCALLTYPE GetLOD() override { return 0; }
	DWORD STDMETHODCALLTYPE GetLevelCount() override { return (DWORD)m_levels.size(); }
	// IDirect3DTexture8
	HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT level, D3DSURFACE_DESC *desc) override;
	HRESULT STDMETHODCALLTYPE GetSurfaceLevel(UINT level, IDirect3DSurface8 **surf) override;
	HRESULT STDMETHODCALLTYPE LockRect(UINT level, D3DLOCKED_RECT *lr, const RECT *rect, DWORD flags) override;
	HRESULT STDMETHODCALLTYPE UnlockRect(UINT level) override;
	HRESULT STDMETHODCALLTYPE AddDirtyRect(const RECT *) override { return D3D_OK; }

	void gx_upload_level(UINT level);   // конверсия m_bits уровня → glTexImage2D
	void gx_bind();                     // флаш dirtyMask + glBindTexture + MAX_LEVEL по загруженным мипам
	// Применяет сэмплер-стейты только при изменении (текстура должна быть привязана).
	void gx_sampler(GLint wrapS, GLint wrapT, GLint minF, GLint magF);
	// Проверка без применения: нужен ли glTexParameteri (тогда звать gx_sampler
	// с активным юнитом этой текстуры).
	bool gx_sampler_differs(GLint wrapS, GLint wrapT, GLint minF, GLint magF) const {
		return m_wrapS != wrapS || m_wrapT != wrapT || m_minF != minF || m_magF != magF;
	}
	int gx_top_level() const { return m_appliedMaxLevel; }   // доступная вершина мип-цепочки
	bool gx_dirty() const { return m_dirtyMask != 0; }       // есть невыгруженные уровни
	GLuint gx_gl() const { return m_gl; }
	// --- диагностика (форензик-дамп draw-состояний) ---
	UINT gx_width() const { return m_levels.empty() ? 0 : m_levels[0]->m_desc.Width; }
	UINT gx_height() const { return m_levels.empty() ? 0 : m_levels[0]->m_desc.Height; }
	int gx_format() const { return m_levels.empty() ? 0 : (int)m_levels[0]->m_desc.Format; }
	uint32_t gx_uploaded() const { return m_uploadedMask; }
	GLuint gx_ensure_rt();              // FBO с этой текстурой как color attachment (render-to-texture)
	void gx_release_rt();               // снести FBO+depth (текстура остаётся), следующий ensure пересоздаст

private:
	std::atomic<LONG> m_ref{1};
	std::vector<GXSurface *> m_levels;
	GLuint m_gl = 0;
	GLuint m_fbo = 0;           // render-to-texture (Pillarbox и др.)
	GLuint m_depthRbo = 0;
	int m_fboSamples = 0;       // MSAA-сэмплы, с которыми собран m_fbo (0 = без MSAA)
	uint32_t m_dirtyMask = 0;   // уровни, не выгруженные из-за чужого потока (флаш на bind в G2)
	uint32_t m_uploadedMask = 0;   // какие уровни реально доехали до GL
	GLint m_appliedMaxLevel = 0;
	GLint m_appliedBaseLevel = 0;
	GLint m_wrapS = 0, m_wrapT = 0, m_minF = 0, m_magF = 0;   // кэш сэмплера
};

/*****************************************************************************
 * GXVertexBuffer / GXIndexBuffer — заглушки до G1.
 */
class GXVertexBuffer final : public IDirect3DVertexBuffer8 {
public:
	GXVertexBuffer(UINT length, DWORD usage, DWORD fvf, D3DPOOL pool)
		: m_data(length), m_usage(usage), m_fvf(fvf), m_pool(pool) {}

	GX_IUNKNOWN_IMPL
	HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **dev) override { if (dev) *dev = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, const void *, DWORD, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, void *, DWORD *) override { GX_STUB(D3DERR_NOTFOUND); }
	HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { GX_STUB(D3D_OK); }
	DWORD   STDMETHODCALLTYPE SetPriority(DWORD) override { GX_STUB(0); }
	DWORD   STDMETHODCALLTYPE GetPriority() override { GX_STUB(0); }
	void    STDMETHODCALLTYPE PreLoad() override { GX_STUB_VOID(); }
	D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override { return D3DRTYPE_VERTEXBUFFER; }
	// Lock отдаёт CPU-зеркало, Unlock орфанит записанный префикс (HWM) в GL.
	// ВНИМАНИЕ: диапазонные мапы (glMapBufferRange на Unlock) уже пробовали
	// ДВАЖДЫ — оба раза хрипы в звуке на Mali (даже гибрид без выдачи мапы
	// движку); INVALIDATE_RANGE вешает первый кадр. Не возвращаться без
	// решения корня (см. память проекта).
	HRESULT STDMETHODCALLTYPE Lock(UINT offset, UINT size, BYTE **data, DWORD flags) override;
	HRESULT STDMETHODCALLTYPE Unlock() override;
	void gx_upload();   // m_data[0..hwm) → GL-буфер (создаёт при первом вызове)
	HRESULT STDMETHODCALLTYPE GetDesc(D3DVERTEXBUFFER_DESC *desc) override {
		if (!desc) return D3DERR_INVALIDCALL;
		desc->Format = D3DFMT_VERTEXDATA; desc->Type = D3DRTYPE_VERTEXBUFFER;
		desc->Usage = m_usage; desc->Pool = m_pool; desc->Size = (UINT)m_data.size(); desc->FVF = m_fvf;
		return D3D_OK;
	}

	std::vector<uint8_t> m_data;   // системная память под Lock

	GLuint gx_gl() const { return m_gl; }

private:
	std::atomic<LONG> m_ref{1};
	DWORD m_usage; DWORD m_fvf; D3DPOOL m_pool;
	GLuint m_gl = 0;
	bool m_dirty = false;
	UINT m_hwm = 0;   // записанный префикс с последнего DISCARD (см. Lock)
};

class GXIndexBuffer final : public IDirect3DIndexBuffer8 {
public:
	GXIndexBuffer(UINT length, DWORD usage, D3DFORMAT format, D3DPOOL pool)
		: m_data(length), m_usage(usage), m_format(format), m_pool(pool) {}

	GX_IUNKNOWN_IMPL
	HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **dev) override { if (dev) *dev = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, const void *, DWORD, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, void *, DWORD *) override { GX_STUB(D3DERR_NOTFOUND); }
	HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { GX_STUB(D3D_OK); }
	DWORD   STDMETHODCALLTYPE SetPriority(DWORD) override { GX_STUB(0); }
	DWORD   STDMETHODCALLTYPE GetPriority() override { GX_STUB(0); }
	void    STDMETHODCALLTYPE PreLoad() override { GX_STUB_VOID(); }
	D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override { return D3DRTYPE_INDEXBUFFER; }
	// См. комментарий у GXVertexBuffer::Lock.
	HRESULT STDMETHODCALLTYPE Lock(UINT offset, UINT size, BYTE **data, DWORD flags) override;
	HRESULT STDMETHODCALLTYPE Unlock() override;
	void gx_upload();   // m_data[0..hwm) → GL-буфер (создаёт при первом вызове)
	HRESULT STDMETHODCALLTYPE GetDesc(D3DINDEXBUFFER_DESC *desc) override {
		if (!desc) return D3DERR_INVALIDCALL;
		desc->Format = m_format; desc->Type = D3DRTYPE_INDEXBUFFER;
		desc->Usage = m_usage; desc->Pool = m_pool; desc->Size = (UINT)m_data.size();
		return D3D_OK;
	}

	std::vector<uint8_t> m_data;   // системная память под Lock

	GLuint gx_gl() const { return m_gl; }

private:
	std::atomic<LONG> m_ref{1};
	DWORD m_usage; D3DFORMAT m_format; D3DPOOL m_pool;
	GLuint m_gl = 0;
	bool m_dirty = false;
	UINT m_hwm = 0;   // записанный префикс с последнего DISCARD (см. Lock)
};

/*****************************************************************************
 * GXDevice — IDirect3DDevice8. В G0 реализованы только кадровые методы,
 * остальное GX_STUB (их лог = ворклист G1).
 */
class GXDevice final : public IDirect3DDevice8 {
public:
	GXDevice(SDL_Window *win, SDL_GLContext ctx, const D3DPRESENT_PARAMETERS *pp);

	GX_IUNKNOWN_IMPL
	// --- реализуемые в G0.4 (d3d8_gles_device.cpp) ---
	HRESULT STDMETHODCALLTYPE TestCooperativeLevel() override;
	HRESULT STDMETHODCALLTYPE BeginScene() override;
	HRESULT STDMETHODCALLTYPE EndScene() override;
	HRESULT STDMETHODCALLTYPE Clear(DWORD rect_count, const D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil) override;
	HRESULT STDMETHODCALLTYPE Present(const RECT *src, const RECT *dst, HWND wnd, const RGNDATA *dirty) override;
	HRESULT STDMETHODCALLTYPE GetBackBuffer(UINT idx, D3DBACKBUFFER_TYPE type, IDirect3DSurface8 **out) override;
	HRESULT STDMETHODCALLTYPE GetRenderTarget(IDirect3DSurface8 **out) override;
	HRESULT STDMETHODCALLTYPE GetDepthStencilSurface(IDirect3DSurface8 **out) override;
	HRESULT STDMETHODCALLTYPE SetViewport(const D3DVIEWPORT8 *vp) override;
	HRESULT STDMETHODCALLTYPE GetDisplayMode(D3DDISPLAYMODE *mode) override;
	HRESULT STDMETHODCALLTYPE GetDeviceCaps(D3DCAPS8 *caps) override;

	// --- G2: конвейер (d3d8_gles_pipeline.cpp) ---
	HRESULT STDMETHODCALLTYPE SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX *m) override;
	HRESULT STDMETHODCALLTYPE GetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *m) override;
	HRESULT STDMETHODCALLTYPE SetVertexShader(DWORD handle) override;
	HRESULT STDMETHODCALLTYPE GetVertexShader(DWORD *handle) override;
	HRESULT STDMETHODCALLTYPE SetStreamSource(UINT stream, IDirect3DVertexBuffer8 *vb, UINT stride) override;
	HRESULT STDMETHODCALLTYPE SetIndices(IDirect3DIndexBuffer8 *ib, UINT baseVertexIndex) override;
	HRESULT STDMETHODCALLTYPE SetTexture(DWORD stage, IDirect3DBaseTexture8 *tex) override;
	HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE state, DWORD value) override;
	HRESULT STDMETHODCALLTYPE GetRenderState(D3DRENDERSTATETYPE state, DWORD *value) override;
	HRESULT STDMETHODCALLTYPE DrawPrimitive(D3DPRIMITIVETYPE type, UINT startVertex, UINT primCount) override;
	HRESULT STDMETHODCALLTYPE DrawIndexedPrimitive(D3DPRIMITIVETYPE type, UINT minIndex, UINT numVertices, UINT startIndex, UINT primCount) override;
	HRESULT STDMETHODCALLTYPE DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT primCount, const void *data, UINT stride) override;
	HRESULT STDMETHODCALLTYPE DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE type, UINT minIndex, UINT numVertices, UINT primCount, const void *indexData, D3DFORMAT indexFormat, const void *data, UINT stride) override;

	// --- заглушки (ворклист G1) ---
	UINT    STDMETHODCALLTYPE GetAvailableTextureMem() override { GX_STUB(256 * 1024 * 1024); }
	HRESULT STDMETHODCALLTYPE ResourceManagerDiscardBytes(DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetDirect3D(IDirect3D8 **d3d) override { if (d3d) *d3d = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *p) override { if (p) memset(p, 0, sizeof(*p)); GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE SetCursorProperties(UINT, UINT, IDirect3DSurface8 *) override { GX_STUB(D3D_OK); }
	void    STDMETHODCALLTYPE SetCursorPosition(UINT, UINT, DWORD) override { GX_STUB_VOID(); }
	WINBOOL STDMETHODCALLTYPE ShowCursor(WINBOOL) override { GX_STUB(FALSE); }
	HRESULT STDMETHODCALLTYPE CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS *, IDirect3DSwapChain8 **out) override { if (out) *out = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE Reset(D3DPRESENT_PARAMETERS *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetRasterStatus(D3DRASTER_STATUS *rs) override { if (rs) memset(rs, 0, sizeof(*rs)); GX_STUB(D3D_OK); }
	void    STDMETHODCALLTYPE SetGammaRamp(DWORD, const D3DGAMMARAMP *) override { GX_STUB_VOID(); }
	void    STDMETHODCALLTYPE GetGammaRamp(D3DGAMMARAMP *ramp) override { if (ramp) memset(ramp, 0, sizeof(*ramp)); GX_STUB_VOID(); }
	// Ресурсы в системной памяти (GL-выгрузка — G1): движок в Do_Onetime_Device_Dependent_Inits
	// сразу создаёт текстуры/буферы и разыменовывает без проверок — nullptr = SEGV.
	HRESULT STDMETHODCALLTYPE CreateTexture(UINT w, UINT h, UINT levels, DWORD usage, D3DFORMAT fmt, D3DPOOL pool, IDirect3DTexture8 **out) override;
	HRESULT STDMETHODCALLTYPE CreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer8 **out) override;
	HRESULT STDMETHODCALLTYPE CreateIndexBuffer(UINT length, DWORD usage, D3DFORMAT fmt, D3DPOOL pool, IDirect3DIndexBuffer8 **out) override;
	HRESULT STDMETHODCALLTYPE CreateRenderTarget(UINT w, UINT h, D3DFORMAT fmt, D3DMULTISAMPLE_TYPE, WINBOOL, IDirect3DSurface8 **out) override;
	HRESULT STDMETHODCALLTYPE CreateDepthStencilSurface(UINT w, UINT h, D3DFORMAT fmt, D3DMULTISAMPLE_TYPE, IDirect3DSurface8 **out) override;
	HRESULT STDMETHODCALLTYPE CreateImageSurface(UINT w, UINT h, D3DFORMAT fmt, IDirect3DSurface8 **out) override;
	HRESULT STDMETHODCALLTYPE CreateVolumeTexture(UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DVolumeTexture8 **out) override { if (out) *out = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE CreateCubeTexture(UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DCubeTexture8 **out) override { if (out) *out = nullptr; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE CopyRects(IDirect3DSurface8 *src, const RECT *rects, UINT rectCount, IDirect3DSurface8 *dst, const POINT *points) override;
	HRESULT STDMETHODCALLTYPE UpdateTexture(IDirect3DBaseTexture8 *, IDirect3DBaseTexture8 *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetFrontBuffer(IDirect3DSurface8 *) override { GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE SetRenderTarget(IDirect3DSurface8 *rt, IDirect3DSurface8 *z) override;
	HRESULT STDMETHODCALLTYPE MultiplyTransform(D3DTRANSFORMSTATETYPE, const D3DMATRIX *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetViewport(D3DVIEWPORT8 *vp) override {
		if (vp) { vp->X = 0; vp->Y = 0; vp->Width = m_width; vp->Height = m_height; vp->MinZ = 0.0f; vp->MaxZ = 1.0f; }
		GX_STUB(D3D_OK);
	}
	HRESULT STDMETHODCALLTYPE SetMaterial(const D3DMATERIAL8 *m) override {
		if (!m) return D3DERR_INVALIDCALL;
		m_material = *m;
		++m_lightGen;
		return D3D_OK;
	}
	HRESULT STDMETHODCALLTYPE GetMaterial(D3DMATERIAL8 *m) override {
		if (!m) return D3DERR_INVALIDCALL;
		*m = m_material;
		return D3D_OK;
	}
	HRESULT STDMETHODCALLTYPE SetLight(DWORD idx, const D3DLIGHT8 *l) override {
		if (!l) return D3DERR_INVALIDCALL;
		if (idx < 4) { m_lights[idx] = *l; ++m_lightGen; }
		return D3D_OK;
	}
	HRESULT STDMETHODCALLTYPE GetLight(DWORD idx, D3DLIGHT8 *l) override {
		if (!l) return D3DERR_INVALIDCALL;
		if (idx < 4) *l = m_lights[idx]; else memset(l, 0, sizeof(*l));
		return D3D_OK;
	}
	HRESULT STDMETHODCALLTYPE LightEnable(DWORD idx, WINBOOL enable) override {
		if (idx < 4) {
			const DWORD old = m_lightMask;
			if (enable) m_lightMask |= (1u << idx); else m_lightMask &= ~(1u << idx);
			if (m_lightMask != old) ++m_lightGen;
		}
		return D3D_OK;
	}
	HRESULT STDMETHODCALLTYPE GetLightEnable(DWORD idx, WINBOOL *e) override {
		if (!e) return D3DERR_INVALIDCALL;
		*e = (idx < 4 && (m_lightMask & (1u << idx))) ? TRUE : FALSE;
		return D3D_OK;
	}
	HRESULT STDMETHODCALLTYPE SetClipPlane(DWORD, const float *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetClipPlane(DWORD, float *p) override { if (p) memset(p, 0, sizeof(float) * 4); GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE BeginStateBlock() override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE EndStateBlock(DWORD *token) override { if (token) *token = 1; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE ApplyStateBlock(DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE CaptureStateBlock(DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE DeleteStateBlock(DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE CreateStateBlock(D3DSTATEBLOCKTYPE, DWORD *token) override { if (token) *token = 1; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE SetClipStatus(const D3DCLIPSTATUS8 *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetClipStatus(D3DCLIPSTATUS8 *cs) override { if (cs) memset(cs, 0, sizeof(*cs)); GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetTexture(DWORD, IDirect3DBaseTexture8 **t) override { if (t) *t = nullptr; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetTextureStageState(DWORD, D3DTEXTURESTAGESTATETYPE, DWORD *v) override { if (v) *v = 0; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value) override {
		if (stage < 2 && (UINT)type < 33)
			m_tss[stage][type] = value;
		return D3D_OK;
	}
	HRESULT STDMETHODCALLTYPE ValidateDevice(DWORD *passes) override { if (passes) *passes = 1; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetInfo(DWORD, void *, DWORD) override { GX_STUB(S_FALSE); }
	HRESULT STDMETHODCALLTYPE SetPaletteEntries(UINT, const PALETTEENTRY *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPaletteEntries(UINT, PALETTEENTRY *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE SetCurrentTexturePalette(UINT) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetCurrentTexturePalette(UINT *n) override { if (n) *n = 0; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE ProcessVertices(UINT, UINT, UINT, IDirect3DVertexBuffer8 *, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE CreateVertexShader(const DWORD *, const DWORD *, DWORD *shader, DWORD) override { if (shader) *shader = 0; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE DeleteVertexShader(DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE SetVertexShaderConstant(DWORD, const void *, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetVertexShaderConstant(DWORD, void *, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetVertexShaderDeclaration(DWORD, void *, DWORD *) override { GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE GetVertexShaderFunction(DWORD, void *, DWORD *) override { GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE GetStreamSource(UINT, IDirect3DVertexBuffer8 **vb, UINT *stride) override { if (vb) *vb = nullptr; if (stride) *stride = 0; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetIndices(IDirect3DIndexBuffer8 **ib, UINT *base) override { if (ib) *ib = nullptr; if (base) *base = 0; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE CreatePixelShader(const DWORD *, DWORD *shader) override { if (shader) *shader = 0; GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE SetPixelShader(DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPixelShader(DWORD *h) override { if (h) *h = 0; GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE DeletePixelShader(DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE SetPixelShaderConstant(DWORD, const void *, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPixelShaderConstant(DWORD, void *, DWORD) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE GetPixelShaderFunction(DWORD, void *, DWORD *) override { GX_STUB(D3DERR_NOTAVAILABLE); }
	HRESULT STDMETHODCALLTYPE DrawRectPatch(UINT, const float *, const D3DRECTPATCH_INFO *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE DrawTriPatch(UINT, const float *, const D3DTRIPATCH_INFO *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE DeletePatch(UINT) override { GX_STUB(D3D_OK); }

private:
	// gx_ensure_program: компиляция универсального шейдера (лениво);
	// gx_apply_state: программа+uniform'ы+атрибуты+текстуры перед draw.
	bool gx_ensure_program();
	bool gx_apply_state(const uint8_t *vertexBase, UINT stride, GLuint vboOverride);

	std::atomic<LONG> m_ref{1};
	SDL_Window *m_win = nullptr;
	SDL_GLContext m_ctx = nullptr;
	UINT m_width = 0;
	UINT m_height = 0;
	GXSurface *m_backBuffer = nullptr;
	GXSurface *m_depthStencil = nullptr;

	// --- состояние конвейера (G2) ---
	D3DMATRIX m_world, m_view, m_proj;
	D3DMATRIX m_texMat[2];   // текстурные матрицы (texgen шрауда/облаков)
	DWORD m_fvf = 0;
	GXVertexBuffer *m_vb = nullptr; UINT m_vbStride = 0;
	GXIndexBuffer *m_ib = nullptr;  UINT m_ibBase = 0;
	GXTexture *m_tex[2] = {nullptr, nullptr};
	DWORD m_rs[256] = {};        // последнее значение каждого renderstate (Get + отложенная семантика G3)
	DWORD m_tss[2][33] = {};     // texture stage states (дефолты D3D8 — в конструкторе)
	D3DMATERIAL8 m_material = {};
	D3DLIGHT8 m_lights[4] = {};
	uint32_t m_lightMask = 0;
	// --- render-to-texture ---
	GLuint m_curFbo = 0;        // 0 = default framebuffer
	UINT m_rtWidth = 0, m_rtHeight = 0;   // размер текущего таргета (для viewport-флипа)
	UINT m_vpWidth = 0, m_vpHeight = 0;   // размер текущего вьюпорта (полупиксельный сдвиг D3D)
	// --- GL-объекты конвейера ---
	GLuint m_prog = 0;
	GLint m_locMVP = -1, m_locRhw = -1, m_locScreen = -1, m_locFlipY = -1, m_locHalfPixel = -1;
	GLint m_locTex0 = -1, m_locTex1 = -1, m_locTex0Bound = -1, m_locTex1Bound = -1;
	GLint m_locCStage[2] = {-1, -1}, m_locAStage[2] = {-1, -1};
	GLint m_locAlphaFunc = -1, m_locAlphaRef = -1;
	GLint m_locWorld = -1, m_locLighting = -1, m_locMatDiffuse = -1;
	GLint m_locMatSrc = -1, m_locMatAmbient = -1, m_locMatEmissive = -1, m_locAmbSum = -1;
	GLint m_locNumLights = -1;
	GLint m_locLightPos = -1, m_locLightCol = -1, m_locLightAtt = -1;
	GLint m_locTFactor = -1;
	GLint m_locWV = -1, m_locUVSrc = -1, m_locUVProj = -1, m_locUVMat[2] = {-1, -1};
	// --- FPS-оверлей (Present) ---
	void gx_draw_fps_overlay();
	double m_fpsWindowStart = 0.0;
	int m_fpsFrames = 0;
	int m_fpsValue = 0;
	GLuint m_scratchVBO = 0, m_scratchIBO = 0;   // для Draw*UP
	// --- FXAA: композит основного таргета на экран своим шейдером ---
	bool gx_try_fxaa_composite(D3DPRIMITIVETYPE type, UINT primCount, const void *data, UINT stride);
	bool gx_ensure_fxaa_program();
	GLuint m_fxaaProg = 0;
	bool m_fxaaFailed = false;
	GLint m_fxaaLocTex = -1, m_fxaaLocRcp = -1;
	// --- форензик-дамп draw-состояний: файл-флаг <internal>/gx_diag.txt (число
	// кадров), дамп в <internal>/gx_drawdump.txt; поллинг из Present ---
	void gx_diag_poll();
	FILE *m_diagFile = nullptr;
	int m_diagFrames = 0;
	int m_frameNo = 0;
	int m_drawNo = 0;

	// --- Кэши горячего пути (десятки тысяч GL-вызовов/кадр без них: ~30-40 на
	// draw × ~2000 draws). Генерации (gen) растут на Set*, applied-тени хранят
	// последнее ушедшее в GL значение; расхождение = переслать. Всё сбрасывает
	// gx_invalidate_gl_caches() после чужеродного GL (fps-оверлей). ---
	UINT m_lightGen = 1;    // bump: SetLight/LightEnable/SetMaterial/связанные RS
	UINT m_xformGen = 1;    // bump: SetTransform(WORLD/VIEW/PROJECTION)
	UINT m_texMatGen[2] = {1, 1};   // bump: SetTransform(TEXTURE0/1)
	void gx_invalidate_gl_caches();
	UINT m_appliedXformGen = 0;     // uMVP/uWV (мировая ветка)
	UINT m_appliedWorldGen = 0;     // uWorld (свет)
	UINT m_appliedLightGen = 0;
	UINT m_appliedTexMatGen[2] = {0, 0};
	int m_appliedWVKind = 0;        // 0=нет, 1=world*view, 2=identity(RHW)
	int m_appliedTexMatKind[2] = {0, 0};   // 0=нет, 1=матрица, 2=identity
	int m_appliedRhw = -1, m_appliedLightingOn = -1, m_appliedCv = -1;
	int m_appliedUvSrc[2] = {-1, -1}, m_appliedUvProj[2] = {-1, -1};
	int m_appliedTexBound[2] = {-1, -1};
	int m_appliedScreenW = -1, m_appliedScreenH = -1;
	int m_appliedVpW = -1, m_appliedVpH = -1;
	float m_appliedFlip = 0.0f;
	GLuint m_appliedTexId[2] = {(GLuint)-1, (GLuint)-1};
	GLuint m_appliedProg = 0;
	// конфигурация вершинных атрибутов (пойнтеры/enable по FVF)
	GLuint m_attrVbo = (GLuint)-1;
	const uint8_t *m_attrBase = (const uint8_t *)(size_t)-1;
	UINT m_attrStride = 0;
	DWORD m_attrFvf = 0xFFFFFFFFu;
	int m_attrLit = -1;
	GLuint m_appliedIbo = (GLuint)-1;
	DWORD m_rsApplied[256] = {};        // последнее применённое в GL значение стейта
	bool m_rsAppliedValid[256] = {};    // false → применить заново (см. SetRenderState)
};

/*****************************************************************************
 * GXDirect3D8 — фабрика; ключевые методы в d3d8_gles_main.cpp.
 */
class GXDirect3D8 final : public IDirect3D8 {
public:
	GX_IUNKNOWN_IMPL
	// --- реализуемые (d3d8_gles_main.cpp) ---
	UINT    STDMETHODCALLTYPE GetAdapterCount() override;
	HRESULT STDMETHODCALLTYPE GetAdapterIdentifier(UINT adapter, DWORD flags, D3DADAPTER_IDENTIFIER8 *id) override;
	UINT    STDMETHODCALLTYPE GetAdapterModeCount(UINT adapter) override;
	HRESULT STDMETHODCALLTYPE EnumAdapterModes(UINT adapter, UINT mode, D3DDISPLAYMODE *m) override;
	HRESULT STDMETHODCALLTYPE GetAdapterDisplayMode(UINT adapter, D3DDISPLAYMODE *m) override;
	HRESULT STDMETHODCALLTYPE CheckDeviceFormat(UINT adapter, D3DDEVTYPE type, D3DFORMAT adapterFmt, DWORD usage, D3DRESOURCETYPE rtype, D3DFORMAT checkFmt) override;
	HRESULT STDMETHODCALLTYPE GetDeviceCaps(UINT adapter, D3DDEVTYPE type, D3DCAPS8 *caps) override;
	HRESULT STDMETHODCALLTYPE CreateDevice(UINT adapter, D3DDEVTYPE type, HWND hwnd, DWORD flags, D3DPRESENT_PARAMETERS *pp, IDirect3DDevice8 **outDev) override;

	// --- заглушки ---
	HRESULT STDMETHODCALLTYPE RegisterSoftwareDevice(void *) override { GX_STUB(D3D_OK); }
	HRESULT STDMETHODCALLTYPE CheckDeviceType(UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, WINBOOL) override { return D3D_OK; }
	HRESULT STDMETHODCALLTYPE CheckDeviceMultiSampleType(UINT, D3DDEVTYPE, D3DFORMAT, WINBOOL, D3DMULTISAMPLE_TYPE ms) override {
		return (ms == D3DMULTISAMPLE_NONE) ? D3D_OK : D3DERR_NOTAVAILABLE;
	}
	HRESULT STDMETHODCALLTYPE CheckDepthStencilMatch(UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, D3DFORMAT) override { return D3D_OK; }
	HMONITOR STDMETHODCALLTYPE GetAdapterMonitor(UINT) override { return (HMONITOR)nullptr; }

private:
	std::atomic<LONG> m_ref{1};
};
