#include "audio.h"
#include "platform.h"
#include <cstdio>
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

void unload(int sound) {
	if (sound <= 0) return;
	plat::audio_lock();
	if (sound < (int)sounds.size()) {
		for (auto &c : channels)
			if (c.active && c.sound == sound) c.active = false;
		std::vector<short>().swap(sounds[sound].pcm);
		sounds[sound].frames = 0;
	}
	plat::audio_unlock();
}

// ---- the music stream: the main thread decodes into a ring of output frames, the mixer reads it ----
namespace {
const int kRing = 48000 * 3; // frames
struct Stream {
	FILE *f = nullptr;
	long data_start = 0, data_bytes = 0, read_bytes = 0;
	int chans = 1, rate = 48000;
	bool loop = true, active = false, ended = false;
	float vol = 1;
	double phase = 0;                // position between src[0] and src[1] of the resampler
	float src[2][2] = {{0, 0}, {0, 0}}; // the two source frames around the output point
	bool primed = false;
	std::vector<float> ring = std::vector<float>(kRing * 2);
	size_t wpos = 0, rpos = 0; // frames written and read, ever (the mixer moves rpos, under the lock)
} st;

bool next_source_frame(float out[2]) {
	if (!st.f) return false;
	if (st.read_bytes + 2 * st.chans > st.data_bytes) {
		if (!st.loop) return false;
		fseek(st.f, st.data_start, SEEK_SET);
		st.read_bytes = 0;
	}
	uint8_t b[4];
	if (fread(b, 1, 2 * st.chans, st.f) != (size_t)(2 * st.chans)) return false;
	st.read_bytes += 2 * st.chans;
	out[0] = (short)(b[0] | b[1] << 8) / 32768.0f;
	out[1] = st.chans == 2 ? (short)(b[2] | b[3] << 8) / 32768.0f : out[0];
	return true;
}
} // namespace

bool stream_play(const std::string &path, float volume, bool loop) {
	stream_stop();
	FILE *f = fopen(plat::data_path(path).c_str(), "rb");
	if (!f) return false;
	uint8_t h[12];
	if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) { fclose(f); return false; }
	int chans = 1, rate = 48000, bits = 16;
	long data_start = 0, data_bytes = 0;
	uint8_t c[24];
	while (fread(c, 1, 8, f) == 8) {
		unsigned sz = rd32(c + 4);
		if (!memcmp(c, "fmt ", 4)) {
			uint8_t fmt[16];
			if (fread(fmt, 1, 16, f) != 16) break;
			chans = rd16(fmt + 2);
			rate = (int)rd32(fmt + 4);
			bits = rd16(fmt + 14);
			fseek(f, (long)sz - 16 + (sz & 1), SEEK_CUR);
		} else if (!memcmp(c, "data", 4)) {
			data_start = ftell(f);
			data_bytes = sz;
			break;
		} else fseek(f, (long)sz + (sz & 1), SEEK_CUR);
	}
	if (!data_start || bits != 16 || chans < 1 || chans > 2 || rate <= 0) { fclose(f); return false; }
	plat::audio_lock();
	st.f = f;
	st.data_start = data_start;
	st.data_bytes = data_bytes;
	st.read_bytes = 0;
	st.chans = chans;
	st.rate = rate;
	st.loop = loop;
	st.vol = volume;
	st.phase = 0;
	st.primed = false;
	st.ended = false;
	st.wpos = st.rpos = 0;
	st.active = true;
	plat::audio_unlock();
	stream_update();
	return true;
}

void stream_stop() {
	plat::audio_lock();
	st.active = false;
	FILE *f = st.f;
	st.f = nullptr;
	plat::audio_unlock();
	if (f) fclose(f);
}

bool stream_done() {
	plat::audio_lock();
	bool done = !st.active || (st.ended && st.rpos >= st.wpos);
	plat::audio_unlock();
	return done;
}

void stream_volume(float v) { st.vol = v; }

void stream_update() {
	if (!st.f || st.ended) return;
	plat::audio_lock();
	size_t room = kRing - (st.wpos - st.rpos), w = st.wpos;
	plat::audio_unlock();
	// keep about two seconds ahead of the mixer, written outside the lock (only the mixer's reads need it)
	size_t want = room > 48000 ? room - 48000 : 0;
	if (want < 4096) return;
	if (!st.primed) {
		if (!next_source_frame(st.src[0]) || !next_source_frame(st.src[1])) { st.ended = true; return; }
		st.primed = true;
	}
	double step = (double)st.rate / 48000.0;
	size_t n = 0;
	for (; n < want; n++) {
		float t = (float)st.phase;
		float *o = &st.ring[((w + n) % kRing) * 2];
		o[0] = st.src[0][0] + (st.src[1][0] - st.src[0][0]) * t;
		o[1] = st.src[0][1] + (st.src[1][1] - st.src[0][1]) * t;
		st.phase += step;
		bool more = true;
		while (st.phase >= 1 && more) {
			st.phase -= 1;
			st.src[0][0] = st.src[1][0];
			st.src[0][1] = st.src[1][1];
			more = next_source_frame(st.src[1]);
		}
		if (!more) { st.ended = true; n++; break; }
	}
	plat::audio_lock();
	st.wpos = w + n;
	plat::audio_unlock();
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
	if (st.active) {
		float v = st.vol * master * group_vol[GROUP_MUSIC];
		for (int i = 0; i < frames && st.rpos < st.wpos; i++, st.rpos++) {
			const float *in = &st.ring[(st.rpos % kRing) * 2];
			out[2 * i] += in[0] * v;
			out[2 * i + 1] += in[1] * v;
		}
	}
	plat::audio_unlock();
	for (int i = 0; i < 2 * frames; i++) {
		float x = out[i];
		out[i] = x > 1 ? 1 : (x < -1 ? -1 : x);
	}
}

} // namespace audio
