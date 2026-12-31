# Urfa Koşusu — UI Design System

## Product and platform
- Product: 3D third-person endless runner set in Şanlıurfa.
- Primary platform: portrait Android phones; desktop builds remain supported.
- Visual identity: contemporary low-poly 3D world with warm Urfa stone, copper, fabric and water materials. Do not replace this with pixel art, flat web-app styling or unrelated sci-fi motifs.
- Preserve the C++17 / SDL3 / OpenGL renderer and the existing bitmap-font pipeline.

## Visual tokens
| Token | Value | Use |
|---|---:|---|
| Background | `#0E1418` | Main menu backdrop (approximation of RGB 0.055, 0.080, 0.095) |
| Panel | `#162226` | Header and secondary panels (approximation of RGB 0.085, 0.135, 0.155) |
| Teal accent | `#1F4A52` | Secondary buttons and interactive outlines (approximation of RGB 0.12, 0.29, 0.32) |
| Gold | `#FFD033` | Primary action, important values and reward emphasis |
| Cream | `#FAEED1` | Primary text |
| Disabled | existing `kDisabled` | Disabled states only |

The in-world material palette remains defined in `src/render/Palette.h`. Menu colors must complement, not replace, that world palette.

## Main menu hierarchy
1. A framed title block: URFA KOŞUSU, ŞANLIURFA and a short contextual strapline.
2. One dominant full-width OYNA action, with gold outline and warm fill.
3. Six secondary destinations in a two-column grid: Karakterler, Mağaza, Görevler, Koleksiyon, Ayarlar and Rekorlar.
4. A concise control hint and a footer showing gold and the current record.

The Play action is the strongest visual control. Secondary actions share one visual treatment; do not give every button equal visual weight.

## Interaction and layout
- Prefer portrait-first responsive geometry. Avoid fixed menu positions that overflow shorter devices.
- Menu button hit areas must remain at least 48 x 48 logical pixels; keep clear separation between adjacent controls.
- The pause control is 48 x 48. Preserve painter-order rendering for overlays.
- Keep a visible hierarchy through size, spacing, shape and contrast rather than relying on color alone.
- Do not add hover-only interactions. Every primary interaction must work through touch and mouse.
- Avoid long, rapidly repeated animations or sounds that compete with gameplay.

## Typography
- Use the existing 5 x 7 bitmap font in `src/ui/Font.cpp`; it supports uppercase Turkish characters.
- Scale labels to fit their button width. Keep labels short and avoid decorative text that competes with the play action.
- Maintain strong light-on-dark contrast. The current bitmap font is small and is not a substitute for a full accessibility font system.

## In-game HUD
- Keep score, gold and isot readable without obscuring the runner or the next obstacle.
- The pause control stays separated from the score and collectible indicators.
- Keep swimming feedback contextual; show the swim gauge only in water.
- Pause and game-over overlays must preserve a clear primary action (Resume or Restart) and a secondary return-to-menu action.

## Asset and audio guardrails
- Blender is the source-authoring tool for the runner model. Preserve the user's imported `runner.glb`; generate fallback assets separately.
- Current runtime looks up these animation clips: `idle`, `run`, `jump`, `slide`, `swim`, `hit`, `fall`. Validate exported GLB animation names, skinning, transforms and materials before replacing an asset.
- The project currently has Blender export scripts under `tools/blender/`. Their documented version is Blender 4.x / 4.3, while the installed Blender Core skill targets Blender 5.2/5.3; verify exporter compatibility before changing the pipeline.
- For Earshot, design a coherent small set of gameplay sounds: coin pickup, boost pickup, jump, slide, water splash/stroke, obstacle impact, menu confirm and menu back. Repeated events should have several level-matched variations. Leave ambience subtle and non-looping where it would mask gameplay cues.
- Do not commit generated or unreviewed audio. Listen to every generated candidate, check clipping and relative loudness, then add only approved assets and wire them into an explicit SDL audio layer.
- Unity Foundations is reference material only. The game remains C++ / SDL3; do not migrate scenes, input, physics or rendering to Unity.

## Current implementation
- Main menu: responsive primary-action + two-column layout in `src/ui/Menu.cpp`; presentation in `src/main.cpp`.
- HUD touch target: `src/game/Hud.cpp`.
- UI tests: `tests/ui_test.cpp` and `tests/presentation_test.cpp`.
- Keep this file as the shared visual source of truth. Page-specific changes should be documented separately rather than silently changing the global direction.
