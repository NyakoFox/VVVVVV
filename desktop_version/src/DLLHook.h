#ifndef DLLHOOK_H
#define DLLHOOK_H

#define DLL_EXPORT

#include <stdint.h>
#include <SDL3/SDL.h>
#include <vector>
#include <string>

#include "Editor.h"

enum VLIBState
{
    VLIBSTATE_INITIALIZING = 0,
    VLIBSTATE_WAITING = 1,
    VLIBSTATE_PLAYTESTING = 2
};

enum VVV_EventType
{
    VVV_EventType_NONE,
    VVV_EventType_KEYDOWN,
    VVV_EventType_KEYUP,
    VVV_EventType_MOUSEBUTTONDOWN,
    VVV_EventType_MOUSEBUTTONUP,
    VVV_EventType_MOUSEMOTION,
    VVV_EventType_GAMEPAD_ADDED,
    VVV_EventType_GAMEPAD_REMOVED,
    VVV_EventType_GAMEPAD_BUTTON_DOWN,
    VVV_EventType_GAMEPAD_BUTTON_UP,
    VVV_EventType_GAMEPAD_AXIS_MOTION
};

struct VVV_Event
{
    VVV_EventType type;
    SDL_Keycode keysym;
    int button;
    int x;
    int y;
    bool repeat;
    SDL_JoystickID gamepad_id;
    SDL_GamepadAxisEvent gaxis;
    SDL_GamepadButtonEvent gbutton;
};

extern void* screenbufferPointer;
extern std::string DLLbasePath;
extern unsigned char* injected_level;
extern size_t injected_level_len;
extern VLIBState vlib_state;
extern std::vector<VVV_Event> vlib_events;

extern "C" SDL_DECLSPEC int SDLCALL version(void);

extern "C" SDL_DECLSPEC int SDLCALL mainLoop(int argc, char* argv[]);

extern "C" SDL_DECLSPEC void SDLCALL setScreenbufferPointer(void* ptr);
extern "C" SDL_DECLSPEC void SDLCALL setBasePath(const char* path);
extern "C" SDL_DECLSPEC bool SDLCALL injectLevel(const char* level_data, const char* playassets);
extern "C" SDL_DECLSPEC void SDLCALL playLevel(CliPlaytestArgs pt_args);


extern "C" SDL_DECLSPEC bool SDLCALL get_flag(int flag);
extern "C" SDL_DECLSPEC void SDLCALL set_flag(int flag, bool value);
extern "C" SDL_DECLSPEC void SDLCALL set_invincibility(bool invincible);
extern "C" SDL_DECLSPEC void SDLCALL set_roomname_bg(bool translucent);
extern "C" SDL_DECLSPEC void SDLCALL set_volume(int volume);
extern "C" SDL_DECLSPEC void SDLCALL set_sound_volume(int volume);

extern "C" SDL_DECLSPEC int SDLCALL get_ghost_count(void);
extern "C" SDL_DECLSPEC GhostInfo SDLCALL get_ghost_info(int index);

extern "C" SDL_DECLSPEC void SDLCALL quitPlaytesting(void);
extern "C" SDL_DECLSPEC VLIBState SDLCALL getState(void);

void setVLIBState(VLIBState state);

bool VVV_PollEvent(VVV_Event* event);
void VVV_PushEvent(VVV_Event* event);
extern "C" SDL_DECLSPEC void SDLCALL clear_input(void);
extern "C" SDL_DECLSPEC void SDLCALL simulate_keyevent(const char* event_type, const char* new_key, bool repeat);
extern "C" SDL_DECLSPEC void SDLCALL simulate_mouseevent(const char* event_type, int button, int x, int y);
extern "C" SDL_DECLSPEC void SDLCALL simulate_mousemoveevent(int x, int y);
extern "C" SDL_DECLSPEC SDL_JoystickID SDLCALL simulate_gamepadadded(const char* name, Uint16 vendor_id, Uint16 product_id);
extern "C" SDL_DECLSPEC void SDLCALL simulate_gamepadremoved(SDL_JoystickID id);
extern "C" SDL_DECLSPEC void SDLCALL simulate_gamepadbutton(SDL_JoystickID id, int button, bool down);
extern "C" SDL_DECLSPEC void SDLCALL simulate_gamepadaxis(SDL_JoystickID id, int axis, float value);

#endif /* DLLHOOK_H */
