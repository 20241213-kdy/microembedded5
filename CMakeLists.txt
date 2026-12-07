cmake_minimum_required(VERSION 3.16)
project(tetris_box LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

add_executable(tetris
  src/main.cpp
  src/tetris.cpp
  src/renderer.cpp
  src/gpio.cpp
  src/led.cpp
  src/buzzer.cpp)

target_compile_options(tetris PRIVATE -Wall -Wextra)
target_link_libraries(tetris PRIVATE PkgConfig::SDL2)

# GPIO 버튼 (libgpiod). v2.x와 v1.6.x(Ubuntu 22.04/24.04 기본)를 모두 지원.
# PC에서 키보드만 테스트하려면 -DTETRIS_USE_GPIO=OFF
option(TETRIS_USE_GPIO "Enable GPIO buttons via libgpiod" ON)
if(TETRIS_USE_GPIO)
  pkg_check_modules(GPIOD2 IMPORTED_TARGET libgpiod>=2.0)
  if(GPIOD2_FOUND)
    target_compile_definitions(tetris PRIVATE USE_GPIOD2)
    target_link_libraries(tetris PRIVATE PkgConfig::GPIOD2)
  else()
    pkg_check_modules(GPIOD1 IMPORTED_TARGET libgpiod>=1.5)
    if(GPIOD1_FOUND)
      target_compile_definitions(tetris PRIVATE USE_GPIOD1)
      target_link_libraries(tetris PRIVATE PkgConfig::GPIOD1)
    else()
      message(WARNING "libgpiod not found: building keyboard-only version")
    endif()
  endif()
endif()
