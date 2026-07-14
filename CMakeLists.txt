cmake_minimum_required(VERSION 3.20)
project(ogxbox_uwp_spike LANGUAGES CXX)

# NOTE: This builds ONLY the Milestone 0 feasibility spike (src/cpu/trap) as a plain
# Win32 desktop console executable. It does not build a UWP package. See README.md and
# platform/uwp/ for how the spike logic gets wrapped into an actual Developer Mode UWP
# app once the desktop spike passes. Windows-only (uses <Windows.h>, VirtualAlloc,
# AddVectoredExceptionHandler).

if(NOT WIN32)
    message(FATAL_ERROR
        "This target uses Win32 APIs (VirtualAlloc/AddVectoredExceptionHandler) and must "
        "be configured on Windows with MSVC. It cannot be built in this environment.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(spike
    src/cpu/trap/trap.cpp
    src/cpu/trap/spike_main.cpp
)

target_include_directories(spike PRIVATE src)
target_compile_definitions(spike PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# kernel/hle and hw/nv2a are header/stub skeletons only at this stage (see docs/ARCHITECTURE.md
# section 6, "Sequencing") and are intentionally not part of the build yet.
