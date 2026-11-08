# libd3d8_gles.so — drop-in D3D8 поверх OpenGL ES 3.0 (Android; позже desktop-GL для Linux).
add_library(d3d8_gles SHARED
    d3d8_gles_main.cpp
    d3d8_gles_device.cpp
    d3d8_gles_resources.cpp
    d3d8_gles_pipeline.cpp
    gx_profile.cpp
    gx_format.cpp
)
# BEFORE: корневой CMake глобально добавляет CompatLib/Include, где свой windows.h;
# нам нужен DXVK native-шим (тот же, из которого движок берёт d3d8.h — ABI).
target_include_directories(d3d8_gles BEFORE PRIVATE
    ${CMAKE_SOURCE_DIR}/references/fbraz3-dxvk/include/native
    ${CMAKE_SOURCE_DIR}/references/fbraz3-dxvk/include/native/windows
    ${CMAKE_SOURCE_DIR}/references/fbraz3-dxvk/include/native/directx
)
target_link_libraries(d3d8_gles PRIVATE SDL3::SDL3 GLESv3 log android)
target_compile_options(d3d8_gles PRIVATE -fvisibility=hidden)
# ASan-диагностика heap corruption: бэкенд — главный подозреваемый, инструментируем
# наравне с движком (core_config он не линкует, поэтому флаги отдельно).
if(SAGE_ASAN)
    target_compile_options(d3d8_gles PRIVATE -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(d3d8_gles PRIVATE -fsanitize=address -shared-libasan)
endif()
set_target_properties(d3d8_gles PROPERTIES CXX_STANDARD 20)
