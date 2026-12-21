cmake_minimum_required(VERSION 3.20)
project(ps4_fan_control_offline CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PS4_FAN_BUILD_TESTS "Build portable host unit tests (uses MockFanBackend)" ON)
option(PS4_FAN_TARGET_PS4 "Build OpenOrbis PS4 executable (no network libs)" OFF)

set(FAN_COMMON_FLAGS
  -O2
  -Wall
  -Wextra
  -Wno-unused-parameter
  -fno-exceptions
  -fno-rtti
)

# Pure offline core library (no UI, no sockets, no temperature curve).
add_library(ps4_fan_core STATIC
  src/core/fan_config.cpp
  src/core/fan_controller.cpp
  src/ui/menu_model.cpp
)
target_include_directories(ps4_fan_core PUBLIC src)
target_compile_options(ps4_fan_core PRIVATE ${FAN_COMMON_FLAGS})

if(PS4_FAN_TARGET_PS4)
  # OpenOrbis PS4 .pkg executable target (no SceNetCtl, no pthread web server).
  # NOTE: Verify exact linker libraries and flags with your OpenOrbis SDK version.
  # See Makefile.orbis and pkg/build_pkg.sh for the full eboot.bin / .pkg pipeline.
  add_executable(ps4-fan-control.elf
    src/main_ps4.cpp
    src/hardware/payload_executor.cpp
    src/hardware/payload_fan_backend.cpp
    src/ui/console_ui_ps4.cpp
  )
  target_link_libraries(ps4-fan-control.elf PRIVATE
    ps4_fan_core
    SceVideoOut
    ScePad
    SceUserService
    kernel
  )
  target_compile_definitions(ps4-fan-control.elf PRIVATE __ORBIS__)
  target_compile_options(ps4-fan-control.elf PRIVATE ${FAN_COMMON_FLAGS})
endif()

if(PS4_FAN_BUILD_TESTS AND NOT PS4_FAN_TARGET_PS4)
  enable_testing()
  add_executable(test_core
    tests/test_core.cpp
    src/hardware/mock_fan_backend.cpp
    src/hardware/payload_executor.cpp
    src/hardware/payload_fan_backend.cpp
  )
  target_link_libraries(test_core PRIVATE ps4_fan_core)
  target_compile_options(test_core PRIVATE ${FAN_COMMON_FLAGS})
  add_test(NAME test_core COMMAND test_core WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
