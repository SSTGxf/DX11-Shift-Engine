#version 450
// carview's fast-path UI fragment shader: single-tap textured glyphs/sprites
// and flat solid/gradient rects with minimal register footprint at 5K Retina.
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_color;
layout(location = 2) flat in float v_alpha_mul;

layout(set = 0, binding = 1) uniform sampler2D atlas;

layout(location = 0) out vec4 out_color;

void main() {
  vec4 c = (v_uv.x >= 0.0) ? (textureLod(atlas, v_uv, 0.0) * v_color) : v_color;
  out_color = vec4(c.rgb * c.a, c.a * v_alpha_mul);
}
