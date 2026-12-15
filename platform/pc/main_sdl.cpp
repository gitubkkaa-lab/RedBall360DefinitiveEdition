// PC build (SDL3): a window, keyboard and gamepads, audio. Also a headless test mode:
//   redball360 --data DIR --script FILE
// where FILE lists "tick command" lines: "down BUTTON", "up BUTTON", "tap BUTTON",
// "shot out.png", "quit". Ticks count fixed updates of whatever runs (launcher 60/s, games their own rate).
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "../../src/engine/audio.h"
#include "../../src/engine/gfx.h"
#include "../../src/engine/platform.h"
#include "../../src/launcher/app.h"
#include <cstdarg>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

static SDL_Renderer *renderer;
static SDL_Texture *target;
static std::vector<SDL_Texture *> textures(1, nullptr);
// each texture's alpha as white (the colour transforms' add term draws with it, additively)
static std::vector<SDL_Texture *> silhouettes(1, nullptr);
static std::string data_dir = "data", save_dir;
static SDL_AudioStream *audio_stream;
// SDL's software renderer ignores premultiplied blending on rotated quads; the headless test
// mode (software only) un-premultiplies textures and uses straight alpha instead.
static bool straight_alpha = false;

// ---- platform ----
namespace plat {
bool dev_mode = false;
bool read_file(const std::string &path, std::vector<uint8_t> &out) {
	std::ifstream f(data_dir + "/" + path, std::ios::binary);
	if (!f) return false;
	out.assign(std::istreambuf_iterator<char>(f), {});
	return true;
}
std::string data_path(const std::string &path) { return data_dir + "/" + path; }
// Profiles: a PC has no accounts, so one, "Jogador", is chosen from the start and keeps its saves in the save
// folder itself. RB_PROFILES="Ana,Beto" lists those instead, none chosen, each saving in perfis/<name>/ (to test
// the launcher's profile menu).
static std::vector<Profile> pc_profiles;
static int pc_chosen = -1;
static std::string profile_dir() {
	if (pc_chosen < 0) return "";
	if (!getenv("RB_PROFILES")) return save_dir;
	return save_dir + "perfis/" + pc_profiles[pc_chosen].name + "/";
}
static void init_profiles() {
	const char *env = getenv("RB_PROFILES");
	if (!env) {
		pc_profiles.push_back({0, "Jogador"});
		pc_chosen = 0;
		return;
	}
	std::stringstream ss(env);
	std::string n;
	while (std::getline(ss, n, ',') && pc_profiles.size() < 4)
		if (!n.empty()) pc_profiles.push_back({(int)pc_profiles.size(), n});
}
std::vector<Profile> profiles() { return pc_profiles; }
bool show_sign_in() { return false; }
void choose_profile(int slot) {
	pc_chosen = slot >= 0 && slot < (int)pc_profiles.size() ? slot : -1;
	if (pc_chosen >= 0 && getenv("RB_PROFILES")) {
		SDL_CreateDirectory((save_dir + "perfis").c_str());
		SDL_CreateDirectory(profile_dir().c_str());
	}
}
ProfileState profile_state() { return pc_chosen >= 0 ? PROFILE_READY : PROFILE_NONE; }
std::string profile_name() { return pc_chosen >= 0 ? pc_profiles[pc_chosen].name : ""; }
bool system_ui_open() { return false; }

bool load_config(std::string &out) {
	std::ifstream f(save_dir + "config.txt", std::ios::binary);
	if (!f) return false;
	out.assign(std::istreambuf_iterator<char>(f), {});
	return true;
}
void store_config(const std::string &data) {
	std::ofstream f(save_dir + "config.txt", std::ios::binary);
	f << data;
}

bool load_save(const std::string &name, std::string &out) {
	if (pc_chosen < 0) return false;
	std::ifstream f(profile_dir() + name + ".sav", std::ios::binary);
	if (!f) return false;
	out.assign(std::istreambuf_iterator<char>(f), {});
	return true;
}
void store_save(const std::string &name, const std::string &data) {
	if (pc_chosen < 0) return;
	std::ofstream f(profile_dir() + name + ".sav", std::ios::binary);
	f << data;
}
void use_core(int) {}
void log(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
}
void audio_lock() {
	if (audio_stream) SDL_LockAudioStream(audio_stream);
}
void audio_unlock() {
	if (audio_stream) SDL_UnlockAudioStream(audio_stream);
}
} // namespace plat

// ---- renderer ----
namespace gfx {
int create_texture(int w, int h, const uint8_t *rgba) {
	SDL_Texture *t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
	if (!t) return 0;
	if (straight_alpha) {
		std::vector<uint8_t> px(rgba, rgba + (size_t)w * h * 4);
		for (size_t i = 0; i < px.size(); i += 4) {
			unsigned a = px[i + 3];
			for (int k = 0; k < 3; k++) px[i + k] = a ? (uint8_t)SDL_min(255u, px[i + k] * 255u / a) : 0;
		}
		SDL_UpdateTexture(t, nullptr, px.data(), w * 4);
	} else {
		SDL_UpdateTexture(t, nullptr, rgba, w * 4);
	}
	SDL_SetTextureBlendMode(t, straight_alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_BLEND_PREMULTIPLIED);
	SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
	textures.push_back(t);
	SDL_Texture *sil = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
	if (sil) {
		std::vector<uint8_t> px((size_t)w * h * 4);
		for (size_t i = 0; i < px.size(); i += 4) {
			uint8_t a = rgba[i + 3];
			px[i] = px[i + 1] = px[i + 2] = straight_alpha ? 255 : a;
			px[i + 3] = a;
		}
		SDL_UpdateTexture(sil, nullptr, px.data(), w * 4);
		SDL_SetTextureBlendMode(sil, straight_alpha ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_ADD_PREMULTIPLIED);
		SDL_SetTextureScaleMode(sil, SDL_SCALEMODE_LINEAR);
	}
	silhouettes.push_back(sil);
	return (int)textures.size() - 1;
}
void destroy_texture(int id) {
	if (id > 0 && id < (int)textures.size() && textures[id]) {
		SDL_DestroyTexture(textures[id]);
		textures[id] = nullptr;
		if (silhouettes[id]) SDL_DestroyTexture(silhouettes[id]);
		silhouettes[id] = nullptr;
	}
}
void begin_frame(uint32_t rgb) {
	SDL_SetRenderTarget(renderer, target);
	SDL_SetRenderDrawColor(renderer, rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255, 255);
	SDL_RenderClear(renderer);
	SDL_SetRenderDrawBlendMode(renderer, straight_alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_BLEND_PREMULTIPLIED);
}
static void draw_one(SDL_Texture *t, const Vertex q[4], SDL_Texture *sil) {
	SDL_Vertex v[4];
	for (int i = 0; i < 4; i++) {
		v[i].position = {q[i].x, q[i].y};
		float a = q[i].a, k = straight_alpha && a > 0 ? 1 / a : 1;
		v[i].color = {q[i].r * k, q[i].g * k, q[i].b * k, a};
		v[i].tex_coord = {q[i].u, q[i].v};
	}
	static const int idx[6] = {0, 1, 2, 0, 2, 3};
	if (!SDL_RenderGeometry(renderer, t, v, 4, idx, 6)) {
		static int errors = 0;
		if (errors++ < 5) plat::log("gfx: SDL_RenderGeometry: %s", SDL_GetError());
	}
	// the added colour: a second pass of the texture's alpha, additive
	bool add = false;
	for (int i = 0; i < 4; i++) add |= q[i].ar > 0 || q[i].ag > 0 || q[i].ab > 0;
	if (!add || (t && !sil)) return;
	for (int i = 0; i < 4; i++) v[i].color = {SDL_min(q[i].ar, 1.0f), SDL_min(q[i].ag, 1.0f), SDL_min(q[i].ab, 1.0f), 1};
	if (!t) SDL_SetRenderDrawBlendMode(renderer, straight_alpha ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_ADD_PREMULTIPLIED);
	SDL_RenderGeometry(renderer, sil, v, 4, idx, 6);
	if (!t) SDL_SetRenderDrawBlendMode(renderer, straight_alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_BLEND_PREMULTIPLIED);
}
void draw_quad(int texture, const Vertex q[4]) {
	SDL_Texture *t = texture > 0 && texture < (int)textures.size() ? textures[texture] : nullptr;
	SDL_Texture *sil = t ? silhouettes[texture] : nullptr;
	// SDL's software renderer (the headless tests) overflows an int on big textured triangles and silently drops
	// them: a big quad goes in pieces there
	float span = 0;
	for (int i = 0; i < 4; i++) span = SDL_max(span, SDL_max(SDL_fabsf(q[i].x - q[(i + 1) % 4].x), SDL_fabsf(q[i].y - q[(i + 1) % 4].y)));
	int n = straight_alpha && t ? (int)SDL_ceilf(span / 256) : 1;
	if (n <= 1) {
		draw_one(t, q, sil);
		return;
	}
	auto at = [&](float s, float r) {
		// bilinear across the quad: s along 0->1, r along 0->3
		Vertex top, bottom, out;
		const float *a = &q[0].x, *b = &q[1].x, *c = &q[3].x, *d = &q[2].x;
		float *pt = &top.x, *pb = &bottom.x, *po = &out.x;
		for (int k = 0; k < 11; k++) { // every float of a Vertex
			pt[k] = a[k] + (b[k] - a[k]) * s;
			pb[k] = c[k] + (d[k] - c[k]) * s;
			po[k] = pt[k] + (pb[k] - pt[k]) * r;
		}
		return out;
	};
	for (int j = 0; j < n; j++)
		for (int i = 0; i < n; i++) {
			float s0 = i / (float)n, s1 = (i + 1) / (float)n, r0 = j / (float)n, r1 = (j + 1) / (float)n;
			Vertex p[4] = {at(s0, r0), at(s1, r0), at(s1, r1), at(s0, r1)};
			draw_one(t, p, sil);
		}
}
void end_frame() {}
} // namespace gfx

static void SDLCALL audio_callback(void *, SDL_AudioStream *stream, int additional, int) {
	static std::vector<float> buf;
	int frames = additional / 8;
	if (frames <= 0) return;
	buf.resize(frames * 2);
	audio::mix(buf.data(), frames);
	SDL_PutAudioStreamData(stream, buf.data(), frames * 8);
}

static const std::map<std::string, Button> kNames = {
	{"LEFT", BTN_LEFT}, {"RIGHT", BTN_RIGHT}, {"UP", BTN_UP}, {"DOWN", BTN_DOWN}, {"A", BTN_A}, {"B", BTN_B},
	{"X", BTN_X}, {"Y", BTN_Y}, {"START", BTN_START}, {"BACK", BTN_BACK}, {"LB", BTN_LB}, {"RB", BTN_RB}};

static bool key_button(SDL_Keycode k, Button &b) {
	switch (k) {
	case SDLK_LEFT: case SDLK_A: b = BTN_LEFT; return true;
	case SDLK_RIGHT: case SDLK_D: b = BTN_RIGHT; return true;
	case SDLK_UP: case SDLK_W: b = BTN_UP; return true;
	case SDLK_DOWN: case SDLK_S: b = BTN_DOWN; return true;
	case SDLK_SPACE: case SDLK_Z: b = BTN_A; return true;
	case SDLK_BACKSPACE: case SDLK_C: b = BTN_B; return true;
	case SDLK_R: case SDLK_X: b = BTN_X; return true;
	case SDLK_M: b = BTN_Y; return true;
	case SDLK_RETURN: case SDLK_P: b = BTN_START; return true;
	case SDLK_ESCAPE: b = BTN_BACK; return true;
	case SDLK_Q: b = BTN_LB; return true;
	case SDLK_E: b = BTN_RB; return true;
	default: return false;
	}
}

static void save_shot(const std::string &path) {
	SDL_SetRenderTarget(renderer, target);
	SDL_Surface *s = SDL_RenderReadPixels(renderer, nullptr);
	if (!s) return;
	SDL_Surface *c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_ABGR8888);
	stbi_write_png(path.c_str(), c->w, c->h, 4, c->pixels, c->pitch);
	SDL_DestroySurface(c);
	SDL_DestroySurface(s);
}

// headless: the mixer's output, 48 kHz stereo float, written as the ticks run
static FILE *audio_out;

struct ScriptLine {
	long tick;
	std::string cmd, arg;
};

int main(int argc, char **argv) {
	std::string script_path;
	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--data") && i + 1 < argc) data_dir = argv[++i];
		else if (!strcmp(argv[i], "--script") && i + 1 < argc) script_path = argv[++i];
		else if (!strcmp(argv[i], "--dev")) plat::dev_mode = true;
		else if (!strcmp(argv[i], "--audio-out") && i + 1 < argc) audio_out = fopen(argv[++i], "wb");
	}
	bool headless = !script_path.empty();
	if (headless) {
		straight_alpha = true;
		// the test drives the mixer itself (--audio-out); the device stays silent
		SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
		SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
	} else if (data_dir == "data") {
		const char *base = SDL_GetBasePath();
		if (base) data_dir = std::string(base) + "data";
	}
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return 1;
	}
	if (headless) {
		save_dir = "./";
	} else {
		char *pref = SDL_GetPrefPath("RedBall360", "DefinitiveEdition");
		save_dir = pref ? pref : "./";
		SDL_free(pref);
	}
	plat::init_profiles();
	SDL_Window *win = SDL_CreateWindow("Red Ball 360 Definitive Edition", 1280, 720, SDL_WINDOW_RESIZABLE);
	renderer = SDL_CreateRenderer(win, headless ? "software" : nullptr);
	if (!win || !renderer) {
		fprintf(stderr, "window: %s\n", SDL_GetError());
		return 1;
	}
	SDL_SetRenderVSync(renderer, 1);
	target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, gfx::kScreenW, gfx::kScreenH);
	SDL_SetTextureScaleMode(target, SDL_SCALEMODE_LINEAR);

	SDL_AudioSpec spec = {SDL_AUDIO_F32, 2, 48000};
	if (!headless) audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_callback, nullptr);
	if (audio_stream) SDL_ResumeAudioStreamDevice(audio_stream);

	if (!app::init()) {
		fprintf(stderr, "data folder not found or incomplete: %s\n", data_dir.c_str());
		return 1;
	}

	std::vector<ScriptLine> script;
	if (headless) {
		std::ifstream f(script_path);
		std::string line;
		while (std::getline(f, line)) {
			std::istringstream is(line);
			ScriptLine s;
			if (is >> s.tick >> s.cmd) {
				is >> s.arg;
				script.push_back(s);
			}
		}
	}
	size_t next = 0;
	long tick_no = 0;
	bool down[BTN_COUNT] = {}, prev[BTN_COUNT] = {}, tap_release[BTN_COUNT] = {};
	bool running = true;
	Uint64 last = SDL_GetPerformanceCounter();
	double acc = 0;
	SDL_Gamepad *pads[4] = {};

	while (running) {
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			Button b;
			switch (e.type) {
			case SDL_EVENT_QUIT: running = false; break;
			case SDL_EVENT_KEY_DOWN:
				if (e.key.key == SDLK_F11) SDL_SetWindowFullscreen(win, !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
				if (!e.key.repeat && key_button(e.key.key, b)) down[b] = true;
				break;
			case SDL_EVENT_KEY_UP:
				if (key_button(e.key.key, b)) down[b] = false;
				break;
			case SDL_EVENT_GAMEPAD_ADDED:
				for (auto &p : pads)
					if (!p) { p = SDL_OpenGamepad(e.gdevice.which); break; }
				break;
			}
		}
		// gamepads add to the keyboard
		bool pad[BTN_COUNT] = {};
		for (auto *p : pads) {
			if (!p) continue;
			float lx = SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
			float ly = SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
			pad[BTN_LEFT] |= lx < -0.4f || SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
			pad[BTN_RIGHT] |= lx > 0.4f || SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
			pad[BTN_UP] |= ly < -0.5f || SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_DPAD_UP);
			pad[BTN_DOWN] |= ly > 0.5f || SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
			pad[BTN_A] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_SOUTH);
			pad[BTN_B] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_EAST);
			pad[BTN_X] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_WEST);
			pad[BTN_Y] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_NORTH);
			pad[BTN_START] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_START);
			pad[BTN_BACK] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_BACK);
			pad[BTN_LB] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
			pad[BTN_RB] |= SDL_GetGamepadButton(p, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
		}

		int steps;
		if (headless) {
			steps = 1;
		} else {
			Uint64 now = SDL_GetPerformanceCounter();
			acc += (double)(now - last) / SDL_GetPerformanceFrequency();
			last = now;
			double dt = 1.0 / app::frame_rate();
			if (acc > 0.25) acc = 0.25;
			steps = (int)(acc / dt);
			acc -= steps * dt;
		}
		for (int s = 0; s < steps; s++) {
			if (headless) {
				for (int i = 0; i < BTN_COUNT; i++)
					if (tap_release[i]) down[i] = tap_release[i] = false;
				while (next < script.size() && script[next].tick <= tick_no) {
					ScriptLine &l = script[next++];
					auto it = kNames.find(l.arg);
					if (l.cmd == "down" && it != kNames.end()) down[it->second] = true;
					else if (l.cmd == "up" && it != kNames.end()) down[it->second] = false;
					else if (l.cmd == "tap" && it != kNames.end()) down[it->second] = tap_release[it->second] = true;
					else if (l.cmd == "shot") {
						app::render();
						save_shot(l.arg);
					} else if (l.cmd == "quit") running = false;
				}
			}
			Input in;
			for (int i = 0; i < BTN_COUNT; i++) {
				in.down[i] = down[i] || pad[i];
				in.pressed[i] = in.down[i] && !prev[i];
				prev[i] = in.down[i];
				if (in.pressed[i]) in.pad = 0; // the keyboard and the controllers: player 1's
			}
			app::tick(in);
			tick_no++;
			if (audio_out) {
				static std::vector<float> buf;
				int frames = (int)(48000 / app::frame_rate());
				buf.resize(frames * 2);
				audio::mix(buf.data(), frames);
				fwrite(buf.data(), sizeof(float), buf.size(), audio_out);
			}
		}
		if (headless) continue;
		app::render();
		SDL_SetRenderTarget(renderer, nullptr);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderClear(renderer);
		int ww, wh;
		SDL_GetRenderOutputSize(renderer, &ww, &wh);
		float sc = SDL_min(ww / 1280.0f, wh / 720.0f);
		SDL_FRect dst = {(ww - 1280 * sc) / 2, (wh - 720 * sc) / 2, 1280 * sc, 720 * sc};
		SDL_RenderTexture(renderer, target, nullptr, &dst);
		SDL_RenderPresent(renderer);
	}
	app::shutdown();
	SDL_Quit();
	return 0;
}
