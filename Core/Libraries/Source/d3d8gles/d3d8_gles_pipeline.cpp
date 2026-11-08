#include "d3d8_gles.h"
#include <cmath>
#include <ctime>

// Статистика кадра (сбрасывает Present) — числовая диагностика «что рисуется».
int g_gxDrawCalls = 0;
int g_gxTexturedDraws = 0;
long g_gxTris = 0;

// Кэш юниформов комбайнера: оверлей пишет юниформы напрямую и инвалидирует его.
namespace {
struct GXUniformKey {
	DWORD c[2][4], a[2][4], tf, afunc, aref;
};
GXUniformKey g_lastUniforms;
bool g_uniformCacheValid = false;
}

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
	int normalOffset = -1;
	int diffuseOffset = -1;
	int uv0Offset = -1;
	int uv0Size = 2;        // компонент float
	int uv1Offset = -1;
	int uv1Size = 2;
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
	if (fvf & D3DFVF_NORMAL) { L.normalOffset = (int)off; off += 12; }
	if (fvf & D3DFVF_PSIZE) { off += 4; }
	if (fvf & D3DFVF_DIFFUSE) { L.diffuseOffset = (int)off; off += 4; }
	if (fvf & D3DFVF_SPECULAR) { off += 4; }
	const UINT texCount = (fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT;
	for (UINT i = 0; i < texCount; ++i) {
		// TEXCOORDSIZE-биты: 0→2D, 1→3D, 2→4D, 3→1D
		const DWORD bits = (fvf >> (16 + i * 2)) & 3;
		const UINT comps = (bits == 0) ? 2 : (bits == 1) ? 3 : (bits == 2) ? 4 : 1;
		if (i == 0) { L.uv0Offset = (int)off; L.uv0Size = (int)comps; }
		if (i == 1) { L.uv1Offset = (int)off; L.uv1Size = (int)comps; }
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
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec2 aUV0;
layout(location=4) in vec2 aUV1;
uniform mat4 uMVP;
uniform mat4 uWorld;
uniform bool uRhw;
uniform vec2 uScreen;
uniform float uFlipY;   // -1 при рендере в FBO: строка 0 текстуры = верх (D3D-сэмплинг)
uniform vec2 uHalfPixel;   // (1/ширина, 1/высота) вьюпорта: полпикселя в NDC
// UV на СТЕЙДЖ: источник (0=набор0, 1=набор1, 2=camera-space позиция texgen)
// и текстурная матрица (identity если TTF=DISABLE). Шрауд/облака = texgen.
uniform mat4 uWV;
uniform ivec2 uUVSrc;
uniform ivec2 uUVProj;   // 3 = PROJECTED|COUNT3 (делить uv на 3-ю компоненту)
uniform mat4 uUVMat0;
uniform mat4 uUVMat1;
// Вершинный свет (D3D fixed-function): источники MATERIALSOURCE честные —
// diffuse/ambient/emissive берутся из материала или вершинного цвета (COLOR1).
// Скины пишут в вершинный diffuse НОЛЬ при DiffuseColorSource=MATERIAL
// (dx8renderer.cpp), игнорирование источника давало чёрную пехоту.
uniform bool uLighting;
uniform ivec3 uMatSrc;      // x/y/z: diffuse/ambient/emissive, 0=материал 1=вершина
uniform vec3 uMatAmbient;
uniform vec3 uMatEmissive;
uniform vec3 uAmbSum;       // RS_AMBIENT + Σ light.Ambient (умножается на ambient)
uniform vec4 uMatDiffuse;
uniform int uNumLights;
// xyz: направление (dir) или мировая позиция (point); w: 0=directional, 1=point
uniform vec4 uLightPos[4];
uniform vec3 uLightCol[4];
uniform vec4 uLightAtt[4];   // a0, a1, a2, range (point)
out vec4 vColor;
out vec3 vUV0;   // (u,v,q): q=1 без проекции; PROJECTED|COUNT3 делит на q попиксельно
out vec3 vUV1;
void main() {
	if (uRhw) {
		// XYZRHW: экранные пиксели (Y вниз) -> NDC
		gl_Position = vec4(aPos.x / uScreen.x * 2.0 - 1.0,
		                   1.0 - aPos.y / uScreen.y * 2.0,
		                   aPos.z * 2.0 - 1.0, 1.0);
	} else {
		gl_Position = uMVP * vec4(aPos.xyz, 1.0);
	}
	// Правило растеризации D3D8: центр пикселя — в целых координатах, в GL —
	// в +0.5. Сдвигаем всё на полпикселя вправо-вниз, как D3D. Без этого
	// 2D движка (Render2D сам сдвигает на -0.5 под D3D) ложилось на полпикселя
	// мимо сетки: билинейка на стыках плиток кнопок/полос подмешивала соседний
	// тексель атласа — вертикальные полоски по всей ширине.
	gl_Position.xy += vec2(uHalfPixel.x, -uHalfPixel.y) * gl_Position.w;
	gl_Position.y *= uFlipY;
	vec4 dif = aColor.bgra;   // D3DCOLOR в памяти: B,G,R,A
	if (uLighting) {
		vec4 vcol = dif;
		dif = uMatSrc.x == 1 ? vcol : uMatDiffuse;
		vec3 amb = uMatSrc.y == 1 ? vcol.rgb : uMatAmbient;
		vec3 emi = uMatSrc.z == 1 ? vcol.rgb : uMatEmissive;
		vec3 n = normalize(mat3(uWorld) * aNormal);
		vec3 wpos = (uWorld * vec4(aPos.xyz, 1.0)).xyz;
		vec3 c = emi + uAmbSum * amb;
		for (int i = 0; i < uNumLights; ++i) {
			vec3 ldir;
			float atten = 1.0;
			if (uLightPos[i].w > 0.5) {          // point
				vec3 toL = uLightPos[i].xyz - wpos;
				float d = length(toL);
				ldir = toL / max(d, 1e-4);
				vec4 A = uLightAtt[i];
				atten = d <= A.w ? 1.0 / max(A.x + A.y * d + A.z * d * d, 1e-4) : 0.0;
			} else {                              // directional
				ldir = -uLightPos[i].xyz;
			}
			c += uLightCol[i] * (max(dot(n, ldir), 0.0) * atten) * dif.rgb;
		}
		vColor = vec4(clamp(c, 0.0, 1.0), dif.a);
	} else {
		vColor = dif;
	}
	// Источники UV: 0/1 = наборы координат, 2 = camera-space позиция (шрауд/облака),
	// 3 = camera-space вектор отражения (вода), 4 = camera-space нормаль.
	vec4 s0, s1;
	{
		vec3 vpos = (uWV * vec4(aPos.xyz, 1.0)).xyz;
		vec3 vnorm = normalize(mat3(uWV) * aNormal);
		s0 = uUVSrc.x == 2 ? vec4(vpos, 1.0)
		   : uUVSrc.x == 3 ? vec4(reflect(normalize(vpos), vnorm), 1.0)
		   : uUVSrc.x == 4 ? vec4(vnorm, 1.0)
		   : vec4(uUVSrc.x == 1 ? aUV1 : aUV0, 0.0, 1.0);
		s1 = uUVSrc.y == 2 ? vec4(vpos, 1.0)
		   : uUVSrc.y == 3 ? vec4(reflect(normalize(vpos), vnorm), 1.0)
		   : uUVSrc.y == 4 ? vec4(vnorm, 1.0)
		   : vec4(uUVSrc.y == 1 ? aUV1 : aUV0, 0.0, 1.0);
	}
	// D3DTTFF_PROJECTED|COUNT3 (проекционные тени): матрица выдаёт (u,v,q),
	// деление на q — во фрагментном шейдере (попиксельно, иначе смаз).
	vec4 t0 = uUVMat0 * s0;
	vec4 t1 = uUVMat1 * s1;
	vUV0 = uUVProj.x == 3 ? t0.xyz : vec3(t0.xy, 1.0);
	vUV1 = uUVProj.y == 3 ? t1.xyz : vec3(t1.xy, 1.0);
}
)";

// Fixed-function комбайнер: 2 стейджа D3D8 (COLOROP/ALPHAOP + args) + альфа-тест.
// Коды D3DTOP: 1=DISABLE 2=SELECTARG1 3=SELECTARG2 4=MODULATE 5=MOD2X 6=MOD4X 7=ADD.
// Коды D3DTA: 0=DIFFUSE 1=CURRENT 2=TEXTURE (прочее → CURRENT).
const char *GX_FS = R"(#version 300 es
precision mediump float;
uniform sampler2D uTex0;
uniform sampler2D uTex1;
uniform bool uTex0Bound;
uniform bool uTex1Bound;
uniform ivec4 uCStage0;   // x=op y=arg1 z=arg2 w=arg0 (3-аргументные ops)
uniform ivec4 uAStage0;
uniform ivec4 uCStage1;
uniform ivec4 uAStage1;
uniform int uAlphaFunc;   // 0=выкл, иначе D3DCMP 1..8
uniform float uAlphaRef;
uniform vec4 uTFactor;    // D3DRS_TEXTUREFACTOR (аргумент D3DTA_TFACTOR)
in vec4 vColor;
in vec3 vUV0;
in vec3 vUV1;
out vec4 fragColor;
vec4 pick(int a, vec4 tex, vec4 cur, vec4 dif) {
	int base = a & 0xF;
	vec4 v = base == 2 ? tex : base == 0 ? dif : base == 3 ? uTFactor : cur;
	if ((a & 0x20) != 0) v = vec4(v.aaa, v.a);   // D3DTA_ALPHAREPLICATE
	if ((a & 0x10) != 0) v = vec4(1.0) - v;      // D3DTA_COMPLEMENT
	return v;
}
vec4 stageOp(ivec4 cs, ivec4 as_, vec4 tex, vec4 cur, vec4 dif) {
	vec4 c1 = pick(cs.y, tex, cur, dif), c2 = pick(cs.z, tex, cur, dif);
	vec4 a1 = pick(as_.y, tex, cur, dif), a2 = pick(as_.z, tex, cur, dif);
	vec4 c0 = pick(cs.w, tex, cur, dif);
	vec3 rgb = cs.x == 2 ? c1.rgb
	         : cs.x == 3 ? c2.rgb
	         : cs.x == 4 ? c1.rgb * c2.rgb
	         : cs.x == 5 ? c1.rgb * c2.rgb * 2.0
	         : cs.x == 6 ? c1.rgb * c2.rgb * 4.0
	         : cs.x == 7 ? c1.rgb + c2.rgb
	         : cs.x == 8 ? c1.rgb + c2.rgb - 0.5
	         : cs.x == 9 ? (c1.rgb + c2.rgb - 0.5) * 2.0
	         : cs.x == 10 ? c1.rgb - c2.rgb
	         : cs.x == 11 ? c1.rgb + c2.rgb * (1.0 - c1.rgb)
	         : cs.x == 12 ? mix(c2.rgb, c1.rgb, dif.a)
	         : cs.x == 13 ? mix(c2.rgb, c1.rgb, tex.a)
	         : cs.x == 14 ? mix(c2.rgb, c1.rgb, uTFactor.a)
	         : cs.x == 16 ? mix(c2.rgb, c1.rgb, cur.a)
	         : cs.x == 24 ? vec3(4.0 * dot(c1.rgb - 0.5, c2.rgb - 0.5))
	         : cs.x == 25 ? c0.rgb + c1.rgb * c2.rgb
	         : cs.x == 26 ? mix(c2.rgb, c1.rgb, c0.rgb)
	         : cur.rgb;
	float a = as_.x == 2 ? a1.a
	        : as_.x == 3 ? a2.a
	        : as_.x == 4 ? a1.a * a2.a
	        : as_.x == 7 ? a1.a + a2.a
	        : as_.x == 8 ? a1.a + a2.a - 0.5
	        : as_.x == 10 ? a1.a - a2.a
	        : as_.x == 12 ? mix(a2.a, a1.a, dif.a)
	        : as_.x == 13 ? mix(a2.a, a1.a, tex.a)
	        : as_.x == 14 ? mix(a2.a, a1.a, uTFactor.a)
	        : as_.x == 16 ? mix(a2.a, a1.a, cur.a)
	        : cur.a;
	return vec4(rgb, a);
}
void main() {
	vec4 cur = vColor;
	if (uCStage0.x != 1) {
		vec4 t0 = uTex0Bound ? texture(uTex0, vUV0.xy / vUV0.z) : vec4(1.0);
		cur = stageOp(uCStage0, uAStage0, t0, cur, vColor);
	}
	if (uCStage1.x != 1) {
		vec4 t1 = uTex1Bound ? texture(uTex1, vUV1.xy / vUV1.z) : vec4(1.0);
		cur = stageOp(uCStage1, uAStage1, t1, cur, vColor);
	}
	if (uAlphaFunc != 0) {
		bool pass = uAlphaFunc == 8
		         || (uAlphaFunc == 1 ? false
		           : uAlphaFunc == 2 ? cur.a <  uAlphaRef + 0.002 && cur.a > uAlphaRef - 0.002
		           : uAlphaFunc == 3 ? cur.a <  uAlphaRef
		           : uAlphaFunc == 4 ? cur.a <= uAlphaRef
		           : uAlphaFunc == 5 ? cur.a >  uAlphaRef
		           : uAlphaFunc == 6 ? cur.a != uAlphaRef
		           : cur.a >= uAlphaRef);
		if (!pass) discard;
	}
	fragColor = cur;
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
	m_locMVP       = glGetUniformLocation(m_prog, "uMVP");
	m_locRhw       = glGetUniformLocation(m_prog, "uRhw");
	m_locScreen    = glGetUniformLocation(m_prog, "uScreen");
	m_locFlipY     = glGetUniformLocation(m_prog, "uFlipY");
	m_locHalfPixel = glGetUniformLocation(m_prog, "uHalfPixel");
	m_locTex0      = glGetUniformLocation(m_prog, "uTex0");
	m_locTex1      = glGetUniformLocation(m_prog, "uTex1");
	m_locTex0Bound = glGetUniformLocation(m_prog, "uTex0Bound");
	m_locTex1Bound = glGetUniformLocation(m_prog, "uTex1Bound");
	m_locCStage[0] = glGetUniformLocation(m_prog, "uCStage0");
	m_locAStage[0] = glGetUniformLocation(m_prog, "uAStage0");
	m_locCStage[1] = glGetUniformLocation(m_prog, "uCStage1");
	m_locAStage[1] = glGetUniformLocation(m_prog, "uAStage1");
	m_locAlphaFunc = glGetUniformLocation(m_prog, "uAlphaFunc");
	m_locAlphaRef  = glGetUniformLocation(m_prog, "uAlphaRef");
	m_locWorld      = glGetUniformLocation(m_prog, "uWorld");
	m_locLighting   = glGetUniformLocation(m_prog, "uLighting");
	m_locMatSrc     = glGetUniformLocation(m_prog, "uMatSrc");
	m_locMatAmbient = glGetUniformLocation(m_prog, "uMatAmbient");
	m_locMatEmissive= glGetUniformLocation(m_prog, "uMatEmissive");
	m_locAmbSum     = glGetUniformLocation(m_prog, "uAmbSum");
	m_locMatDiffuse = glGetUniformLocation(m_prog, "uMatDiffuse");
	m_locNumLights  = glGetUniformLocation(m_prog, "uNumLights");
	m_locLightPos   = glGetUniformLocation(m_prog, "uLightPos");
	m_locLightCol   = glGetUniformLocation(m_prog, "uLightCol");
	m_locLightAtt   = glGetUniformLocation(m_prog, "uLightAtt");
	m_locTFactor    = glGetUniformLocation(m_prog, "uTFactor");
	m_locWV         = glGetUniformLocation(m_prog, "uWV");
	m_locUVSrc      = glGetUniformLocation(m_prog, "uUVSrc");
	m_locUVProj     = glGetUniformLocation(m_prog, "uUVProj");
	m_locUVMat[0]   = glGetUniformLocation(m_prog, "uUVMat0");
	m_locUVMat[1]   = glGetUniformLocation(m_prog, "uUVMat1");
	glUseProgram(m_prog);
	glUniform1i(m_locTex0, 0);
	glUniform1i(m_locTex1, 1);
	glGenBuffers(1, &m_scratchVBO);
	glGenBuffers(1, &m_scratchIBO);
	GXLOG("universal FF shader linked");
	GX_GLCHECK();
	return true;
}

// Сброс всех applied-теней GL-состояния: зовётся после чужеродного GL
// (fps-оверлей пишет юниформы/атрибуты/стейты напрямую). Только память —
// GL не трогает, поэтому безопасен и без контекста.
void GXDevice::gx_invalidate_gl_caches()
{
	g_uniformCacheValid = false;
	memset(m_rsAppliedValid, 0, sizeof(m_rsAppliedValid));
	m_appliedXformGen = m_appliedWorldGen = m_appliedLightGen = 0;
	m_appliedTexMatGen[0] = m_appliedTexMatGen[1] = 0;
	m_appliedWVKind = m_appliedTexMatKind[0] = m_appliedTexMatKind[1] = 0;
	m_appliedRhw = m_appliedLightingOn = m_appliedCv = -1;
	m_appliedUvSrc[0] = m_appliedUvSrc[1] = -1;
	m_appliedUvProj[0] = m_appliedUvProj[1] = -1;
	m_appliedTexBound[0] = m_appliedTexBound[1] = -1;
	m_appliedScreenW = m_appliedScreenH = -1;
	m_appliedVpW = m_appliedVpH = -1;
	m_appliedFlip = 0.0f;
	m_appliedTexId[0] = m_appliedTexId[1] = (GLuint)-1;
	m_appliedProg = 0;
	m_attrVbo = (GLuint)-1;
	m_attrBase = (const uint8_t *)(size_t)-1;
	m_attrStride = 0;
	m_attrFvf = 0xFFFFFFFFu;
	m_attrLit = -1;
	m_appliedIbo = (GLuint)-1;
}

// vertexBase — байтовое смещение начала вершины 0 в VBO (BaseVertexIndex без
// glDrawElementsBaseVertex, которого нет в ES 3.0).
// Каждый GL-вызов здесь умножается на ~2000 draw/кадр, поэтому всё уходит в GL
// только при расхождении с applied-тенью (меню: ~35 вызовов/draw → единицы).
bool GXDevice::gx_apply_state(const uint8_t *vertexBase, UINT stride, GLuint vbo)
{
	if (!gx_ensure_program())
		return false;
	if (m_appliedProg != m_prog) {
		glUseProgram(m_prog);
		m_appliedProg = m_prog;
	}

	const GXFvfLayout L = gx_parse_fvf(m_fvf);
	const UINT effStride = stride ? stride : L.stride;

	const int rhw = L.rhw ? 1 : 0;
	if (m_appliedRhw != rhw) {
		glUniform1i(m_locRhw, rhw);
		m_appliedRhw = rhw;
	}
	if (m_appliedScreenW != (int)m_rtWidth || m_appliedScreenH != (int)m_rtHeight) {
		glUniform2f(m_locScreen, (float)m_rtWidth, (float)m_rtHeight);
		m_appliedScreenW = (int)m_rtWidth;
		m_appliedScreenH = (int)m_rtHeight;
	}
	if (m_appliedVpW != (int)m_vpWidth || m_appliedVpH != (int)m_vpHeight) {
		glUniform2f(m_locHalfPixel, m_vpWidth ? 1.0f / (float)m_vpWidth : 0.0f,
		                            m_vpHeight ? 1.0f / (float)m_vpHeight : 0.0f);
		m_appliedVpW = (int)m_vpWidth;
		m_appliedVpH = (int)m_vpHeight;
	}
	const float flip = m_curFbo ? -1.0f : 1.0f;
	if (m_appliedFlip != flip) {
		glUniform1f(m_locFlipY, flip);
		m_appliedFlip = flip;
	}
	static const float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
	if (!L.rhw) {
		if (m_appliedWVKind != 1 || m_appliedXformGen != m_xformGen) {
			float wv[16], mvp[16];
			gx_mat_mul(&m_world._11, &m_view._11, wv);
			gx_mat_mul(wv, &m_proj._11, mvp);
			glUniformMatrix4fv(m_locMVP, 1, GL_FALSE, mvp);
			glUniformMatrix4fv(m_locWV, 1, GL_FALSE, wv);   // texgen camera-space
			m_appliedWVKind = 1;
			m_appliedXformGen = m_xformGen;
		}
	} else if (m_appliedWVKind != 2) {
		glUniformMatrix4fv(m_locWV, 1, GL_FALSE, kIdentity);
		m_appliedWVKind = 2;
	}

	// Источник UV и текстурная матрица per-stage: набор 0/1, texgen
	// CAMERASPACEPOSITION (шрауд/облака террейна); TTF=DISABLE → identity.
	// PROJECTED|COUNT3 (0x103, проекционные тени) → шейдер делит uv на q.
	int uvSrc[2], uvProj[2];
	for (int st = 0; st < 2; ++st) {
		const DWORD tci = m_tss[st][D3DTSS_TEXCOORDINDEX];
		const DWORD tciFlags = tci & 0xFFFF0000u;
		switch (tciFlags) {
		case D3DTSS_TCI_CAMERASPACEPOSITION:         uvSrc[st] = 2; break;
		case D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR: uvSrc[st] = 3; break;   // вода
		case D3DTSS_TCI_CAMERASPACENORMAL:           uvSrc[st] = 4; break;
		default:                                     uvSrc[st] = (int)(tci & 0xFFFF) ? 1 : 0; break;
		}
		const DWORD ttf = m_tss[st][D3DTSS_TEXTURETRANSFORMFLAGS];
		uvProj[st] = ((ttf & D3DTTFF_PROJECTED) != 0 && (ttf & 0xFF) == D3DTTFF_COUNT3) ? 3 : 0;
		const int matKind = ttf != 0 ? 1 : 2;
		if (m_appliedTexMatKind[st] != matKind ||
		    (matKind == 1 && m_appliedTexMatGen[st] != m_texMatGen[st])) {
			glUniformMatrix4fv(m_locUVMat[st], 1, GL_FALSE, matKind == 1 ? &m_texMat[st]._11 : kIdentity);
			m_appliedTexMatKind[st] = matKind;
			m_appliedTexMatGen[st] = m_texMatGen[st];
		}
	}
	if (m_appliedUvSrc[0] != uvSrc[0] || m_appliedUvSrc[1] != uvSrc[1]) {
		glUniform2i(m_locUVSrc, uvSrc[0], uvSrc[1]);
		m_appliedUvSrc[0] = uvSrc[0];
		m_appliedUvSrc[1] = uvSrc[1];
	}
	if (m_appliedUvProj[0] != uvProj[0] || m_appliedUvProj[1] != uvProj[1]) {
		glUniform2i(m_locUVProj, uvProj[0], uvProj[1]);
		m_appliedUvProj[0] = uvProj[0];
		m_appliedUvProj[1] = uvProj[1];
	}

	// Вершинный свет (directional-подмножество D3D fixed-function)
	const bool lighting = m_rs[D3DRS_LIGHTING] && !L.rhw && L.normalOffset >= 0;

	// Конфигурация атрибутов: пойнтеры имя-относительные (VBO+offset), валидны,
	// пока не сменились буфер/раскладка/база — орфан glBufferData их НЕ рушит.
	if (m_attrVbo != vbo || m_attrBase != vertexBase || m_attrStride != effStride ||
	    m_attrFvf != m_fvf || m_attrLit != (lighting ? 1 : 0)) {
		m_attrVbo = vbo;
		m_attrBase = vertexBase;
		m_attrStride = effStride;
		m_attrFvf = m_fvf;
		m_attrLit = lighting ? 1 : 0;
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
		if (lighting) {
			glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, (GLsizei)effStride, vertexBase + L.normalOffset);
			glEnableVertexAttribArray(1);
		} else {
			glDisableVertexAttribArray(1);
		}
		if (L.uv0Offset >= 0) {
			glVertexAttribPointer(3, L.uv0Size, GL_FLOAT, GL_FALSE, (GLsizei)effStride, vertexBase + L.uv0Offset);
			glEnableVertexAttribArray(3);
		} else {
			glDisableVertexAttribArray(3);
		}
		if (L.uv1Offset >= 0) {
			glVertexAttribPointer(4, L.uv1Size, GL_FLOAT, GL_FALSE, (GLsizei)effStride, vertexBase + L.uv1Offset);
			glEnableVertexAttribArray(4);
		} else {
			glDisableVertexAttribArray(4);
		}
	}
	++g_gxDrawCalls;
	if (m_tex[0]) ++g_gxTexturedDraws;

	if (m_appliedLightingOn != (lighting ? 1 : 0)) {
		glUniform1i(m_locLighting, lighting ? 1 : 0);
		m_appliedLightingOn = lighting ? 1 : 0;
	}
	if (lighting) {
		if (m_appliedWorldGen != m_xformGen) {
			glUniformMatrix4fv(m_locWorld, 1, GL_FALSE, &m_world._11);
			m_appliedWorldGen = m_xformGen;
		}
		// Источники цветов материала (D3DRS_*MATERIALSOURCE): вершинный COLOR1
		// только при COLORVERTEX и наличии diffuse в FVF; COLOR2 (specular) не
		// носим — материал. Порядок ivec3: diffuse, ambient, emissive.
		// Весь блок света переезжает в GL только при смене lightGen (материал/
		// источники/связанные RS) или cv (зависит от FVF текущего draw).
		const int cv = (m_rs[D3DRS_COLORVERTEX] != 0 && L.diffuseOffset >= 0) ? 1 : 0;
		if (m_appliedLightGen != m_lightGen || m_appliedCv != cv) {
			m_appliedLightGen = m_lightGen;
			m_appliedCv = cv;
			auto matSrc = [&](DWORD rs) -> GLint {
				return (cv && m_rs[rs] == D3DMCS_COLOR1) ? 1 : 0;
			};
			glUniform3i(m_locMatSrc, matSrc(D3DRS_DIFFUSEMATERIALSOURCE),
			            matSrc(D3DRS_AMBIENTMATERIALSOURCE), matSrc(D3DRS_EMISSIVEMATERIALSOURCE));
			glUniform3f(m_locMatAmbient, m_material.Ambient.r, m_material.Ambient.g, m_material.Ambient.b);
			glUniform3f(m_locMatEmissive, m_material.Emissive.r, m_material.Emissive.g, m_material.Emissive.b);
			// ambient-сумма: глобальный RS_AMBIENT + Σ Ambient включённых источников
			const DWORD ambRS = m_rs[D3DRS_AMBIENT];
			float ambSum[3] = {
				((ambRS >> 16) & 0xFF) / 255.0f,
				((ambRS >> 8) & 0xFF) / 255.0f,
				(ambRS & 0xFF) / 255.0f,
			};
			float posdir[16] = {}, cols[12] = {}, atts[16] = {};
			int n = 0;
			for (int i = 0; i < 4 && n < 4; ++i) {
				if (!(m_lightMask & (1u << i))) continue;
				const D3DLIGHT8 &lt = m_lights[i];
				ambSum[0] += lt.Ambient.r;
				ambSum[1] += lt.Ambient.g;
				ambSum[2] += lt.Ambient.b;
				if (lt.Type == D3DLIGHT_DIRECTIONAL) {
					const float len = sqrtf(lt.Direction.x * lt.Direction.x + lt.Direction.y * lt.Direction.y + lt.Direction.z * lt.Direction.z);
					const float inv = len > 0.0f ? 1.0f / len : 0.0f;
					posdir[n * 4 + 0] = lt.Direction.x * inv;
					posdir[n * 4 + 1] = lt.Direction.y * inv;
					posdir[n * 4 + 2] = lt.Direction.z * inv;
					posdir[n * 4 + 3] = 0.0f;
				} else {   // point (и spot как приближение точечного)
					posdir[n * 4 + 0] = lt.Position.x;
					posdir[n * 4 + 1] = lt.Position.y;
					posdir[n * 4 + 2] = lt.Position.z;
					posdir[n * 4 + 3] = 1.0f;
					atts[n * 4 + 0] = lt.Attenuation0;
					atts[n * 4 + 1] = lt.Attenuation1;
					atts[n * 4 + 2] = lt.Attenuation2;
					atts[n * 4 + 3] = lt.Range > 0.0f ? lt.Range : 1e9f;
				}
				cols[n * 3 + 0] = lt.Diffuse.r;
				cols[n * 3 + 1] = lt.Diffuse.g;
				cols[n * 3 + 2] = lt.Diffuse.b;
				++n;
			}
			glUniform3fv(m_locAmbSum, 1, ambSum);
			glUniform1i(m_locNumLights, n);
			glUniform4fv(m_locLightPos, 4, posdir);
			glUniform3fv(m_locLightCol, 4, cols);
			glUniform4fv(m_locLightAtt, 4, atts);
			glUniform4f(m_locMatDiffuse, m_material.Diffuse.r, m_material.Diffuse.g, m_material.Diffuse.b, m_material.Diffuse.a);
		}
	}

	// Текстуры обоих стейджей + сэмплер-стейты из TSS (адресация/фильтры/мипы).
	// glActiveTexture/glBindTexture только при реальной смене привязки юнита;
	// g_gxTexBindDirty = кто-то биндил мимо кэша (выгрузка уровня, захват кадра).
	// Инвариант: после apply активный юнит — GL_TEXTURE0.
	static const GLint addrMap[5] = {GL_REPEAT, GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE};
	bool touchedUnit = false;
	for (int st = 0; st < 2; ++st) {
		GXTexture *t = m_tex[st];
		if (!t) {
			if (g_gxTexBindDirty || m_appliedTexId[st] != 0) {
				glActiveTexture(GL_TEXTURE0 + st);
				glBindTexture(GL_TEXTURE_2D, 0);
				m_appliedTexId[st] = 0;
				touchedUnit = true;
			}
			continue;
		}
		const bool needBind = g_gxTexBindDirty || t->gx_gl() == 0 || t->gx_dirty() ||
		                      m_appliedTexId[st] != t->gx_gl();
		if (needBind) {
			glActiveTexture(GL_TEXTURE0 + st);
			t->gx_bind();
			m_appliedTexId[st] = t->gx_gl();
			touchedUnit = true;
		}
		const DWORD au = m_tss[st][D3DTSS_ADDRESSU], av = m_tss[st][D3DTSS_ADDRESSV];
		GLint minF = GL_LINEAR;
		if (t->gx_top_level() > 0) {
			const DWORD mip = m_tss[st][D3DTSS_MIPFILTER];
			if (mip == D3DTEXF_POINT)       minF = GL_LINEAR_MIPMAP_NEAREST;
			else if (mip == D3DTEXF_LINEAR) minF = GL_LINEAR_MIPMAP_LINEAR;
		}
		const GLint wrapS = addrMap[au < 5 ? au : 0], wrapT = addrMap[av < 5 ? av : 0];
		const GLint magF = m_tss[st][D3DTSS_MAGFILTER] == D3DTEXF_POINT ? GL_NEAREST : GL_LINEAR;
		if (t->gx_sampler_differs(wrapS, wrapT, minF, magF)) {
			if (!needBind) {
				glActiveTexture(GL_TEXTURE0 + st);   // текстура уже привязана к юниту
				touchedUnit = true;
			}
			t->gx_sampler(wrapS, wrapT, minF, magF);
		}
	}
	g_gxTexBindDirty = false;
	if (touchedUnit)
		glActiveTexture(GL_TEXTURE0);
	if (m_appliedTexBound[0] != (m_tex[0] ? 1 : 0)) {
		glUniform1i(m_locTex0Bound, m_tex[0] ? 1 : 0);
		m_appliedTexBound[0] = m_tex[0] ? 1 : 0;
	}
	if (m_appliedTexBound[1] != (m_tex[1] ? 1 : 0)) {
		glUniform1i(m_locTex1Bound, m_tex[1] ? 1 : 0);
		m_appliedTexBound[1] = m_tex[1] ? 1 : 0;
	}

	// Комбайнер/альфа-тест/TCI/TFACTOR — юниформы только при изменении (кэш).
	// Аргументы несут модификаторы COMPLEMENT (0x10) и ALPHAREPLICATE (0x20) —
	// pick() в шейдере применяет их честно (сплошные чёрные выжженные пятна
	// были из-за отрезанного ALPHAREPLICATE: форма — в вершинной альфе).
	GXUniformKey key;
	for (int st = 0; st < 2; ++st) {
		key.c[st][0] = m_tss[st][D3DTSS_COLOROP];
		key.c[st][1] = m_tss[st][D3DTSS_COLORARG1] & 0x3F;
		key.c[st][2] = m_tss[st][D3DTSS_COLORARG2] & 0x3F;
		key.c[st][3] = m_tss[st][D3DTSS_COLORARG0] & 0x3F;
		key.a[st][0] = m_tss[st][D3DTSS_ALPHAOP];
		key.a[st][1] = m_tss[st][D3DTSS_ALPHAARG1] & 0x3F;
		key.a[st][2] = m_tss[st][D3DTSS_ALPHAARG2] & 0x3F;
		key.a[st][3] = m_tss[st][D3DTSS_ALPHAARG0] & 0x3F;
	}
	key.tf = m_rs[D3DRS_TEXTUREFACTOR];
	key.afunc = m_rs[D3DRS_ALPHATESTENABLE] ? m_rs[D3DRS_ALPHAFUNC] : 0;
	key.aref = m_rs[D3DRS_ALPHAREF] & 0xFF;
	if (!g_uniformCacheValid || memcmp(&key, &g_lastUniforms, sizeof(key)) != 0) {
		g_lastUniforms = key;
		g_uniformCacheValid = true;
		for (int st = 0; st < 2; ++st) {
			glUniform4i(m_locCStage[st], (GLint)key.c[st][0], (GLint)key.c[st][1], (GLint)key.c[st][2], (GLint)key.c[st][3]);
			glUniform4i(m_locAStage[st], (GLint)key.a[st][0], (GLint)key.a[st][1], (GLint)key.a[st][2], (GLint)key.a[st][3]);
		}
		glUniform1i(m_locAlphaFunc, (GLint)key.afunc);
		glUniform1f(m_locAlphaRef, (float)key.aref / 255.0f);
		glUniform4f(m_locTFactor,
		            ((key.tf >> 16) & 0xFF) / 255.0f, ((key.tf >> 8) & 0xFF) / 255.0f,
		            (key.tf & 0xFF) / 255.0f, ((key.tf >> 24) & 0xFF) / 255.0f);
	}

	// Форензик-дамп текущего draw (включается файлом gx_diag.txt, см. gx_diag_poll)
	if (m_diagFile && m_diagFrames > 0) {
		fprintf(m_diagFile,
		        "f=%d d=%d fvf=%05lX st=%u rhw=%d ze=%lu zw=%lu zf=%lu zb=%lu be=%lu b=%lu/%lu "
		        "at=%lu:%lu:%lu cw=%lX lit=%d cv=%lu ms=%lu%lu%lu tf=%08lX "
		        "c0=%lu:%lu,%lu,%lu a0=%lu:%lu,%lu c1=%lu:%lu,%lu,%lu a1=%lu:%lu,%lu "
		        "tci=%lX/%lX ttf=%lu/%lu",
		        m_frameNo, m_drawNo, (unsigned long)m_fvf, effStride, L.rhw ? 1 : 0,
		        (unsigned long)m_rs[D3DRS_ZENABLE], (unsigned long)m_rs[D3DRS_ZWRITEENABLE],
		        (unsigned long)m_rs[D3DRS_ZFUNC], (unsigned long)m_rs[D3DRS_ZBIAS],
		        (unsigned long)m_rs[D3DRS_ALPHABLENDENABLE],
		        (unsigned long)m_rs[D3DRS_SRCBLEND], (unsigned long)m_rs[D3DRS_DESTBLEND],
		        (unsigned long)m_rs[D3DRS_ALPHATESTENABLE], (unsigned long)m_rs[D3DRS_ALPHAFUNC],
		        (unsigned long)(m_rs[D3DRS_ALPHAREF] & 0xFF),
		        (unsigned long)m_rs[D3DRS_COLORWRITEENABLE], lighting ? 1 : 0,
		        (unsigned long)m_rs[D3DRS_COLORVERTEX],
		        (unsigned long)m_rs[D3DRS_DIFFUSEMATERIALSOURCE],
		        (unsigned long)m_rs[D3DRS_AMBIENTMATERIALSOURCE],
		        (unsigned long)m_rs[D3DRS_EMISSIVEMATERIALSOURCE],
		        (unsigned long)m_rs[D3DRS_TEXTUREFACTOR],
		        (unsigned long)m_tss[0][D3DTSS_COLOROP], (unsigned long)m_tss[0][D3DTSS_COLORARG1],
		        (unsigned long)m_tss[0][D3DTSS_COLORARG2], (unsigned long)m_tss[0][D3DTSS_COLORARG0],
		        (unsigned long)m_tss[0][D3DTSS_ALPHAOP], (unsigned long)m_tss[0][D3DTSS_ALPHAARG1],
		        (unsigned long)m_tss[0][D3DTSS_ALPHAARG2],
		        (unsigned long)m_tss[1][D3DTSS_COLOROP], (unsigned long)m_tss[1][D3DTSS_COLORARG1],
		        (unsigned long)m_tss[1][D3DTSS_COLORARG2], (unsigned long)m_tss[1][D3DTSS_COLORARG0],
		        (unsigned long)m_tss[1][D3DTSS_ALPHAOP], (unsigned long)m_tss[1][D3DTSS_ALPHAARG1],
		        (unsigned long)m_tss[1][D3DTSS_ALPHAARG2],
		        (unsigned long)m_tss[0][D3DTSS_TEXCOORDINDEX], (unsigned long)m_tss[1][D3DTSS_TEXCOORDINDEX],
		        (unsigned long)m_tss[0][D3DTSS_TEXTURETRANSFORMFLAGS], (unsigned long)m_tss[1][D3DTSS_TEXTURETRANSFORMFLAGS]);
		// стенсил+cull: отладка объёмных теней (проходы INCR/DECR по фронт/бэк фейсам)
		fprintf(m_diagFile, " cm=%lu se=%lu sfn=%lu sref=%lX smsk=%lX swm=%lX sop=%lu/%lu/%lu",
		        (unsigned long)m_rs[D3DRS_CULLMODE], (unsigned long)m_rs[D3DRS_STENCILENABLE],
		        (unsigned long)m_rs[D3DRS_STENCILFUNC], (unsigned long)m_rs[D3DRS_STENCILREF],
		        (unsigned long)m_rs[D3DRS_STENCILMASK], (unsigned long)m_rs[D3DRS_STENCILWRITEMASK],
		        (unsigned long)m_rs[D3DRS_STENCILFAIL], (unsigned long)m_rs[D3DRS_STENCILZFAIL],
		        (unsigned long)m_rs[D3DRS_STENCILPASS]);
		for (int st = 0; st < 2; ++st) {
			if (m_tex[st])
				fprintf(m_diagFile, " t%d=%p:%ux%u:f%d:gl%u:um%X", st, (void *)m_tex[st],
				        m_tex[st]->gx_width(), m_tex[st]->gx_height(), m_tex[st]->gx_format(),
				        m_tex[st]->gx_gl(), m_tex[st]->gx_uploaded());
			else
				fprintf(m_diagFile, " t%d=0", st);
		}
		fprintf(m_diagFile, " w=%.1f,%.1f,%.1f md=%.2f,%.2f,%.2f,%.2f me=%.2f,%.2f,%.2f\n",
		        m_world._41, m_world._42, m_world._43,
		        m_material.Diffuse.r, m_material.Diffuse.g, m_material.Diffuse.b, m_material.Diffuse.a,
		        m_material.Emissive.r, m_material.Emissive.g, m_material.Emissive.b);
		++m_drawNo;
	}
	return true;
}

/*****************************************************************************
 * Состояние.
 */

HRESULT GXDevice::SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX *m)
{
	if (!m) return D3DERR_INVALIDCALL;
	// Генерации инвалидируют кэш матричных юниформов; memcmp отсекает повторную
	// установку того же значения (view/proj и текстурные матрицы шлются часто).
	switch (state) {
	case D3DTS_WORLD:
		if (memcmp(&m_world, m, sizeof(*m)) != 0) { m_world = *m; ++m_xformGen; }
		break;
	case D3DTS_VIEW:
		if (memcmp(&m_view, m, sizeof(*m)) != 0) { m_view = *m; ++m_xformGen; }
		break;
	case D3DTS_PROJECTION:
		if (memcmp(&m_proj, m, sizeof(*m)) != 0) { m_proj = *m; ++m_xformGen; }
		break;
	case D3DTS_TEXTURE0:
		if (memcmp(&m_texMat[0], m, sizeof(*m)) != 0) { m_texMat[0] = *m; ++m_texMatGen[0]; }
		break;
	case D3DTS_TEXTURE1:
		if (memcmp(&m_texMat[1], m, sizeof(*m)) != 0) { m_texMat[1] = *m; ++m_texMatGen[1]; }
		break;
	default: break;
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
	m_vpWidth = m_rtWidth;
	m_vpHeight = m_rtHeight;
	// Y-флип меняет winding — переприменить cull, если движок его задавал
	// (значение то же — снять валид-флаг, иначе ранний выход съест переприменение).
	if (m_rs[D3DRS_CULLMODE]) {
		m_rsAppliedValid[D3DRS_CULLMODE] = false;
		SetRenderState(D3DRS_CULLMODE, m_rs[D3DRS_CULLMODE]);
	}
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
	if ((UINT)state < 256) {
		m_rs[state] = value;
		// Ранний выход: то же значение уже применено в GL. Валид-флаг снимают
		// точки, трогающие GL мимо этого метода (Clear, оверлей, смена RT).
		if (m_rsAppliedValid[state] && m_rsApplied[state] == value)
			return D3D_OK;
		m_rsApplied[state] = value;
		m_rsAppliedValid[state] = true;
	}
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
	case D3DRS_COLORWRITEENABLE: {
		// Теневые объёмы пишут ТОЛЬКО в стенсил (value=0) — без этого они
		// рисуются чёрными ящиками в цветовой буфер.
		const GLboolean r = (value & 0x1) ? GL_TRUE : GL_FALSE;   // D3DCOLORWRITEENABLE_RED
		const GLboolean g = (value & 0x2) ? GL_TRUE : GL_FALSE;
		const GLboolean b = (value & 0x4) ? GL_TRUE : GL_FALSE;
		const GLboolean a = (value & 0x8) ? GL_TRUE : GL_FALSE;
		glColorMask(r, g, b, a);
		break;
	}
	case D3DRS_STENCILENABLE:
		value ? glEnable(GL_STENCIL_TEST) : glDisable(GL_STENCIL_TEST);
		break;
	case D3DRS_STENCILFAIL:
	case D3DRS_STENCILZFAIL:
	case D3DRS_STENCILPASS: {
		auto sop = [](DWORD v) -> GLenum {
			switch (v) {
			case D3DSTENCILOP_ZERO:    return GL_ZERO;
			case D3DSTENCILOP_REPLACE: return GL_REPLACE;
			case D3DSTENCILOP_INCRSAT: return GL_INCR;
			case D3DSTENCILOP_DECRSAT: return GL_DECR;
			case D3DSTENCILOP_INVERT:  return GL_INVERT;
			case D3DSTENCILOP_INCR:    return GL_INCR_WRAP;
			case D3DSTENCILOP_DECR:    return GL_DECR_WRAP;
			default:                   return GL_KEEP;
			}
		};
		glStencilOp(sop(m_rs[D3DRS_STENCILFAIL]), sop(m_rs[D3DRS_STENCILZFAIL]), sop(m_rs[D3DRS_STENCILPASS]));
		break;
	}
	case D3DRS_STENCILFUNC:
	case D3DRS_STENCILREF:
	case D3DRS_STENCILMASK: {
		// D3D8 сравнивает (ref & mask) OP (stencil & mask), усечённые до битности
		// стенсила. КРИТИЧНО маскировать ref до 8 бит: движок шлёт 0x80808080,
		// который как знаковый GLint отрицателен и клампится GL в 0 — из-за этого
		// GEQUAL-тест валил ВЕСЬ второй (DECRSAT) проход теневых объёмов, объём
		// оставался закрашенным целиком («труба» от объекта до земли).
		// Маску передаём КАК ЕСТЬ: mask=0 в D3D означает «всегда истинно»
		// ((ref&0) OP (s&0)) — в GL семантика та же, подменять на 0xFF..F нельзя.
		const DWORD fn = m_rs[D3DRS_STENCILFUNC];
		glStencilFunc((fn >= 1 && fn <= 8) ? GL_NEVER + (fn - 1) : GL_ALWAYS,
		              (GLint)(m_rs[D3DRS_STENCILREF] & 0xFFu),
		              m_rs[D3DRS_STENCILMASK] & 0xFFu);
		break;
	}
	case D3DRS_STENCILWRITEMASK:
		glStencilMask(value);
		break;
	case D3DRS_ZBIAS:
		// Декали (следы снарядов), волны/пена берега (W3DWaterTracks) рисуются
		// поверх коллинеарной геометрии с ZBIAS>0. GL-эквивалент — polygon offset
		// К КАМЕРЕ (отрицательный). Шаг ~256 единиц depth-буфера ≈ грубости
		// D3D8-железа (~2^-16 на шаг); slope -1 спасает декали на склонах.
		if (value) {
			glEnable(GL_POLYGON_OFFSET_FILL);
			glPolygonOffset(-1.0f, -(float)value * 256.0f);
		} else {
			glDisable(GL_POLYGON_OFFSET_FILL);
		}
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
	case D3DRS_AMBIENT:
	case D3DRS_COLORVERTEX:
	case D3DRS_DIFFUSEMATERIALSOURCE:
	case D3DRS_AMBIENTMATERIALSOURCE:
	case D3DRS_EMISSIVEMATERIALSOURCE:
		++m_lightGen;   // входят в блок световых юниформов (см. gx_apply_state)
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
 * FPS-оверлей: реальный презентационный FPS семисегментными цифрами
 * вверху по центру. Рисуется нашим же шейдером (RHW-путь), состояния GL
 * восстанавливаются из m_rs — кэш DX8Wrapper не рассинхронизируется.
 */

void GXDevice::gx_draw_fps_overlay()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	const double now = (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
	++m_fpsFrames;
	if (m_fpsWindowStart == 0.0)
		m_fpsWindowStart = now;
	if (now - m_fpsWindowStart >= 0.5) {
		m_fpsValue = (int)((double)m_fpsFrames / (now - m_fpsWindowStart) + 0.5);
		m_fpsFrames = 0;
		m_fpsWindowStart = now;
	}
	if (!m_prog)
		return;   // шейдера ещё нет — нечем рисовать (первые кадры)

	// --- геометрия цифр: 7-сегментный знакогенератор ---
	static const uint8_t segMask[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
	const float DW = 22.0f, DH = 38.0f, TH = 5.0f, GAP = 8.0f, TOP = 10.0f;
	char text[8];
	snprintf(text, sizeof(text), "%d", m_fpsValue > 999 ? 999 : m_fpsValue);
	const int nDigits = (int)strlen(text);
	const float totalW = nDigits * DW + (nDigits - 1) * GAP;
	float x0 = ((float)m_width - totalW) * 0.5f;

	float verts[16 * 7 * 12];   // до 16 цифр * 7 сегментов * 2 треугольника
	int nv = 0;
	auto quad = [&](float x, float y, float w, float h) {
		const float x1 = x + w, y1 = y + h;
		const float q[12] = {x, y, x1, y, x1, y1, x, y, x1, y1, x, y1};
		memcpy(verts + nv, q, sizeof(q));
		nv += 12;
	};
	for (int i = 0; i < nDigits; ++i) {
		const int d = text[i] - '0';
		if (d < 0 || d > 9) continue;
		const uint8_t m = segMask[d];
		const float x = x0 + i * (DW + GAP), y = TOP;
		const float half = (DH - TH) / 2.0f;
		if (m & 0x01) quad(x + TH, y, DW - 2 * TH, TH);                        // A верх
		if (m & 0x02) quad(x + DW - TH, y + TH * 0.5f, TH, half);              // B прав.верх
		if (m & 0x04) quad(x + DW - TH, y + DH / 2, TH, half);                 // C прав.низ
		if (m & 0x08) quad(x + TH, y + DH - TH, DW - 2 * TH, TH);              // D низ
		if (m & 0x10) quad(x, y + DH / 2, TH, half);                           // E лев.низ
		if (m & 0x20) quad(x, y + TH * 0.5f, TH, half);                        // F лев.верх
		if (m & 0x40) quad(x + TH, y + (DH - TH) / 2, DW - 2 * TH, TH);        // G середина
	}
	if (nv == 0)
		return;

	// --- состояние GL под оверлей ---
	glUseProgram(m_prog);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_STENCIL_TEST);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glDepthMask(GL_FALSE);
	glViewport(0, 0, (GLsizei)m_width, (GLsizei)m_height);
	glUniform1i(m_locRhw, 1);
	glUniform2f(m_locScreen, (float)m_width, (float)m_height);
	glUniform1f(m_locFlipY, 1.0f);
	glUniform2f(m_locHalfPixel, 0.0f, 0.0f);   // свои цифры, D3D-правило не нужно
	glUniform1i(m_locLighting, 0);
	glUniform1i(m_locAlphaFunc, 0);
	glUniform4i(m_locCStage[0], 1, 2, 1, 1);   // DISABLE: fragColor = vColor
	glUniform4i(m_locCStage[1], 1, 2, 1, 1);
	glBindBuffer(GL_ARRAY_BUFFER, m_scratchVBO);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(nv * sizeof(float)), verts, GL_STREAM_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 8, nullptr);
	glEnableVertexAttribArray(0);
	glDisableVertexAttribArray(1);
	glDisableVertexAttribArray(2);
	glDisableVertexAttribArray(3);
	glDisableVertexAttribArray(4);
	glVertexAttrib4f(2, 0.0f, 1.0f, 0.2f, 1.0f);   // зелёный (симметричен .bgra)
	glDrawArrays(GL_TRIANGLES, 0, nv / 2);

	// --- восстановить состояния по последним значениям движка ---
	gx_invalidate_gl_caches();   // оверлей писал юниформы/атрибуты/стейты напрямую
	SetRenderState(D3DRS_ZENABLE, m_rs[D3DRS_ZENABLE]);
	SetRenderState(D3DRS_ZWRITEENABLE, m_rs[D3DRS_ZWRITEENABLE]);
	SetRenderState(D3DRS_ALPHABLENDENABLE, m_rs[D3DRS_ALPHABLENDENABLE]);
	if (m_rs[D3DRS_CULLMODE]) SetRenderState(D3DRS_CULLMODE, m_rs[D3DRS_CULLMODE]);
	SetRenderState(D3DRS_STENCILENABLE, m_rs[D3DRS_STENCILENABLE]);
	SetRenderState(D3DRS_COLORWRITEENABLE, m_rs[D3DRS_COLORWRITEENABLE]);
}

/*****************************************************************************
 * FXAA: DX8Wrapper::Pillarbox_End выводит основной оффскрин-таргет на экран
 * одним квадом (XYZRHW|TEX1, 4 вершины). При включённом FXAA этот квад рисуется
 * своим шейдером (FXAA 3.x, упрощённый вариант Лоттеса), дальше — как оверлей:
 * кэши сброшены, стейты восстановлены из m_rs.
 */
namespace {

const char *GX_FXAA_VS = R"(#version 300 es
layout(location=0) in vec2 aPos;
layout(location=1) in vec2 aUV;
out vec2 vUV;
void main() {
	vUV = aUV;
	gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

const char *GX_FXAA_FS = R"(#version 300 es
precision highp float;
uniform sampler2D uTex;
uniform vec2 uRcp;   // 1 / размер текстуры
in vec2 vUV;
out vec4 fragColor;
const float REDUCE_MIN = 1.0 / 128.0;
const float REDUCE_MUL = 1.0 / 8.0;
const float SPAN_MAX = 8.0;
void main() {
	const vec3 luma = vec3(0.299, 0.587, 0.114);
	vec3 rgbM = texture(uTex, vUV).rgb;
	float lumaNW = dot(texture(uTex, vUV + vec2(-1.0, -1.0) * uRcp).rgb, luma);
	float lumaNE = dot(texture(uTex, vUV + vec2( 1.0, -1.0) * uRcp).rgb, luma);
	float lumaSW = dot(texture(uTex, vUV + vec2(-1.0,  1.0) * uRcp).rgb, luma);
	float lumaSE = dot(texture(uTex, vUV + vec2( 1.0,  1.0) * uRcp).rgb, luma);
	float lumaM = dot(rgbM, luma);
	float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
	float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
	vec2 dir = vec2(-((lumaNW + lumaNE) - (lumaSW + lumaSE)), (lumaNW + lumaSW) - (lumaNE + lumaSE));
	float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * (0.25 * REDUCE_MUL), REDUCE_MIN);
	float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
	dir = clamp(dir * rcpDirMin, vec2(-SPAN_MAX), vec2(SPAN_MAX)) * uRcp;
	vec3 rgbA = 0.5 * (texture(uTex, vUV + dir * (1.0 / 3.0 - 0.5)).rgb +
	                   texture(uTex, vUV + dir * (2.0 / 3.0 - 0.5)).rgb);
	vec3 rgbB = rgbA * 0.5 + 0.25 * (texture(uTex, vUV - dir * 0.5).rgb +
	                                  texture(uTex, vUV + dir * 0.5).rgb);
	float lumaB = dot(rgbB, luma);
	fragColor = vec4((lumaB < lumaMin || lumaB > lumaMax) ? rgbA : rgbB, 1.0);
}
)";

} // namespace

bool GXDevice::gx_ensure_fxaa_program()
{
	if (m_fxaaProg)
		return true;
	if (m_fxaaFailed)
		return false;
	GLuint vs = gx_compile(GL_VERTEX_SHADER, GX_FXAA_VS);
	GLuint fs = gx_compile(GL_FRAGMENT_SHADER, GX_FXAA_FS);
	if (!vs || !fs) {
		if (vs) glDeleteShader(vs);
		if (fs) glDeleteShader(fs);
		m_fxaaFailed = true;
		return false;
	}
	GLuint prog = glCreateProgram();
	glAttachShader(prog, vs);
	glAttachShader(prog, fs);
	glLinkProgram(prog);
	glDeleteShader(vs);
	glDeleteShader(fs);
	GLint ok = 0;
	glGetProgramiv(prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log[1024] = {};
		glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
		GXWARN("FXAA program link failed: %s", log);
		glDeleteProgram(prog);
		m_fxaaFailed = true;
		return false;
	}
	m_fxaaProg = prog;
	m_fxaaLocTex = glGetUniformLocation(prog, "uTex");
	m_fxaaLocRcp = glGetUniformLocation(prog, "uRcp");
	GXLOG("FXAA program ready");
	return true;
}

bool GXDevice::gx_try_fxaa_composite(D3DPRIMITIVETYPE type, UINT primCount, const void *data, UINT stride)
{
	GXTexture *tex = m_tex[0];
	if (m_curFbo != 0 || tex == nullptr || tex != g_gxMainRt || type != D3DPT_TRIANGLESTRIP ||
	    primCount != 2 || stride != 6 * sizeof(float) || m_fvf != (D3DFVF_XYZRHW | D3DFVF_TEX1) ||
	    tex->gx_gl() == 0 || !gx_ensure_fxaa_program())
		return false;

	// пиксели бэкбуфера (с D3D-полупикселем -0.5) → NDC; UV как есть: при рендере
	// в FBO D3D-верх лежит в строке 0 текстуры (uFlipY=-1)
	float verts[16];
	for (int i = 0; i < 4; ++i) {
		const float *v = (const float *)((const uint8_t *)data + (size_t)i * stride);
		verts[i * 4 + 0] = (v[0] + 0.5f) / (float)m_width * 2.0f - 1.0f;
		verts[i * 4 + 1] = 1.0f - (v[1] + 0.5f) / (float)m_height * 2.0f;
		verts[i * 4 + 2] = v[4];
		verts[i * 4 + 3] = v[5];
	}

	glUseProgram(m_fxaaProg);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_STENCIL_TEST);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glViewport(0, 0, (GLsizei)m_width, (GLsizei)m_height);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tex->gx_gl());
	tex->gx_sampler(GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
	glUniform1i(m_fxaaLocTex, 0);
	glUniform2f(m_fxaaLocRcp, 1.0f / (float)tex->gx_width(), 1.0f / (float)tex->gx_height());
	glBindBuffer(GL_ARRAY_BUFFER, m_scratchVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STREAM_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void *)(2 * sizeof(float)));
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glDisableVertexAttribArray(2);
	glDisableVertexAttribArray(3);
	glDisableVertexAttribArray(4);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	g_gxTris += 2;

	gx_invalidate_gl_caches();   // свой шейдер/атрибуты/текстура мимо кэшей
	g_gxTexBindDirty = true;
	SetRenderState(D3DRS_ZENABLE, m_rs[D3DRS_ZENABLE]);
	SetRenderState(D3DRS_ZWRITEENABLE, m_rs[D3DRS_ZWRITEENABLE]);
	SetRenderState(D3DRS_ALPHABLENDENABLE, m_rs[D3DRS_ALPHABLENDENABLE]);
	if (m_rs[D3DRS_CULLMODE]) SetRenderState(D3DRS_CULLMODE, m_rs[D3DRS_CULLMODE]);
	SetRenderState(D3DRS_STENCILENABLE, m_rs[D3DRS_STENCILENABLE]);
	SetRenderState(D3DRS_COLORWRITEENABLE, m_rs[D3DRS_COLORWRITEENABLE]);
	GX_GLCHECK();
	return true;
}

/*****************************************************************************
 * Draw.
 */

HRESULT GXDevice::DrawPrimitive(D3DPRIMITIVETYPE type, UINT startVertex, UINT primCount)
{
	if (!m_vb || !primCount) return D3D_OK;
	m_vb->gx_upload();   // no-op если уже в GL
	g_gxTris += (long)primCount;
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
	g_gxTris += (long)primCount;
	GLsizei count = 0;
	const GLenum mode = gx_prim_mode(type, primCount, count);
	// BaseVertexIndex через смещение атрибутов (ES 3.0 без glDrawElementsBaseVertex)
	if (!gx_apply_state((const uint8_t *)nullptr + (size_t)m_ibBase * m_vbStride, m_vbStride, m_vb->gx_gl()))
		return D3D_OK;
	const GLuint ibo = m_ib->gx_gl();
	if (g_gxBufBindDirty || m_appliedIbo != ibo) {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
		m_appliedIbo = ibo;
		g_gxBufBindDirty = false;
	}
	glDrawElements(mode, count, GL_UNSIGNED_SHORT, (const void *)((size_t)startIndex * 2));
	GX_GLCHECK();
	return D3D_OK;
}

HRESULT GXDevice::DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT primCount, const void *data, UINT stride)
{
	if (!data || !primCount || !gx_ensure_program()) return D3D_OK;
	if (g_gxFxaa && gx_try_fxaa_composite(type, primCount, data, stride))
		return D3D_OK;
	g_gxTris += (long)primCount;
	GLsizei count = 0;
	const GLenum mode = gx_prim_mode(type, primCount, count);
	glBindBuffer(GL_ARRAY_BUFFER, m_scratchVBO);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * stride), data, GL_STREAM_DRAW);
	g_gxUploadBytes += (size_t)count * stride;
	++g_gxUploadCount;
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
	g_gxTris += (long)primCount;
	GLsizei count = 0;
	const GLenum mode = gx_prim_mode(type, primCount, count);
	const bool idx32 = (indexFormat == D3DFMT_INDEX32);
	glBindBuffer(GL_ARRAY_BUFFER, m_scratchVBO);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)numVertices * stride), data, GL_STREAM_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_scratchIBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * (idx32 ? 4 : 2)), indexData, GL_STREAM_DRAW);
	g_gxUploadBytes += (size_t)numVertices * stride + (size_t)count * (idx32 ? 4 : 2);
	g_gxUploadCount += 2;
	m_appliedIbo = m_scratchIBO;   // биндили напрямую — кэш индексного биндинга в курсе
	if (!gx_apply_state(nullptr, stride, m_scratchVBO))
		return D3D_OK;
	glDrawElements(mode, count, idx32 ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, nullptr);
	GX_GLCHECK();
	return D3D_OK;
}
