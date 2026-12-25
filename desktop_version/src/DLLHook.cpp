#include "DLLHook.h"

#include <SDL3/SDL.h>

#include <vector>

#include "Alloc.h"
#include "CustomLevels.h"
#include "Editor.h"
#include "Entity.h"
#include "Exit.h"
#include "FileSystemUtils.h"
#include "Graphics.h"
#include "Game.h"
#include "Screen.h"
#include "Script.h"
#include "UtilityClass.h"
#include "Map.h"
#include "Music.h"
#include "KeyPoll.h"
#include "Vlogging.h"

void* screenbufferPointer = NULL;
std::string DLLbasePath;
unsigned char* injected_level = NULL;
size_t injected_level_len = 0;
VLIBState vlib_state = VLIBSTATE_INITIALIZING;
std::vector<VVV_Event> vlib_events;

void setVLIBState(VLIBState state)
{
    vlib_state = state;
}

VLIBState getState(void)
{
    return vlib_state;
}

extern "C" SDL_DECLSPEC int SDLCALL version(void)
{
    return 2;
}

extern "C" SDL_DECLSPEC void SDLCALL setScreenbufferPointer(void* ptr)
{
    screenbufferPointer = ptr;
}

extern "C" SDL_DECLSPEC void SDLCALL setBasePath(const char* path)
{
    DLLbasePath = path;
}

extern "C" SDL_DECLSPEC bool SDLCALL injectLevel(const char* level_data, const char* playassets)
{
    injected_level = (unsigned char*)SDL_malloc(SDL_strlen(level_data) + 1);

    if (injected_level == NULL)
    {
        vlog_error("Failed to allocate memory for injected level data!");
        VVV_exit(1);
    }

    SDL_memcpy(injected_level, level_data, SDL_strlen(level_data) + 1);
    injected_level_len = SDL_strlen(level_data);

    game.levelpage = 0;
    game.playcustomlevel = 0;
    game.playassets = playassets;
    game.menustart = true;

    LevelMetaData meta;
    CliPlaytestArgs pt_args;
    if (cl.getLevelMetaDataAndPlaytestArgs("levels/special/dll.vvvvvv", meta, &pt_args)) {
        cl.ListOfMetaData.clear();
        cl.ListOfMetaData.push_back(meta);
    }
    else {
        cl.loadZips();
        if (cl.getLevelMetaDataAndPlaytestArgs("levels/special/dll.vvvvvv", meta, &pt_args)) {
            cl.ListOfMetaData.clear();
            cl.ListOfMetaData.push_back(meta);
        }
        else {
            vlog_error("Level not found");
            VVV_exit(1);
        }
    }

    game.loadcustomlevelstats();
    game.customleveltitle = cl.ListOfMetaData[game.playcustomlevel].title;
    game.customlevelfilename = cl.ListOfMetaData[game.playcustomlevel].filename;
    game.cliplaytest = true;

    bool success = cl.load(game.customlevelfilename);

    if (injected_level != NULL)
    {
        // we injected a level, so let's free the memory we used for that
        SDL_free(injected_level);
        injected_level = NULL;
        injected_level_len = 0;
    }

    return success;
}

extern "C" SDL_DECLSPEC void SDLCALL playLevel(CliPlaytestArgs pt_args)
{
    game.playx = pt_args.x;
    game.playy = pt_args.y;
    game.playrx = pt_args.rx;
    game.playry = pt_args.ry;
    game.playgc = pt_args.gc;
    game.playmusic = pt_args.music;

    script.startgamemode(Start_CUSTOM_QUICKSAVE);

    graphics.fademode = FADE_NONE;

    setVLIBState(VLIBSTATE_PLAYTESTING);
}

extern "C" SDL_DECLSPEC bool SDLCALL get_flag(int flag)
{
    if (INBOUNDS_ARR(flag, obj.flags))
    {
        return obj.flags[flag];
    }
    return false;
}

extern "C" SDL_DECLSPEC void SDLCALL set_flag(int flag, bool value)
{
    if (INBOUNDS_ARR(flag, obj.flags))
    {
        obj.flags[flag] = value;
    }
}

extern "C" SDL_DECLSPEC void SDLCALL set_invincibility(bool invincible)
{
    map.invincibility = invincible;
}

extern "C" SDL_DECLSPEC void SDLCALL set_roomname_bg(bool translucent)
{
    graphics.translucentroomname = translucent;
}

extern "C" SDL_DECLSPEC void SDLCALL set_volume(int volume)
{
    music.user_music_volume = volume;
}

extern "C" SDL_DECLSPEC void SDLCALL set_sound_volume(int volume)
{
    music.user_sound_volume = volume;
}

extern "C" SDL_DECLSPEC int SDLCALL get_ghost_count(void)
{
    return ed.ghosts.size();
}

extern "C" SDL_DECLSPEC GhostInfo SDLCALL get_ghost_info(int index)
{
    SDL_assert(INBOUNDS_VEC(index, ed.ghosts));

    return ed.ghosts[index];
}

extern "C" SDL_DECLSPEC void SDLCALL quitPlaytesting(void)
{
    game.returntoeditor();
}

bool VVV_PollEvent(VVV_Event* event)
{
    if (vlib_events.size() == 0)
    {
        return false;
    }

    *event = vlib_events.front();
    vlib_events.erase(vlib_events.begin());
    return true;
}

void VVV_PushEvent(VVV_Event* event)
{
    vlib_events.push_back(*event);
}

extern "C" SDL_DECLSPEC void SDLCALL clear_input(void)
{
    key.keymap.clear();
    key.leftbutton = 0;
    key.rightbutton = 0;
    key.middlebutton = 0;
    game.mapheld = false;
    game.interactheld = false;
    game.jumpheld = false;
}

extern "C" SDL_DECLSPEC void SDLCALL simulate_keyevent(const char* event_type, const char* new_key, bool repeat)
{
    VVV_Event event;
    SDL_zero(event);

    if (SDL_strcmp(event_type, "keydown") == 0)
    {
        event.type = VVV_EventType_KEYDOWN;
    }
    else if (SDL_strcmp(event_type, "keyup") == 0)
    {
        event.type = VVV_EventType_KEYUP;
    }
    else
    {
        vlog_error("Invalid event type: %s", event_type);
        return;
    }

    event.keysym = SDL_GetKeyFromName(new_key);
    event.repeat = repeat;

    VVV_PushEvent(&event);
}

extern "C" SDL_DECLSPEC void SDLCALL simulate_mouseevent(const char* event_type, int button, int x, int y)
{
    VVV_Event event;
    SDL_zero(event);

    if (SDL_strcmp(event_type, "mousedown") == 0)
    {
        event.type = VVV_EventType_MOUSEBUTTONDOWN;
    }
    else if (SDL_strcmp(event_type, "mouseup") == 0)
    {
        event.type = VVV_EventType_MOUSEBUTTONUP;
    }
    else
    {
        vlog_error("Invalid event type: %s", event_type);
        return;
    }

    event.button = button;
    event.x = x;
    event.y = y;

    VVV_PushEvent(&event);
}

extern "C" SDL_DECLSPEC void SDLCALL simulate_mousemoveevent(int x, int y)
{
    VVV_Event event;
    SDL_zero(event);

    event.type = VVV_EventType_MOUSEMOTION;
    event.x = x;
    event.y = y;

    VVV_PushEvent(&event);
}

extern "C" SDL_DECLSPEC SDL_JoystickID SDLCALL simulate_gamepadadded(const char* name, Uint16 vendor_id, Uint16 product_id)
{
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);

    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.vendor_id = vendor_id;
    desc.product_id = product_id;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
    desc.name = name ? name : "L\xC3\x96VE Gamepad";

    SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    if (id == 0) return 0;

    SDL_Gamepad* pad = SDL_OpenGamepad(id);
    if (!pad) {
        SDL_DetachVirtualJoystick(id);
        return 0;
    }

    VVV_Event event;
    SDL_zero(event);
    event.type = VVV_EventType_GAMEPAD_ADDED;
    event.gamepad_id = id;
    VVV_PushEvent(&event);

    return id;
}

extern "C" SDL_DECLSPEC void SDLCALL simulate_gamepadremoved(SDL_JoystickID id)
{
    VVV_Event event;
    SDL_zero(event);
    event.type = VVV_EventType_GAMEPAD_REMOVED;
    event.gamepad_id = id;
    VVV_PushEvent(&event);

    SDL_DetachVirtualJoystick(id);
}

extern "C" SDL_DECLSPEC void SDLCALL simulate_gamepadbutton(SDL_JoystickID id, int button, bool down)
{
    std::map<SDL_JoystickID, SDL_Gamepad*>::iterator it = key.controllers.find(id);

    if (it != key.controllers.end()) {
        SDL_SetJoystickVirtualButton(SDL_GetGamepadJoystick(it->second), button, down);
    }

    VVV_Event event;
    SDL_zero(event);
    event.type = down ? VVV_EventType_GAMEPAD_BUTTON_DOWN : VVV_EventType_GAMEPAD_BUTTON_UP;
    event.gamepad_id = id;
    event.gbutton.button = (Uint8)button;
    VVV_PushEvent(&event);
}

extern "C" SDL_DECLSPEC void SDLCALL simulate_gamepadaxis(SDL_JoystickID id, int axis, float value)
{
    // convert love2d's -1 - 1 rangeto SDL's Sint16 (-32768, 32767)
    Sint16 svalue = (value < 0.0f) ? (Sint16)(value * 32768.0f) : (Sint16)(value * 32767.0f);

    std::map<SDL_JoystickID, SDL_Gamepad*>::iterator it = key.controllers.find(id);

    if (it != key.controllers.end()) {
        SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(it->second), axis, svalue);
    }

    VVV_Event event;
    SDL_zero(event);
    event.type = VVV_EventType_GAMEPAD_AXIS_MOTION;
    event.gamepad_id = id;
    event.gaxis.axis = (Uint8)axis;
    event.gaxis.value = svalue;
    VVV_PushEvent(&event);
}
