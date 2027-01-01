# assets

## Karakter modeli
- Ana model yolu: `assets/models/runner.glb`. Bu dosya kullanıcı tarafından hazırlanmış tam karakter modeli olarak eklendiğinde kullanılır.
- Yedek model: `assets/models/runner_fallback.glb`. Depoda bulunan, iskeletli ve animasyonlu Urfa koşucusu GLB modelidir; `runner.glb` yoksa oyun bunu yükler.
- Kaynak model Blender'da hazırlanıp glTF 2.0 (.glb) olarak dışa aktarılır. Ayarlar: yalnızca deform kemikleri, Apply Modifiers açık, Y-up, TRIANGLES.
- Runtime klip adları: `idle`, `run`, `jump`, `slide`, `swim`, `hit`, `fall`. Yedek model testleri yedi klibin tamamını ve 77 örnek animasyon karesini kontrol eder.
- Yalnızca TRS düğüm dönüşümleri ve LINEAR/STEP kanal interpolasyonu desteklenir; CUBICSPLINE desteklenmez.

## Malzeme ve normal map durumu
- GLB okuyucu baseColorFactor, metallicFactor, roughnessFactor ve normalTexture indeksini okur.
- PNG/JPG görüntü verileri henüz çözülmez ve GPU'ya yüklenmez. Bu nedenle base-color dokuları ve normal map'ler şu anda ekranda örneklenmez; karakterin malzeme rengi sabit materyal değerlerinden çizilir.
- Gerçek normal mapping için sonraki teknik adımlar: görüntü çözme, glTF texture/image/sampler eşlemesi, teğet (TANGENT) verisi veya teğet üretimi, tangent-space normal dönüşümü ve Android/masaüstü shader örneklemesi. Sadece bir PNG normal map eklemek görsel etki oluşturmaz; renderer desteği de gerekir.

## Test fikstürleri
- `tests/fixtures/rig_bend.glb`: `tools/make_fixture_glb.py` ile üretilen küçük iskelet/animasyon test dosyasıdır.
- `assets/models/runner_fallback.glb`: oyunun gerçek çalışma zamanı yedek karakter modelidir.
