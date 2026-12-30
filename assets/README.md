# assets

## Karakter modeli
- Dosya: `assets/models/runner.glb` (glTF 2.0 Binary).
- Kaynak: Blender'da hazırlanıp "glTF 2.0 (.glb)" olarak dışa aktarılır. Ayarlar: yalnızca Deform kemikleri, Apply Modifiers açık, Y-up, TRIANGLES.
- Gerekli klip adları (yoksa o poz bağlama pozunda kalır): `idle`, `run`, `jump`, `slide`.
- Yalnızca TRS düğüm dönüşümleri, LINEAR kanal interpolasyonu desteklenir; `matrix` ve STEP/CUBICSPLINE yok.
- Doku (PNG/JPG) çözümü ve normal map henüz yoktur; yalnızca materyal sabitleri (baseColorFactor, metallic, roughness) kullanılır.
- Depoda `assets/models/runner.glb` vardır: `tools/make_runner_glb.py` ile üretilmiş yordamsal (Blender'sız) iskeletli model. 21 eklem, 15 materyal, 7340 üçgen.
- Klip adları: `idle`, `run`, `jump`, `slide`, `swim`, `hit`, `fall` (döngüler başlangıç=bitiş).
- Boy 1.986 birim, ayaklar y=0, bakış +Z. `tests/runner_model_test.cpp` bu kuralları doğrular.
- Yerine Blender'da hazırlanan model aynı adla konursa kod değişmez; yukarıdaki biçim kurallarına uymalıdır.
- `tests/fixtures/rig_bend.glb` yalnızca test içindir.

## Test fikstürleri
- `tests/fixtures/rig_bend.glb`: `tools/make_fixture_glb.py` ile üretilir (iki kemik, bir klip).

## Çevre (ortam) modelleri
- Dosyalar: `assets/models/env/palm.glb` (palmiye), `cart.glb` (el arabası), `jar.glb` (kil testi). glTF 2.0 Binary.
- Kod: `src/world/EnvProps.*`. Modeller `envPropPath()` ile tanımlıdır; dosya yoksa o model yerleştirilmez ve oyun çalışmaya devam eder.
- Yerleşim deterministiktir (chunk indeksinden türetilir). Balıklıgöl ve landmark chunk'larında yerleşim yoktur. Modeller yalnızca sokak dışındaki açık alana (x ±10.5..12) konur ve zemine (y = -0.5) basar.
- Mevcut dosyalar `tools/make_env_glb.py` ile üretilmiş **prosedürel yer tutuculardır** (düşük poligon, düz renk). Blender'da hazırlanan gerçek bir modeli aynı dosya adıyla bu klasöre koymak yeterlidir; kod değişmez.
- Gerekli biçim: TRIANGLES, yalnızca TRS düğüm dönüşümleri, materyal `baseColorFactor` / `metallicFactor` / `roughnessFactor` (doku yok). Model taban noktası y = 0 olmalıdır.
- Modeller ekran kalitesine bağlıdır: Low'da kapalı, Medium ve High'da açık (`QualityPreset::envProps`).

## Yol
- Yol, çizilen chunk penceresini kaplayan bir zemin kutusudur; pencere kameranın önünde ve arkasında her zaman dolu olduğu için uç görünmez.
- Her chunk iki şerit sınırında kesikli boya (Material::Trim) çizer.
