# URFA KOŞUSU — Şanlıurfa

Android için dikey, üç boyutlu sonsuz koşu oyunu. Motor: mevcut C++17, SDL3, OpenGL ES 3.0 ve CMake altyapısı; Unity değildir. Windows/Linux masaüstü hedefi geliştirme içindir.

## 0.8.0 geliştirmeleri

- 120 Hz sabit oyun adımı; hareket sırasında kaydırma algılama, üç şerit, ayarlanabilir zıplama/kayma, mesafeye göre hızlanma. En hızlı koşucu için de güvenli engel aralığı.
- Yüzme rotası, çatı geçişleri ve tek güvenli boşluk; Balıklıgöl'ün kutsal balıkları toplanmaz. Balık havuzu dekor, koşu/yüzme kanalı kurmacadır. Kıyı bonusu kısa kalkan verir.
- Sıcak taş/toz paleti, kemerler, pazar tezgâhları, biberler, konik Harran evleri, kale surları; dalga normaline dayalı turkuaz su, yaklaşık gökyüzü yansıması ve kıyı köpüğü. Grafik seviyeleri LOD, sis, parçacık, geometri ve shader ayrıntısını değiştirir. Pil tasarrufu 30 FPS hedefler.
- Prosedürel eklemli karakter; koşu, zıplama, kayma, yüzme, düşme geçişleri. Kuşak ve yelek renkleri. GLB yükleme desteği korunur; üretim karakter modeli henüz yoktur.
- Dokuz bölge, dört özgün bölgesel müzik teması (bağlama/davul/zurna esintili); bölgeye göre çapraz geçiş. Ayrı müzik/efekt ses seviyesi; beş kısa sentezlenmiş oyun efekti.
- Dikey Türkçe menüler, karakter özellikleri, mağaza, görevler, koleksiyon, rekorlar, altın ve mesafe HUD'u. Üç koşucu; Yüzücü su avantajlı, Muhafız kale göreviyle açılır ve bir darbe emen kalkanla başlar.
- Günlük ve kalıcı görevler, altı temsili Göbeklitepe hatırası, iki kuşak varyantı, üç güçlendirme seviyesi. Sürüm ve bütünlük kontrolü içeren yerel kayıt, atomik yazma ve son sağlam yedek; eski kayıtları taşıma.

## Geliştirme

```
src/
  game/         GameLogic, MovementConfig, CharacterAnimator, Camera, Hud, SaveData, Catalog
  world/        UrfaWorld: deterministik bölge/geometri ve çatı boşlukları
  render/       Renderer: GLES/GL, su shader'ı, PBR yaklaşımı, üst katman
  audio/        AudioManager: bölgesel PCM ve efekt karışımı
  asset/        GLB, JSON ve skinning yükleyicileri
  platform/     APK/masaüstü varlık erişimi, kayıt dosyaları
  ui/           Türkçe bitmap yazı ve düğme yerleşimi
  main.cpp      SDL yaşam döngüsü, ekran akışı, girdi, simülasyon, çizim
assets/audio/   16 kHz mono unsigned 8 bit PCM, dört döngü
tests/          bağımsız mantık, kayıt, parkur, UI, kamera, model ve PBR testleri
android/        Gradle ve Android manifesti
third_party/SDL/ vendored SDL3 kaynakları
```

### Birim testleri (Linux / Git Bash)

```bash
bash tools/test.sh
```

13 test programı çalıştırır, ardından ana döngü/render/ses için SDL stub'ıyla C++ sözdizimi kontrolü yapar. Upgrade testi 500 tohum × 6 mesafede güvenli engel aralığı/şeridi, çatı zıplaması, kalkan, görev ve kayıt kurtarmayı doğrular. Stub denetimi gerçek Android bağlantısının yerine geçmez.

### Android APK

GitHub Actions'ta **Urfa Kosusu Android APK** iş akışı main push'ında çalışır; başarılı koşunun Artifacts bölümünde `Urfa-Kosusu-APK` paketi bulunur. Yerelde JDK 17, Gradle 8.7, SDK 34, NDK 26.1.10909125, CMake 3.22.1 gerekir:

```bash
gradle -p android assembleDebug
```

Depodaki SDL3 kaynağı kullanılır; aynı dizine tekrar klonlanmaz. SDL örnek Android projesinin kullanılmayan Gradle wrapper JAR'ı kaldırılmıştır; ana Gradle doğrulaması açık kalır.

### Cihaz kabul testleri (ayrıca yapılmalı)

- Düşük, orta, yüksek kalite ve pil tasarrufu: 15 dakika koşu; FPS, dokunma gecikmesi, sıcaklık ve pil ölçümü.
- Dört kaydırma yönü, su/çatı geçişi, farklı koşucular ve gerçek ekran oranlarında menüler; ses ve müzik sürgüleri.
- Ölüm, yeniden başlatma, arka plana alma, yeniden açma, satın alma, bozuk dosya/yedekten kurtarma.
- Bilinen sınırlar: gerçek karakter rig/modeli ile kumaş fiziği, cascade shadow map, gerçek cubemap/planar reflection ve tam ekran post-processing yok; shader ve prosedürel geometri kullanılıyor. Fiziksel telefonda performans ve görünüm ayrıca doğrulanmalı.

## Kültürel çerçeve ve kaynaklar

Oyun gerçek yerlerin birebir rekonstrüksiyonu değil, saygılı kurgusal bir parkurdur. Balıklıgöl balıklarının kutsal kabul edilmesi yerel inanışa dayanır; balıklar ödül veya engel değildir. Koleksiyon nesneleri gerçek eser değil, temsilî hatıralardır.

- Şanlıurfa Valiliği: Balıklıgöl ve Hz. İbrahim ile ilişkilendirilen yerel anlatı — https://www.sanliurfa.gov.tr/balikligol2
- UNESCO Dünya Mirası: Göbekli Tepe, T biçimli anıtsal sütunlar — https://whc.unesco.org/en/list/1572
- Urfa Kültür Atlası: Harran konik kubbeli evlerinin yapım tekniği — https://www.urfakulturatlasi.com.tr/sokum/detay/halk-mimarisi-urunu-konik-kubbeli-harran-evlerinin-yapim-teknigi-wp8087
