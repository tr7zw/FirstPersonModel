cmake_minimum_required(VERSION 3.22)
project(FPMBedrock LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# preloader-android 0.2.2 keeps its CMake project at the repo root (there is no
# cmake/preloader-sdk subdirectory), and it fetches its own fmt/Boost/etc.
include(FetchContent)
FetchContent_Declare(preloader_android GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
  GIT_TAG 0.2.2)
FetchContent_MakeAvailable(preloader_android)

add_library(FPMBedrock SHARED src/main.cpp src/ModMenuLink.cpp)
# pl/Gloss.h lives in preloader's src/ tree (not include/) in 0.2.2
target_include_directories(FPMBedrock PRIVATE ${preloader_android_SOURCE_DIR}/src)
target_compile_options(FPMBedrock PRIVATE -O2 -fvisibility=hidden)
target_link_libraries(FPMBedrock PRIVATE preloader log)
target_link_options(FPMBedrock PRIVATE -Wl,-z,max-page-size=16384)
