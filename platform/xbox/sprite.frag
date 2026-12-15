#version 450
// The texel (premultiplied) times the colour multiplier, plus the added colour where the texel is opaque.
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_color;
layout(location = 2) in vec4 v_add;
layout(location = 0) out vec4 o_color;
layout(set = 0, binding = 0) uniform sampler2D u_texture;

void main()
{
	vec4 t = texture(u_texture, v_uv);
	o_color = v_color * t + vec4(v_add.rgb * t.a, 0.0);
}
