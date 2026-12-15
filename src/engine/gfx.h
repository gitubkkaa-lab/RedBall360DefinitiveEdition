// Renderer interface: textured quads with premultiplied alpha. Each platform implements it
// (platform/pc with SDL3, platform/xbox with xsdk's GPU layer).
#pragma once
#include <cstdint>

namespace gfx {

constexpr int kScreenW = 1280;
constexpr int kScreenH = 720;

struct Vertex {
	float x, y;       // screen pixels, origin top left
	float u, v;       // 0..1
	float r, g, b, a; // multiplier, premultiplied (r,g,b already scaled by a)
	// added colour (Flash colour transforms' add term), premultiplied: out += (ar,ag,ab) * texel alpha
	float ar = 0, ag = 0, ab = 0;
};

// Creates a texture from premultiplied RGBA8 pixels (row major, 4 bytes a texel). Returns an id > 0.
int create_texture(int w, int h, const uint8_t *rgba);
void destroy_texture(int id);

// Frame: begin, any number of quads, end. Quads are drawn in order.
void begin_frame(uint32_t clear_rgb);
// Four corners in order: top-left, top-right, bottom-right, bottom-left.
void draw_quad(int texture, const Vertex v[4]);
// A solid rectangle (texture 0 draws untextured).
void end_frame();

} // namespace gfx
