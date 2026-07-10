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
