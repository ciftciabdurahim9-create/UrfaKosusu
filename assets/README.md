# assets

## Karakter modeli
- Dosya: `assets/models/runner.glb` (glTF 2.0 Binary).
- Kaynak: Blender'da hazırlanıp "glTF 2.0 (.glb)" olarak dışa aktarılır. Ayarlar: yalnızca Deform kemikleri, Apply Modifiers açık, Y-up, TRIANGLES.
- Gerekli klip adları (yoksa o poz bağlama pozunda kalır): `idle`, `run`, `jump`, `slide`.
- Yalnızca TRS düğüm dönüşümleri, LINEAR kanal interpolasyonu desteklenir; `matrix` ve STEP/CUBICSPLINE yok.
- Doku (PNG/JPG) çözümü ve normal map henüz yoktur; yalnızca materyal sabitleri (baseColorFactor, metallic, roughness) kullanılır.
- Bu depoda henüz gerçek bir karakter modeli YOKTUR. `tests/fixtures/rig_bend.glb` yalnızca test içindir.

## Test fikstürleri
- `tests/fixtures/rig_bend.glb`: `tools/make_fixture_glb.py` ile üretilir (iki kemik, bir klip).

## Özgün bölgesel ses
- `audio/balikligol.pcm`, `carsi.pcm`, `kale.pcm`, `harran.pcm`: bu proje için oluşturulan özgün enstrümantal müzik; mono 16 kHz unsigned 8-bit PCM, 11.82 sn döngüler.
- AudioManager bölgeler arasında çapraz geçiş yapar, ses efektleri ayrı karıştırılır.
