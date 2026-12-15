#version 450
// A corner of a sprite: screen pixels, its colour multiplier (premultiplied), texture coordinates and the colour
// added (premultiplied, location 3: TEXCOORD index 1).
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec4 a_color;
layout(location = 2) in vec2 a_uv;
layout(location = 3) in vec4 a_add;
layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_color;
layout(location = 2) out vec4 v_add;
// xy: 2 / width, -2 / height, so pixels map to clip space, y up.
layout(push_constant) uniform Push { vec4 scale; } pc;

void main()
{
	gl_Position = vec4(a_position.x * pc.scale.x - 1.0, a_position.y * pc.scale.y + 1.0, 0.0, 1.0);
	v_uv = a_uv;
	v_color = a_color;
	v_add = a_add;
}
