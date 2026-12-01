#version 450
// carview's fast-path UI vertex shader: plain textured quads (glyphs/sprites)
// and flat solid/gradient rects sharing the exact ui::Instance vertex buffer.
layout(location = 0) in vec4 in_rect;
layout(location = 1) in vec4 in_q;
layout(location = 2) in uvec4 in_cw;  // color, color2, kind, flags

layout(push_constant) uniform Push {
  vec2 inv_half;  // scale * 2 / screen size
  vec2 offset;    // origin * 2 / screen size - 1
} pc;

layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_color;
layout(location = 2) flat out float v_alpha_mul;

const vec2 kCorner[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));

void main() {
  vec2 c = kCorner[gl_VertexIndex];
  vec2 pix = mix(in_rect.xy, in_rect.zw, c);
  gl_Position = vec4(pix * pc.inv_half + pc.offset, 0.0, 1.0);
  bool is_tex = (in_cw.z == 4u);
  v_uv = is_tex ? mix(in_q.xy, in_q.zw, c) : vec2(-1.0);
  vec4 c0 = unpackUnorm4x8(in_cw.x).bgra;
  vec4 c1 = unpackUnorm4x8(in_cw.y).bgra;
  v_color = is_tex ? c0 : mix(c0, c1, c.y);
  v_alpha_mul = ((in_cw.w & 32u) != 0u) ? 0.0 : 1.0;
}
