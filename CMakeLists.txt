cmake_minimum_required(VERSION 3.16)
if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
endif()
project(PixelForge VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The sources use `using namespace std;`. With C++17 that makes std::byte collide with
# the Windows SDK's own `byte` typedef (error C2872: 'byte': ambiguous symbol).
# The project never uses std::byte, so disable it in MSVC's standard library.
if(MSVC)
    add_compile_definitions(_HAS_STD_BYTE=0)
endif()

# Core domain & all 4 Design Patterns (completely decoupled from UI/DirectX)
add_library(pixelforge_core STATIC
    src/core/ImageBuffer.cpp
    src/core/GdiPlusSession.cpp
    src/core/ImageLoader.cpp
    src/patterns/decorator/ConcreteFilters.cpp
    src/patterns/factory/FilterFactory.cpp
    src/patterns/factory/StrategyFactory.cpp
    src/patterns/strategy/EnhancementStrategies.cpp
    src/patterns/strategy/ExportStrategies.cpp
    src/patterns/observer/ImageDocument.cpp
)
target_include_directories(pixelforge_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(pixelforge_core PUBLIC gdiplus)
if(MSVC)
    target_compile_options(pixelforge_core PRIVATE /W4 /EHsc)
endif()

# Dear ImGui static library (core + Win32 + DirectX 11 backends)
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)
add_library(imgui_lib STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(imgui_lib PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

# Native Desktop Studio Executable (WIN32 subsystem with mainCRTStartup, no console window)
add_executable(PixelForge WIN32
    src/main.cpp
    src/ui/CanvasTextureObserver.cpp
    src/ui/HistogramObserver.cpp
    src/ui/ActivityLogObserver.cpp
    src/ui/FileDialog.cpp
    src/ui/StudioApp.cpp
)
target_link_libraries(PixelForge PRIVATE
    pixelforge_core
    imgui_lib
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    gdiplus
    comdlg32
    user32
    gdi32
    shell32
)
if(MSVC)
    target_compile_options(PixelForge PRIVATE /W4 /EHsc)
    target_link_options(PixelForge PRIVATE /ENTRY:mainCRTStartup)
endif()

add_custom_command(TARGET PixelForge POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:PixelForge>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/logo.png"
        "$<TARGET_FILE_DIR:PixelForge>/assets/logo.png"
)

# Automated Unit Test Executable
add_executable(PixelForgeTests
    tests/test_patterns.cpp
)
target_link_libraries(PixelForgeTests PRIVATE pixelforge_core)
if(MSVC)
    target_compile_options(PixelForgeTests PRIVATE /W4 /EHsc)
endif()
