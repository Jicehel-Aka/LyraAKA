// Les Ruines de Lyra (seldon39) pour Gamebuino AKA : couche matérielle seule.
// Le jeu (components/lyra) est repris sans modification de la version META 3.3.
#include "gb_core.h"
#include "gb_graphics.h"
#include "gb_audio_player.h"
#include "gb_ll_audio.h"
#include "gb_ll_common.h"
#include "core/input.h"
#include "aka_runtime/aka_runtime.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include "App.h"      // en dernier : ses macros entrent en conflit avec celles d'ESP-IDF

gb_core g_core;
gb_graphics gfx;   // global : utilisé par aka_runtime
static L::App app;
static L::Synth synth;

// ---------- son : le synthé calcule à 16000 Hz, rééchantillonné vers la sortie AKA ----------
class LyraTrack : public gb_audio_track_base {
public:
    volatile bool muted = false;           // menu système ouvert
private:
    uint32_t acc = 0;
    int32_t cur = 0;
public:
    int play_callback(int16_t* out, uint16_t n) override {
        for (int i = 0; i < n; i++) {
            acc += 16000;
            while (acc >= GB_AUDIO_SAMPLE_RATE) {
                acc -= GB_AUDIO_SAMPLE_RATE;
                int s = synth.sample();
                int v = synth.volume;
                s = ((s * v) >> 2) * 32;
                cur = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
            }
            out[i] = muted ? 0 : (int16_t)cur;
        }
        return 0;
    }
    void stop_playing() override {}
    bool is_playing() override { return true; }
};
static gb_audio_player player;
static LyraTrack track;

// Même cœur que app_main et priorité supérieure : le synthé voit le jeu comme
// sous l'interruption audio de la META.
static void audioTask(void*) {
    for (;;) { player.pool(); vTaskDelay(pdMS_TO_TICKS(4)); }
}
static void onVolume(uint8_t music, uint8_t) {
    player.set_master_volume(music >= 100 ? 255 : music * 255 / 100);
}

// ---------- image : 160x128 (colonnes, RGB565 inversé) vers 300x240 centré ----------
constexpr int DW = 300, DH = 240, OX = (320 - DW) / 2;
static uint16_t strip[64 + 8 * L::SH];         // marge : le rendu déborde au-dessus d'une colonne
static uint8_t mapY[DH];

// Chaque bande de 8 colonnes est agrandie dès qu'elle est calculée : pas d'image intermédiaire.
static void render() {
    int dx = 0;
    for (int k = 0; k < L::SW / 8; k++) {
        app.strip(k, strip + 64);
        for (; dx < DW && dx * L::SW / DW < (k + 1) * 8; dx++) {
            const uint16_t* col = strip + 64 + (dx * L::SW / DW - k * 8) * L::SH;
            for (int y = 0; y < DH; y++) {
                uint16_t c = __builtin_bswap16(col[mapY[y]]);            // RGB565
                gfx.drawPixel(OX + dx, y,                                // AKA : rouge en poids faible
                              (uint16_t)((c >> 11) | (c & 0x07E0) | (c << 11)));
            }
        }
    }
}

// ---------- boutons : bits du jeu = bas, gauche, droite, haut, A, B ----------
static uint8_t gameKeys(const Keys& k) {
    const int DEAD = JOYX_MID / 2;
    bool l = k.left  || k.joxx < JOYX_MID - DEAD;
    bool r = k.right || k.joxx > JOYX_MID + DEAD;
    bool u = k.up    || k.joxy > JOYX_MID + DEAD;
    bool d = k.down  || k.joxy < JOYX_MID - DEAD;
    return d | l << 1 | r << 2 | u << 3 | k.A << 4 | k.B << 5;          // RUN éteint la console : non utilisé
}

// Entrée « Options du jeu » du menu système : ouvre l'écran de pause du jeu
// (duels rapides, écran titre) à la fermeture du menu.
static bool wantGameMenu = false;
static void onGameMenu() { wantGameMenu = true; }

// ---------- sauvegarde ----------
static char savePath[96];
static bool loadSave(L::SaveData& d) {
    FILE* f = fopen(savePath, "rb");
    if (!f) return false;
    bool ok = fread(&d, 1, sizeof d, f) == sizeof d;
    fclose(f);
    return ok;
}
static void writeSave(const L::SaveData& d) {
    FILE* f = fopen(savePath, "wb");
    if (!f) return;
    fwrite(&d, 1, sizeof d, f);
    fclose(f);
}

extern "C" void app_main(void) {
    g_core.init();
    input_init();
    akaRuntime.begin("Lyra");
    akaRuntime.setCredits("Les Ruines de Lyra", "seldon39 (version 3.3 : Claude)",
                          "Code MIT ; dessins, recit, musiques reserves",
                          "github.com/seldon39/LesRuinesDeLyra");
    static const char* const kControls[] = {"CTRL_MOVE", "CTRL_A", "CTRL_B", "CTRL_PAUSE", nullptr};
    akaRuntime.setControlsKeys(kControls);
    akaRuntime.setVolumeChangedCallback(onVolume);
    akaRuntime.setGameMenuCallback(onGameMenu);
    snprintf(savePath, sizeof savePath, "%s/PARTIE.SAV", akaRuntime.gamePath());

    for (int y = 0; y < DH; y++) mapY[y] = y * L::SH / DH;

    L::SaveData d;
    bool ok = loadSave(d);
    synth.init();
    app.boot(&synth, ok ? &d : 0, esp_random());

    onVolume(akaRuntime.getMusicVolume(), 0);
    player.add_track(&track);
    xTaskCreatePinnedToCore(audioTask, "lyraAudio", 4096, nullptr, 5, nullptr, xPortGetCoreID());

    int64_t next = esp_timer_get_time();
    bool menuWasOpen = false, waitRelease = false;
    for (;;) {
        // 25 images par seconde
        next += 40000;
        int64_t wait = next - esp_timer_get_time();
        if (wait < 1000) { next = esp_timer_get_time(); wait = 1000; }
        vTaskDelay(pdMS_TO_TICKS(wait / 1000));

        Keys keys;
        input_poll(keys);
        if (!akaRuntime.update(keys)) { track.muted = true; menuWasOpen = true; continue; }
        if (menuWasOpen) { menuWasOpen = false; waitRelease = true; track.muted = false; gfx.clear(0); }

        uint8_t bits = gameKeys(keys);
        // le A ou B qui ferme le menu système ne doit pas agir dans le jeu
        if (waitRelease) { if (bits & 0x30) bits &= ~0x30; else waitRelease = false; }
        if (wantGameMenu) { wantGameMenu = false; bits |= 1 << 6; }
        app.frame(bits);
        render();
        gfx.update();

        if (app.saveReq) { app.saveReq = false; writeSave(app.sv); }
        if (app.quitReq) { app.quitReq = false; akaRuntime.returnToLoader(); }
    }
}
