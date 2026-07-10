#include "d3d8_gles.h"

// GXSurface: стаб-поверхность с корректным Desc и системной памятью.
// GL-сторона (выгрузка в текстуру/FBO) — G1.

GXSurface::GXSurface(UINT width, UINT height, D3DFORMAT format)
{
	m_desc.Format = format;
	m_desc.Type   = D3DRTYPE_SURFACE;
	m_desc.Usage  = 0;
	m_desc.Pool   = D3DPOOL_DEFAULT;
	m_desc.MultiSampleType = D3DMULTISAMPLE_NONE;
	m_desc.Width  = width;
	m_desc.Height = height;
	m_desc.Size   = width * height * 4;   // G1: честный размер по формату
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
	// G0: системная память всей поверхности, pitch 4 байта/пиксель.
	// G1: pitch по формату + учёт rect + выгрузка в GL на Unlock.
	if (m_bits.empty())
		m_bits.resize((size_t)m_desc.Width * m_desc.Height * 4);
	const UINT pitch = m_desc.Width * 4;
	uint8_t *base = m_bits.data();
	if (rect)
		base += (size_t)rect->top * pitch + (size_t)rect->left * 4;
	lr->Pitch = (INT)pitch;
	lr->pBits = base;
	return D3D_OK;
}

HRESULT GXSurface::UnlockRect()
{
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
		m_levels.push_back(new GXSurface(w, h, format));
		w = (w > 1) ? w / 2 : 1;
		h = (h > 1) ? h / 2 : 1;
	}
}

GXTexture::~GXTexture()
{
	for (GXSurface *s : m_levels)
		s->Release();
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
	return m_levels[level]->UnlockRect();
}
