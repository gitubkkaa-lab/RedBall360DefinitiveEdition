// Software mixer: 48 kHz stereo; sounds are 16-bit stereo WAVs at 48 kHz (tools/assets converts them).
#pragma once
#include <string>

namespace audio {
int load(const std::string &path);           // sound id, 0 on failure
void unload_all();
void unload(int sound);                       // frees one sound (its id stays unused)
// What a sound is, for the settings' volumes: effects or music.
enum Group { GROUP_SFX, GROUP_MUSIC, GROUP_COUNT };
int play(int sound, float volume = 1, int loops = 1, int start_frame = 0, Group group = GROUP_SFX); // channel id; loops <= 0 repeats forever
bool playing(int channel);
void stop(int channel);
void set_volume(int channel, float volume);
int position(int channel);                    // frames played
void stop_all();
void set_master(float v);
void set_group_volume(Group group, float v); // scales every channel of the group, playing or to come
// Music streamed from a WAV file (16-bit, mono or stereo, any rate), read a little at a time instead of loaded
// whole: one stream at a time, in the music group. stream_update() (once a tick, on the main thread) keeps its
// buffer full; stream_done() is true once a non-looping stream has played to its end.
bool stream_play(const std::string &path, float volume = 1, bool loop = true);
void stream_stop();
bool stream_done();
void stream_volume(float v);
void stream_update();
// Called by the platform's audio thread: fills interleaved stereo floats.
void mix(float *out, int frames);
} // namespace audio
