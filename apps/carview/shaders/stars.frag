#version 450
// carview starfield instanced quad fragment shader (SPEC-SKY-AND-TOD §3.3).
layout(constant_id = 0) const bool kLinearOut = false;

layout(location = 0) in float v_alpha;
layout(location = 1) in vec2 v_uv;
layout(location = 0) out vec4 out_color;

void main() {
  if (v_alpha <= 0.0005) discard;
  // Exact SPEC-SKY-AND-TOD §3.3 star colour (1.0, 1.0, 1.0) and premultiplied alpha.
  float a = clamp(v_alpha, 0.0, 1.0);
  float out_a = kLinearOut ? a : pow(a, 1.0 / 2.2);
  out_color = vec4(vec3(out_a), out_a);
}
