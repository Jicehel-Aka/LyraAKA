// Les Ruines de Lyra (seldon39) sur PC (Windows, Linux) : même code de jeu que l'AKA.
#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <string>
#include "App.h"

static L::App app;
static L::Synth synth;
static std::string savePath;

static bool loadSave(L::SaveData& d) {
    FILE* f = fopen(savePath.c_str(), "rb");
    if (!f) return false;
    bool ok = fread(&d, 1, sizeof d, f) == sizeof d;
    fclose(f);
    return ok;
}
static void writeSave(const L::SaveData& d) {
    FILE* f = fopen(savePath.c_str(), "wb");
    if (!f) return;
    fwrite(&d, 1, sizeof d, f);
    fclose(f);
}

// bits du jeu : bas, gauche, droite, haut, A, B, pause
static uint8_t readKeys(SDL_GameController* pad) {
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    bool d = k[SDL_SCANCODE_DOWN], l = k[SDL_SCANCODE_LEFT];
    bool r = k[SDL_SCANCODE_RIGHT], u = k[SDL_SCANCODE_UP];
    bool a = k[SDL_SCANCODE_X] || k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_RETURN];
    bool b = k[SDL_SCANCODE_C] || k[SDL_SCANCODE_BACKSPACE];
    bool p = k[SDL_SCANCODE_ESCAPE] || k[SDL_SCANCODE_P];
    if (pad) {
        auto btn = [&](SDL_GameControllerButton n) { return SDL_GameControllerGetButton(pad, n) != 0; };
        int x = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
        int y = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
        d |= btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || y > 16000;
        u |= btn(SDL_CONTROLLER_BUTTON_DPAD_UP) || y < -16000;
        l |= btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || x < -16000;
        r |= btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || x > 16000;
        a |= btn(SDL_CONTROLLER_BUTTON_A);
        b |= btn(SDL_CONTROLLER_BUTTON_B);
        p |= btn(SDL_CONTROLLER_BUTTON_START);
    }
    return d | l << 1 | r << 2 | u << 3 | a << 4 | b << 5 | p << 6;
}

int main(int argc, char** argv) {
    // --capture fichier.bmp : joue 100 images sans entrée, enregistre la dernière et quitte (tests)
    const char* capture = (argc > 2 && !strcmp(argv[1], "--capture")) ? argv[2] : nullptr;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL : %s\n", SDL_GetError());
        return 1;
    }
    SDL_InitSubSystem(SDL_INIT_AUDIO);             // sans carte son, le jeu tourne quand même
    SDL_Window* win = SDL_CreateWindow("Les Ruines de Lyra", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, L::SW * 5, L::SH * 5, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, 0);
    if (!win || !ren) { fprintf(stderr, "SDL : %s\n", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(ren, L::SW, L::SH);
    SDL_Texture* tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING, L::SW, L::SH);

    // son envoyé depuis la boucle principale : le synthé n'a qu'un seul fil
    SDL_AudioSpec want = {};
    want.freq = 16000; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 512;
    SDL_AudioDeviceID audio = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    if (audio) SDL_PauseAudioDevice(audio, 0);

    SDL_GameController* pad = nullptr;
    char* dir = SDL_GetPrefPath("LyraAKA", "LesRuinesDeLyra");
    savePath = std::string(dir ? dir : "") + "PARTIE.SAV";
    SDL_free(dir);

    L::SaveData d;
    bool ok = !capture && loadSave(d);
    synth.init();
    app.boot(&synth, ok ? &d : 0, (uint32_t)SDL_GetPerformanceCounter());

    static uint16_t frame[L::SW * L::SH], strip[64 + 8 * L::SH];
    Uint32 next = SDL_GetTicks();
    bool run = true;
    for (int n = 0; run; n++) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) run = false;
            if (e.type == SDL_CONTROLLERDEVICEADDED && !pad) pad = SDL_GameControllerOpen(e.cdevice.which);
            if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad &&
                e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))) {
                SDL_GameControllerClose(pad); pad = nullptr;
            }
            if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_F11)
                SDL_SetWindowFullscreen(win, (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP)
                                                 ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
        }

        if (audio) app.lag = (uint8_t)(SDL_GetQueuedAudioSize(audio) / 2 * 75 / 16000);
        app.frame(readKeys(pad));

        for (int k = 0; k < L::SW / 8; k++) {
            app.strip(k, strip + 64);
            for (int x = 0; x < 8; x++)
                for (int y = 0; y < L::SH; y++)
                    frame[y * L::SW + k * 8 + x] = __builtin_bswap16(strip[64 + x * L::SH + y]);
        }
        SDL_UpdateTexture(tex, nullptr, frame, L::SW * 2);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, nullptr, nullptr);
        SDL_RenderPresent(ren);

        if (audio) {                               // garde environ 3 images de son d'avance
            int16_t buf[1920];
            int need = 1920 - (int)(SDL_GetQueuedAudioSize(audio) / 2);
            for (int i = 0; i < need; i++) {
                int s = ((synth.sample() * synth.volume) >> 2) * 32;
                buf[i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
            }
            if (need > 0) SDL_QueueAudio(audio, buf, need * 2);
        }

        if (!capture && app.saveReq) writeSave(app.sv);
        app.saveReq = false;
        if (app.quitReq) run = false;
        if (capture && n == 100) {
            SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom(frame, L::SW, L::SH, 16, L::SW * 2, SDL_PIXELFORMAT_RGB565);
            SDL_SaveBMP(s, capture);
            SDL_FreeSurface(s);
            run = false;
        }

        next += 40;                                // 25 images par seconde
        Sint32 wait = (Sint32)(next - SDL_GetTicks());
        if (wait > 0) SDL_Delay(wait); else next = SDL_GetTicks();
    }
    SDL_Quit();
    return 0;
}
