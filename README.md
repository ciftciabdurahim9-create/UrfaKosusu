# URFA KOŞUSU

3D dikey endless runner. Hedef platform: Android telefon (APK). Windows 11 bilgisayar yalnızca kodlama, derleme ve test içindir; PC sürümü oyun olarak üretilmez.

Teknoloji: C++17, SDL3, OpenGL ES 3.0 (Android) / OpenGL 3.3 core (PC testi), CMake, Android NDK. Unity, Unreal ve Godot kullanılmaz.

## Proje yapısı

```
urfa-kosusu/
├── CMakeLists.txt            CMake yapılandırması (PC ve Android)
├── README.md
├── .gitignore
├── src/
│   ├── main.cpp              SDL3 pencere, döngü, girdi
│   ├── game/
│   │   ├── GameLogic.h/.cpp  Şerit, zıplama, engel, altın, skor, kamera (SDL'siz)
│   │   └── Math.h            Vec3, Mat4, lookAt, perspective
│   └── render/
│       ├── Renderer.h/.cpp   GL kutu çizici ve stilize aydınlatma/sis
├── tests/
│   └── logic_test.cpp        Oyun mantığı testleri (SDL/GL gerektirmez)
└── android/                  Gradle projesi (APK)
    ├── settings.gradle, build.gradle
    └── app/
        ├── build.gradle
        └── src/main/AndroidManifest.xml
```

`third_party/SDL/` git'e dahil değildir; SDL3 kaynağı elle veya `git clone` ile eklenir.

## Durum ve test sonuçları

| Bölüm | Durum |
|---|---|
| `GameLogic` (mantık) | Test edildi: Linux g++ 13.3, `-Wall -Wextra -Werror`, `tests/logic_test.cpp` geçti |
| `Math.h` | Mantık testleri üzerinden dolaylı olarak test edildi |
| `Renderer.cpp` | **Test edilmedi.** SDL3/GL başlıkları olmadığı için derlenmedi |
| `main.cpp` | **Test edilmedi.** SDL3 başlıkları olmadığı için derlenmedi |
| `CMakeLists.txt` (PC) | **Test edilmedi.** CMake ve SDL3 bu ortamda yok |
| `CMakeLists.txt` (Android) | **Test edilmedi.** NDK ve SDL3 kaynağı yok |
| Android Gradle/Manifest | **Test edilmedi.** APK üretilmedi |
| Oyun içi görünüm ve kontrol | **Test edilmedi.** Çalıştırılmadı |

Bu ortamda SDL3, OpenGL başlıkları, CMake ve Android SDK/NDK bulunmadığı için yukarıdaki işaretli bölümler yalnızca yazılmış, doğrulanmamıştır.

## Windows 11 — PC geliştirme derlemesi

Gereksinimler:
1. Visual Studio 2022 (İş yükü: "C++ ile masaüstü geliştirme")
2. CMake 3.21 veya üzeri (Visual Studio ile gelen sürüm yeterli olabilir)
3. Git
4. SDL3 (kaynak veya geliştirici paketi)

SDL3 kurulumu (PowerShell):
```powershell
git clone --branch release-3.2.0 https://github.com/libsdl-org/SDL.git C:\sdk\SDL
cmake -S C:\sdk\SDL -B C:\sdk\SDL\build -A x64 -DCMAKE_INSTALL_PREFIX=C:\sdk\SDL3
cmake --build C:\sdk\SDL\build --config Release
cmake --install C:\sdk\SDL\build --config Release
setx SDL3_DIR "C:\sdk\SDL3\lib\cmake\SDL3"
```
Not: `release-3.2.0` etiketi örnektir; SDL3'ün kullandığınız sürümünü https://github.com/libsdl-org/SDL/releases üzerinden kontrol edin. `setx` sonrasında yeni bir terminal açın.

Proje derleme:
```powershell
cd urfa-kosusu
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
.\build\Release\urfa_kosusu.exe
```
Doğrulama: `ctest` yalnızca mantık testini çalıştırır. `urfa_kosusu.exe` açılışı **test edilmemiştir**.

## Windows 11 — Android APK derleme

Gereksinimler:
1. Android Studio (güncel sürüm). SDK Manager'dan şunları kurun:
   - Android SDK Platform 34
   - Android SDK Build-Tools
   - NDK (Side by side) 26.1.10909125
   - CMake 3.22.1
2. SDL3 kaynağı: `third_party\SDL` klasörü altına kopyalanır.
   ```powershell
   git clone --branch release-3.2.0 https://github.com/libsdl-org/SDL.git urfa-kosusu\third_party\SDL
   ```
3. SDL3 Java kaynakları (SDLActivity): SDL3 deposundaki `android-project\app\src\main\java\org\libsdl\app` klasörünü `android\app\src\main\java\org\libsdl\app` altına kopyalayın. **Bu adım test edilmemiştir.** SDL'nin Android şablonundaki sürümle uyumlu olmalıdır.
4. Gradle wrapper: Android Studio ile `android` klasörünü açın; Studio wrapper'ı kendisi oluşturur. Komut satırından kullanacaksanız önce Gradle'ı kurun ve `android` klasöründe `gradle wrapper --gradle-version 8.7` çalıştırın. **Wrapper dosyaları depoda yoktur.**
5. Derleme:
   ```powershell
   cd urfa-kosusu\android
   .\gradlew.bat assembleDebug
   ```
   APK çıktısı: `android\app\build\outputs\apk\debug\app-debug.apk`.
6. Telefona aktarım: USB hata ayıklama açıkken `adb install -r app-debug.apk` veya dosyayı telefona kopyalayıp kurun.

**Bu adımların hiçbiri bu ortamda test edilmemiştir.** Olası sorunlar: SDL sürüm uyumsuzluğu, NDK sürüm farkı, Gradle/AGP sürüm eşleşmesi, `abiFilters` (yalnız arm64-v8a) ve SDL Java kaynaklarının eksikliği.

## Kontroller
- Telefon: yukarı kaydır = zıpla, sola/sağa kaydır = şerit değiştir.
- PC (test): ok tuşları, boşluk/yukarı zıplama, fare sürükleme. Ölünce R veya tıklama ile yeniden başlat.

## Bilinen eksikler
- Metin HUD'u yok; skor PC'de pencere başlığında, Android'de görünmüyor.
- Ses yok. Kalıcı yüksek skor yok.
- Karakter ve çevre basit kutulardan oluşur; özgün Urfa modelleri henüz yok.
