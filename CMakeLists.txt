cmake_minimum_required(VERSION 3.21)
project(UrfaKosusu LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Windows (PC geliştirme): SDL3 kurulu değilse ve ağ varsa FetchContent ile indirilebilir.
option(URFA_FETCH_SDL3 "SDL3'ü GitHub'dan FetchContent ile indir (ağ gerekir)" OFF)
set(URFA_SDL3_TAG "release-3.2.0" CACHE STRING "FetchContent için SDL3 etiketi")

if(MSVC)
  # UTF-8 kaynak (Türkçe metinler) ve uyarılar
  add_compile_options(/utf-8 /W3)
else()
  add_compile_options(-Wall -Wextra)
endif()

set(GAME_SOURCES
    src/game/GameLogic.cpp
    src/game/Character.cpp
    src/asset/Json.cpp
    src/asset/Glb.cpp
    src/platform/Assets.cpp
    src/platform/Storage.cpp
    src/game/SaveData.cpp
    src/world/UrfaWorld.cpp
    src/render/Renderer.cpp)

# ---- SDL3 ----------------------------------------------------------------
if(ANDROID)
  # Android: SDL3 kaynağı third_party/SDL altında olmalı (bkz. README).
  if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt)
    message(FATAL_ERROR "third_party/SDL bulunamadı. README'deki Android adımlarını izleyin.")
  endif()
  set(SDL_SHARED ON CACHE BOOL "" FORCE)
  set(SDL_STATIC OFF CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  add_subdirectory(third_party/SDL)
elseif(URFA_FETCH_SDL3)
  include(FetchContent)
  FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG ${URFA_SDL3_TAG}
    GIT_SHALLOW TRUE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(SDL3)
else()
  find_package(SDL3 CONFIG REQUIRED)  # SDL3_DIR -> lib/cmake/SDL3
endif()

# Hedef adı sürüme/kurulum yoluna göre değişebilir.
if(TARGET SDL3::SDL3)
  set(URFA_SDL_TARGET SDL3::SDL3)
elseif(TARGET SDL3-shared)
  set(URFA_SDL_TARGET SDL3-shared)
else()
  message(FATAL_ERROR "SDL3 hedefi bulunamadı (SDL3::SDL3 / SDL3-shared).")
endif()

# ---- Oyun ------------------------------------------------------------------
if(ANDROID)
  # Android SDL şablonu "main" adlı kütüphaneyi yükler.
  add_library(main SHARED src/main.cpp ${GAME_SOURCES})
  target_link_libraries(main PRIVATE ${URFA_SDL_TARGET} GLESv3 EGL android log)
else()
  add_executable(urfa_kosusu src/main.cpp ${GAME_SOURCES})
  target_link_libraries(urfa_kosusu PRIVATE ${URFA_SDL_TARGET})

  if(WIN32)
    # SDL3.dll ve assets/ klasörünü çıktı dizinine kopyala
    add_custom_command(TARGET urfa_kosusu POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
              $<TARGET_FILE:${URFA_SDL_TARGET}> $<TARGET_FILE_DIR:urfa_kosusu>
      COMMAND ${CMAKE_COMMAND} -E copy_directory
              ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:urfa_kosusu>/assets
      VERBATIM)
  endif()

  # ---- Testler (SDL/GL gerektirmez) ----
  add_executable(urfa_logic_test tests/logic_test.cpp src/game/GameLogic.cpp)
  add_executable(urfa_character_test tests/character_test.cpp src/game/Character.cpp)
  add_executable(urfa_world_test tests/world_test.cpp src/world/UrfaWorld.cpp)
  add_executable(urfa_glb_test tests/glb_test.cpp src/asset/Glb.cpp src/asset/Json.cpp)
  add_executable(urfa_gameplay_test tests/gameplay_test.cpp src/game/GameLogic.cpp)
  add_executable(urfa_save_test tests/save_test.cpp src/game/SaveData.cpp src/platform/Storage.cpp)
  target_compile_definitions(urfa_glb_test PRIVATE
      URFA_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
  enable_testing()
  add_test(NAME logic COMMAND urfa_logic_test)
  add_test(NAME character COMMAND urfa_character_test)
  add_test(NAME world COMMAND urfa_world_test)
  add_test(NAME glb COMMAND urfa_glb_test)
  add_test(NAME gameplay COMMAND urfa_gameplay_test)
  add_test(NAME save COMMAND urfa_save_test)
endif()
