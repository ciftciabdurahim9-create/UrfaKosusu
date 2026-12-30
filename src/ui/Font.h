#pragma once
#include <cstdint>
#include <vector>

namespace urfa::ui {

// Hafif 5x7 bitmap font. Büyük harf, rakam, temel noktalama ve Türkçe büyük harfler
// (Ç Ğ İ Ö Ş Ü). Küçük harfler büyük harfe çevrilir (ı -> I, i -> İ).
// Metin UTF-8 olarak verilir.
struct TextQuad {
  float x, y, w, h;
};

constexpr int kGlyphCols = 5;
constexpr int kGlyphRows = 7;
constexpr int kAdvance = 6;  // sütun + boşluk

// Metnin piksel genişliği (scale: bir font pikselinin ekran boyutu).
float textWidth(const char* utf8, float scale);
// Metni dikdörtgenlere dönüştürüp out'a ekler. (x, y): sol üst köşe.
void appendText(std::vector<TextQuad>& out, const char* utf8, float x, float y, float scale);
// Bu kod noktası için glif var mı?
bool hasGlyph(uint32_t codepoint);

}  // namespace urfa::ui
