#include "audio.h"
#include "platform.h"
#include <cstring>
#include <vector>

namespace audio {

struct Sound { std::vector<short> pcm; int frames = 0; };
struct Channel { int id = 0; int sound = 0; int pos = 0; int loops = 1; float vol = 1; bool active = false; int group = 0; };

static std::vector<Sound> sounds(1);
static Channel channels[32];
static int next_id = 1;
static float master = 1;
static float group_vol[audio::GROUP_COUNT] = {1, 1};

static unsigned rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
static unsigned rd16(const uint8_t *p) { return p[0] | p[1] << 8; }

int load(const std::string &path) {
	std::vector<uint8_t> f;
	if (!plat::read_file(path, f) || f.size() < 44) return 0;
	int chans = 2, bits = 16;
	size_t i = 12;
	const uint8_t *data = nullptr;
	size_t bytes = 0;
	while (i + 8 <= f.size()) {
		unsigned sz = rd32(&f[i + 4]);
		if (!memcmp(&f[i], "fmt ", 4)) { chans = rd16(&f[i + 10]); bits = rd16(&f[i + 22]); }
		if (!memcmp(&f[i], "data", 4)) { data = &f[i + 8]; bytes = sz; break; }
		i += 8 + sz + (sz & 1);
	}
	if (!data || bits != 16) return 0;
	if (data + bytes > f.data() + f.size()) bytes = f.data() + f.size() - data;
	Sound s;
	size_t n = bytes / 2;
	std::vector<short> raw(n);
	for (size_t k = 0; k < n; k++) raw[k] = (short)rd16(data + 2 * k);
	if (chans == 1) {
		s.pcm.resize(n * 2);
		for (size_t k = 0; k < n; k++) s.pcm[2 * k] = s.pcm[2 * k + 1] = raw[k];
	} else s.pcm = std::move(raw);
	s.frames = (int)(s.pcm.size() / 2);
	plat::audio_lock();
	sounds.push_back(std::move(s));
	int id = (int)sounds.size() - 1;
	plat::audio_unlock();
	return id;
}

void unload_all() {
	plat::audio_lock();
	for (auto &c : channels) c.active = false;
	sounds.resize(1);
	plat::audio_unlock();
}

int play(int sound, float volume, int loops, int start, Group group) {
	if (sound <= 0 || sound >= (int)sounds.size()) return 0;
	plat::audio_lock();
	Channel *slot = nullptr;
	for (auto &c : channels)
		if (!c.active) { slot = &c; break; }
	int id = 0;
	if (slot) {
		slot->id = id = next_id++;
		slot->sound = sound;
		slot->pos = start;
		slot->loops = loops;
		slot->vol = volume;
		slot->group = group;
		slot->active = true;
	}
	plat::audio_unlock();
	return id;
}

static Channel *find(int id) {
	if (!id) return nullptr;
	for (auto &c : channels)
		if (c.active && c.id == id) return &c;
	return nullptr;
}

bool playing(int ch) {
	plat::audio_lock();
	bool r = find(ch) != nullptr;
	plat::audio_unlock();
	return r;
}

void stop(int ch) {
	plat::audio_lock();
	if (Channel *c = find(ch)) c->active = false;
	plat::audio_unlock();
}

void set_volume(int ch, float v) {
	plat::audio_lock();
	if (Channel *c = find(ch)) c->vol = v;
	plat::audio_unlock();
}

int position(int ch) {
	plat::audio_lock();
	Channel *c = find(ch);
	int p = c ? c->pos : 0;
	plat::audio_unlock();
	return p;
}

void stop_all() {
	plat::audio_lock();
	for (auto &c : channels) c.active = false;
	plat::audio_unlock();
}

void set_master(float v) { master = v; }
void set_group_volume(Group group, float v) {
	if (group >= 0 && group < GROUP_COUNT) group_vol[group] = v;
}

void mix(float *out, int frames) {
	memset(out, 0, sizeof(float) * 2 * frames);
	plat::audio_lock();
	for (auto &c : channels) {
		if (!c.active) continue;
		const Sound &s = sounds[c.sound];
		float v = c.vol * master * group_vol[c.group] / 32768.0f;
		for (int i = 0; i < frames; i++) {
			if (c.pos >= s.frames) {
				if (c.loops <= 0 || --c.loops > 0) c.pos = 0;
				else { c.active = false; break; }
			}
			out[2 * i] += s.pcm[2 * c.pos] * v;
			out[2 * i + 1] += s.pcm[2 * c.pos + 1] * v;
			c.pos++;
		}
	}
	plat::audio_unlock();
	for (int i = 0; i < 2 * frames; i++) {
		float x = out[i];
		out[i] = x > 1 ? 1 : (x < -1 ? -1 : x);
	}
}

} // namespace audio
