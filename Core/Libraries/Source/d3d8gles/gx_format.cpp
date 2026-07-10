#include "gx_format.h"
#include <cstring>

GXFormatInfo gx_format_info(D3DFORMAT fmt)
{
	switch (fmt) {
	case D3DFMT_A8R8G8B8:
	case D3DFMT_X8R8G8B8: return {4, 0, false, true};
	case D3DFMT_R5G6B5:
	case D3DFMT_A1R5G5B5:
	case D3DFMT_A4R4G4B4: return {2, 0, false, true};
	case D3DFMT_L8:
	case D3DFMT_A8:       return {1, 0, false, true};
	case D3DFMT_DXT1:     return {0, 8, true, true};
	case D3DFMT_DXT2:
	case D3DFMT_DXT3:
	case D3DFMT_DXT4:
	case D3DFMT_DXT5:     return {0, 16, true, true};
	// depth-поверхности данных на CPU не носят — считаем 4 б/пикс на всякий Lock
	case D3DFMT_D24S8:
	case D3DFMT_D16:      return {4, 0, false, true};
	default:              return {4, 0, false, false};   // неизвестное — не рухнуть
	}
}

UINT gx_surface_pitch(D3DFORMAT fmt, UINT w)
{
	GXFormatInfo fi = gx_format_info(fmt);
	if (fi.compressed)
		return ((w + 3) / 4) * fi.blockBytes;   // байты на ряд блоков — так ждёт движок
	return w * fi.bytesPerPixel;
}

UINT gx_surface_size(D3DFORMAT fmt, UINT w, UINT h)
{
	GXFormatInfo fi = gx_format_info(fmt);
	if (fi.compressed)
		return gx_surface_pitch(fmt, w) * ((h + 3) / 4);
	return gx_surface_pitch(fmt, w) * h;
}

/*****************************************************************************
 * DXT-декод (BC1/BC2/BC3) — блочный, в RGBA8888.
 */

static void gx_decode_color_block(const uint8_t *block, uint8_t out[16][4], bool dxt1)
{
	const uint16_t c0 = (uint16_t)(block[0] | (block[1] << 8));
	const uint16_t c1 = (uint16_t)(block[2] | (block[3] << 8));
	uint8_t pal[4][4];
	// R5G6B5 → 888 c расширением битов
	auto expand = [](uint16_t c, uint8_t *rgb) {
		rgb[0] = (uint8_t)(((c >> 11) & 0x1F) * 255 / 31);
		rgb[1] = (uint8_t)(((c >> 5)  & 0x3F) * 255 / 63);
		rgb[2] = (uint8_t)(( c        & 0x1F) * 255 / 31);
	};
	expand(c0, pal[0]); pal[0][3] = 255;
	expand(c1, pal[1]); pal[1][3] = 255;
	if (!dxt1 || c0 > c1) {
		for (int i = 0; i < 3; ++i) {
			pal[2][i] = (uint8_t)((2 * pal[0][i] + pal[1][i]) / 3);
			pal[3][i] = (uint8_t)((pal[0][i] + 2 * pal[1][i]) / 3);
		}
		pal[2][3] = 255; pal[3][3] = 255;
	} else {   // DXT1 c прозрачным чёрным
		for (int i = 0; i < 3; ++i) {
			pal[2][i] = (uint8_t)((pal[0][i] + pal[1][i]) / 2);
			pal[3][i] = 0;
		}
		pal[2][3] = 255; pal[3][3] = 0;
	}
	const uint32_t bits = (uint32_t)(block[4] | (block[5] << 8) | (block[6] << 16) | ((uint32_t)block[7] << 24));
	for (int i = 0; i < 16; ++i)
		memcpy(out[i], pal[(bits >> (i * 2)) & 3], 4);
}

static void gx_decode_dxt(D3DFORMAT fmt, const uint8_t *src, UINT srcPitch, UINT w, UINT h, uint8_t *dst)
{
	const bool dxt1 = (fmt == D3DFMT_DXT1);
	const bool dxt5 = (fmt == D3DFMT_DXT4 || fmt == D3DFMT_DXT5);
	const UINT blockBytes = dxt1 ? 8 : 16;
	const UINT bw = (w + 3) / 4, bh = (h + 3) / 4;
	for (UINT by = 0; by < bh; ++by) {
		const uint8_t *row = src + (size_t)by * srcPitch;
		for (UINT bx = 0; bx < bw; ++bx) {
			const uint8_t *block = row + (size_t)bx * blockBytes;
			uint8_t texels[16][4];
			gx_decode_color_block(block + (dxt1 ? 0 : 8), texels, dxt1);
			if (dxt5) {   // интерполированная альфа BC3
				const uint8_t a0 = block[0], a1 = block[1];
				uint8_t apal[8];
				apal[0] = a0; apal[1] = a1;
				if (a0 > a1)
					for (int i = 1; i < 7; ++i) apal[i + 1] = (uint8_t)(((7 - i) * a0 + i * a1) / 7);
				else {
					for (int i = 1; i < 5; ++i) apal[i + 1] = (uint8_t)(((5 - i) * a0 + i * a1) / 5);
					apal[6] = 0; apal[7] = 255;
				}
				uint64_t abits = 0;
				for (int i = 0; i < 6; ++i) abits |= (uint64_t)block[2 + i] << (i * 8);
				for (int i = 0; i < 16; ++i)
					texels[i][3] = apal[(abits >> (i * 3)) & 7];
			} else if (!dxt1) {   // явная 4-битная альфа BC2 (DXT2/3)
				for (int i = 0; i < 16; ++i) {
					const uint8_t nib = (uint8_t)((block[i / 2] >> ((i % 2) * 4)) & 0xF);
					texels[i][3] = (uint8_t)(nib * 17);
				}
			}
			for (UINT py = 0; py < 4; ++py) {
				const UINT y = by * 4 + py;
				if (y >= h) break;
				uint8_t *out = dst + ((size_t)y * w + bx * 4) * 4;
				for (UINT px = 0; px < 4 && bx * 4 + px < w; ++px)
					memcpy(out + px * 4, texels[py * 4 + px], 4);
			}
		}
	}
}

void gx_convert_to_rgba(D3DFORMAT fmt, const uint8_t *src, UINT srcPitch, UINT w, UINT h, uint8_t *dst)
{
	GXFormatInfo fi = gx_format_info(fmt);
	if (fi.compressed) {
		gx_decode_dxt(fmt, src, srcPitch, w, h, dst);
		return;
	}
	for (UINT y = 0; y < h; ++y) {
		const uint8_t *s = src + (size_t)y * srcPitch;
		uint8_t *d = dst + (size_t)y * w * 4;
		switch (fmt) {
		case D3DFMT_A8R8G8B8:
		case D3DFMT_X8R8G8B8:   // в памяти LE: B,G,R,A → RGBA
			for (UINT x = 0; x < w; ++x, s += 4, d += 4) {
				d[0] = s[2]; d[1] = s[1]; d[2] = s[0];
				d[3] = (fmt == D3DFMT_A8R8G8B8) ? s[3] : 255;
			}
			break;
		case D3DFMT_R5G6B5:
			for (UINT x = 0; x < w; ++x, s += 2, d += 4) {
				const uint16_t c = (uint16_t)(s[0] | (s[1] << 8));
				d[0] = (uint8_t)(((c >> 11) & 0x1F) * 255 / 31);
				d[1] = (uint8_t)(((c >> 5)  & 0x3F) * 255 / 63);
				d[2] = (uint8_t)(( c        & 0x1F) * 255 / 31);
				d[3] = 255;
			}
			break;
		case D3DFMT_A1R5G5B5:
			for (UINT x = 0; x < w; ++x, s += 2, d += 4) {
				const uint16_t c = (uint16_t)(s[0] | (s[1] << 8));
				d[0] = (uint8_t)(((c >> 10) & 0x1F) * 255 / 31);
				d[1] = (uint8_t)(((c >> 5)  & 0x1F) * 255 / 31);
				d[2] = (uint8_t)(( c        & 0x1F) * 255 / 31);
				d[3] = (c & 0x8000) ? 255 : 0;
			}
			break;
		case D3DFMT_A4R4G4B4:
			for (UINT x = 0; x < w; ++x, s += 2, d += 4) {
				const uint16_t c = (uint16_t)(s[0] | (s[1] << 8));
				d[0] = (uint8_t)(((c >> 8)  & 0xF) * 17);
				d[1] = (uint8_t)(((c >> 4)  & 0xF) * 17);
				d[2] = (uint8_t)(( c        & 0xF) * 17);
				d[3] = (uint8_t)(((c >> 12) & 0xF) * 17);
			}
			break;
		case D3DFMT_L8:
			for (UINT x = 0; x < w; ++x, ++s, d += 4) { d[0] = d[1] = d[2] = *s; d[3] = 255; }
			break;
		case D3DFMT_A8:
			for (UINT x = 0; x < w; ++x, ++s, d += 4) { d[0] = d[1] = d[2] = 255; d[3] = *s; }
			break;
		default:
			memset(d, 0xFF, (size_t)w * 4);   // неизвестный формат — белая строка, видно гистограммой
			break;
		}
	}
}
