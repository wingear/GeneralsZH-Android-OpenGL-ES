#pragma once
// Таблица D3D-форматов и CPU-конверсии в RGBA8888 для GL-выгрузки.
// Всё грузим как GL_RGBA8: единый путь, DXT декодируем на CPU (у Mali нет s3tc).
#include <windows.h>
#include <d3d8.h>
#include <cstdint>

struct GXFormatInfo {
	UINT bytesPerPixel;   // 0 для compressed
	UINT blockBytes;      // DXT: 8 (DXT1) или 16 (DXT2-5)
	bool compressed;
	bool supported;
};

GXFormatInfo gx_format_info(D3DFORMAT fmt);
// Pitch/размер системной памяти поверхности в ЕЁ формате (DXT — по блокам, как ждёт движок от LockRect).
UINT gx_surface_pitch(D3DFORMAT fmt, UINT w);
UINT gx_surface_size(D3DFORMAT fmt, UINT w, UINT h);
// Конверсия всей поверхности в RGBA8888 (dst = w*h*4 байт).
void gx_convert_to_rgba(D3DFORMAT fmt, const uint8_t *src, UINT srcPitch, UINT w, UINT h, uint8_t *dst);
