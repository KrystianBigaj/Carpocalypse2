#include "sdl3_ssdx.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stb/stb_vorbis.c"

#include <s3/internal/audio.h>

static const int gS3_audio_max_volume = 255;

int PDS3StopSampleChannel(tS3_channel* pChannel);
int PDS3UpdateChannelVolume(tS3_channel* pChannel);
int PDS3UpdateChannelFrequency(tS3_channel* pChannel);
int PDS3IsCDAPlaying(void);
int PDS3InitCDA(void);
void PDS3UpdateCDAVolume(tS3_channel* pChannel, int pVolume);

typedef struct {
    Uint8* data;
    Uint32 size;
    Uint32 frame_count;
    SDL_AudioSpec spec;
} tS3_audio_sample;

/* A sample that is being played. The audio thread mixes it to stereo, so that its position can change at any time. */
typedef struct tS3_audio_voice {
    struct tS3_audio_voice* next;
    SDL_AudioStream* stream;
    const tS3_audio_sample* sample;
    Uint32 position;
    int looping;
    int ended;
    float gain[2];
    float target_gain[2];
} tS3_audio_voice;

static tS3_audio_voice* gS3_voices;

/* The audio thread decodes the music while it plays. The compressed track is in memory, so that the thread never waits for the disk. */
typedef struct {
    SDL_AudioStream* stream;
    stb_vorbis* decoder;
    unsigned char* file;
    int channels;
    int playing;
    int paused;
    int ended;
} tS3_cda_state;

static tS3_cda_state gS3_cda;

static tS3_audio_voice* PDS3_GetVoice(tS3_channel* pChannel) {
    tS3_audio_voice* voice;

    if (pChannel == NULL) {
        return NULL;
    }
    voice = (tS3_audio_voice*)pChannel->type_struct_sample;
    if (voice == NULL) {
        voice = (tS3_audio_voice*)malloc(sizeof(tS3_audio_voice));
        if (voice == NULL) {
            return NULL;
        }
        memset(voice, 0, sizeof(*voice));
        voice->next = gS3_voices;
        gS3_voices = voice;
        pChannel->type_struct_sample = (char*)voice;
    }
    return voice;
}

static void PDS3_CloseVoice(tS3_audio_voice* voice) {
    if (voice == NULL) {
        return;
    }
    if (voice->stream != NULL) {
        SDL_DestroyAudioStream(voice->stream);
        voice->stream = NULL;
    }
    voice->sample = NULL;
    voice->looping = 0;
    voice->ended = 0;
}

static float PDS3_ReadSample(const tS3_audio_sample* sample, Uint32 index) {

    if (sample->spec.format == SDL_AUDIO_U8) {
        return (sample->data[index] - 128) / 128.f;
    }
    return ((const Sint16*)sample->data)[index] / 32768.f;
}

/* Called by the audio thread when the stream of a voice runs dry */
static void SDLCALL PDS3_FillVoice(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount) {
    tS3_audio_voice* voice = userdata;
    const tS3_audio_sample* sample = voice->sample;
    float frames[256][2];
    int count_frames;
    int count;
    int i;

    (void)total_amount;
    count_frames = (additional_amount + (int)sizeof(frames[0]) - 1) / (int)sizeof(frames[0]);
    while (count_frames > 0 && !voice->ended) {
        count = SDL_min(count_frames, (int)SDL_arraysize(frames));
        for (i = 0; i < count; i++) {
            if (voice->position >= sample->frame_count) {
                if (!voice->looping) {
                    voice->ended = 1;
                    break;
                }
                voice->position = 0;
            }
            if (sample->spec.channels == 1) {
                frames[i][0] = frames[i][1] = PDS3_ReadSample(sample, voice->position);
            } else {
                frames[i][0] = PDS3_ReadSample(sample, voice->position * sample->spec.channels);
                frames[i][1] = PDS3_ReadSample(sample, voice->position * sample->spec.channels + 1);
            }
            voice->position++;
            /* Slide to a new position, a jump would be heard as a click */
            voice->gain[0] += (voice->target_gain[0] - voice->gain[0]) * 0.01f;
            voice->gain[1] += (voice->target_gain[1] - voice->gain[1]) * 0.01f;
            frames[i][0] *= voice->gain[0];
            frames[i][1] *= voice->gain[1];
        }
        SDL_PutAudioStreamData(stream, frames, i * (int)sizeof(frames[0]));
        count_frames -= i;
    }
    if (voice->ended) {
        SDL_FlushAudioStream(stream);
    }
}

/* Called by the audio thread when the stream of the music runs dry */
static void SDLCALL PDS3_FillCDA(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount) {
    tS3_cda_state* cda = userdata;
    short samples[4096];
    int count;
    int size;

    (void)total_amount;
    while (additional_amount > 0 && !cda->ended) {
        count = stb_vorbis_get_samples_short_interleaved(cda->decoder, cda->channels, samples, (int)SDL_arraysize(samples));
        if (count <= 0) {
            cda->ended = 1;
            SDL_FlushAudioStream(stream);
            break;
        }
        size = count * cda->channels * (int)sizeof(samples[0]);
        SDL_PutAudioStreamData(stream, samples, size);
        additional_amount -= size;
    }
}

static void PDS3_CloseCDA(void) {
    if (gS3_cda.stream != NULL) {
        SDL_DestroyAudioStream(gS3_cda.stream);
    }
    if (gS3_cda.decoder != NULL) {
        stb_vorbis_close(gS3_cda.decoder);
    }
    free(gS3_cda.file);
    SDL_zero(gS3_cda);
}

/* Reads with fopen, which finds the files of the game on every system */
static unsigned char* PDS3_ReadFile(const char* pPath, int* pSize) {
    FILE* f;
    long size;
    unsigned char* data;

    f = fopen(pPath, "rb");
    if (f == NULL) {
        return NULL;
    }
    data = NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (size = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0) {
        data = (unsigned char*)malloc(size);
        if (data != NULL && fread(data, 1, size, f) != (size_t)size) {
            free(data);
            data = NULL;
        }
        *pSize = (int)size;
    }
    fclose(f);
    return data;
}

static SDL_AudioFormat S3FormatFromBits(int pBits_per_sample) {
    if (pBits_per_sample >= 16) {
        return SDL_AUDIO_S16;
    }
    return SDL_AUDIO_U8;
}

int PDS3Init(void) {
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL3 audio init error: %s\n", SDL_GetError());
        return 0;
    }
    strcpy(gS3_path_separator, "/");
    strcpy(gS3_sound_folder_name, "SOUND");
    S3Enable();
    PDS3InitCDA();
    return 1;
}

void PDS3Stop(void) {
    PDS3_CloseCDA();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

int PDS3Return0_B(void) {
    return 0;
}

int PDS3Return0_C(tS3_channel* pChannel) {
    (void)pChannel;
    return 0;
}

int PDS3InitCDA(void) {
    SDL_PathInfo path_info;
    const char* resolved_path;
#ifndef _WIN32
    /* SDL_GetPathInfo runs inside libSDL3, which the fopen/open --wrap cannot
     * reach, so resolve the file name against the real directory contents
     * here (Windows has no resolver to consult; its file system folds case). */
    extern const char* carpocalypse2_fix_path_case(const char* pPath);
    resolved_path = carpocalypse2_fix_path_case("MUSIC/Track02.ogg");
#else
    resolved_path = "MUSIC/Track02.ogg";
#endif
    if (!SDL_GetPathInfo(resolved_path, &path_info) || path_info.type != SDL_PATHTYPE_FILE) {
        return 0;
    }
    S3EnableCDA();
    return 1;
}

const char* PDS3GetWorkingDirectory(void) {
    return ".";
}

void* PDS3CreateSoundBuffer(tS3_wav_info* pWav_info, void* pWav_buffer) {
    tS3_audio_sample* sample;

    (void)pWav_buffer;

    if (pWav_info == NULL || pWav_info->samples == NULL || pWav_info->wav_info_header == NULL
            || pWav_info->sample_size <= 0) {
        return NULL;
    }
    sample = (tS3_audio_sample*)malloc(sizeof(tS3_audio_sample));
    if (sample == NULL) {
        return NULL;
    }
    memset(sample, 0, sizeof(*sample));
    sample->size = (Uint32)pWav_info->sample_size;
    sample->data = (Uint8*)malloc(sample->size);
    if (sample->data == NULL) {
        free(sample);
        return NULL;
    }
    memcpy(sample->data, pWav_info->samples, sample->size);
    SDL_zero(sample->spec);
    sample->spec.freq = (int)pWav_info->wav_info_header->sample_rate;
    sample->spec.channels = (Uint8)pWav_info->wav_info_header->number_of_channels;
    sample->spec.format = S3FormatFromBits((int)pWav_info->wav_info_header->bits_per_sample);
    if (sample->spec.channels > 0) {
        sample->frame_count = sample->size / SDL_AUDIO_FRAMESIZE(sample->spec);
    }
    return sample;
}

void PDS3ReleaseSound(tS3_descriptor* pSound_descriptor) {
    tS3_audio_sample* sample;
    tS3_audio_voice* voice;

    if (pSound_descriptor == NULL || pSound_descriptor->pd_handle == NULL) {
        return;
    }
    sample = (tS3_audio_sample*)pSound_descriptor->pd_handle;
    for (voice = gS3_voices; voice != NULL; voice = voice->next) {
        if (voice->sample == sample) {
            PDS3_CloseVoice(voice);
        }
    }
    if (sample->data != NULL) {
        free(sample->data);
    }
    free(sample);
    pSound_descriptor->pd_handle = NULL;
}

int PDReverseAudio(tS3_channel* pChannel) {
    tS3_audio_sample* sample;
    tS3_audio_voice* voice;
    Uint8* tmp_buffer;
    Uint32 i;

    if (pChannel == NULL || pChannel->descriptor == NULL) {
        return 1;
    }
    sample = (tS3_audio_sample*)pChannel->descriptor->pd_handle;
    if (sample == NULL || sample->data == NULL || sample->size == 0) {
        return 1;
    }
    tmp_buffer = (Uint8*)malloc(sample->size);
    if (tmp_buffer == NULL) {
        return 1;
    }
    voice = (tS3_audio_voice*)pChannel->type_struct_sample;
    if (voice != NULL && voice->stream != NULL) {
        SDL_LockAudioStream(voice->stream);
    }
    memcpy(tmp_buffer, sample->data, sample->size);
    for (i = 0; i < sample->size; i++) {
        sample->data[i] = tmp_buffer[sample->size - 1 - i];
    }
    if (voice != NULL && voice->stream != NULL) {
        SDL_UnlockAudioStream(voice->stream);
    }
    free(tmp_buffer);
    return 0;
}

int PDS3PlaySample(tS3_channel* pChannel) {
    tS3_audio_sample* sample;
    tS3_audio_voice* voice;
    SDL_AudioSpec spec;

    if (pChannel == NULL || pChannel->descriptor == NULL) {
        return 1;
    }
    if (pChannel->descriptor->type != 0) {
        return 1;
    }
    sample = (tS3_audio_sample*)pChannel->descriptor->pd_handle;
    if (sample == NULL || sample->data == NULL || sample->frame_count == 0) {
        return 1;
    }
    voice = PDS3_GetVoice(pChannel);
    if (voice == NULL) {
        return 1;
    }

    PDS3_CloseVoice(voice);
    voice->sample = sample;
    voice->position = 0;
    voice->looping = (pChannel->repetitions == 0);
    voice->target_gain[0] = voice->target_gain[1] = 1.f;
    SDL_zero(spec);
    spec.freq = sample->spec.freq;
    spec.channels = 2;
    spec.format = SDL_AUDIO_F32;
    voice->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, PDS3_FillVoice, voice);
    if (voice->stream == NULL) {
        PDS3_CloseVoice(voice);
        return 1;
    }
    PDS3UpdateChannelVolume(pChannel);
    PDS3UpdateChannelFrequency(pChannel);
    voice->gain[0] = voice->target_gain[0];
    voice->gain[1] = voice->target_gain[1];
    SDL_ResumeAudioStreamDevice(voice->stream);
    return 1;
}

int PDS3IsSamplePlaying(tS3_channel* pChannel) {
    tS3_audio_voice* voice;
    int playing;

    if (pChannel == NULL) {
        return 0;
    }
    voice = (tS3_audio_voice*)pChannel->type_struct_sample;
    if (voice != NULL && voice->stream != NULL) {
        SDL_LockAudioStream(voice->stream);
        playing = !voice->ended || SDL_GetAudioStreamAvailable(voice->stream) > 0;
        SDL_UnlockAudioStream(voice->stream);
        if (playing) {
            return 1;
        }
    }
    PDS3StopSampleChannel(pChannel);
    return 0;
}

int PDS3StopSampleChannel(tS3_channel* pChannel) {
    tS3_audio_voice* voice;

    if (pChannel == NULL) {
        return 1;
    }
    if (pChannel->descriptor != NULL && pChannel->descriptor->type == pChannel->type
            && pChannel->descriptor->pd_handle != NULL) {
        voice = (tS3_audio_voice*)pChannel->type_struct_sample;
        if (voice != NULL) {
            PDS3_CloseVoice(voice);
        }
        if (gS3_callbacks.on_sample_channel_stop != NULL && pChannel->active) {
            gS3_callbacks.on_sample_channel_stop(pChannel);
        }
    }
    if (pChannel->active) {
        pChannel->needs_service = 1;
    }
    return 1;
}

/* The original gives DirectSound its volumes in hundredths of a decibel */
static float PDS3_GainFromDecibels(int pHundredths) {

    return powf(10.f, pHundredths / 2000.f);
}

int PDS3UpdateChannelVolume(tS3_channel* pChannel) {
    tS3_audio_voice* voice;
    int volume;
    int ds_volume;
    int pan;

    if (pChannel == NULL) {
        return 1;
    }
    if (pChannel->type == 2) {
        if (pChannel->owner_outlet != NULL) {
            PDS3UpdateCDAVolume(pChannel, pChannel->owner_outlet->volume);
        }
        return 1;
    }
    if (pChannel->type != 0) {
        return 1;
    }
    if (pChannel->descriptor == NULL || pChannel->descriptor->type != pChannel->type
            || pChannel->owner_outlet == NULL) {
        return 1;
    }
    voice = (tS3_audio_voice*)pChannel->type_struct_sample;
    if (voice == NULL || voice->stream == NULL) {
        return 1;
    }
    volume = (int)(pChannel->owner_outlet->volume / 255.f * pChannel->volume_multiplier * 11.76470588235294f);
    ds_volume = SDL_clamp(volume - 3000, -9999, 0);
    SDL_SetAudioStreamGain(voice->stream, PDS3_GainFromDecibels(ds_volume));
    if (gS3_callbacks.on_sample_channel_set_volume != NULL) {
        gS3_callbacks.on_sample_channel_set_volume(pChannel, volume);
    }
    if (ds_volume != 0 && pChannel->spatial_sound) {
        pan = SDL_clamp((int)(pChannel->field_0x28 * 9999.f), -9999, 9999);
        if (gS3_callbacks.on_sample_channel_set_pan != NULL) {
            gS3_callbacks.on_sample_channel_set_pan(pChannel, pChannel->field_0x28);
        }
        /* A sound from the right is made quieter on the left and the other way round */
        SDL_LockAudioStream(voice->stream);
        voice->target_gain[0] = pan > 0 ? PDS3_GainFromDecibels(-pan) : 1.f;
        voice->target_gain[1] = pan < 0 ? PDS3_GainFromDecibels(pan) : 1.f;
        SDL_UnlockAudioStream(voice->stream);
    }
    return 1;
}

int PDS3UpdateChannelFrequency(tS3_channel* pChannel) {
    tS3_audio_voice* voice;
    tS3_audio_sample* sample;

    if (pChannel == NULL) {
        return 1;
    }
    if (pChannel->type != 0 || pChannel->descriptor == NULL || pChannel->descriptor->type != pChannel->type) {
        return 1;
    }
    voice = (tS3_audio_voice*)pChannel->type_struct_sample;
    if (voice == NULL || voice->stream == NULL) {
        return 1;
    }
    sample = (tS3_audio_sample*)pChannel->descriptor->pd_handle;
    if (sample == NULL || sample->spec.freq <= 0) {
        return 1;
    }
    SDL_SetAudioStreamFrequencyRatio(voice->stream, (float)SDL_min(pChannel->rate, 100000) / (float)sample->spec.freq);
    return 1;
}

int PDS3StopMidiChannel(tS3_channel* pChannel) {
    (void)pChannel;
    return 0;
}

int PDS3MuteMidiChannel(tS3_channel* pChannel) {
    (void)pChannel;
    return 0;
}

int PDS3UnmuteMidiChannel(tS3_channel* pChannel) {
    (void)pChannel;
    return 0;
}

int PDS3PauseMidiChannel(tS3_channel* pChannel) {
    (void)pChannel;
    return 0;
}

int PDS3ResumeMidiChannel(tS3_channel* pChannel) {
    (void)pChannel;
    return 0;
}

int PDS3UpdateMidiChannelPitch(tS3_channel* pChannel, int pPitch) {
    (void)pChannel;
    (void)pPitch;
    return 1;
}

int PDS3StopMidiChannelWrapper(tS3_channel* pChannel, int pArg2, int pArg3, int pArg4, int pArg5, int pArg6) {
    (void)pArg2;
    (void)pArg3;
    (void)pArg4;
    (void)pArg5;
    (void)pArg6;
    PDS3StopMidiChannel(pChannel);
    return 0;
}

int PDS3PauseCDA(volatile undefined4 pUnused_arg) {
    (void)pUnused_arg;
    if (gS3_cda.stream == NULL || !gS3_cda.playing || gS3_cda.paused) {
        return 0;
    }
    if (SDL_PauseAudioStreamDevice(gS3_cda.stream)) {
        gS3_cda.paused = 1;
    }
    return 0;
}

int PDS3ResumeCDA(tS3_channel* pChannel) {
    (void)pChannel;
    if (gS3_cda.stream == NULL || !gS3_cda.playing || !gS3_cda.paused) {
        return 0;
    }
    if (SDL_ResumeAudioStreamDevice(gS3_cda.stream)) {
        gS3_cda.paused = 0;
    }
    return 0;
}

tS3_error_codes PDS3StartMidiChannel(tS3_channel* pChannel) {
    (void)pChannel;
    return eS3_error_memory;
}

int PDS3IsMIDIStopped(tS3_channel* pChannel) {
    (void)pChannel;
    return 1;
}

int PDS3StopCDAChannel(tS3_channel* pChannel) {
    (void)pChannel;
    PDS3_CloseCDA();
    return 0;
}

tS3_error_codes PDS3PlayCDAChannel(tS3_channel* pChannel) {
    char path[256];
    char* endptr;
    int track;
    int error;
    unsigned char* file;
    int file_size;
    stb_vorbis* decoder;
    stb_vorbis_info info;
    SDL_AudioSpec spec;
    SDL_PathInfo path_info;
    const char* resolved_path;
    float volume;

    if (pChannel == NULL || pChannel->descriptor == NULL || pChannel->descriptor->path == NULL) {
        return eS3_error_start_cda;
    }
    track = (int)strtoul(pChannel->descriptor->path, &endptr, 10);
    if (endptr == pChannel->descriptor->path) {
        return eS3_error_start_cda;
    }
    snprintf(path, sizeof(path), "MUSIC/Track%02d.ogg", track);
#ifndef _WIN32
    /* SDL_GetPathInfo runs inside libSDL3, which the fopen/open --wrap cannot
     * reach, so resolve the file name against the real directory contents
     * here (Windows has no resolver to consult; its file system folds case). */
    {
        extern const char* carpocalypse2_fix_path_case(const char* pPath);
        resolved_path = carpocalypse2_fix_path_case(path);
    }
#else
    resolved_path = path;
#endif
    if (!SDL_GetPathInfo(resolved_path, &path_info) || path_info.type != SDL_PATHTYPE_FILE) {
        return eS3_error_start_cda;
    }

    file = PDS3_ReadFile(resolved_path, &file_size);
    if (file == NULL) {
        return eS3_error_start_cda;
    }
    decoder = stb_vorbis_open_memory(file, file_size, &error, NULL);
    if (decoder == NULL) {
        free(file);
        return eS3_error_start_cda;
    }
    info = stb_vorbis_get_info(decoder);

    PDS3_CloseCDA();
    gS3_cda.file = file;
    gS3_cda.decoder = decoder;
    gS3_cda.channels = info.channels;

    SDL_zero(spec);
    spec.freq = (int)info.sample_rate;
    spec.channels = info.channels;
    spec.format = SDL_AUDIO_S16;
    gS3_cda.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, PDS3_FillCDA, &gS3_cda);
    if (gS3_cda.stream == NULL) {
        PDS3_CloseCDA();
        return eS3_error_start_cda;
    }
    gS3_cda.playing = 1;
    if (pChannel->owner_outlet != NULL) {
        volume = pChannel->owner_outlet->volume / 255.0f;
        if (volume < 0.f) {
            volume = 0.f;
        }
        if (volume > 1.f) {
            volume = 1.f;
        }
        SDL_SetAudioStreamGain(gS3_cda.stream, volume);
    }
    SDL_ResumeAudioStreamDevice(gS3_cda.stream);
    return eS3_error_none;
}

void PDS3ServiceCDA(int pDelta_time) {
    tS3_outlet* o;
    tS3_channel* c;

    (void)pDelta_time;
    PDS3IsCDAPlaying();

    for (o = gS3_state.outlets; o != NULL; o = o->next) {
        for (c = o->channel_list; c != NULL; c = c->next) {
            S3ServiceChannel(c);
        }
    }
}

void PDS3UpdateCDAVolume(tS3_channel* pChannel, int pVolume) {
    float gain;

    (void)pChannel;
    if (gS3_cda.stream == NULL) {
        return;
    }
    gain = pVolume / (float)gS3_audio_max_volume;
    SDL_SetAudioStreamGain(gS3_cda.stream, gain);
}

int PDS3IsCDAPlaying(void) {

    if (gS3_cda.stream == NULL || !gS3_cda.playing) {
        return 0;
    }
    SDL_LockAudioStream(gS3_cda.stream);
    if (gS3_cda.ended && SDL_GetAudioStreamAvailable(gS3_cda.stream) <= 0) {
        gS3_cda.playing = 0;
    }
    SDL_UnlockAudioStream(gS3_cda.stream);
    return gS3_cda.playing;
}
