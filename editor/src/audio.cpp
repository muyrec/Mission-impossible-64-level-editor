// Plays one sound at a time: any sample rate, an optional loop, volume and left/right balance.
#include "app.h"
#include <SDL.h>
#include <atomic>
#include <cmath>
#include <mutex>

namespace app {

static SDL_AudioDeviceID dev = 0;
static int outRate = 44100;
static std::mutex mtx;
struct Voice { std::vector<int16_t> pcm; double pos = 0, step = 1; bool loop = false; double ls = 0, le = 0; float gl = 1, gr = 1; long long left = -1; int tag = -1; bool on = false; };
static Voice V;

static void callback(void*, Uint8* stream, int len) {
    float* out = (float*)stream; int frames = len / (int)(2 * sizeof(float));
    std::lock_guard<std::mutex> l(mtx);
    for (int i = 0; i < frames; i++) {
        float s = 0;
        if (V.on) {
            if (V.loop && V.pos >= V.le) V.pos -= (V.le - V.ls);
            size_t a = (size_t)V.pos; double f = V.pos - a;
            if (a >= V.pcm.size() || V.left == 0) V.on = false;
            else {
                double x0 = V.pcm[a], x1 = a + 1 < V.pcm.size() ? V.pcm[a + 1] : (V.loop ? V.pcm[(size_t)V.ls] : 0);
                s = (float)((x0 + (x1 - x0) * f) / 32768.0);
                V.pos += V.step; if (V.left > 0) V.left--;
            }
        }
        out[2 * i] = s * V.gl; out[2 * i + 1] = s * V.gr;
    }
}
static bool ensure() {
    if (dev) return true;
    if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    SDL_AudioSpec want{}, have{}; want.freq = 44100; want.format = AUDIO_F32SYS; want.channels = 2; want.samples = 1024; want.callback = callback;
    dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if (!dev) return false;
    outRate = have.freq; SDL_PauseAudioDevice(dev, 0); return true;
}
void playPcm(const std::vector<int16_t>& pcm, double rate, const std::optional<Loop>& loop, double vol, double pan, double secs, int tag) {
    if (!ensure()) { status = "Sound playback isn't available on this computer."; return; }
    std::lock_guard<std::mutex> l(mtx);
    V = Voice(); V.pcm = pcm; V.step = rate / outRate; V.tag = tag; V.on = !pcm.empty();
    if (loop && loop->end > loop->start + 1 && loop->end <= pcm.size()) { V.loop = true; V.ls = loop->start; V.le = loop->end; }
    // left/right like the web editor's StereoPanner: equal-power for a mono source
    double x = (std::max(-1.0, std::min(1.0, pan)) + 1) / 2; V.gl = (float)(vol * std::cos(x * M_PI / 2)); V.gr = (float)(vol * std::sin(x * M_PI / 2));
    if (pan == 0) { V.gl = V.gr = (float)vol; }
    V.left = secs > 0 ? (long long)(secs * outRate) : -1;
}
void stopSound() { std::lock_guard<std::mutex> l(mtx); V.on = false; }
int playingTag() { std::lock_guard<std::mutex> l(mtx); return V.on ? V.tag : -1; }

}  // namespace app
