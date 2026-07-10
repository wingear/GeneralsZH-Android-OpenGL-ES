#include "d3d8_gles.h"

// Статистика кадра (сбрасывает Present) — числовая диагностика «что рисуется».
int g_gxDrawCalls = 0;
int g_gxTexturedDraws = 0;

// G2: fixed-function конвейер поверх одного универсального GLSL ES 3.0 шейдера.
// Матрицы: D3D row-major × row-vector ⇒ память D3D-матрицы без транспонирования
// эквивалентна GL column-major (M_gl = M_d3d^T автоматически).

/*****************************************************************************
 * FVF-раскладка.
 */
namespace {

struct GXFvfLayout {
	UINT stride = 0;
	bool rhw = false;
	int posOffset = -1;     // всегда 0
	int diffuseOffset = -1;
	int uv0Offset = -1;
	int uv0Size = 2;        // компонент float
};

GXFvfLayout gx_parse_fvf(DWORD fvf)
{
	GXFvfLayout L;
	UINT off = 0;
	const DWORD posMask = fvf & D3DFVF_POSITION_MASK;
	L.posOffset = 0;
	if (posMask == D3DFVF_XYZRHW) { L.rhw = true; off += 16; }
	else if (posMask == D3DFVF_XYZB4) { off += 12 + 16; }   // skinning-веса пропускаем
	else { off += 12; }                                      // XYZ (и прочие как минимум)
	if (fvf & D3DFVF_NORMAL) { off += 12; }                  // нормали — G3 (свет)
	if (fvf & D3DFVF_PSIZE) { off += 4; }
	if (fvf & D3DFVF_DIFFUSE) { L.diffuseOffset = (int)off; off += 4; }
	if (fvf & D3DFVF_SPECULAR) { off += 4; }
	const UINT texCount = (fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT;
	for (UINT i = 0; i < texCount; ++i) {
		// TEXCOORDSIZE-биты: 0→2D, 1→3D, 2→4D, 3→1D
		const DWORD bits = (fvf >> (16 + i * 2)) & 3;
		const UINT comps = (bits == 0) ? 2 : (bits == 1) ? 3 : (bits == 2) ? 4 : 1;
		if (i == 0) { L.uv0Offset = (int)off; L.uv0Size = (int)comps; }
		off += comps * 4;
	}
	L.stride = off;
	return L;
}

GLenum gx_prim_mode(D3DPRIMITIVETYPE type, UINT primCount, GLsizei &vertexCount)
{
	switch (type) {
	case D3DPT_POINTLIST:     vertexCount = (GLsizei)primCount;     return GL_POINTS;
	case D3DPT_LINELIST:      vertexCount = (GLsizei)primCount * 2; return GL_LINES;
	case D3DPT_LINESTRIP:     vertexCount = (GLsizei)primCount + 1; return GL_LINE_STRIP;
	case D3DPT_TRIANGLELIST:  vertexCount = (GLsizei)primCount * 3; return GL_TRIANGLES;
	case D3DPT_TRIANGLESTRIP: vertexCount = (GLsizei)primCount + 2; return GL_TRIANGLE_STRIP;
	case D3DPT_TRIANGLEFAN:   vertexCount = (GLsizei)primCount + 2; return GL_TRIANGLE_FAN;
	default:                  vertexCount = 0;                      return GL_TRIANGLES;
	}
}

GLenum gx_blend(DWORD d3d)
{
	switch (d3d) {
	case D3DBLEND_ZERO:         return GL_ZERO;
	case D3DBLEND_ONE:          return GL_ONE;
	case D3DBLEND_SRCCOLOR:     return GL_SRC_COLOR;
	case D3DBLEND_INVSRCCOLOR:  return GL_ONE_MINUS_SRC_COLOR;
	case D3DBLEND_SRCALPHA:     return GL_SRC_ALPHA;
	case D3DBLEND_INVSRCALPHA:  return GL_ONE_MINUS_SRC_ALPHA;
	case D3DBLEND_DESTALPHA:    return GL_DST_ALPHA;
	case D3DBLEND_INVDESTALPHA: return GL_ONE_MINUS_DST_ALPHA;
	case D3DBLEND_DESTCOLOR:    return GL_DST_COLOR;
	case D3DBLEND_INVDESTCOLOR: return GL_ONE_MINUS_DST_COLOR;
	case D3DBLEND_SRCALPHASAT:  return GL_SRC_ALPHA_SATURATE;
	default:                    return GL_ONE;
	}
}

// C = A*B в row-vector конвенции D3D (v*A*B): стандартное row-major умножение.
void gx_mat_mul(const float *A, const float *B, float out[16])
{
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c)
			out[r * 4 + c] = A[r * 4 + 0] * B[0 * 4 + c] + A[r * 4 + 1] * B[1 * 4 + c] +
			                 A[r * 4 + 2] * B[2 * 4 + c] + A[r * 4 + 3] * B[3 * 4 + c];
}

const char *GX_VS = R"(#version 300 es
layout(location=0) in vec4 aPos;
layout(location=2) in vec4 aColor;
layout(location=3) in vec2 aUV0;
uniform mat4 uMVP;
uniform bool uRhw;
uniform vec2 uScreen;
uniform float uFlipY;   // -1 при рендере в FBO: строка 0 текстуры = верх (D3D-сэмплинг)
out vec4 vColor;
out vec2 vUV0;
void main() {
	if (uRhw) {
		// XYZRHW: экранные пиксели (Y вниз) -> NDC
		gl_Position = vec4(aPos.x / uScreen.x * 2.0 - 1.0,
		                   1.0 - aPos.y / uScreen.y * 2.0,
		                   aPos.z * 2.0 - 1.0, 1.0);
	} else {
		gl_Position = uMVP * vec4(aPos.xyz, 1.0);
	}
	gl_Position.y *= uFlipY;
	vColor = aColor.bgra;   // D3DCOLOR в памяти: B,G,R,A
	vUV0 = aUV0;
}
)";

const char *GX_FS = R"(#version 300 es
precision mediump float;
uniform sampler2D uTex0;
uniform bool uUseTex0;
in vec4 vColor;
in vec2 vUV0;
out vec4 fragColor;
void main() {
	vec4 c = vColor;
	if (uUseTex0) c *= texture(uTex0, vUV0);
	fragColor = c;
}
)";

GLuint gx_compile(GLenum stage, const char *src)
{
	GLuint sh = glCreateShader(stage);
	glShaderSource(sh, 1, &src, nullptr);
	glCompileShader(sh);
	GLint ok = 0;
	glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[1024] = {};
		glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
		GXWARN("shader compile failed: %s", log);
		glDeleteShader(sh);
		return 0;
	}
	return sh;
}

} // namespace

bool GXDevice::gx_ensure_program()
{
	if (m_prog)
		return true;
	GLuint vs = gx_compile(GL_VERTEX_SHADER, GX_VS);
	GLuint fs = gx_compile(GL_FRAGMENT_SHADER, GX_FS);
	if (!vs || !fs)
		return false;
	m_prog = glCreateProgram();
	glAttachShader(m_prog, vs);
	glAttachShader(m_prog, fs);
	glLinkProgram(m_prog);
	glDeleteShader(vs);
	glDeleteShader(fs);
	GLint ok = 0;
	glGetProgramiv(m_prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log[1024] = {};
		glGetProgramInfoLog(m_prog, sizeof(log), nullptr, log);
		GXWARN("program link failed: %s", log);
		glDeleteProgram(m_prog); m_prog = 0;
		return false;
	}
	m_locMVP     = glGetUniformLocation(m_prog, "uMVP");
	m_locRhw     = glGetUniformLocation(m_prog, "uRhw");
	m_locScreen  = glGetUniformLocation(m_prog, "uScreen");
	m_locUseTex0 = glGetUniformLocation(m_prog, "uUseTex0");
	m_locTex0    = glGetUniformLocation(m_prog, "uTex0");
	m_locFlipY   = glGetUniformLocation(m_prog, "uFlipY");
	glGenBuffers(1, &m_scratchVBO);
	glGenBuffers(1, &m_scratchIBO);
	GXLOG("universal FF shader linked");
	GX_GLCHECK();
	return true;
}

// vertexBase — байтовое смещение начала вершины 0 в VBO (BaseVertexIndex без
// glDrawElementsBaseVertex, которого нет в ES 3.0).
bool GXDevice::gx_apply_state(const uint8_t *vertexBase, UINT stride, GLuint vbo)
{
	if (!gx_ensure_program())
		return false;
	glUseProgram(m_prog);

	const GXFvfLayout L = gx_parse_fvf(m_fvf);
	const UINT effStride = stride ? stride : L.stride;

	glUniform1i(m_locRhw, L.rhw ? 1 : 0);
	glUniform2f(m_locScreen, (float)m_rtWidth, (float)m_rtHeight);
	glUniform1f(m_locFlipY, m_curFbo ? -1.0f : 1.0f);
	if (!L.rhw) {
		float wv[16], mvp[16];
		gx_mat_mul(&m_world._11, &m_view._11, wv);
		gx_mat_mul(wv, &m_proj._11, mvp);
		glUniformMatrix4fv(m_locMVP, 1, GL_FALSE, mvp);
	}

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glVertexAttribPointer(0, L.rhw ? 4 : 3, GL_FLOAT, GL_FALSE, (GLsizei)effStride, vertexBase + L.posOffset);
	glEnableVertexAttribArray(0);
	if (L.diffuseOffset >= 0) {
		glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLsizei)effStride, vertexBase + L.diffuseOffset);
		glEnableVertexAttribArray(2);
	} else {
		glDisableVertexAttribArray(2);
		glVertexAttrib4f(2, 1.0f, 1.0f, 1.0f, 1.0f);   // .bgra от белого — белый
	}
	++g_gxDrawCalls;
	// Диагностика G2: детали первых 25 draw-вызовов сессии.
	static int drawDiagLeft = 25;
	if (drawDiagLeft > 0) {
		--drawDiagLeft;
		GXLOG("drawdiag fvf=0x%lx stride=%u rhw=%d diffuse@%d uv@%d tex=%p blend=%lu src=%lu dst=%lu",
		      (unsigned long)m_fvf, effStride, L.rhw ? 1 : 0, L.diffuseOffset, L.uv0Offset,
		      (void *)m_tex[0], (unsigned long)m_rs[D3DRS_ALPHABLENDENABLE],
		      (unsigned long)m_rs[D3DRS_SRCBLEND], (unsigned long)m_rs[D3DRS_DESTBLEND]);
	}
	const bool useTex = (m_tex[0] != nullptr) && (L.uv0Offset >= 0);
	if (useTex) {
		++g_gxTexturedDraws;
		glVertexAttribPointer(3, L.uv0Size, GL_FLOAT, GL_FALSE, (GLsizei)effStride, vertexBase + L.uv0Offset);
		glEnableVertexAttribArray(3);
		glActiveTexture(GL_TEXTURE0);
		m_tex[0]->gx_bind();
		glUniform1i(m_locTex0, 0);
	} else {
		glDisableVertexAttribArray(3);
	}
	glUniform1i(m_locUseTex0, useTex ? 1 : 0);
	return true;
}

/*****************************************************************************
 * Состояние.
 */

HRESULT GXDevice::SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX *m)
{
	if (!m) return D3DERR_INVALIDCALL;
	switch (state) {
	case D3DTS_WORLD:      m_world = *m; break;
	case D3DTS_VIEW:       m_view = *m; break;
	case D3DTS_PROJECTION: m_proj = *m; break;
	default: break;   // текстурные трансформы — G3
	}
	return D3D_OK;
}

HRESULT GXDevice::GetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *m)
{
	if (!m) return D3DERR_INVALIDCALL;
	switch (state) {
	case D3DTS_WORLD:      *m = m_world; break;
	case D3DTS_VIEW:       *m = m_view; break;
	case D3DTS_PROJECTION: *m = m_proj; break;
	default:
		memset(m, 0, sizeof(*m));
		m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
		break;
	}
	return D3D_OK;
}

HRESULT GXDevice::SetVertexShader(DWORD handle)
{
	m_fvf = handle;   // caps VS/PS=0 ⇒ движок передаёт только FVF-коды
	return D3D_OK;
}

HRESULT GXDevice::GetVertexShader(DWORD *handle)
{
	if (!handle) return D3DERR_INVALIDCALL;
	*handle = m_fvf;
	return D3D_OK;
}

HRESULT GXDevice::SetStreamSource(UINT stream, IDirect3DVertexBuffer8 *vb, UINT stride)
{
	if (stream != 0) {
		static bool warned = false;
		if (!warned) { GXWARN("SetStreamSource stream=%u (только 0 поддержан)", stream); warned = true; }
		return D3D_OK;
	}
	m_vb = static_cast<GXVertexBuffer *>(vb);
	m_vbStride = stride;
	return D3D_OK;
}

HRESULT GXDevice::SetIndices(IDirect3DIndexBuffer8 *ib, UINT baseVertexIndex)
{
	m_ib = static_cast<GXIndexBuffer *>(ib);
	m_ibBase = baseVertexIndex;
	return D3D_OK;
}

HRESULT GXDevice::SetRenderTarget(IDirect3DSurface8 *rt, IDirect3DSurface8 *)
{
	// nullptr/бэкбуфер → default framebuffer; поверхность текстуры → её FBO.
	// Z-поверхность игнорируем: у FBO собственный depth-renderbuffer.
	GXSurface *s = static_cast<GXSurface *>(rt);
	if (!s || s == m_backBuffer || !s->m_owner) {
		m_curFbo = 0;
		m_rtWidth = m_width;
		m_rtHeight = m_height;
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	} else {
		const GLuint fbo = s->m_owner->gx_ensure_rt();
		if (!fbo)
			return D3DERR_NOTAVAILABLE;
		m_curFbo = fbo;
		m_rtWidth = s->m_desc.Width;
		m_rtHeight = s->m_desc.Height;
		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	}
	glViewport(0, 0, (GLsizei)m_rtWidth, (GLsizei)m_rtHeight);
	// Y-флип меняет winding — переприменить cull, если движок его задавал.
	if (m_rs[D3DRS_CULLMODE])
		SetRenderState(D3DRS_CULLMODE, m_rs[D3DRS_CULLMODE]);
	GX_GLCHECK();
	return D3D_OK;
}

HRESULT GXDevice::SetTexture(DWORD stage, IDirect3DBaseTexture8 *tex)
{
	if (stage < 2)
		m_tex[stage] = static_cast<GXTexture *>(tex);   // только 2D (Cube/Volume не создаём)
	return D3D_OK;
}

HRESULT GXDevice::SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
	if ((UINT)state < 256) m_rs[state] = value;
	switch (state) {
	case D3DRS_ALPHABLENDENABLE:
		value ? glEnable(GL_BLEND) : glDisable(GL_BLEND);
		break;
	case D3DRS_SRCBLEND:
	case D3DRS_DESTBLEND:
		glBlendFunc(gx_blend(m_rs[D3DRS_SRCBLEND] ? m_rs[D3DRS_SRCBLEND] : D3DBLEND_ONE),
		            gx_blend(m_rs[D3DRS_DESTBLEND] ? m_rs[D3DRS_DESTBLEND] : D3DBLEND_ZERO));
		break;
	case D3DRS_ZENABLE:
		value ? glEnable(GL_DEPTH_TEST) : glDisable(GL_DEPTH_TEST);
		break;
	case D3DRS_ZWRITEENABLE:
		glDepthMask(value ? GL_TRUE : GL_FALSE);
		break;
	case D3DRS_ZFUNC:
		// D3DCMP_* 1..8 → GL_NEVER..GL_ALWAYS (одинаковый порядок)
		if (value >= 1 && value <= 8) glDepthFunc(GL_NEVER + (value - 1));
		break;
	case D3DRS_CULLMODE:
		if (value == D3DCULL_NONE) {
			glDisable(GL_CULL_FACE);
		} else {
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
			// D3DCULL_CCW отбрасывает CCW ⇒ фронт = CW; NDC-ориентация совпадает.
			// Рендер в FBO Y-флипнут (uFlipY=-1) ⇒ winding инвертируется.
			bool frontCW = (value == D3DCULL_CCW);
			if (m_curFbo) frontCW = !frontCW;
			glFrontFace(frontCW ? GL_CW : GL_CCW);
		}
		break;
	default: {
		// незнакомый стейт: молча копим (семантика — G3), лог один раз на id
		static bool logged[256] = {};
		if ((UINT)state < 256 && !logged[state]) {
			logged[state] = true;
			GXLOG("RS %u = %lu (deferred to G3)", (UINT)state, (unsigned long)value);
		}
		break;
	}
	}
	return D3D_OK;
}

HRESULT GXDevice::GetRenderState(D3DRENDERSTATETYPE state, DWORD *value)
{
	if (!value) return D3DERR_INVALIDCALL;
	*value = ((UINT)state < 256) ? m_rs[state] : 0;
	return D3D_OK;
}

/*****************************************************************************
 * Draw.
 */

HRESULT GXDevice::DrawPrimitive(D3DPRIMITIVETYPE type, UINT startVertex, UINT primCount)
{
	if (!m_vb || !primCount) return D3D_OK;
	m_vb->gx_upload();   // no-op если уже в GL
	GLsizei count = 0;
	const GLenum mode = gx_prim_mode(type, primCount, count);
	if (!gx_apply_state(nullptr, m_vbStride, m_vb->gx_gl()))
		return D3D_OK;
	glDrawArrays(mode, (GLint)startVertex, count);
	GX_GLCHECK();
	return D3D_OK;
}

HRESULT GXDevice::DrawIndexedPrimitive(D3DPRIMITIVETYPE type, UINT, UINT, UINT startIndex, UINT primCount)
{
	if (!m_vb || !m_ib || !primCount) return D3D_OK;
	m_vb->gx_upload();
	m_ib->gx_upload();
	GLsizei count = 0;
	const GLenum mode = gx_prim_mode(type, primCount, count);
	// BaseVertexIndex через смещение атрибутов (ES 3.0 без glDrawElementsBaseVertex)
	if (!gx_apply_state((const uint8_t *)nullptr + (size_t)m_ibBase * m_vbStride, m_vbStride, m_vb->gx_gl()))
		return D3D_OK;
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ib->gx_gl());
	glDrawElements(mode, count, GL_UNSIGNED_SHORT, (const void *)((size_t)startIndex * 2));
	GX_GLCHECK();
	return D3D_OK;
}

HRESULT GXDevice::DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT primCount, const void *data, UINT stride)
{
	if (!data || !primCount || !gx_ensure_program()) return D3D_OK;
	GLsizei count = 0;
	const GLenum mode = gx_prim_mode(type, primCount, count);
	glBindBuffer(GL_ARRAY_BUFFER, m_scratchVBO);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * stride), data, GL_STREAM_DRAW);
	if (!gx_apply_state(nullptr, stride, m_scratchVBO))
		return D3D_OK;
	glDrawArrays(mode, 0, count);
	GX_GLCHECK();
	return D3D_OK;
}

HRESULT GXDevice::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE type, UINT, UINT numVertices, UINT primCount,
                                         const void *indexData, D3DFORMAT indexFormat, const void *data, UINT stride)
{
	if (!data || !indexData || !primCount || !gx_ensure_program()) return D3D_OK;
	GLsizei count = 0;
	const GLenum mode = gx_prim_mode(type, primCount, count);
	const bool idx32 = (indexFormat == D3DFMT_INDEX32);
	glBindBuffer(GL_ARRAY_BUFFER, m_scratchVBO);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)numVertices * stride), data, GL_STREAM_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_scratchIBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * (idx32 ? 4 : 2)), indexData, GL_STREAM_DRAW);
	if (!gx_apply_state(nullptr, stride, m_scratchVBO))
		return D3D_OK;
	glDrawElements(mode, count, idx32 ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, nullptr);
	GX_GLCHECK();
	return D3D_OK;
}
