#pragma once
#include <android/log.h>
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
#define GX_GLCHECK() do { GLenum gxe_ = glGetError(); \
	if (gxe_ != 0) GXWARN("GLERR 0x%x in %s", gxe_, __PRETTY_FUNCTION__); } while(0)
