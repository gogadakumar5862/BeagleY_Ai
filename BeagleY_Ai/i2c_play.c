/*
 * i2s_play.c - BeagleY-AI I2S Audio Player using ALSA
 *
 * Compile:  gcc i2s_play.c -o i2s_play -lasound -lm
 * Usage:    ./i2s_play music.wav
 *           ./i2s_play music.wav hw:Loopback,0,0
 *
 * Default device: hw:Loopback,0,0
 * For real I2S:   hw:HDMI,0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <alsa/asoundlib.h>

/* ─── WAV Header ─────────────────────────────────────────── */
typedef struct {
    char     riff[4];           /* "RIFF"              */
    uint32_t file_size;
    char     wave[4];           /* "WAVE"              */
    char     fmt[4];            /* "fmt "              */
    uint32_t fmt_size;          /* 16 for PCM          */
    uint16_t audio_format;      /* 1 = PCM             */
    uint16_t channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    char     data[4];           /* "data"              */
    uint32_t data_size;
} __attribute__((packed)) WavHeader;

/* ─── Generate simple test WAV in memory ────────────────── */
void generate_sine_wav(const char *filename, float freq_hz,
                       int sample_rate, int duration_sec)
{
    int total_samples = sample_rate * duration_sec;
    int16_t *buf = malloc(total_samples * 2 * sizeof(int16_t)); /* stereo */

    for (int i = 0; i < total_samples; i++) {
        int16_t sample = (int16_t)(32767.0f *
                         sinf(2.0f * M_PI * freq_hz * i / sample_rate));
        buf[i * 2]     = sample;   /* Left  */
        buf[i * 2 + 1] = sample;   /* Right */
    }

    FILE *fp = fopen(filename, "wb");
    if (!fp) { perror("fopen"); free(buf); return; }

    WavHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    memcpy(hdr.riff, "RIFF", 4);
    memcpy(hdr.wave, "WAVE", 4);
    memcpy(hdr.fmt,  "fmt ", 4);
    memcpy(hdr.data, "data", 4);

    uint32_t data_bytes = total_samples * 2 * sizeof(int16_t);
    hdr.file_size       = 36 + data_bytes;
    hdr.fmt_size        = 16;
    hdr.audio_format    = 1;           /* PCM */
    hdr.channels        = 2;
    hdr.sample_rate     = sample_rate;
    hdr.bits_per_sample = 16;
    hdr.block_align     = hdr.channels * (hdr.bits_per_sample / 8);
    hdr.byte_rate       = sample_rate * hdr.block_align;
    hdr.data_size       = data_bytes;

    fwrite(&hdr, sizeof(hdr), 1, fp);
    fwrite(buf, sizeof(int16_t), total_samples * 2, fp);
    fclose(fp);
    free(buf);

    printf("[GEN] Created '%s'  freq=%.0fHz  dur=%ds  rate=%dHz\n",
           filename, freq_hz, duration_sec, sample_rate);
}

/* ─── Play WAV via ALSA ──────────────────────────────────── */
int play_wav(const char *filename, const char *device)
{
    FILE *fp = fopen(filename, "rb");
    if (!fp) { perror("fopen wav"); return -1; }

    WavHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, fp) != 1) {
        fprintf(stderr, "Error: Cannot read WAV header\n");
        fclose(fp); return -1;
    }

    if (memcmp(hdr.riff, "RIFF", 4) || memcmp(hdr.wave, "WAVE", 4)) {
        fprintf(stderr, "Error: Not a valid WAV file\n");
        fclose(fp); return -1;
    }

    printf("\n===== WAV Info =====\n");
    printf("  File       : %s\n", filename);
    printf("  Channels   : %d\n", hdr.channels);
    printf("  Sample Rate: %d Hz\n", hdr.sample_rate);
    printf("  Bit Depth  : %d bit\n", hdr.bits_per_sample);
    printf("  Data Size  : %u bytes\n", hdr.data_size);
    printf("  Duration   : ~%.1f sec\n",
           (float)hdr.data_size / hdr.byte_rate);
    printf("  Device     : %s\n", device);
    printf("====================\n\n");

    /* ── Open ALSA ── */
    snd_pcm_t *pcm;
    int err;

    err = snd_pcm_open(&pcm, device, SND_PCM_STREAM_PLAYBACK, 0);
    if (err < 0) {
        fprintf(stderr, "ALSA open error: %s\n", snd_strerror(err));
        fclose(fp); return -1;
    }

    /* ── HW Params ── */
    snd_pcm_hw_params_t *params;
    snd_pcm_hw_params_alloca(&params);
    snd_pcm_hw_params_any(pcm, params);

    snd_pcm_hw_params_set_access(pcm, params,
                                 SND_PCM_ACCESS_RW_INTERLEAVED);

    snd_format_t fmt = (hdr.bits_per_sample == 16)
                       ? SND_PCM_FORMAT_S16_LE
                       : SND_PCM_FORMAT_S32_LE;
    snd_pcm_hw_params_set_format(pcm, params, fmt);
    snd_pcm_hw_params_set_channels(pcm, params, hdr.channels);

    unsigned int rate = hdr.sample_rate;
    snd_pcm_hw_params_set_rate_near(pcm, params, &rate, 0);
    snd_pcm_hw_params(pcm, params);

    printf("[ALSA] Device opened. Rate=%uHz\n", rate);

    /* ── Read & Play ── */
    int frame_bytes = hdr.channels * (hdr.bits_per_sample / 8);
    int period_frames = 1024;
    uint8_t *buffer = malloc(period_frames * frame_bytes);

    uint32_t remaining = hdr.data_size;
    printf("[PLAY] Playing...  (Ctrl+C to stop)\n");

    while (remaining > 0) {
        int to_read = (remaining < (uint32_t)(period_frames * frame_bytes))
                      ? remaining
                      : period_frames * frame_bytes;

        int read_bytes = fread(buffer, 1, to_read, fp);
        if (read_bytes <= 0) break;

        int frames = read_bytes / frame_bytes;
        err = snd_pcm_writei(pcm, buffer, frames);

        if (err == -EPIPE) {
            fprintf(stderr, "[WARN] Buffer underrun - recovering\n");
            snd_pcm_prepare(pcm);
        } else if (err < 0) {
            fprintf(stderr, "[ERR] Write error: %s\n", snd_strerror(err));
            break;
        }

        remaining -= read_bytes;

        /* Progress bar */
        float pct = 100.0f * (1.0f - (float)remaining / hdr.data_size);
        printf("\r  Progress: [%-40s] %.1f%%",
               "########################################" +
               (int)(40 - pct * 0.4f), pct);
        fflush(stdout);
    }

    printf("\n[DONE] Playback complete!\n");

    snd_pcm_drain(pcm);
    snd_pcm_close(pcm);
    free(buffer);
    fclose(fp);
    return 0;
}

/* ─── Main ───────────────────────────────────────────────── */
int main(int argc, char *argv[])
{
    const char *device   = "hw:Loopback,0,0";
    const char *wavfile  = "music.wav";

    if (argc >= 2) wavfile = argv[1];
    if (argc >= 3) device  = argv[2];

    /* If WAV doesn't exist, auto-generate a test one */
    FILE *test = fopen(wavfile, "rb");
    if (!test) {
        printf("[INFO] '%s' not found — generating test sine wave...\n",
               wavfile);
        generate_sine_wav(wavfile, 440.0f, 48000, 5);   /* 440Hz, 5 sec */
    } else {
        fclose(test);
    }

    return play_wav(wavfile, device);
}
