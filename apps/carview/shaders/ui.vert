#version 450
// carview's UI layer (ui.h): one instanced quad per shape, in pixels.
layout(location = 0) in vec4 in_rect;
layout(location = 1) in vec4 in_p;
layout(location = 2) in vec4 in_q;
layout(location = 3) in vec4 in_r;
layout(location = 4) in vec4 in_m;
layout(location = 5) in uvec4 in_cw;  // color, color2, kind, flags

layout(push_constant) uniform Push {
  vec2 inv_half;  // scale * 2 / screen size
  vec2 offset;    // origin * 2 / screen size - 1 (0,0 virtual -> -1,-1 when full screen)
} pc;

layout(location = 0) out vec2 pix;
layout(location = 1) flat out vec4 rect;
layout(location = 2) flat out vec4 p;
layout(location = 3) flat out vec4 q;
layout(location = 4) flat out vec4 r;
layout(location = 5) flat out vec4 m;
layout(location = 6) flat out uvec4 cw;
layout(location = 7) out vec2 v_t;
layout(location = 8) flat out vec4 v_c0;
layout(location = 9) flat out vec4 v_c1;
layout(location = 10) flat out vec2 v_rot;

const vec2 kCorner[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));

void main() {
  vec2 c = kCorner[gl_VertexIndex];
  pix = mix(in_rect.xy, in_rect.zw, c);
  rect = in_rect;
  p = in_p;
  q = in_q;
  r = in_r;
  m = in_m;
  cw = in_cw;
  v_t = c;
  v_c0 = unpackUnorm4x8(in_cw.x).bgra;  // 0xAARRGGBB in memory as B, G, R, A
  v_c1 = unpackUnorm4x8(in_cw.y).bgra;
  bool is_rot = (in_cw.z == 4u || in_cw.z == 5u) && (in_p.y > 0.0);
  v_rot = is_rot ? vec2(cos(in_p.w), sin(in_p.w)) : vec2(1.0, 0.0);
  gl_Position = vec4(pix * pc.inv_half + pc.offset, 0.0, 1.0);
}
