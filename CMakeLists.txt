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
    src/game/FrameLimiter.cpp
    src/game/Catalog.cpp
    src/game/Camera.cpp
    src/game/Hud.cpp
    src/ui/Font.cpp
    src/ui/Menu.cpp
    src/world/UrfaWorld.cpp
    src/render/NormalMap.cpp
    src/render/Pbr.cpp
    src/render/Renderer.cpp)

option(URFA_TEST_ONLY "Build portable tests without SDL3 or OpenGL" OFF)

# ---- SDL3 ----------------------------------------------------------------
if(NOT URFA_TEST_ONLY)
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
  find_package(SDL3 CONFIG QUIET)  # SDL3_DIR -> lib/cmake/SDL3
  if(NOT TARGET SDL3::SDL3 AND NOT TARGET SDL3-shared)
    message(FATAL_ERROR
      "SDL3 bulunamadı.\n"
      "  (1) SDL3'ü kurup SDL3_DIR ortam değişkenini ...\\SDL3\\lib\\cmake\\SDL3 yoluna ayarlayın "
      "(README: Windows bölümü), ya da\n"
      "  (2) cmake -B build -DURFA_FETCH_SDL3=ON ile ağdan indirin (internet gerekir).")
  endif()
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

endif() # Android / desktop
endif() # NOT URFA_TEST_ONLY

if(NOT ANDROID)
  # ---- Testler (SDL/GL gerektirmez) ----
  add_executable(urfa_logic_test tests/logic_test.cpp src/game/GameLogic.cpp src/world/UrfaWorld.cpp)
  add_executable(urfa_character_test tests/character_test.cpp src/game/Character.cpp)
  add_executable(urfa_world_test tests/world_test.cpp src/world/UrfaWorld.cpp)
  add_executable(urfa_glb_test tests/glb_test.cpp src/asset/Glb.cpp src/asset/Json.cpp)
  add_executable(urfa_gameplay_test tests/gameplay_test.cpp src/game/GameLogic.cpp src/world/UrfaWorld.cpp)
  add_executable(urfa_mechanics_test tests/mechanics_test.cpp src/game/GameLogic.cpp src/game/Character.cpp src/world/UrfaWorld.cpp)
  add_executable(urfa_presentation_test tests/presentation_test.cpp src/game/Camera.cpp src/game/Hud.cpp src/ui/Font.cpp)
  add_executable(urfa_pbr_test tests/pbr_test.cpp src/render/Pbr.cpp)
  add_executable(urfa_normalmap_test tests/normalmap_test.cpp src/render/NormalMap.cpp)
  add_executable(urfa_mat_inverse_test tests/mat_inverse_test.cpp)
  add_executable(urfa_ui_test tests/ui_test.cpp src/game/Hud.cpp src/ui/Font.cpp src/ui/Menu.cpp src/game/Catalog.cpp src/game/SaveData.cpp src/platform/Storage.cpp)
  add_executable(urfa_save_test tests/save_test.cpp src/game/SaveData.cpp src/platform/Storage.cpp)
  add_executable(urfa_frame_test tests/frame_test.cpp src/game/FrameLimiter.cpp src/game/SaveData.cpp)
  add_executable(urfa_catalog_test tests/catalog_test.cpp src/game/Catalog.cpp src/game/SaveData.cpp src/game/GameLogic.cpp src/world/UrfaWorld.cpp src/platform/Storage.cpp)
  target_compile_definitions(urfa_glb_test PRIVATE
      URFA_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
  add_executable(urfa_parkour_test tests/parkour_test.cpp src/game/GameLogic.cpp src/world/UrfaWorld.cpp)
  add_executable(urfa_glb_ext_test tests/glb_ext_test.cpp src/asset/Glb.cpp src/asset/Json.cpp)
  add_executable(urfa_runner_asset_test tests/runner_asset_test.cpp src/asset/Glb.cpp src/asset/Json.cpp)
  target_compile_definitions(urfa_runner_asset_test PRIVATE URFA_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
  add_executable(urfa_tree_test tests/tree_test.cpp)
  enable_testing()
  add_test(NAME tree COMMAND urfa_tree_test)
  add_test(NAME runner_asset COMMAND urfa_runner_asset_test)
  add_test(NAME glb_ext COMMAND urfa_glb_ext_test)
  add_test(NAME parkour COMMAND urfa_parkour_test)
  add_test(NAME logic COMMAND urfa_logic_test)
  add_test(NAME character COMMAND urfa_character_test)
  add_test(NAME world COMMAND urfa_world_test)
  add_test(NAME glb COMMAND urfa_glb_test)
  add_test(NAME gameplay COMMAND urfa_gameplay_test)
  add_test(NAME mechanics COMMAND urfa_mechanics_test)
  add_test(NAME presentation COMMAND urfa_presentation_test)
  add_test(NAME ui COMMAND urfa_ui_test)
  add_test(NAME pbr COMMAND urfa_pbr_test)
  add_test(NAME normalmap COMMAND urfa_normalmap_test)
  add_test(NAME mat_inverse COMMAND urfa_mat_inverse_test)
  add_test(NAME save COMMAND urfa_save_test)
  add_test(NAME frame COMMAND urfa_frame_test)
  add_test(NAME catalog COMMAND urfa_catalog_test)
endif()
