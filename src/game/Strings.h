#pragma once

namespace urfa {

// Türkçe metin tablosu. Çizim henüz metin desteklemediği için şu an yalnızca pencere başlığında kullanılır.
enum class Text : unsigned char {
  AppTitle, Play, Characters, Shop, Missions, Collection, Settings, Records,
  Resume, Restart, Quit, Back, Gold, Isot, Score, HighScore, Paused, GameOver,
  QualityLow, QualityMedium, QualityHigh, Count,
};

inline const char* text(Text t) {
  switch (t) {
    case Text::AppTitle: return "URFA KOŞUSU";
    case Text::Play: return "Oyna";
    case Text::Characters: return "Karakterler";
    case Text::Shop: return "Mağaza";
    case Text::Missions: return "Görevler";
    case Text::Collection: return "Koleksiyon";
    case Text::Settings: return "Ayarlar";
    case Text::Records: return "Rekorlar";
    case Text::Resume: return "Devam Et";
    case Text::Restart: return "Yeniden Başla";
    case Text::Quit: return "Ana Menü";
    case Text::Back: return "Geri";
    case Text::Gold: return "Altın";
    case Text::Isot: return "İsot";
    case Text::Score: return "Skor";
    case Text::HighScore: return "Rekor";
    case Text::Paused: return "DURAKLATILDI";
    case Text::GameOver: return "OYUN BİTTİ";
    case Text::QualityLow: return "Düşük";
    case Text::QualityMedium: return "Orta";
    case Text::QualityHigh: return "Yüksek";
    case Text::Count: break;
  }
  return "";
}

}  // namespace urfa
