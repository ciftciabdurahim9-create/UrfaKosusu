# assets

## Karakter modeli
- Dosya: `assets/models/runner.glb` (glTF 2.0 Binary).
- Kaynak: Blender'da hazırlanıp "glTF 2.0 (.glb)" olarak dışa aktarılır. Ayarlar: yalnızca Deform kemikleri, Apply Modifiers açık, Y-up, TRIANGLES.
- Runtime klip adları: `idle`, `run`, `jump`, `slide`, `swim`, `hit`, `fall`. `hit` ve `fall` eksikse oyun mevcut yedek animasyon davranışına döner; tam karakter animasyonu için yedi klibin tamamını dışa aktarın.
- Yalnızca TRS düğüm dönüşümleri, LINEAR kanal interpolasyonu desteklenir; `matrix` ve STEP/CUBICSPLINE yok.
- Doku (PNG/JPG) çözümü ve normal map henüz yoktur; yalnızca materyal sabitleri (baseColorFactor, metallic, roughness) kullanılır.
- Bu depoda henüz gerçek bir karakter modeli YOKTUR. `tests/fixtures/rig_bend.glb` yalnızca test içindir.

## Test fikstürleri
- `tests/fixtures/rig_bend.glb`: `tools/make_fixture_glb.py` ile üretilir (iki kemik, bir klip).
