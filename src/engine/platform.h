// What the engine needs from the platform besides drawing.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace plat {
// Reads a file from the data folder ("rb1/scene.txt" and so on).
bool read_file(const std::string &path, std::vector<uint8_t> &out);
// Persistent small saves (progress), keyed by name.
bool load_save(const std::string &name, std::string &out);
void store_save(const std::string &name, const std::string &data);
void log(const char *fmt, ...);
// Developer mode (PC --dev): RB skips the current level, for testing the game flow.
extern bool dev_mode;
// The audio callback runs on another thread; the engine guards its mixer with these.
void audio_lock();
void audio_unlock();
} // namespace plat
