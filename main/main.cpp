// VOUIVRE pour Gamebuino AKA : couche matérielle seule.
// Jeu : version META 1.1, moteur porté en 320x240 (components/vouivre), rendu sur les deux cœurs.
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
#include "freertos/semphr.h"
#include "Game.h"

gb_core g_core;
gb_graphics gfx;   // global : utilisé par aka_runtime
static V::Game game;
static V::Synth synth;
static V::Engine engine2;                  // copie du moteur pour le second cœur

// ---------- son : le synthé calcule à 16000 Hz, rééchantillonné vers la sortie AKA ----------
class GameTrack : public gb_audio_track_base {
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
                s = ((s * v) >> 2) * 64;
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
static GameTrack track;

// Même cœur que app_main et priorité supérieure : le synthé voit le jeu comme
// sous l'interruption audio de la META.
static void audioTask(void*) {
    for (;;) { player.pool(); vTaskDelay(pdMS_TO_TICKS(4)); }
}
static void onVolume(uint8_t music, uint8_t) {
    player.set_master_volume(music >= 100 ? 255 : music * 255 / 100);
}

// ---------- image : 320x240 natif, une moitié d'écran par cœur ----------
static uint16_t bufs[2][384 + 8 * V::SH];      // marge : le rendu déborde au-dessus d'une colonne
static TaskHandle_t renderHandle;
static SemaphoreHandle_t renderDone;

static void renderHalf(int half, V::Engine& eng) {
    uint16_t* b = bufs[half] + 384;
    for (int k = half * 20; k < half * 20 + 20; k++) {
        game.strip(k, b, eng);
        for (int x = 0; x < 8; x++) {
            const uint16_t* col = b + x * V::SH;
            for (int y = 0; y < V::SH; y++) {
                uint16_t c = __builtin_bswap16(col[y]);                  // RGB565
                gfx.drawPixel(k * 8 + x, y,                              // AKA : rouge en poids faible
                              (uint16_t)((c >> 11) | (c & 0x07E0) | (c << 11)));
            }
        }
    }
}
static void renderTask(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        renderHalf(1, engine2);
        xSemaphoreGive(renderDone);
    }
}
static void render() {
    game.hudPrep();
    memcpy((void*)&engine2, (const void*)&game.e, sizeof engine2);
    xTaskNotifyGive(renderHandle);
    renderHalf(0, game.e);
    xSemaphoreTake(renderDone, portMAX_DELAY);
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
static bool loadSave(V::SaveData& d) {
    FILE* f = fopen(savePath, "rb");
    if (!f) return false;
    bool ok = fread(&d, 1, sizeof d, f) == sizeof d;
    fclose(f);
    return ok;
}
static void writeSave(const V::SaveData& d) {
    FILE* f = fopen(savePath, "wb");
    if (!f) return;
    fwrite(&d, 1, sizeof d, f);
    fclose(f);
}

extern "C" void app_main(void) {
    g_core.init();
    input_init();
    akaRuntime.begin("Vouivre");
    akaRuntime.setCredits("Vouivre", "Jeu META 1.1 : Claude", "Portage AKA", "");
    static const char* const kControls[] = {"CTRL_MOVE", "CTRL_A", "CTRL_B", "CTRL_PAUSE", nullptr};
    akaRuntime.setControlsKeys(kControls);
    akaRuntime.setVolumeChangedCallback(onVolume);
    akaRuntime.setGameMenuCallback(onGameMenu);
    snprintf(savePath, sizeof savePath, "%s/PARTIE.SAV", akaRuntime.gamePath());


    V::SaveData d;
    bool ok = loadSave(d);
    synth.init();
    game.boot(&synth, ok ? &d : 0, esp_random(), false);
    renderDone = xSemaphoreCreateBinary();
    xTaskCreatePinnedToCore(renderTask, "rendu2", 8192, nullptr, 5, &renderHandle, 1);

    onVolume(akaRuntime.getMusicVolume(), 0);
    player.add_track(&track);
    xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 5, nullptr, xPortGetCoreID());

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
        if (wantGameMenu) { wantGameMenu = false; bits |= V::K_MENU; }
        game.frame(bits);
        int64_t t0 = esp_timer_get_time();
        render();
        int64_t dt = esp_timer_get_time() - t0;
        // qualité adaptative : zone proche une colonne sur deux si le dessin est trop long
        if (dt > 36000) game.e.lod = 1; else if (dt < 24000) game.e.lod = 0;
        gfx.update();

        if (game.saveReq) { game.saveReq = false; writeSave(game.sv); }
        if (game.quitReq) { game.quitReq = false; akaRuntime.returnToLoader(); }
    }
}
