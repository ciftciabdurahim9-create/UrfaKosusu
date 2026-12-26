cmake_minimum_required(VERSION 3.21)
project(UrfaKosusu LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GAME_SOURCES src/game/GameLogic.cpp src/render/Renderer.cpp)

if(ANDROID)
  # SDL3 kaynağı third_party/SDL altında olmalı (bkz. README).
  if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt)
    message(FATAL_ERROR "third_party/SDL bulunamadı. README'deki adımları izleyin.")
  endif()
  add_subdirectory(third_party/SDL)
  # Android SDL şablonu "main" adlı kütüphaneyi yükler.
  add_library(main SHARED src/main.cpp ${GAME_SOURCES})
  target_link_libraries(main PRIVATE SDL3::SDL3 GLESv3 EGL android log)
else()
  find_package(SDL3 CONFIG REQUIRED)
  add_executable(urfa_kosusu src/main.cpp ${GAME_SOURCES})
  target_link_libraries(urfa_kosusu PRIVATE SDL3::SDL3)

  # Oyun mantığı testi: SDL veya GL gerektirmez.
  add_executable(urfa_logic_test tests/logic_test.cpp src/game/GameLogic.cpp)
  enable_testing()
  add_test(NAME logic COMMAND urfa_logic_test)
endif()
