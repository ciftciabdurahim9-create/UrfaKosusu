#pragma once

namespace urfa {

enum class Screen : unsigned char {
  Splash, MainMenu, Playing, Paused, GameOver,
  Characters, Shop, Missions, Collection, Settings, Records,
};

// Ekran geçiş tablosu. Alt ekranlar yalnızca ana menüye döner.
inline bool canNavigate(Screen from, Screen to) {
  switch (from) {
    case Screen::Splash:
      return to == Screen::MainMenu;
    case Screen::MainMenu:
      return to == Screen::Playing || to == Screen::Characters || to == Screen::Shop ||
             to == Screen::Missions || to == Screen::Collection || to == Screen::Settings ||
             to == Screen::Records;
    case Screen::Playing:
      return to == Screen::Paused || to == Screen::GameOver;
    case Screen::Paused:
      return to == Screen::Playing || to == Screen::MainMenu;
    case Screen::GameOver:
      return to == Screen::Playing || to == Screen::MainMenu;
    default:
      return to == Screen::MainMenu;
  }
}

class ScreenFlow {
public:
  Screen current() const { return cur_; }
  bool go(Screen to) {
    if (!canNavigate(cur_, to)) return false;
    cur_ = to;
    return true;
  }

private:
  Screen cur_ = Screen::Splash;
};

}  // namespace urfa
