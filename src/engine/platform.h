// What the engine needs from the platform besides drawing.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace plat {
// Reads a file from the data folder ("rb1/scene.txt" and so on).
bool read_file(const std::string &path, std::vector<uint8_t> &out);
// The full path of a file of the data folder, for reading it in parts (music streams).
std::string data_path(const std::string &path);
// Persistent small saves (progress), keyed by name, in the chosen player profile's storage (on the Xbox, a save
// package in that profile's content). With no profile ready, nothing loads and nothing is stored.
bool load_save(const std::string &name, std::string &out);
void store_save(const std::string &name, const std::string &data);

// The console's settings (language, controls): one small file for everyone, readable before any sign-in.
bool load_config(std::string &out);
void store_config(const std::string &data);

// Player profiles (the Xbox's signed-in users), each with saves of its own.
struct Profile {
	int slot;          // the controller slot the profile is signed in on (0..3)
	std::string name;  // gamertag
};
enum ProfileState { PROFILE_NONE, PROFILE_LOADING, PROFILE_READY, PROFILE_FAILED };
std::vector<Profile> profiles();        // signed in now
bool show_sign_in();                    // opens the system's sign-in dialog; false: there's none (results show in profiles())
void choose_profile(int slot);          // loads that profile's saves; watch profile_state()
ProfileState profile_state();           // call once a frame: also moves loading along
std::string profile_name();             // the chosen profile's, while ready
bool system_ui_open();                  // a system dialog (Guide, sign-in) is over the title: ignore input
void log(const char *fmt, ...);
// Called first thing on a worker thread (k = 1, 2): on the Xbox it moves the thread to a core of its own, so the
// work really runs in parallel (a new thread starts on its creator's hardware thread). Elsewhere it does nothing.
void use_core(int k);
// Developer mode (PC --dev): RB skips the current level, for testing the game flow.
extern bool dev_mode;
// The audio callback runs on another thread; the engine guards its mixer with these.
void audio_lock();
void audio_unlock();
} // namespace plat
