set(PROFILE_SRC
    "internal_cmd.h"
    "internal_funclevel.h"
    "internal_highlevel.h"
    "internal_result.h"
    "internal.h"
    "profile_cmd.cpp"
    "profile_doc.h"
    "profile_funclevel.cpp"
    "profile_funclevel.h"
    "profile_highlevel.cpp"
    "profile_highlevel.h"
    "profile_result.cpp"
    "profile_result.h"
    "profile.cpp"
    "profile.h"
)

add_library(core_profile_legacy STATIC)

target_sources(core_profile_legacy PRIVATE ${PROFILE_SRC})

# linux-port(asan): профайлер не в пути краша. PCH+ASan (транзитивно от core_config) ломает
# va_list в fortified locale-заголовках → исключаем его целиком: no-ASan + PCH-off, а потерю
# PCH-force-include CppMacros компенсируем -include (для этой цели). Всё это no-op без ASan.
if(SAGE_ASAN)
    set_target_properties(core_profile_legacy PROPERTIES DISABLE_PRECOMPILE_HEADERS ON)
    target_compile_options(core_profile_legacy PRIVATE
        -fno-sanitize=address
        -include ${CMAKE_SOURCE_DIR}/Dependencies/Utility/Utility/CppMacros.h)
endif()

target_include_directories(core_profile_legacy INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_precompile_headers(core_profile_legacy PRIVATE
    [["Utility/CppMacros.h"]] # Must be first, to be removed when abandoning VC6
    "profile.h"
    "internal.h"
)

target_link_libraries(core_profile_legacy PRIVATE
    core_wwcommon
    corei_always
)
