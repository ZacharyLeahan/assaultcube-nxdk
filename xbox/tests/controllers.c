#define SDL_MAIN_HANDLED
#include "../controllers.h"
#include <assert.h>
#include <stdio.h>

static void poll(Pad pads[PAD_COUNT]) {
    SDL_PumpEvents();
    SDL_FlushEvents(SDL_EVENT_FIRST,SDL_EVENT_LAST);
    refresh_pads(pads);
}

static Pad *find(Pad pads[PAD_COUNT], SDL_JoystickID id) {
    for (int i = 0; i < PAD_COUNT; ++i)
        if (pads[i].handle && pads[i].id == id) return &pads[i];
    return NULL;
}

static SDL_JoystickID attach(void) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes=SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
    SDL_JoystickID id=SDL_AttachVirtualJoystick(&desc);
    assert(id);
    return id;
}

int main(void) {
    assert(SDL_Init(SDL_INIT_GAMEPAD));
    int count;
    SDL_JoystickID *ids=SDL_GetGamepads(&count);
    assert(ids);
    SDL_free(ids);
    if (count > PAD_COUNT-2) {
        puts("Two free controller slots are required for the virtual swap test.");
        SDL_Quit();
        return 77;
    }
    Pad pads[PAD_COUNT] = {0};
    poll(pads);
    SDL_JoystickID removed=attach(), other=attach();
    poll(pads);
    Pad *old = find(pads,removed);
    assert(old && find(pads,other));
    SDL_Gamepad *retained = find(pads,other)->handle;
    old->previous_start = old->previous_swap = old->previous_reload = 1;
    old->reset_ms = 900;
    assert(SDL_DetachVirtualJoystick(removed));
    // Simulate an entire swap between two game frames, with the other pad still attached.
    SDL_JoystickID fresh=attach();
    poll(pads);
    assert(!find(pads,removed) && find(pads,other)->handle == retained);
    Pad *pad = find(pads,fresh);
    assert(pad && !pad->previous_start && !pad->previous_swap && !pad->previous_reload && !pad->reset_ms);
    SDL_Joystick *joystick = SDL_GetGamepadJoystick(pad->handle);
    assert(SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_START, true));
    poll(pads);
    assert(SDL_GetGamepadButton(pad->handle,SDL_GAMEPAD_BUTTON_START));
    assert(!SDL_GetGamepadButton(retained,SDL_GAMEPAD_BUTTON_START));
    assert(SDL_DetachVirtualJoystick(fresh));
    poll(pads);
    assert(!find(pads,fresh) && find(pads,other)->handle == retained);
    for (int i = 0; i < PAD_COUNT; ++i)
        if (pads[i].handle) SDL_CloseGamepad(pads[i].handle);
    SDL_Quit();
    puts("Passed late attach, device reindexing, swap, replacement input and removal.");
}
