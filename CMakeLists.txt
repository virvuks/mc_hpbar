cmake_minimum_required(VERSION 3.24)
project(mc_hpbar LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(minhook GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git GIT_TAG v1.3.4)
FetchContent_Declare(imgui   GIT_REPOSITORY https://github.com/ocornut/imgui.git       GIT_TAG v1.91.9)
FetchContent_MakeAvailable(minhook imgui)

add_library(mc_hpbar SHARED
  src/main.cpp
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp)
target_include_directories(mc_hpbar PRIVATE src ${imgui_SOURCE_DIR} ${minhook_SOURCE_DIR}/include)
target_compile_definitions(mc_hpbar PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(mc_hpbar PRIVATE minhook d3d11 dxgi d3dcompiler)
