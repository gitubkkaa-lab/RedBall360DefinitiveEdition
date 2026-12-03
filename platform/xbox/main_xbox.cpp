// Xbox 360 build (xsdk): the GPU draws the engine's quads in batches, a feeder thread mixes the audio, and
// controller 1 plays. The data folder sits beside the .xex: game:/data.
#include "../../src/engine/audio.h"
#include "../../src/engine/gfx.h"
#include "../../src/engine/platform.h"
#include "../../src/launcher/app.h"
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include <sys/stat.h>

extern "C" {
#include "redball360_shaders.h"
#include "xsdk/audio.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/splash.h"
#include "xsdk/texture.h"
#include "xsdk/thread.h"
}

static const char *kData = "game:/data/";
static const char *kSaves = "game:/saves/";

// ---- platform ----
static std::mutex audio_mutex;
namespace plat {
bool dev_mode = false;
bool read_file(const std::string &path, std::vector<uint8_t> &out) {
	FILE *f = fopen((kData + path).c_str(), "rb");
	if (!f) return false;
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	out.resize(n > 0 ? n : 0);
	size_t got = n > 0 ? fread(out.data(), 1, n, f) : 0;
	fclose(f);
	return (long)got == n;
}
bool load_save(const std::string &name, std::string &out) {
	FILE *f = fopen((kSaves + name + ".sav").c_str(), "rb");
	if (!f) return false;
	char buf[512];
	size_t n = fread(buf, 1, sizeof buf, f);
	fclose(f);
	out.assign(buf, n);
	return true;
}
void store_save(const std::string &name, const std::string &data) {
	mkdir("game:/saves", 0777);
	FILE *f = fopen((kSaves + name + ".sav").c_str(), "wb");
	if (!f) return;
	fwrite(data.data(), 1, data.size(), f);
	fclose(f); // closed at once: Xbox Home ends the title without flushing stdio
}
void log(const char *fmt, ...) {
	char buf[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	xsdk_log_write("%s", buf);
}
void audio_lock() { audio_mutex.lock(); }
void audio_unlock() { audio_mutex.unlock(); }
} // namespace plat

// ---- renderer: quads batched into GPU memory, a draw per run of one texture ----
namespace {
struct GpuVertex {
	float x, y, r, g, b, a, u, v;
};
const uint32_t kStride = sizeof(GpuVertex); // 32 bytes
const uint32_t kMaxQuads = 16000;           // a frame's worth; draws split in runs of 65535 / 6 quads
const uint32_t kBuffers = 2;

const XsdkVertexElement kLayout[] = {
	{.usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 0},
	{.usage = XSDK_USAGE_COLOR, .format = XSDK_VERTEX_FLOAT4, .offset_bytes = 8},
	{.usage = XSDK_USAGE_TEXCOORD, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 24},
};

XsdkShader vs, ps;
XsdkBlendState blend;
XsdkSamplerState sampler;
std::vector<XsdkTexture *> textures(1, nullptr);
XsdkTexture white;
volatile uint32_t *vbuf[kBuffers];
uint32_t fences[kBuffers];
volatile uint32_t *ibuf;
uint32_t cur = 0;            // which vertex buffer this frame fills
uint32_t quads = 0;          // quads written this frame
uint32_t run_start = 0;      // first quad of the run not yet drawn
int run_texture = -1;
uint32_t frame_address = 0;
uint32_t screen_w = 1280, screen_h = 720;
float push[4];

XsdkTexture *texture_of(int id) {
	return id > 0 && id < (int)textures.size() && textures[id] ? textures[id] : &white;
}

void flush() {
	if (quads == run_start) return;
	uint32_t count = quads - run_start;
	xsdk_gpu_invalidate(xsdk_gpu_address(vbuf[cur] + run_start * 4 * kStride / 4), count * 4 * kStride);
	xsdk_gpu_set_texture(SPRITE_FRAG_SAMPLER_0_0, texture_of(run_texture), &sampler);
	xsdk_gpu_set_vertices(0, xsdk_gpu_address(vbuf[cur] + run_start * 4 * kStride / 4), count * 4 * kStride);
	xsdk_gpu_draw_indexed(XSDK_PRIMITIVE_TRIANGLE_LIST, xsdk_gpu_address(ibuf), count * 6, false);
	run_start = quads;
}

uint32_t argb_of(const uint8_t *p) { return (uint32_t)p[3] << 24 | p[0] << 16 | p[1] << 8 | p[2]; }

bool make_texture(XsdkTexture *t, int w, int h, const uint8_t *rgba) {
	if (!NT_SUCCESS(xsdk_texture_create(t, XSDK_FORMAT_A8R8G8B8, w, h, 1, true))) return false;
	std::vector<uint32_t> texels((size_t)w * h);
	for (size_t i = 0; i < texels.size(); i++) texels[i] = argb_of(rgba + i * 4);
	xsdk_texture_upload(t, 0, texels.data(), w * 4);
	xsdk_gpu_invalidate(t->address, t->size_bytes);
	return true;
}
} // namespace

namespace gfx {
int create_texture(int w, int h, const uint8_t *rgba) {
	XsdkTexture *t = new XsdkTexture();
	if (!make_texture(t, w, h, rgba)) {
		plat::log("gfx: texture %dx%d failed", w, h);
		delete t;
		return 0;
	}
	textures.push_back(t);
	return (int)textures.size() - 1;
}
void destroy_texture(int id) {
	if (id <= 0 || id >= (int)textures.size() || !textures[id]) return;
	// the GPU may still read it: wait for what's queued
	xsdk_gpu_wait(xsdk_gpu_fence(), 1000);
	xsdk_texture_free(textures[id]);
	delete textures[id];
	textures[id] = nullptr;
}
void begin_frame(uint32_t clear_rgb) {
	// this buffer's last frame must be done before it's written again
	if (fences[cur]) xsdk_gpu_wait(fences[cur], 1000);
	quads = run_start = 0;
	run_texture = -1;
	xsdk_gpu_set_target(screen_w, screen_h);
	xsdk_gpu_set_shaders(&vs, &ps);
	xsdk_built_shader_set_literals(&sprite_vert);
	xsdk_built_shader_set_literals(&sprite_frag);
	push[0] = 2.0f / screen_w;
	push[1] = -2.0f / screen_h;
	push[2] = push[3] = 0;
	xsdk_gpu_set_vertex_constants(SPRITE_VERT_PUSH, push, SPRITE_VERT_PUSH_REGISTERS);
	xsdk_gpu_set_blend(&blend);
	float r = (clear_rgb >> 16 & 255) / 255.0f, g = (clear_rgb >> 8 & 255) / 255.0f, b = (clear_rgb & 255) / 255.0f;
	Vertex bg[4] = {{0, 0, 0, 0, r, g, b, 1}, {(float)kScreenW, 0, 1, 0, r, g, b, 1}, {(float)kScreenW, (float)kScreenH, 1, 1, r, g, b, 1}, {0, (float)kScreenH, 0, 1, r, g, b, 1}};
	draw_quad(0, bg);
}
void draw_quad(int texture, const Vertex v[4]) {
	if (quads >= kMaxQuads) return;
	if (texture != run_texture) {
		flush();
		run_texture = texture;
	}
	// the engine draws at 1280x720; the display may be smaller (interlaced outputs)
	float sx = screen_w / (float)kScreenW, sy = screen_h / (float)kScreenH;
	volatile uint32_t *out = vbuf[cur] + quads * 4 * kStride / 4;
	for (int i = 0; i < 4; i++) {
		GpuVertex gv = {v[i].x * sx, v[i].y * sy, v[i].r, v[i].g, v[i].b, v[i].a, v[i].u, v[i].v};
		uint32_t words[8];
		memcpy(words, &gv, sizeof words);
		for (int k = 0; k < 8; k++) out[i * 8 + k] = words[k]; // volatile 32-bit stores (docs/PITFALLS.md)
	}
	quads++;
	if (quads - run_start >= 65535 / 6) flush(); // a draw takes up to 65535 indices
}
void end_frame() {
	flush();
	xsdk_gpu_resolve(frame_address, screen_w, screen_h, 0xFF000000);
	fences[cur] = xsdk_gpu_fence();
	cur = (cur + 1) % kBuffers;
}
} // namespace gfx

static bool gpu_setup() {
	if (!NT_SUCCESS(xsdk_shader_load(&vs, sprite_vert.container, sprite_vert.container_bytes)) ||
		!NT_SUCCESS(xsdk_shader_load(&ps, sprite_frag.container, sprite_frag.container_bytes))) {
		plat::log("redball360: the shaders didn't load");
		return false;
	}
	const uint32_t strides[] = {kStride};
	if (!NT_SUCCESS(xsdk_shader_set_vertex_layout(&vs, kLayout, sizeof kLayout / sizeof kLayout[0], strides))) {
		plat::log("redball360: the vertex layout failed");
		return false;
	}
	// premultiplied alpha
	XsdkBlend b = {};
	b.color_source = XSDK_BLEND_ONE;
	b.color_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA;
	b.color_op = XSDK_BLEND_OP_ADD;
	b.alpha_source = XSDK_BLEND_ONE;
	b.alpha_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA;
	b.alpha_op = XSDK_BLEND_OP_ADD;
	b.write_mask = XSDK_WRITE_ALL;
	xsdk_gpu_blend_state(&blend, &b);
	XsdkSampler s = {};
	s.mag_filter = XSDK_FILTER_LINEAR;
	s.min_filter = XSDK_FILTER_LINEAR;
	s.mip_filter = XSDK_FILTER_POINT;
	s.address_u = XSDK_ADDRESS_CLAMP;
	s.address_v = XSDK_ADDRESS_CLAMP;
	s.address_w = XSDK_ADDRESS_CLAMP;
	xsdk_texture_sampler_state(&sampler, &s);
	std::vector<uint8_t> w(8 * 8 * 4, 255); // untextured quads sample white
	if (!make_texture(&white, 8, 8, w.data())) return false;
	for (uint32_t i = 0; i < kBuffers; i++) {
		vbuf[i] = xsdk_gpu_alloc(kMaxQuads * 4 * kStride);
		if (!vbuf[i]) return false;
	}
	// one index list for every run: quad q is corners 4q..4q+3; runs restart at their own vertices
	const uint32_t max_run = 65535 / 6;
	ibuf = xsdk_gpu_alloc(max_run * 12);
	if (!ibuf) return false;
	for (uint32_t q = 0; q < max_run; q++) {
		uint16_t i[6] = {(uint16_t)(q * 4), (uint16_t)(q * 4 + 1), (uint16_t)(q * 4 + 2), (uint16_t)(q * 4), (uint16_t)(q * 4 + 2), (uint16_t)(q * 4 + 3)};
		uint32_t words[3];
		memcpy(words, i, sizeof words);
		for (int k = 0; k < 3; k++) ibuf[q * 3 + k] = words[k];
	}
	xsdk_gpu_invalidate(xsdk_gpu_address(ibuf), max_run * 12);
	return true;
}

// ---- audio: the feeder mixes stereo into the driver's 6 channels ----
static volatile bool audio_running = false;
static uint32_t feed(void *) {
	static float stereo[256 * 2];
	while (audio_running) {
		float *frame;
		NTSTATUS status = xsdk_audio_next_frame(100, &frame);
		if (status == STATUS_IO_TIMEOUT) continue;
		if (status != STATUS_SUCCESS) return 0;
		audio::mix(stereo, 256);
		for (int i = 0; i < 256; i++) {
			frame[XSDK_AUDIO_FRONT_LEFT * 256 + i] = stereo[i * 2];
			frame[XSDK_AUDIO_FRONT_RIGHT * 256 + i] = stereo[i * 2 + 1];
		}
		for (int c = 2; c < 6; c++)
			for (int i = 0; i < 256; i++) frame[c * 256 + i] = 0;
		xsdk_audio_queue_frame();
	}
	return 0;
}

// ---- input ----
static void read_pad(bool down[BTN_COUNT]) {
	for (int i = 0; i < BTN_COUNT; i++) down[i] = false;
	for (uint32_t user = 0; user < 4; user++) {
		INPUT_STATE st = {};
		if (XamInputGetState(user, 0, &st) != ERROR_SUCCESS) continue;
		const INPUT_GAMEPAD &p = st.gamepad;
		const int dz = 12000;
		down[BTN_LEFT] |= (p.buttons & INPUT_GAMEPAD_DPAD_LEFT) || p.thumb_lx < -dz;
		down[BTN_RIGHT] |= (p.buttons & INPUT_GAMEPAD_DPAD_RIGHT) || p.thumb_lx > dz;
		down[BTN_UP] |= (p.buttons & INPUT_GAMEPAD_DPAD_UP) || p.thumb_ly > dz + 4000;
		down[BTN_DOWN] |= (p.buttons & INPUT_GAMEPAD_DPAD_DOWN) || p.thumb_ly < -dz - 4000;
		down[BTN_A] |= (p.buttons & INPUT_GAMEPAD_A) != 0;
		down[BTN_B] |= (p.buttons & INPUT_GAMEPAD_B) != 0;
		down[BTN_X] |= (p.buttons & INPUT_GAMEPAD_X) != 0;
		down[BTN_Y] |= (p.buttons & INPUT_GAMEPAD_Y) != 0;
		down[BTN_START] |= (p.buttons & INPUT_GAMEPAD_START) != 0;
		down[BTN_BACK] |= (p.buttons & INPUT_GAMEPAD_BACK) != 0;
		down[BTN_LB] |= (p.buttons & INPUT_GAMEPAD_LEFT_SHOULDER) != 0;
		down[BTN_RB] |= (p.buttons & INPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
	}
}

int main() {
	plat::log("redball360: starting");
	xsdk_splash_show(1500);
	if (!NT_SUCCESS(xsdk_gpu_open())) {
		plat::log("redball360: xsdk_gpu_open failed");
		return 1;
	}
	if (!gpu_setup()) return 1;
	if (!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &screen_w, &screen_h))) {
		plat::log("redball360: xsdk_present_open failed");
		return 1;
	}
	HANDLE feeder = 0;
	if (NT_SUCCESS(xsdk_audio_open(0))) {
		audio_running = true;
		if (!NT_SUCCESS(xsdk_thread_create(&feeder, 64 * 1024, feed, nullptr))) plat::log("redball360: no audio thread");
	}
	if (!app::init()) {
		plat::log("redball360: data folder missing or incomplete (game:/data)");
		return 1;
	}
	bool prev[BTN_COUNT] = {};
	auto last = std::chrono::steady_clock::now();
	double acc = 0;
	for (;;) {
		bool down[BTN_COUNT];
		read_pad(down);
		auto now = std::chrono::steady_clock::now();
		acc += std::chrono::duration<double>(now - last).count();
		last = now;
		if (acc > 0.25) acc = 0.25;
		double dt = 1.0 / app::frame_rate();
		bool first = true;
		while (acc >= dt) {
			Input in;
			for (int i = 0; i < BTN_COUNT; i++) {
				in.down[i] = down[i];
				in.pressed[i] = first && down[i] && !prev[i];
			}
			if (first)
				for (int i = 0; i < BTN_COUNT; i++) prev[i] = down[i];
			first = false;
			app::tick(in);
			acc -= dt;
			dt = 1.0 / app::frame_rate();
		}
		uint32_t address;
		if (!NT_SUCCESS(xsdk_present_begin(&address, 5000))) {
			plat::log("redball360: xsdk_present_begin failed");
			break;
		}
		frame_address = address;
		app::render();
		xsdk_present_end();
	}
	app::shutdown();
	audio_running = false;
	xsdk_audio_close();
	(void)feeder;
	xsdk_present_close();
	xsdk_gpu_close();
	return 0;
}
