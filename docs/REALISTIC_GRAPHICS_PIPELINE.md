# Urfa Kosusu - Gercekci Grafik Hedefi

Bu belge, Android ve masaustu icin ortak grafik gelistirme sirasini tanimlar. Hedef: oyuncak gorunumlu olmayan, yari-gercekci Sanliurfa temali 3D kosu oyunu.

## Hedef ozellikler

1. Detayli 3D cevre: moduler tarihi tas mimarisi, sokak geometrisi, kaldirim, duvar, kemer, avlu ve tekrar kullanilabilir cevre setleri. Modeller mobil icin LOD ve mesh optimizasyonu icermeli.
2. PBR: albedo/base color, normal, roughness ve metallic dokulari. Kumas, tas/asfalt ve su icin ayri materyal profilleri. Normal map tangent-space TBN ile uygulanmali.
3. Instancing: ayni agac/bitki mesh'lerini tek cizim grubunda instance transformlariyla cizmek; mesafe bazli yogunluk ve LOD.
4. HDRI sky + IBL: equirectangular HDR/EXR veya onceden donusturulmus cubemap; diffuse irradiance ve prefiltered specular ortam aydinlatmasi. HDR olmayan fallback sky Android'de korunmali.
5. Particles: yagmur ve su temas/sicrama efektleri; sabit zaman adimi, havuzlanmis parcaciklar, kalite ayari ve GPU/CPU fallback.
6. Volumetric fog: once ucuz depth/distance tabanli katmanli sis; gercek volumetrik raymarch yalnizca yuksek kalite cihazlarda ve dusuk cozunurlukte.
7. Reflections: once planar/SSR-benzeri sinirli yansima. SSR icin depth buffer ve scene color gerekir; mobilde yansima cozunurlugu ve adim sayisi sinirlanmali. Islak zemin roughness ve Fresnel ile kontrol edilmeli.
8. Bloom: HDR ara hedef, parlaklik esigi, downsample/blur ve tonemap zinciri. Far/stop lambalari emissive olmali; bloom dusuk/orta/yuksek kalite secenekli olmali.

## Mevcut renderer gercekleri

- Renderer su anda OpenGL ES 3.0 / OpenGL 3.3 ile tek renkli vertex akisi ciziyor.
- PBR aydinlatmasi ucgenler eklenirken CPU tarafinda hesaplanip vertex renklerine yaziliyor.
- Fragment shader'da world-space stilize detay ve mesafe sisi var.
- Gercek GPU PBR materyal dokulari, normal-map texture sampling, HDR render target, depth tabanli post-process zinciri ve gercek SSR henuz bulunmuyor.
- GLB okuyucu UV, UV1, tangent ve normal texture metadata'sini sakliyor; ancak PNG/JPEG goruntu decode ve GPU texture yukleme henuz tamamlanmis degil.
- Mevcut su gorunumu sky-color Fresnel yaklasimi; ekran-uzayi yansimasi degil.
- Mevcut gokyuzu gradient/bulut geometrisi; HDRI cubemap ve IBL degil.

## Uygulama sirasi

### Faz A - GPU materyal temeli
1. Android ve masaustu GL fonksiyon yukleyicisini genislet.
2. GLB image bufferView/data URI/URI kaynaklarini guvenli sekilde coz.
3. Mevcut bagimliliklari kontrol ettikten sonra tek bir hafif PNG/JPEG decoder sec; bellek ve boyut limitleri uygula.
4. Texture nesnesi, sampler, UV, tangent ve TBN normal mapping ekle.
5. Base color, metallic-roughness, normal ve emissive materyal baglantilarini yap.
6. CPU PBR yolunu fallback olarak tut; test fixture ve GLB testleri ekle.

### Faz B - cevre verimi ve atmosfer
1. Instanced mesh API ve agac/bitki instance batch sistemi.
2. Mesh LOD, mesafe culling ve Android kalite profilleri.
3. HDRI cubemap/IBL ve HDR yoksa mevcut sky fallback.
4. Particles: yagmur ve su sicrama havuzlari.
5. Distance fog'dan baslayarak derinlik tabanli sis.

### Faz C - post processing
1. Framebuffer/render texture ve depth texture altyapisi.
2. HDR veya uygun tonemapping ara hedefi.
3. Bloom bright-pass + blur + composite.
4. Islak zemin icin once planar/uygun fallback yansima, ardindan sinirli SSR.
5. Ekran boyutuna gore dinamik render scale ve kalite profilleri.

## Mobil performans kurallari

- OpenGL ES 3.0 ile sinirli kal; masaustu-only extension zorunlu olmasin.
- Her pahali ozellik icin Low/Medium/High profil ve kapatma secenegi olsun.
- SSR, volumetrik sis ve bloom dusuk cozunurlukte calisabilsin.
- Agaclar instancing + LOD + mesafe culling kullanmali.
- Texture atlaslari, mipmap ve maksimum texture boyutu sinirlarini kullan.
- Her fazda portable testler ve Android Actions APK build'i calistirilmali.

## Kabul kriterleri

- Normal map acik/kapali testinde belirgin ama dogru yuzey detay farki.
- PBR materyallerinde isik yonu ve roughness degisimi tutarli.
- Agac sayisi artarken draw-call sayisi kontrol altinda.
- HDRI kapali veya desteklenmeyen cihazlarda fallback sahne gorunur.
- Particle sistemi uzun sureli kosuda bellek biriktirmez.
- Sis uzaklikla tutarli ve gorus mesafesini tamamen kapatmaz.
- SSR kapali cihazlarda zemin materyali bozulmaz.
- Bloom sadece emissive/parlak alanlari etkiler, tum ekrani sisirmez.
- Android dusuk kalite profili kararlı kare hizi saglar.

## Gelistirme disiplini

Degisiklikler yalnizca `test/urfa-2-stage1` dalinda yapilir. Her faz kucuk commitlere bolunur; portable testler ve Android CI sonucu dogrulanmadan ozellik tamamlandi denmez. `main` dalina dokunulmaz.
