#pragma once
// GX-ASAN: снятие TBI-тега (старший байт) с указателя на границе движка.
//
// На Android 13+ тегирование указателей кучи (TBI, старший байт напр. 0xb4) ВКЛЮЧЕНО
// принудительно: android:allowNativeHeapPointerTagging=false — no-op, а mallopt(
// M_BIONIC_SET_HEAP_TAGGING_LEVEL, NONE) отклоняется (уровень можно понизить только
// до создания потоков, а в Android-процессе они есть всегда). Инлайновая shadow-проверка
// ASan НЕ снимает тег перед вычислением адреса теневой памяти ((p>>3)+offset), поэтому
// любой доступ инструментированного кода к тегированному указателю улетает в дикий адрес.
//
// Память самого движка (GameMemory → GlobalAlloc → malloc → перехват ASan → asan_malloc)
// НЕ тегируется, поэтому объекты движка ASan видит корректно. Тегированы лишь указатели
// из bionic/SDL (env-строки, SDL-пути). Их снимаем тег на границе перед чтением
// инструментированным кодом. Untagged-адрес — это реальный адрес (TBI игнорит старший
// байт при доступе), а теневая карта ASan для него замаплена как addressable → чтение OK.
//
// В не-ASan сборках (и не-Android) — тождество: тег безвреден, старший байт игнорится TBI.

#if defined(__ANDROID__) && (defined(__SANITIZE_ADDRESS__) || (defined(__has_feature) && __has_feature(address_sanitizer)))
#include <cstdint>
#include <cstdlib>
static inline const char *gx_untag(const char *p)
{
	return p ? (const char *)((uintptr_t)p & 0x00FFFFFFFFFFFFFFULL) : p;
}
// Универсальное снятие тега с произвольного указателя (напр. struct dirent* из readdir):
// вернуть значение с обнулённым старшим байтом, БЕЗ разыменования (чистая арифметика).
static inline void *gx_untag_ptr(void *p)
{
	return (void *)((uintptr_t)p & 0x00FFFFFFFFFFFFFFULL);
}
// Возвращает НОВЫЙ (asan-, значит untagged-) массив argv со снятым тегом и у самого
// массива, и у каждой строки. Нужно, потому что SDL/bionic отдаёт argv в тегированной
// памяти: чтение __argv[i] инструментированным кодом (CommandLine::parse) роняет
// shadow-проверку на тегированном адресе. Исходный argv читаем через untagged-копию
// указателя (тот же реальный адрес — TBI игнорит старший байт).
static inline char **gx_untag_argv(int argc, char **argv)
{
	if (!argv || argc <= 0) return argv;
	char **src = (char **)((uintptr_t)argv & 0x00FFFFFFFFFFFFFFULL);
	char **out = (char **)malloc(sizeof(char *) * (size_t)(argc + 1));
	for (int i = 0; i < argc; ++i)
		out[i] = (char *)((uintptr_t)src[i] & 0x00FFFFFFFFFFFFFFULL);
	out[argc] = nullptr;
	return out;
}
#else
static inline const char *gx_untag(const char *p) { return p; }
static inline void *gx_untag_ptr(void *p) { return p; }
static inline char **gx_untag_argv(int, char **argv) { return argv; }
#endif
