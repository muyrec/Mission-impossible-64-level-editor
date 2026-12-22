/* Sound file readers for "Replace with a sound file": WAV, MP3, FLAC (dr_libs) and Ogg Vorbis (stb_vorbis). */
#define DR_WAV_IMPLEMENTATION
#define DR_MP3_IMPLEMENTATION
#define DR_FLAC_IMPLEMENTATION
#include "dr_wav.h"
#include "dr_mp3.h"
#include "dr_flac.h"
#undef STB_VORBIS_HEADER_ONLY
#include "../third_party/stb_vorbis.c"
#include <stdlib.h>

/* Decodes a whole file to interleaved float samples. Returns 1 on success; free *out with free(). */
int mi64_decode_audio(const unsigned char* data, size_t n, float** out, int* channels, int* rate, unsigned long long* frames) {
    unsigned int ch = 0, sr = 0; drwav_uint64 fr = 0; float* p;
    p = drwav_open_memory_and_read_pcm_frames_f32(data, n, &ch, &sr, &fr, NULL);
    if (p) { *out = (float*)malloc(sizeof(float) * fr * ch); memcpy(*out, p, sizeof(float) * fr * ch); drwav_free(p, NULL); *channels = ch; *rate = sr; *frames = fr; return 1; }
    { drflac_uint64 ff = 0; p = drflac_open_memory_and_read_pcm_frames_f32(data, n, &ch, &sr, &ff, NULL);
      if (p) { *out = (float*)malloc(sizeof(float) * ff * ch); memcpy(*out, p, sizeof(float) * ff * ch); drflac_free(p, NULL); *channels = ch; *rate = sr; *frames = ff; return 1; } }
    { int c = 0, r = 0; short* s = NULL; int nf = stb_vorbis_decode_memory(data, (int)n, &c, &r, &s);
      if (nf > 0 && s) { float* o = (float*)malloc(sizeof(float) * (size_t)nf * c); for (size_t i = 0; i < (size_t)nf * c; i++) o[i] = s[i] / 32768.0f; free(s); *out = o; *channels = c; *rate = r; *frames = nf; return 1; } }
    { drmp3_config cfg; drmp3_uint64 mf = 0; p = drmp3_open_memory_and_read_pcm_frames_f32(data, n, &cfg, &mf, NULL);
      if (p && mf > 0) { *out = (float*)malloc(sizeof(float) * mf * cfg.channels); memcpy(*out, p, sizeof(float) * mf * cfg.channels); drmp3_free(p, NULL); *channels = cfg.channels; *rate = cfg.sampleRate; *frames = mf; return 1; }
      if (p) drmp3_free(p, NULL); }
    return 0;
}
