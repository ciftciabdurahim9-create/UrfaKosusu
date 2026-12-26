# URFA KOŞUSU

3D dikey endless runner. Hedef: Android telefon (APK). Windows 11 yalnızca kodlama, derleme ve test içindir; PC sürümü oyun olarak üretilmez.

C++17, SDL3, OpenGL 3.3 core (PC) / OpenGL ES 3.0 (Android), CMake, Android NDK. Unity, Unreal ve Godot kullanılmaz.

## Yapı

```
urfa-kosusu/
├── CMakeLists.txt          PC ve Android hedefleri, testler
├── src/
│   ├── main.cpp            SDL3 döngüsü, girdi, yaşam döngüsü
│   ├── game/               Oyun mantığı (SDL'siz): GameLogic, Character, Math, Materials
│   ├── render/             Renderer (GL 3.3 / GLES 3.0), Palette
│   ├── world/              UrfaWorld: Balıklıgöl esinli chunk'lar, LOD, balıklar
│   ├── asset/              Json, Glb (GLB 2.0, skinning, animasyon)
│   └── platform/           Assets: masaüstü dosya / Android AAssetManager
├── assets/                 Oyun varlıkları (models/runner.glb yok, bkz. assets/README.md)
├── tests/                  logic, character, world, glb testleri; fixtures/
├── tools/make_fixture_glb.py
├── android/                Gradle projesi (APK)
└── third_party/SDL/        Git'te yok; SDL3 kaynağı buraya elle konur (Android)
```

## Durum (dürüst özet)

| Bölüm | Durum |
|---|---|
| Oyun mantığı, karakter pozları, dünya üretimi, GLB ayrıştırma, skinning | **Derlendi ve test edildi** (Linux g++ 13.3, `-Wall -Wextra -Werror`) |
| `Assets.cpp` (masaüstü dalı) | Derlendi |
| `Renderer.cpp`, `main.cpp` | **Derlenmedi.** SDL3 ve GL başlıkları bu ortamda yoktu |
| `Assets.cpp` (Android JNI dalı) | **Derlenmedi, test edilmedi** |
| CMakeLists.txt (Windows ve Android) | **Çalıştırılmadı.** cmake bu ortamda yok |
| Android Gradle/APK | **Üretilmedi.** Gradle wrapper ve SDL Java kaynakları depoda yok |
| Dokunma, dikey ekran, yaşam döngüsü, GL bağlam kaybı | **Test edilmedi** |
| Gerçek karakter modeli (`runner.glb`) | **Yok** |

Bu depo şu an yalnızca doğrulanmış kod tabanıdır; çalışan bir APK değildir.

## Windows 11 — derleme (PC geliştirme)

Gereksinimler: Visual Studio 2022 (C++ masaüstü), CMake 3.21+, Git. SDL3 için iki yol var:

**A. Kendi SDL3 kurulumu (önerilen)**
```powershell
git clone --branch release-3.2.0 https://github.com/libsdl-org/SDL.git C:\sdk\SDL
cmake -S C:\sdk\SDL -B C:\sdk\SDL\build -A x64 -DCMAKE_INSTALL_PREFIX=C:\sdk\SDL3
cmake --build C:\sdk\SDL\build --config Release
cmake --install C:\sdk\SDL\build --config Release
setx SDL3_DIR "C:\sdk\SDL3\lib\cmake\SDL3"
```
(Etiket örnektir; https://github.com/libsdl-org/SDL/releases üzerinden sürümü doğrulayın. `setx` sonrası yeni terminal açın.)

**B. FetchContent (ağ gerekir, test edilmedi)**
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DURFA_FETCH_SDL3=ON
```

Derleme ve test:
```powershell
cd urfa-kosusu
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
cd build\Release
.\urfa_kosusu.exe
```
- `SDL3.dll` ve `assets\` klasörü çıktı dizinine otomatik kopyalanır (POST_BUILD).
- `ctest` yalnızca SDL'siz testleri çalıştırır. `urfa_kosusu.exe` açılışı **test edilmedi**.

Kontroller (PC): ok tuşları veya fare sürükleme; boşluk/yukarı zıplama; öldükten sonra R veya tıklama.

## Android APK — derleme (Windows 11)

Gereksinimler:
1. Android Studio. SDK Manager: Platform 34, Build-Tools, **NDK 26.1.10909125**, **CMake 3.22.1**.
2. SDL3 kaynağı: `third_party\SDL` içine (Git'te yok, bilerek):
   ```powershell
   git clone --branch release-3.2.0 https://github.com/libsdl-org/SDL.git third_party\SDL
   ```
3. SDL3 Java kaynakları (`org.libsdl.app.SDLActivity`): `third_party\SDL\android-project\app\src\main\java\org\libsdl\app` klasörünü `android\app\src\main\java\org\libsdl\app` altına kopyalayın. Sürüm, kullandığınız SDL ile aynı olmalı.
4. Gradle wrapper: depoda yok. Android Studio'da `android` klasörünü açın (wrapper'ı otomatik oluşturur), ya da Gradle kuruluysa `cd android` ve `gradle wrapper --gradle-version 8.7`.
5. Derleme:
   ```powershell
   cd urfa-kosusu\android
   .\gradlew.bat assembleDebug
   ```
   Çıktı: `android\app\build\outputs\apk\debug\app-debug.apk`.
6. Telefona kurulum: USB hata ayıklama açık, `adb install -r app-debug.apk`.

Paketleme: `assets/` klasörü Gradle ile APK'ya eklenir (`assets/models/...`). `assets/README.md` paketlenmez. Okuma `AAssetManager` üzerinden yapılır (`src/platform/Assets.cpp`).

**Bu adımların hiçbiri bu ortamda çalıştırılmadı.** Olası sorunlar: SDL sürüm uyumsuzluğu, SDL Java kaynaklarının eksik olması, NDK/AGP/Gradle sürüm eşleşmesi, `ignoreAssetsPattern` sözdiziminin AGP sürümünüzle uyumu, JNI `SDL_GetAndroidActivity` çağrılarının SDL sürümüyle eşleşmesi.

## Yaşam döngüsü ve dokunma
- Arka plana geçişte (`SDL_EVENT_WILL_ENTER_BACKGROUND`) oyun duraklar; ön plana dönüşte (`SDL_EVENT_DID_ENTER_FOREGROUND`) GL nesneleri yeniden kurulur. **Test edilmedi.**
- Dokunma: parmak kaldırıldığında kaydırma yönüne göre hareket. Fare olayları, dokunmadan üretilenler hariç tutulur.
- Dikey ekran: manifest'te `portrait`.

## Bilinen eksikler
- Metin HUD'u yok (PC'de skor pencere başlığında, Android'de görünmüyor). Ses yok. Yüksek skor kaydı yok.
- Doku, normal map, gerçekçi su ve gölge haritası yok.
- Klip geçişi (blending) yok. Kayma hareketi oyun mantığına bağlı değil.
- Gerçek karakter modeli yok; geometrik yedek kullanılıyor.
- SDL3 kaynağı depoda değil; nedeni: üçüncü taraf kütüphane, kendi lisans ve sürüm geçmişi var, kopyası depoyu şişirir ve sürüm uyumsuzluğu yaratır. Belirli bir sürüm, yukarıdaki adımlarla ayrıca alınır.
