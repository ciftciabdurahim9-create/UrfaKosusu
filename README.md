# URFA KOŞUSU

3D dikey endless runner, Şanlıurfa temalı. Hedef platform: Android telefon (dikey, APK). Windows 10/11 yalnızca geliştirme, hata ayıklama ve masaüstü testi içindir; PC sürümü oyun olarak üretilmez.

C++17, SDL3, OpenGL 3.3 core (PC) / OpenGL ES 3.0 (Android), CMake, Android NDK. Unity, Unreal ve Godot kullanılmaz.

## Durum özeti

| Alan | Durum |
|---|---|
| Oyun mantığı: üç şerit, zıplama, kayma, engeller, altın, çiğ köfte, duraklatma, yeniden başlatma | **Tamamlandı, test edildi** |
| Yüzme (Balıklıgöl), çatı parkuru, boşluklar, bölgeye özel engel malzemeleri | **Mantık tamam, test edildi**; görünümü ekranda doğrulanmadı |
| Kamera (koşu / su / çatı modları, yumuşatma, hız sınırı) | **Tamamlandı, test edildi** |
| Karakter: geometrik, 27 parça; pozlar Idle/Run/Jump/Slide/Swim; geçişler | **Tamamlandı, test edildi**; ekran görünümü doğrulanmadı |
| GLB 2.0 yükleyici, skinning, animasyon örnekleme | **Tamamlandı, test edildi** (test fikstürü ve gerçek `runner.glb` ile) |
| PNG çözücü (inflate: stored/sabit/dinamik Huffman, 8 bit, renk tipi 0/2/4/6, filtre 0-4) | **Tamamlandı, test edildi** (gerçek PNG fikstürleri, ASan/UBSan temiz); GLB'ye bağlanmadı, GPU'da doküya örnekleme yok |
| Gerçek Urfalı karakter modeli (`assets/models/runner.glb`) | **Üretildi** (`tools/make_runner_glb.py`): 21 eklem, 15 materyal, 7 klip, 7340 üçgen, 343 KB. Test edildi; **oyun içinde ekranda doğrulanmadı**. Model yordamsal (Blender'da çizilmedi); yedek geometrik karakter korunur |
| Çevre GLB modelleri: palmiye, el arabası, kil testi (`assets/models/env/`) | **Tamamlandı, test edildi (yükleme ve yerleşim)**; modeller prosedürel yer tutucu; ekranda görünümü doğrulanmadı |
| Sonsuz yol: chunk penceresini kaplayan zemin, her chunk'ta kesikli şerit çizgisi | **Tamamlandı, test edildi**; ekranda doğrulanmadı |
| Bitmap font (Türkçe büyük harf: Ç Ğ İ Ö Ş Ü; küçük harf büyük harfe çevrilir) | **Tamamlandı, test edildi**; glif biçimleri yaklaşık |
| HUD: skor, altın, isot, bölge adı, yüzme göstergesi, duraklatma/ölüm panelleri | **Tamamlandı, test edildi (yerleşim ve metin verisi)**; ekranda görünümü doğrulanmadı |
| Ana menü: Oyna, Görevler, Ayarlar, Rekorlar çalışır; Karakterler, Mağaza, Koleksiyon "YAKINDA" | **Çalışan bölümler tamam; YAKINDA bölümler işlevsiz** |
| Splash, menü ↔ oyun ↔ duraklatma ↔ ölüm geçişleri (ScreenFlow) | **Mantık test edildi; ana döngüde bağlı** |
| Bölge adı bildirimi | **Tamamlandı** (2.5 sn, son 0.5 sn solar) |
| Su dalgası (24 karo), balık kuyrukları, su geçişi sıçraması | **Tamamlandı**; ekranda doğrulanmadı |
| Gölge haritası, gerçek materyal shader'ı (yansıma, pürüzlülük) | **Yok** |
| Ses efektleri (zıplama, kayma, para, çarpışma) | **Sentezlendi, test edildi (üretim ve karıştırma); cihazda duyulması doğrulanmadı.** Müzik yok. Dosya kullanılmaz; sesler `src/audio/Synth.cpp` içinde üretilir (lisans sorunu yok). |
| Mağaza, karakter seçimi, koleksiyon | **Yok** |
| Android APK | **Üretilmedi.** Bu ortamda Android SDK/NDK indirilemiyor (dl.google.com erişim engeli); Gradle/AGP bağımlılıkları da bu yüzden alınamıyor. |

## Dizin yapısı

```
CMakeLists.txt          PC ve Android hedefleri, testler
src/
  main.cpp              SDL3 döngüsü, ekran akışı, girdi, çizim
  game/                 SDL'siz oyun mantığı
    GameLogic.*         koşu, zıplama, kayma, su, çatı, boşluk, engel, altın, çiğ köfte
    Character.*         eklemli karakter, poz açıları, CharacterAnimator (geçişler)
    Camera.*            üçüncü şahıs kamera (updateCamera)
    Hud.*               HUD yerleşimi, HUD metinleri, RegionBanner
    Screens.h           ScreenFlow (geçiş tablosu)
    SaveData.*          kayıt, görev, kalite ön ayarı
    Materials.h, Math.h
  world/UrfaWorld.*     9 bölgeli chunk üretimi, çatı geçidi, su karoları, LOD, yol şeritleri
  world/EnvProps.*      GLB çevre modelleri: yükleme, deterministik yerleşim
  ui/                   Font.* (5x7 bitmap font), Menu.* (menü düğmeleri)
  render/               Renderer.* (GL 3.3 / GLES 3.0, HUD ortografik katmanı), Palette.h
  asset/                Json.*, Glb.* (GLB 2.0, skinning)
  platform/             Assets.* (APK assets / masaüstü), Storage.* (kayıt dosyası)
tests/                  10 test programı (aşağıda)
tools/make_fixture_glb.py   test fikstürü üretici (karakter değil)
tools/make_env_glb.py       çevre modellerini (palmiye, araba, testi) üretir
tools/sdl_stub/         SDL3 başlık stub'ı (yalnızca sözdizimi denetimi)
android/                Gradle projesi
assets/                 oyun varlıkları (model dosyası yok; bkz. assets/README.md)
```

## Testler

Tüm testler `g++ -std=c++17 -Wall -Wextra -Werror` ile derlenip çalıştırılır (ya da CMake/ctest ile).

| Test | Kapsam |
|---|---|
| logic | şerit, zıplama, engel, altın, hız, ölüm, deterministik tohum |
| gameplay | üst engel/kayma, duraklatma, çiğ köfte, ekran akışı, metinlerin dolu olması |
| save | kayıt biçimi, görev ilerlemesi ve ödülü, kalite ön ayarları, dosya G/Ç |
| character | 27 parça, zemin altına inmeme, periyodiklik, geçiş, ayrıntı parçaları, Hit/Fall pozları (zemin, geçiş) |
| world | 9 bölge, bütçe (≤120 kutu; en büyük ölçülen 43), deterministik çıktı, su, çatı boşlukları, LOD |
| glb | JSON, bozuk GLB reddi, bağlama pozu, skinning, animasyon örnekleme |
| mechanics | yüzme ve su geçişi, kulaç, çatı boşlukları (geç/düş), adil parkur, yüzme pozu |
| presentation | kamera yakınsama ve hız sınırı, modlar, HUD yerleşimi, düğme isabeti, çarpışma sarsıntısının sönmesi, ölüm geri çekilmesi, minimum mesafe (karakterin içine girmeme) |
| ui | Türkçe font, menü yerleşimi ve yakında düğmeleri, görev ödülü, HUD metinleri, bölge bildirimi, ekran akışı |
| pbr | GGX dağılımı, Fresnel, ortam kapanması, su yansıması, materyal yüzey tablosu |
| png | PNG çözümü: 12 gerçek dosya (4 renk tipi × 3 sıkıştırma), bozuk dosya reddi |
| env | çevre GLB'lerinin yüklenmesi, bozuk dosya reddi, yerleşim kuralları ve determinizm, sonsuz yol şeritleri |
| audio | efekt sentezi: sonlu ve [-1,1] örnekler, sönümleme (tıkırtı yok), determinizm, süreler, karıştırıcının yuva sınırı ve kırpması |
| runner_model | `assets/models/runner.glb`: iskelet (21 eklem), deri ağırlığı toplamı, üçgen/köşe bütçesi, materyal çeşitliliği, 7 klip ve süreleri, bağlama pozu boyu/zemini/simetrisi, kliplerde zemin teması, döngü sürekliliği, hareket ve determinizm |

Son çalıştırma: SDL gerektirmeyen testler `g++ -Wall -Wextra -Werror` ile tek tek derlenip çalıştırıldı → **16/16 geçti** (15 eski test + `runner_model`). Gerçek SDL3 3.2.0 ile `ctest` 15/15 sonucu V9 Stage 4 öncesine aittir; bu ortamda SDL3 yok. Windows/Android çalışma zamanı bu ortamda çalıştırılmadı.

## Grafik sistemi (yarı gerçekçi 3D)

- **PBR:** `src/render/Pbr.*`. GGX dağılımı, Schlick-GGX geometri, Schlick Fresnel, Lambert difüz, metalik F0 = albedo. Işık: sıcak gün batımı güneşi + sıcak-soğuk ortam ışığı (`defaultLight`). Materyal yüzey tablosu (`pbrOf`): taş, ahşap, kumaş, pirinç, bakır, altın, su. Tüm değerler CPU'da köşe başına hesaplanır; fragment shader yalnızca sis uygular.
- **Ortam kapanması (AO):** yükseklikten türetilen basit yaklaşım (`aoFromHeight`). Gerçek gölge haritası **yoktur**; yalnızca karakter altındaki blob gölge vardır.
- **Su:** durgun su yüzeyi, Fresnel gökyüzü yansıması. Dalga animasyonu ve yüzme efektleri mevcut.
- **GLB:** materyal metalik ve pürüzlülük değerleri PBR'a aktarılır (`glbSurface`). Doku (PNG/JPG) ve normal map çözülmez; yalnızca sabit değerler kullanılır.
- **Kalite:** Low'da ortam kapanması ve su yansıması kapalı (`pbrDetail=false`); Medium ve High'da açık. Balık, dalga ve kuyruk detayları da kalite ayarına bağlıdır.
- **Test edildi:** `pbr_test` (GGX tepe/yayılma, Fresnel açı bağımlılığı, enerji ve [0,1] sınırları, metalik difüz bastırma, AO, su yansıması, materyal tablosu).
- **Test edilmedi / eksik:** ekran görünümü; Android ve Windows FPS ve bellek ölçümü (köşe başına PBR hesabı mobilde maliyetli olabilir); gerçek gölge haritası; normal map ve doku; gerçek model yok.
- **Blender:** `tools/blender/export_runner_glb.py` karakter dışa aktarma betiği hazırdır; **Blender'da çalıştırılmadı** ve henüz `runner.glb` üretilmedi.

## Derleme denetimi (SDL3 olmadan)

`main.cpp` ve `Renderer.cpp` gerçek SDL3 başlıkları olmadan derlenemez. `tools/sdl_stub/` içindeki stub ile yalnızca C++ sözdizimi ve tipler denetlenebilir:

```
g++ -std=c++17 -Wall -Wextra -Werror -fsyntax-only -Isrc -Itools/sdl_stub src/main.cpp
g++ -std=c++17 -Wall -Wextra -Werror -fsyntax-only -Isrc -Itools/sdl_stub src/render/Renderer.cpp
```

Son çalıştırma: **ikisi de hatasız.** Bu, SDL3 API'sinin doğruluğunu veya gerçek bağlantıyı (link) kanıtlamaz.

## Windows 10 / 11 — derleme ve çalıştırma

Gereksinimler: Visual Studio 2022 (C++ masaüstü geliştirme), CMake 3.21+, Git, SDL3.
SDL3 bulunamazsa CMake şu mesajla durur: "SDL3 bulunamadı" ve iki çözüm yolunu (SDL3_DIR veya `-DURFA_FETCH_SDL3=ON`) gösterir.

SDL3 (örnek sürüm; güncel sürümü https://github.com/libsdl-org/SDL/releases üzerinden doğrulayın):
```powershell
git clone --branch release-3.2.0 https://github.com/libsdl-org/SDL.git C:\sdk\SDL
cmake -S C:\sdk\SDL -B C:\sdk\SDL\build -A x64 -DCMAKE_INSTALL_PREFIX=C:\sdk\SDL3
cmake --build C:\sdk\SDL\build --config Release
cmake --install C:\sdk\SDL\build --config Release
setx SDL3_DIR "C:\sdk\SDL3\lib\cmake\SDL3"
```
(`setx` sonrası yeni terminal açın.) Alternatif: `cmake -B build ... -DURFA_FETCH_SDL3=ON` ile ağdan indirme.

Proje:
```powershell
cd urfa-kosusu
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
cd build\Release
.\urfa_kosusu.exe
```
`SDL3.dll` ve `assets\` çıktı dizinine POST_BUILD ile kopyalanır. Çalıştırmadan önce bu adımların hatasız tamamlandığını kontrol edin; bu ortamda çalıştırılmadı.

Kontroller (PC): sol/sağ ok şerit; yukarı veya boşluk zıplama (suda kulaç); aşağı kayma; ESC veya P duraklatma; R yeniden başlatma; fare tıklaması ve sürükleme dokunmayla aynı işlevi görür.

## Android — derleme ve APK (Windows 10/11)

Gereksinimler: Android Studio (güncel), SDK Platform 34, Build-Tools, **NDK 26.1.10909125**, **CMake 3.22.1**.

1. SDL3 kaynağını proje içine koyun (Git'te yok). Gradle ve CMake bu konumu kullanır; kopyalama gerekmez:
   ```powershell
   git clone --branch release-3.2.0 https://github.com/libsdl-org/SDL.git third_party\SDL
   ```
   Java kaynakları (`org.libsdl.app.SDLActivity`) `third_party\SDL\android-project\app\src\main\java` içinden Gradle'a eklenir. Kaynak yoksa CMake ve Gradle açık bir hata mesajıyla durur.
2. Gradle wrapper (`gradlew`) depoda yok. Android Studio ile `android` klasörünü açın (wrapper'ı kendisi oluşturur). Komut satırı için Gradle 8.7 kurulu olmalı: `cd android` ve `gradle wrapper --gradle-version 8.7`.
4. Derleme: `cd android` ve `.\gradlew.bat assembleDebug`. Çıktı: `android\app\build\outputs\apk\debug\app-debug.apk`.
5. Kurulum: USB hata ayıklama açık, `adb install -r app-debug.apk`.

Varlık yolları tutarlıdır: kod `models/runner.glb` gibi `assets/` köküne göre yol kullanır. Masaüstünde dosya çalıştırılabilir dosyanın yanındaki `assets\` klasöründen (SDL_GetBasePath), Android'de APK içindeki `assets/` kökünden (`AAssetManager`, JNI, `src/platform/Assets.cpp`) okunur. Gradle `assets.srcDirs = ['../../assets']` ile klasörü APK'ya ekler; `README.md` ve `.py` dosyaları hariç tutulur.

**Gerçek model ve ses dosyaları henüz yoktur.** `assets/models/runner.glb` dosyası bulunmadığı için karakter geometrik yedek olarak çizilir. Ses dosyası yoktur ve ses sistemi uygulanmamıştır. Manifest: dikey ekran (`portrait`), OpenGL ES 3.0 ve dokunmatik ekran zorunlu.

**Bu adımların hiçbiri bu ortamda çalıştırılmadı.** Olası sorunlar: SDL sürüm uyumsuzluğu, SDL Java kaynaklarının eksikliği, NDK/AGP/Gradle sürüm eşleşmesi, `androidResources.ignoreAssetsPattern` sözdiziminin AGP sürümünüzle uyumu, JNI çağrılarının (`SDL_GetAndroidActivity`, `SDL_GetAndroidJNIEnv`) SDL sürümüyle uyumu.

## Bilinen eksikler ve sınırlamalar

- HUD metinleri bitmap fonttur; her yatay dolu piksel bir kutu olarak çizilir, bu çizim çağrısı sayısını artırır. Büyük metinler ve yoğun menüler mobil cihazda kare hızını düşürebilir (ölçülmedi).
- Küçük harfler büyük harfle gösterilir; font yalnızca büyük harf Türkçe glifleri içerir. Glif biçimleri yaklaşık.
- Gerçek karakter modeli yok; kod geometrik karakteri kullanır.
- Gölge haritası, materyal shader'ı (taş/ahşap/kumaş/bakır/su için yansıma ve pürüzlülük), ses ve efekt yok.
- Mağaza, karakter seçimi ve koleksiyon bölümleri yok (menüde "YAKINDA").
- Balıklıgöl evleri henüz çeşitlendirilmedi; bölgelere özel hareket farkı yok (yalnızca görünüm).
- Çatıya tırmanma animasyonu yok; yükseklik yumuşakça değişir.
- Kamera ve HUD'un ekrandaki yumuşaklığı, dokunmatik kontrollerin telefonda davranışı ve kalite ayarlarının kare hızı etkisi **test edilmedi**.
- Windows ve Android çalışma zamanı **test edilmedi**; APK üretilmedi.
- GitHub'a yükleme yapılmadı.

## V9 durumu (karakter ve kamera)

- **Hit ve Fall pozları** (`src/game/Character.cpp`): çarpışmada kısa geriye savrulma, ölümden sonra kollar yukarıda düşüş. Oyun durumundan türetilir (`deathAge`), mevcut blend sistemiyle geçer. Yalnızca test edildi (zemin, açılar, geçiş); ekranda görünümü doğrulanmadı.
- **Kamera:** çarpışmada ~0.3 sn sarsıntı, ölümde yavaş geri çekilme, karakter gövdesinden en az 4 birim uzaklık (`kCamMinDist`). Mevcut yumuşatma ve hız sınırı korunur.
- **Yapılmadı:** ayrı Lane Left/Lane Right, Game Over ve Idle/Run varyantlarının ayrı klipleri (geometrik poz sistemi); GLB klipleri için hit/fall (GLB yolu bunlar için idle'a düşer); emülatör ve gerçek cihaz görsel testi.

## V9 Stage 4 sonrası — Aşama 1: gerçek oyuncu modeli

- `tools/make_runner_glb.py` → `assets/models/runner.glb`: Urfa temalı erkek koşucu (kefiye, bıyık, gömlek, altın işlemeli yelek, kuşak, şalvar, çarık).
- 21 eklemli iskelet (Hips, Spine, Chest, Neck, Head, iki kol, iki bacak, ayak ve parmak uçları), yumuşatılmış deri ağırlıkları, 15 PBR materyal.
- Klipler: `idle` 2.4s, `run` 0.72s, `jump` 0.9s, `slide` 0.7s, `swim` 1.1s, `hit` 0.45s, `fall` 0.9s (döngüler başlangıç=bitiş).
- Bağlama pozu: boy 1.986, ayaklar y≈0, x simetrik, bakış +Z. Her klipte ayaklar zemine gömülmez (en düşük y ≥ -0.031).
- Yordamsal modeldir (Blender'da çizilmedi); doku yok, yalnızca materyal sabitleri. `runner_model` testi yükleyiciyle doğrular.
- Oyuna bağlama (Hit/Fall klipleri, şerit eğimi) Aşama 3'te yapılacak; şu an `main.cpp` Hit/Fall için idle klibini kullanır.
- Görünüm yazılımsal önizleme ile denetlendi (bağlama pozu, tüm klipler, yüz yakın çekim); oyunun render'ında ve cihazda görülmedi.
