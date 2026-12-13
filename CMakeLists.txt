cmake_minimum_required(VERSION 3.21)
project(Dota2ModLauncher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")

if(MSVC)
    add_compile_options(/utf-8 /permissive-)
    add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR})

add_executable(Launcher WIN32
    src/main.cpp
    src/app.cpp
    src/ui.cpp
    src/i18n.cpp
    src/catalog.cpp
    src/steam.cpp
    src/texture.cpp
    src/embedded_resources.cpp
    src/embedded_previews.cpp
    src/update.cpp
    src/resource.rc
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(Launcher PRIVATE src ${IMGUI_DIR}/backends)
target_link_libraries(Launcher PRIVATE imgui d3d11 dxgi d3dcompiler shell32 advapi32 ole32 windowscodecs comdlg32 winhttp)
set_target_properties(Launcher PROPERTIES OUTPUT_NAME "Launcher")

source_group("src" FILES src/main.cpp src/app.cpp src/ui.cpp src/i18n.cpp src/catalog.cpp
    src/steam.cpp src/texture.cpp src/embedded_resources.cpp src/embedded_previews.cpp src/update.cpp
    src/app.hpp src/theme.hpp src/i18n.hpp src/catalog.hpp src/settings.hpp src/steam.hpp src/texture.hpp src/embedded_resources.hpp src/embedded_previews.hpp src/update.hpp)