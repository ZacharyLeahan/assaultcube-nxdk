#include "map_rotation.h"
#include <SDL3/SDL.h>
#include <xodk/title/title.h>
#include <xodk/graphics/gpu.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "gpu_render.h"
#include "controllers.h"
#include "lan/lan.h"
#include "ambience.h"

extern const uint8_t shot_audio[] __asm__("_auto"), shot_end[] __asm__("_auto_end");
extern const uint8_t auto_reload[], auto_reload_end[];
extern const uint8_t usp[], usp_end[], pistol_reload[], pistol_reload_end[];
typedef struct { const uint8_t *start,*end; } Clip;
#define DECLARE_CLIP(n) extern const uint8_t n[], n##_end[]
DECLARE_CLIP(jump); DECLARE_CLIP(land); DECLARE_CLIP(pain1); DECLARE_CLIP(die1);
DECLARE_CLIP(footsteps); DECLARE_CLIP(crouch); DECLARE_CLIP(watersteps); DECLARE_CLIP(watercrouch);
DECLARE_CLIP(crouch_in); DECLARE_CLIP(crouch_out);
DECLARE_CLIP(change_gun);
DECLARE_CLIP(sub); DECLARE_CLIP(sub_reload);
DECLARE_CLIP(sniper); DECLARE_CLIP(sniper_reload);
DECLARE_CLIP(grenade_pull); DECLARE_CLIP(grenade_throw); DECLARE_CLIP(grenade_exp);
DECLARE_CLIP(grenade_bounce1); DECLARE_CLIP(grenade_bounce2);
DECLARE_CLIP(pistol_akreload); DECLARE_CLIP(tick9); DECLARE_CLIP(tick11);
DECLARE_CLIP(shotgun); DECLARE_CLIP(shotgun_reload);
DECLARE_CLIP(carbine); DECLARE_CLIP(carbine_reload);
DECLARE_CLIP(step);
DECLARE_CLIP(clip_empty);
DECLARE_CLIP(ric1); DECLARE_CLIP(ric2); DECLARE_CLIP(ric3); DECLARE_CLIP(waterimpact);
DECLARE_CLIP(pain2); DECLARE_CLIP(pain3); DECLARE_CLIP(pain4); DECLARE_CLIP(pain5);
DECLARE_CLIP(gib); DECLARE_CLIP(knife); DECLARE_CLIP(pain6); DECLARE_CLIP(die2);
DECLARE_CLIP(splash1); DECLARE_CLIP(splash2);
DECLARE_CLIP(pickup_ammo_clip); DECLARE_CLIP(pickup_health); DECLARE_CLIP(pickup_helmet); DECLARE_CLIP(pickup_armour);
#define CLIP(n) {n,n##_end}
static const Clip clips[] = {
    [RIFLE_SHOT]={shot_audio,shot_end}, [RIFLE_RELOAD]=CLIP(auto_reload),
    [SNIPER_SHOT]=CLIP(sniper), [SNIPER_RELOAD]=CLIP(sniper_reload),
    [SHOTGUN_SHOT]=CLIP(shotgun), [SHOTGUN_RELOAD]=CLIP(shotgun_reload),
    [CARBINE_SHOT]=CLIP(carbine), [CARBINE_RELOAD]=CLIP(carbine_reload),
    [SMG_SHOT]=CLIP(sub), [SMG_RELOAD]=CLIP(sub_reload),
    [KNIFE_SWING]=CLIP(knife), [GRENADE_PULL]=CLIP(grenade_pull), [GRENADE_THROW]=CLIP(grenade_throw),
    [GRENADE_BOUNCE1]=CLIP(grenade_bounce1), [GRENADE_BOUNCE2]=CLIP(grenade_bounce2), [GRENADE_EXPLODE]=CLIP(grenade_exp),
    [WEAPON_CHANGE]=CLIP(change_gun),
    [BULLET_AIR1]=CLIP(ric1), [BULLET_AIR2]=CLIP(ric2),
    [BULLET_IMPACT]=CLIP(ric3), [BULLET_WATER]=CLIP(waterimpact),
    [WATER_ENTER]=CLIP(splash2), [WATER_EXIT]=CLIP(splash1),
    [AKIMBO_RELOAD]=CLIP(pistol_akreload), [AKIMBO_PICKUP]=CLIP(tick9), [AKIMBO_END]=CLIP(tick11),
    [PISTOL_SHOT]=CLIP(usp), [PISTOL_RELOAD]=CLIP(pistol_reload),
    [PLAYER_JUMP]=CLIP(jump), [PLAYER_LAND]=CLIP(land),
    [SOFT_LAND]=CLIP(step),
    [FOOTSTEPS]=CLIP(footsteps), [CROUCH_STEPS]=CLIP(crouch),
    [WATER_STEPS]=CLIP(watersteps), [WATER_CROUCH_STEPS]=CLIP(watercrouch),
    [CROUCH_IN]=CLIP(crouch_in), [CROUCH_OUT]=CLIP(crouch_out),
    [PLAYER_PAIN]=CLIP(pain6), [PLAYER_DEATH]=CLIP(die1), [ALT_DEATH]=CLIP(die2),
    [BOT_PAIN1]=CLIP(pain1), [BOT_PAIN2]=CLIP(pain2), [BOT_PAIN3]=CLIP(pain3),
    [BOT_PAIN4]=CLIP(pain4), [BOT_PAIN5]=CLIP(pain5), [PICKUP_AMMO]=CLIP(pickup_ammo_clip),
    [PICKUP_HEALTH]=CLIP(pickup_health), [PICKUP_HELMET]=CLIP(pickup_helmet), [PICKUP_ARMOUR]=CLIP(pickup_armour)
};
static SDL_AudioStream *audio_device;
int platform_select_map(unsigned index) {
    if (active_map==index) return 1;
    unsigned previous=active_map;
    if (audio_device) SDL_LockAudioStream(audio_device);
    gpu_unload_map();
    active_map=index;
    ambience_reset();
    int loaded=gpu_load_map();
    if (!loaded) {
        gpu_unload_map();
        active_map=previous;
        if (!index || !gpu_load_map()) xodk_title_launch_dashboard(XODK_TITLE_DASHBOARD_PAGE_MAIN);
    }
    if (audio_device) SDL_UnlockAudioStream(audio_device);
    return loaded;
}

enum { LOCAL_GUN, BOT_GUN, MOVEMENT, PICKUP, PAIN, BOT_VOICE, STANCE, AIR, IMPACT, LOCAL_STEPS, BOT_STEPS, EMPTY_CLICK, GIB };
typedef struct { const int16_t *data; unsigned remaining; int left,right; MatchSound loop; unsigned started; MatchSound effect; } Voice;
static const int volume[]={96,96,48,70,64,96,85,96,96,40,40,96,96};
// A rifle sample lasts 626 ms with 120 ms between rounds. Reserve enough
// voices for both fighters to finish their bursts and begin a reload.
enum { SHOT_VOLUME=64, WEAPON_VOICES=8, LOCAL_WEAPONS=GIB+1, BOT_WEAPONS=LOCAL_WEAPONS+WEAPON_VOICES };
enum { ACTOR_SOUNDS=BOT_WEAPONS+WEAPON_VOICES, ACTOR_VOICES=4 };
static Voice voices[ACTOR_SOUNDS+ACTOR_VOICES];

static Voice *available_voice(unsigned first,unsigned count) {
    Voice *shortest=&voices[first];
    for (unsigned i=first;i<first+count;++i) {
        if (!voices[i].remaining) return &voices[i];
        if (voices[i].remaining<shortest->remaining) shortest=&voices[i];
    }
    return shortest;
}

static void set_footsteps(unsigned channel,MatchSound sound,unsigned now,int active) {
    Voice *v=&voices[channel];
    if (!active) { *v=(Voice){0}; return; }
    if (sound==v->loop) return;
    if (sound==SILENT) {
        if (now-v->started>=200) *v=(Voice){0};
        return;
    }
    const Clip *clip=&clips[sound];
    unsigned len=((uintptr_t)clip->end-(uintptr_t)clip->start)/2;
    unsigned offset=((now*2654435761u>>12)%500)*len/500;
    *v=(Voice){(const int16_t *)clip->start+offset,len-offset,volume[channel],volume[channel],sound,now};
}
static int low_pitch;
static void mix_world(int (*mix)[2],unsigned count) {
    ambience_mix(mix,count);
    for (unsigned i=0;i<sizeof(voices)/sizeof(voices[0]);++i) {
        Voice *v=&voices[i];
        for (unsigned j=0;j<count && (v->remaining || v->loop);) {
            if (!v->remaining) {
                const Clip *clip=&clips[v->loop];
                v->data=(const int16_t *)clip->start;
                v->remaining=((uintptr_t)clip->end-(uintptr_t)clip->start)/2;
            }
            unsigned n=v->remaining<count-j ? v->remaining : count-j;
            for (unsigned k=0;k<n;++k,++j) {
                mix[j][0]+=v->data[k]*v->left;
                mix[j][1]+=v->data[k]*v->right;
            }
            v->data+=n; v->remaining-=n;
        }
    }
}
static void mix_audio(void *unused, Uint8 *out, int len) {
    (void)unused;
    int16_t *stereo=(int16_t *)out;
    static int history[2][2];
    static unsigned fraction;
    for (int frames=len/4;frames>0;) {
        int mix[256][2]={{0}};
        unsigned count=frames>256 ? 256 : (unsigned)frames;
        if(low_pitch) {
            // Resample all active world sounds together at the stock 0.65 pitch.
            int source[167][2]={{0}};
            mix_world(source,(fraction+13*count)/20);
            unsigned pos=0;
            for(unsigned j=0;j<count;++j) {
                fraction+=13;
                if(fraction>=20) {
                    fraction-=20;
                    memcpy(history[0],history[1],sizeof(history[0]));
                    memcpy(history[1],source[pos++],sizeof(history[1]));
                }
                for(unsigned ch=0;ch<2;++ch)
                    mix[j][ch]=history[0][ch]+(history[1][ch]-history[0][ch])/20*(int)fraction;
            }
            ambience_listener_mix(mix,count);
        } else {
            mix_world(mix,count);
            memcpy(history[0],mix[count-1],sizeof(history[0]));
            memcpy(history[1],history[0],sizeof(history[1]));
            fraction=0;
        }
        for (unsigned j=0;j<count;++j) for (int ch=0;ch<2;++ch) {
            int sample=mix[j][ch]/128;
            *stereo++=sample<-32768 ? -32768 : sample>32767 ? 32767 : sample;
        }
        frames-=count;
    }
}
static void spatial_gain(const MatchView *v,MatchPoint pos,float *left,float *right) {
    float dx=pos.x-v->camera.x,dy=pos.y-v->camera.y,dz=pos.z-v->camera.z;
    float distance=sqrtf(dx*dx+dy*dy+dz*dz);
    float pan=(dy*cosf(v->camera_yaw)-dx*sinf(v->camera_yaw))/fmaxf(.001f,distance);
    pan=fmaxf(-1,fminf(1,pan));
    float gain=4/fmaxf(4,distance);
    *left=gain*sqrtf(.5f*(1-pan)); *right=gain*sqrtf(.5f*(1+pan));
}
static float actor_fade(MatchSound sound,float distance) {
    int radius=0;
    switch(sound) {
    case SOFT_LAND:case PLAYER_LAND:radius=24;break;
    case CROUCH_IN:case CROUCH_OUT:radius=14;break;
    case FOOTSTEPS:case WATER_STEPS:radius=20;break;
    case CROUCH_STEPS:case WATER_CROUCH_STEPS:radius=10;break;
    default:break;
    }
    return radius?fmaxf(0,1-distance/radius):1.f;
}
static int actor_volume(MatchSound sound) {
    switch(sound) {
    case PLAYER_JUMP:return 80;
    case SOFT_LAND:return 90;
    case PLAYER_LAND:return 95;
    case CROUCH_IN:return 85;
    case CROUCH_OUT:return 75;
    default:return 100;
    }
}
static void update_audio(const MatchView *v,MatchSound gun) {
    if (!audio_device) return;
    const MatchSound effects[]={gun,v->bot_sound,v->movement_sound,v->pickup_sound,v->pain_sound,v->bot_voice,v->stance_sound,v->air.sound,v->impact.sound};
    SDL_LockAudioStream(audio_device);
    low_pitch=v->underwater_audio || v->ear_ringing;
    ambience_listener(v->underwater_audio,v->ear_ringing);
    ambience_update(v->camera.x,v->camera.y,v->camera.z,v->camera_yaw);
    if (v->gib_sound) {
        float left,right;
        spatial_gain(v,v->gib_origin,&left,&right);
        voices[GIB]=(Voice){(const int16_t *)gib,((uintptr_t)gib_end-(uintptr_t)gib)/2,
                            (int)(volume[GIB]*left),(int)(volume[GIB]*right)};
    }
    if (v->empty_click)
        voices[EMPTY_CLICK]=(Voice){(const int16_t *)clip_empty,
            ((uintptr_t)clip_empty_end-(uintptr_t)clip_empty)/2,volume[EMPTY_CLICK],volume[EMPTY_CLICK]};
    for (unsigned i=0;i<sizeof(effects)/sizeof(effects[0]);++i) {
        if (effects[i]==SILENT) continue;
        const Clip *clip=&clips[effects[i]];
        int gain=volume[i];
        Voice *voice=&voices[i];
        if (effects[i]==RIFLE_SHOT || effects[i]==PISTOL_SHOT || effects[i]==SMG_SHOT || effects[i]==CARBINE_SHOT || effects[i]==SNIPER_SHOT || effects[i]==SHOTGUN_SHOT) {
            voice=available_voice(i==LOCAL_GUN?LOCAL_WEAPONS:BOT_WEAPONS,WEAPON_VOICES);
            gain=SHOT_VOLUME;
        }
        *voice=(Voice){(const int16_t *)clip->start,
            ((uintptr_t)clip->end-(uintptr_t)clip->start)/sizeof(int16_t),gain,gain};
    }
    static MatchPoint origin[2];
    if (v->air.sound) origin[0]=v->air.pos;
    if (v->impact.sound) origin[1]=v->impact.pos;
    for (unsigned i=AIR;i<=IMPACT;++i) if (voices[i].remaining) {
        float left,right;
        spatial_gain(v,origin[i-AIR],&left,&right);
        voices[i].left=(int)(volume[i]*left+.5f); voices[i].right=(int)(volume[i]*right+.5f);
    }
    set_footsteps(LOCAL_STEPS,v->footsteps,v->elapsed_ms,v->phase==PLAYING && !v->respawning);
    set_footsteps(BOT_STEPS,v->bot_footsteps,v->elapsed_ms,v->phase==PLAYING && v->bot_alive);
    float left,right;
    spatial_gain(v,(MatchPoint){v->tx,v->ty,v->bot_floor+PLAYER_EYE_HEIGHT},&left,&right);
    voices[BOT_GUN].left=(int)(volume[BOT_GUN]*left+.5f);
    voices[BOT_GUN].right=(int)(volume[BOT_GUN]*right+.5f);
    for (unsigned i=BOT_WEAPONS;i<BOT_WEAPONS+WEAPON_VOICES;++i) if (voices[i].remaining) {
        voices[i].left=(int)(SHOT_VOLUME*left+.5f);
        voices[i].right=(int)(SHOT_VOLUME*right+.5f);
    }
    voices[BOT_VOICE].left=(int)(volume[BOT_VOICE]*left+.5f);
    voices[BOT_VOICE].right=(int)(volume[BOT_VOICE]*right+.5f);
    float dist=hypotf(hypotf(v->tx-v->camera.x,v->ty-v->camera.y),v->bot_floor+v->bot_height-v->camera.z);
    float gain=volume[BOT_STEPS]*actor_fade(voices[BOT_STEPS].loop,dist);
    voices[BOT_STEPS].left=(int)(gain*left+.5f);
    voices[BOT_STEPS].right=(int)(gain*right+.5f);
    for(unsigned i=0;i<v->actor_effect_count;++i) {
        MatchSound sound=v->actor_effects[i];
        if(!actor_fade(sound,dist)) continue;
        const Clip *clip=&clips[sound];
        Voice *voice=available_voice(ACTOR_SOUNDS,ACTOR_VOICES);
        *voice=(Voice){.data=(const int16_t *)clip->start,
            .remaining=((uintptr_t)clip->end-(uintptr_t)clip->start)/2,.effect=sound};
    }
    for(unsigned i=ACTOR_SOUNDS;i<ACTOR_SOUNDS+ACTOR_VOICES;++i) if(voices[i].remaining) {
        gain=actor_volume(voices[i].effect)*actor_fade(voices[i].effect,dist);
        voices[i].left=(int)(gain*left+.5f);voices[i].right=(int)(gain*right+.5f);
    }
    SDL_UnlockAudioStream(audio_device);
}

static float axis(SDL_Gamepad *pad, SDL_GamepadAxis a) {
    float v = SDL_GetGamepadAxis(pad,a)/32768.f;
    return fabsf(v) < .18f ? 0 : copysignf((fabsf(v)-.18f)/.82f,v);
}

static void read_movement(SDL_Gamepad *pad, float *forward, float *side) {
    float x=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX)/32768.f;
    float y=-SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY)/32768.f;
    float radius=hypotf(x,y);
    if(radius<=.18f) return;
    // Full stick travel reaches the two independent movement keys used by stock.
    float scale=(fminf(1,radius)-.18f)/(.82f*fmaxf(fabsf(x),fabsf(y)));
    *forward+=y*scale;
    *side+=x*scale;
}

// A circular deadzone lets small diagonal aim corrections follow the stick direction.
static void read_aim(SDL_Gamepad *pad, float *turn, float *look) {
    float x=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHTX)/32768.f;
    float y=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHTY)/32768.f;
    float magnitude=sqrtf(x*x+y*y);
    const float deadzone=.10f;
    if (magnitude<=deadzone) return;
    float travel=(fminf(1,magnitude)-deadzone)/(1-deadzone);
    // Keep the onset responsive and give fine corrections more stick travel.
    float scale=travel*(.45f+.55f*travel)/magnitude;
    *turn+=x*scale;
    *look-=y*scale;
}

static void feed_audio(void *userdata,SDL_AudioStream *stream,int needed,int total) {
    (void)total;
    int16_t buffer[256*2];
    while (needed>=4) {
        int bytes=needed>(int)sizeof(buffer)?(int)sizeof(buffer):needed&~3;
        mix_audio(userdata,(Uint8 *)buffer,bytes);
        if (!SDL_PutAudioStreamData(stream,buffer,bytes)) break;
        needed-=bytes;
    }
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD)) return 1;
    SDL_DisplayMode mode;
    SDL_DisplayID display=SDL_GetPrimaryDisplay();
    if (!SDL_GetClosestFullscreenDisplayMode(display,1280,720,60,false,&mode)) {
        const SDL_DisplayMode *current=SDL_GetCurrentDisplayMode(display);
        if (!current) return 1;
        mode=*current;
    }
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,8);
    SDL_Window *window=SDL_CreateWindow("AssaultCube",mode.w,mode.h,SDL_WINDOW_OPENGL);
    if (!window || !SDL_SetWindowFullscreenMode(window,&mode) || !SDL_GL_CreateContext(window)) return 1;
    SDL_GL_SetSwapInterval(1);
    if (!gpu_init(mode.w,mode.h)) return 1;
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES,"256");
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_AudioSpec spec={.format=SDL_AUDIO_S16LE,.channels=2,.freq=48000};
        audio_device=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,feed_audio,NULL);
        if (audio_device) SDL_ResumeAudioStreamDevice(audio_device);
    }
    Pad pads[PAD_COUNT] = {0};
    unsigned last = SDL_GetTicks();
    unsigned sample_start = last, frames = 0, fps10 = 0;
    unsigned previous_vblank=xodk_gpu_get_vertical_blank_count();
    unsigned refreshes=1;
    unsigned refresh_hz=mode.refresh_rate<55 ? 50 : 60;
    float refresh_period=1.f/refresh_hz;
    MatchView view = {0};
    gpu_trace_init();
    match_prepare();
    lan_init();
    match_view(&view);
    SystemMenu system={MENU_CLOSED,0};
    enum { UP=1, DOWN=2, ACCEPT=4, CANCEL=8 };
    unsigned previous_buttons=0;
    int releasing=0,audio_paused=0;
    for (;;) {
        gpu_begin_input(refresh_hz,view.respawning || view.respawn_work_pending,view.bot_shot_pending);
        SDL_PumpEvents();
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
        refresh_pads(pads);
        unsigned now = SDL_GetTicks(), elapsed = now-last;
        last = now;
        lan_poll(now);
        if (now-sample_start >= 2000) {
            fps10 = (frames*10000u + (now-sample_start)/2)/(now-sample_start);
            sample_start = now;
            frames = 0;
        }
        float move = 0, strafe = 0, turn = 0, look = 0;
        int classic=0, tuned=0;
        unsigned buttons=0;
        int scope=0, jump=0, crouch=0, showmap=0;
        int grenade_select=0, knife_select=0, lan_knife=0, swap = 0, fire = 0, refill = 0, start = 0, connected = 0;
        for (int i = 0; i < PAD_COUNT; ++i) if (pads[i].handle) {
            Pad *pad = &pads[i];
            SDL_Gamepad *p = pad->handle;
            ++connected;
            read_movement(p,&move,&strafe);
            read_aim(p,&turn,&look);
            jump |= SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_SOUTH);
            crouch |= SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_EAST);
            showmap |= SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_BACK);
            int rt = axis(p,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > .25f;
            fire |= rt;
            scope |= axis(p,SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > .25f;
            int x = SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_WEST);
            refill |= x && !pad->previous_reload;
            pad->previous_reload = x;
            int y = SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_NORTH);
            int down=SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_DPAD_DOWN);
            if (down) buttons|=DOWN;
            int up=SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_DPAD_UP);
            if (up) buttons|=UP;
            int melee=SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_RIGHT_STICK);
            lan_knife |= melee && !pad->previous_melee;
            pad->previous_melee=melee;
            knife_select |= down && !pad->previous_knife;
            pad->previous_knife=down;
            int menu = SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_START);
            classic |= SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_DPAD_LEFT);
            int right=SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            tuned|=right;grenade_select|=right && !pad->previous_grenade;pad->previous_grenade=right;
            swap |= y && !pad->previous_swap;
            start |= menu && !pad->previous_start;
            pad->previous_swap = y;
            pad->previous_start = menu;
            int reset = rt && axis(p,SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > .5f &&
                     SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_BACK) &&
                     SDL_GetGamepadButton(p,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
            pad->reset_ms = reset ? pad->reset_ms+elapsed : 0;
            if (pad->reset_ms >= 1000) xodk_title_reboot();
        }
        if (jump) buttons|=ACCEPT;
        if (crouch) buttons|=CANCEL;
        unsigned pressed=buttons & ~previous_buttons;
        previous_buttons=buttons;
        int paused=system.choice!=MENU_CLOSED;
        int browser_input=lan_browser_active();
        if (browser_input) {
            if (pressed&CANCEL) lan_browser_close();
            else if (pressed&UP) lan_browser_move(-1);
            else if (pressed&DOWN) lan_browser_move(1);
            else if (pressed&ACCEPT) lan_browser_join();
            releasing=1;
        } else if (!paused && view.phase==READY && !lan_connected() && (pressed&ACCEPT)) {
            lan_browser_open();
            browser_input=1;
        } else if (!paused && ((pressed&UP) || (start && view.phase==PLAYING))) {
            system=(SystemMenu){MENU_RESUME,0};
        } else if (paused) {
            if ((pressed&CANCEL) || start) {
                if (system.confirming) system.confirming=0;
                else system.choice=MENU_CLOSED;
            } else if (pressed&ACCEPT) {
                if (system.choice==MENU_RESUME) system.choice=MENU_CLOSED;
                else if (!system.confirming) system.confirming=1;
                else {
                    switch (system.choice) {
                    case MENU_DASHBOARD: xodk_title_launch_dashboard(XODK_TITLE_DASHBOARD_PAGE_MAIN); xodk_title_reboot(); break;
                    case MENU_RESTART: xodk_title_reboot(); break;
                    case MENU_SHUTDOWN: xodk_title_power_off(); break;
                    default: break;
                    }
                }
            } else if (!system.confirming) {
                if ((pressed&UP) && system.choice>MENU_RESUME) --system.choice;
                if ((pressed&DOWN) && system.choice<MENU_SHUTDOWN) ++system.choice;
            }
            if (system.choice==MENU_CLOSED) releasing=1;
        }
        int network=lan_connected(),menu_input=browser_input || paused || system.choice!=MENU_CLOSED;
        int pause_audio=system.choice!=MENU_CLOSED && !network;
        if(audio_device && pause_audio!=audio_paused) {
            if (pause_audio) SDL_PauseAudioStreamDevice(audio_device);
            else SDL_ResumeAudioStreamDevice(audio_device);
            audio_paused=pause_audio;
        }
        if (releasing && !buttons && !fire) releasing=0;
        MatchInput input = {
            .move = fmaxf(-1,fminf(1,move)), .strafe = fmaxf(-1,fminf(1,strafe)), .turn = turn, .look = look,
            .scope = scope, .fire = fire, .refill = refill, .swap = swap, .knife_select=knife_select, .grenade_select=grenade_select, .start = start,
            .assist_choice=tuned-classic, .jump=jump, .crouch=crouch, .showmap=showmap, .scores=classic
        };
        int aimed=0;
        MatchSound effect=SILENT;
        if(network) {
            if(input.knife_select && !releasing && !menu_input) lan_toggle_primary(now);
            input.knife_select=lan_knife;
            input.start=0;
        }
        if (network || !menu_input) {
            // Other players and grenade fuses stay live in the multiplayer menu.
            if (menu_input || releasing) input=(MatchInput){0};
            match_update(&input, elapsed, refreshes*refresh_period);
            match_view(&view);
            aimed=match_targeted(&view);
            effect=match_attack(&input);
            match_view(&view);
            update_audio(&view,effect);
            if(network) lan_send_sounds(&view);
        }
        if (network) lan_send(&view,&input,effect,now);
        unsigned vblank=gpu_present(&view, &input, aimed, fps10, connected,&system);
        refreshes=vblank-previous_vblank;
        previous_vblank=vblank;
        ++frames;
    }
}
