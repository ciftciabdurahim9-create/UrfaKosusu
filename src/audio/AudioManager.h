#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <vector>
#include <cstdint>
namespace urfa {
enum class SoundCue { Coin, Jump, Slide, Hit, Splash };
class AudioManager {
public:
  bool init();
  void shutdown();
  void pause(bool paused);
  void setRegion(int region);
  void setVolumes(int music, int effects);
  void cue(SoundCue sound);
  void update();
private:
  SDL_AudioStream* stream_ = nullptr;
  std::array<std::vector<uint8_t>,4> loops_;
  int region_ = 0, previousRegion_ = 0;
  size_t cursor_ = 0, previousCursor_ = 0;
  int fade_ = 0;
  float music_ = 0.7f, effects_ = 0.85f;
  struct Effect { SoundCue cue; int sample; };
  std::vector<Effect> cues_;
};
}
