// Software mixer: 48 kHz stereo; sounds are 16-bit stereo WAVs at 48 kHz (tools/assets converts them).
#pragma once
#include <string>

namespace audio {
int load(const std::string &path);           // sound id, 0 on failure
void unload_all();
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
// Called by the platform's audio thread: fills interleaved stereo floats.
void mix(float *out, int frames);
} // namespace audio
