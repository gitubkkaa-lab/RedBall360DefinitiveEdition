// Software mixer: 48 kHz stereo; sounds are 16-bit stereo WAVs at 48 kHz (tools/assets converts them).
#pragma once
#include <string>

namespace audio {
int load(const std::string &path);           // sound id, 0 on failure
void unload_all();
int play(int sound, float volume = 1, int loops = 1, int start_frame = 0); // channel id; loops <= 0 repeats forever
bool playing(int channel);
void stop(int channel);
void set_volume(int channel, float volume);
int position(int channel);                    // frames played
void stop_all();
void set_master(float v);
// Called by the platform's audio thread: fills interleaved stereo floats.
void mix(float *out, int frames);
} // namespace audio
