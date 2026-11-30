#include "controllers.h"

void refresh_pads(Pad pads[PAD_COUNT]) {
    // Device indices can change during a swap. Instance IDs follow the attachment.
    int count=0;
    SDL_JoystickID *ids=SDL_GetGamepads(&count);
    if (!ids) return;
    for (int slot = 0; slot < PAD_COUNT; ++slot) {
        Pad *pad = &pads[slot];
        if (!pad->handle) continue;
        int i = 0;
        while (i < count && ids[i] != pad->id) ++i;
        if (i == count || !SDL_GamepadConnected(pad->handle)) {
            SDL_CloseGamepad(pad->handle);
            *pad = (Pad){0};
        }
    }
    for (int i = 0; i < count; ++i) {
        if (SDL_GetGamepadFromID(ids[i])) continue;
        for (int slot = 0; slot < PAD_COUNT; ++slot) {
            if (pads[slot].handle) continue;
            pads[slot].handle = SDL_OpenGamepad(ids[i]);
            if (pads[slot].handle) pads[slot].id = ids[i];
            break;
        }
    }
    SDL_free(ids);
}
