#pragma once
#include <android/log.h>
#include <cstdint>

// GX-ASAN: снятие TBI-тега (старший байт) с указателя. На Android 13+ куча тегируется
// принудительно; SDL/bionic отдают тегированные указатели (SDL_DisplayMode, SDL_Surface),
// а инлайновая shadow-проверка ASan в инструментированном libd3d8_gles роняется на теге.
// Снимаем тег на границе перед чтением полей. Без ASan/не-Android — тождество.
#if defined(__ANDROID__) && (defined(__SANITIZE_ADDRESS__) || (defined(__has_feature) && __has_feature(address_sanitizer)))
static inline void *gx_untag_ptr(const void *p)
{
	return (void *)((uintptr_t)p & 0x00FFFFFFFFFFFFFFULL);
}
#else
static inline void *gx_untag_ptr(const void *p) { return (void *)p; }
#endif
#define GXLOG(...)  __android_log_print(ANDROID_LOG_INFO,  "GX-GLES", __VA_ARGS__)
#define GXWARN(...) __android_log_print(ANDROID_LOG_WARN,  "GX-GLES", __VA_ARGS__)
// Заглушка: логирует ПЕРВЫЙ вызов каждого метода (не спамит), возвращает ok.
// __PRETTY_FUNCTION__ вместо __func__: имена методов (LockRect, GetDesc...)
// совпадают между классами — ворклисту G1 нужен класс в строке.
#define GX_STUB(ret_ok) do { static bool logged = false; \
	if (!logged) { GXWARN("STUB %s", __PRETTY_FUNCTION__); logged = true; } return ret_ok; } while(0)
#define GX_STUB_VOID() do { static bool logged = false; \
	if (!logged) { GXWARN("STUB %s", __PRETTY_FUNCTION__); logged = true; } } while(0)
// Проверка GL-ошибок в конце GL-методов (критерий G1: glGetError()==0).
// glGetError на каждый draw — синхронизация с драйвером, в горячем пути дорого:
// в обычной сборке выключено, включается -DGX_DEBUG_GL (не NDEBUG — release и так
// собирается с NDEBUG, а проверка нужна по требованию).
#ifdef GX_DEBUG_GL
#define GX_GLCHECK() do { GLenum gxe_ = glGetError(); \
	if (gxe_ != 0) GXWARN("GLERR 0x%x in %s", gxe_, __PRETTY_FUNCTION__); } while(0)
#else
#define GX_GLCHECK() do {} while (0)
#endif
