// DERLEME DENETIMI ICIN STUB: SDL3'un resmi basliklari degildir.
// Amac: main.cpp ve Renderer.cpp icindeki C++ sozdizimi/tip hatalarini bulmak.
// Gercek derleme icin resmi SDL3 kurulumu kullanilmalidir (bkz. README).
#pragma once
#include <cstdint>

typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef uint32_t SDL_MouseID;
typedef uint32_t SDL_Keycode;
typedef void (*SDL_FunctionPointer)(void);
typedef struct SDL_Window SDL_Window;
typedef struct SDL_GLContextState* SDL_GLContext;

#define SDL_INIT_VIDEO 0x20u
#define SDL_WINDOW_OPENGL 0x2u
#define SDL_WINDOW_RESIZABLE 0x20u
#define SDL_TOUCH_MOUSEID ((SDL_MouseID)-1)

enum SDL_GLAttr {
  SDL_GL_DEPTH_SIZE, SDL_GL_DOUBLEBUFFER, SDL_GL_CONTEXT_PROFILE_MASK,
  SDL_GL_CONTEXT_MAJOR_VERSION, SDL_GL_CONTEXT_MINOR_VERSION,
};
#define SDL_GL_CONTEXT_PROFILE_CORE 0x1
#define SDL_GL_CONTEXT_PROFILE_ES 0x4

#define SDL_EVENT_QUIT 0x100u
#define SDL_EVENT_WILL_ENTER_BACKGROUND 0x200u
#define SDL_EVENT_DID_ENTER_FOREGROUND 0x201u
#define SDL_EVENT_KEY_DOWN 0x300u
#define SDL_EVENT_FINGER_DOWN 0x700u
#define SDL_EVENT_FINGER_UP 0x701u
#define SDL_EVENT_FINGER_MOTION 0x702u
#define SDL_EVENT_MOUSE_BUTTON_DOWN 0x401u
#define SDL_EVENT_MOUSE_BUTTON_UP 0x402u

#define SDLK_LEFT 0x40000050u
#define SDLK_RIGHT 0x4000004Fu
#define SDLK_UP 0x40000052u
#define SDLK_DOWN 0x40000051u
#define SDLK_SPACE 0x20u
#define SDLK_P 0x70u
#define SDLK_R 0x72u
#define SDLK_ESCAPE 0x1Bu

union SDL_Event {
  Uint32 type;
  struct { Uint32 type; SDL_Keycode key; } key;
  struct { Uint32 type; float x, y; int64_t fingerID; } tfinger;
  struct { Uint32 type; SDL_MouseID which; float x, y; } button;
};

bool SDL_Init(Uint32 flags);
void SDL_Quit(void);
const char* SDL_GetError(void);
bool SDL_GL_SetAttribute(SDL_GLAttr attr, int value);
SDL_Window* SDL_CreateWindow(const char* title, int w, int h, Uint32 flags);
void SDL_DestroyWindow(SDL_Window* window);
SDL_GLContext SDL_GL_CreateContext(SDL_Window* window);
void SDL_GL_DestroyContext(SDL_GLContext ctx);
bool SDL_GL_SetSwapInterval(int interval);
bool SDL_GL_SwapWindow(SDL_Window* window);
SDL_FunctionPointer SDL_GL_GetProcAddress(const char* proc);
bool SDL_GetWindowSizeInPixels(SDL_Window* window, int* w, int* h);
void SDL_SetWindowTitle(SDL_Window* window, const char* title);
bool SDL_PollEvent(SDL_Event* event);
Uint64 SDL_GetTicksNS(void);
void SDL_Delay(Uint32 ms);
char* SDL_GetPrefPath(const char* org, const char* app);
const char* SDL_GetBasePath(void);
void SDL_free(void* mem);
typedef int64_t SDL_FingerID;
typedef struct SDL_AudioStream SDL_AudioStream;
typedef uint32_t SDL_AudioDeviceID;
struct SDL_AudioSpec { int format; int channels; int freq; };
#define SDL_INIT_AUDIO 0x10u
#define SDL_AUDIO_F32 0x8120
#define SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK 0xffffffffu
SDL_AudioStream* SDL_OpenAudioDeviceStream(SDL_AudioDeviceID, const SDL_AudioSpec*, void*, void*);
bool SDL_ResumeAudioStreamDevice(SDL_AudioStream*);
bool SDL_PauseAudioStreamDevice(SDL_AudioStream*);
void SDL_DestroyAudioStream(SDL_AudioStream*);
int SDL_GetAudioStreamQueued(SDL_AudioStream*);
bool SDL_PutAudioStreamData(SDL_AudioStream*, const void*, int);
