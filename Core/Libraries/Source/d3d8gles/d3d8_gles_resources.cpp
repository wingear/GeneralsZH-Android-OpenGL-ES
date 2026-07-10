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
	if (m_bits.empty())
		m_bits.resize(m_desc.Size);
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
	if (m_gl && SDL_GL_GetCurrentContext())
		glDeleteTextures(1, &m_gl);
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
	GLint prev = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
	if (!m_gl) {
		glGenTextures(1, &m_gl);
		glBindTexture(GL_TEXTURE_2D, m_gl);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
		                m_levels.size() > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)m_levels.size() - 1);
	} else {
		glBindTexture(GL_TEXTURE_2D, m_gl);
	}
	glTexImage2D(GL_TEXTURE_2D, (GLint)level, GL_RGBA, (GLsizei)d.Width, (GLsizei)d.Height,
	             0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	glBindTexture(GL_TEXTURE_2D, (GLuint)prev);
	m_dirtyMask &= ~(1u << level);
	GX_GLCHECK();
}

/*****************************************************************************
 * Буферы: выгрузка всей системной копии на Unlock. Орфанинг/диапазоны — G4 (перф).
 */

HRESULT GXVertexBuffer::Unlock()
{
	if (!SDL_GL_GetCurrentContext())
		return D3D_OK;   // чужой поток: данные останутся в m_data, выгрузка при bind (G2)
	if (!m_gl)
		glGenBuffers(1, &m_gl);
	GLint prev = 0;
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prev);
	glBindBuffer(GL_ARRAY_BUFFER, m_gl);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)m_data.size(), m_data.data(),
	             (m_usage & D3DUSAGE_DYNAMIC) ? GL_STREAM_DRAW : GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, (GLuint)prev);
	GX_GLCHECK();
	return D3D_OK;
}

HRESULT GXIndexBuffer::Unlock()
{
	if (!SDL_GL_GetCurrentContext())
		return D3D_OK;
	if (!m_gl)
		glGenBuffers(1, &m_gl);
	GLint prev = 0;
	glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &prev);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_gl);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)m_data.size(), m_data.data(),
	             (m_usage & D3DUSAGE_DYNAMIC) ? GL_STREAM_DRAW : GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)prev);
	GX_GLCHECK();
	return D3D_OK;
}
