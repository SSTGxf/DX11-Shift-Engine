#version 450
// carview starfield instanced quads from realtimesky.zip/Stars.bin (SPEC-SKY-AND-TOD §3.3).
// Draws 6 vertices (2 triangles) per star instance — avoids POINT_LIST / gl_PointSize for DX12 & Metal parity.
layout(constant_id = 1) const bool kReverseZ = false;

layout(location = 0) in vec4 in_star;  // per-instance: xyz unit direction (celestial sphere), w brightness [0..1]

layout(push_constant) uniform StarPush {
  mat4 view_proj_rot;  // view_projection * world_rotation (translation zeroed, camera at origin)
  vec4 params;         // StarPowers = (0.25, 0.97, 7.0, StarFade)
  vec4 viewport_inv;   // xy = 1/width, 1/height; z = sidereal_angle_rad; w = point_size_px (1.0 at 720p)
} pc;

layout(location = 0) out float v_alpha;
layout(location = 1) out vec2 v_uv;

void main() {
  const vec2 corners[6] = vec2[6](
      vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0),
      vec2(-1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, 1.0));
  vec2 corner = corners[gl_VertexIndex % 6];
  v_uv = corner * 0.5 + 0.5;

  // Sidereal rotation around fixed horizontal XZ axis (cos 10 deg, 0, sin 10 deg)
  // advancing on real-time dt at 0.03 deg/real-second (SPEC-SKY-AND-TOD §3.3).
  const vec3 kAxis = vec3(0.98480775, 0.0, 0.17364818);
  float c = cos(pc.viewport_inv.z), s = sin(pc.viewport_inv.z);
  vec3 dir = in_star.xyz * c + cross(kAxis, in_star.xyz) * s + kAxis * dot(kAxis, in_star.xyz) * (1.0 - c);
  // Hide stars below the horizon.
  if (dir.y < 0.0 || pc.params.w < 0.002) {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    v_alpha = 0.0;
    return;
  }
  // Exact StarPowers = (0.25, 0.97, 7.0, StarFade):
  // star_alpha = StarFade * pow(clamp((w - 0.25) / (0.97 - 0.25), 0, 1), 7.0)
  float t = clamp((in_star.w - pc.params.x) / max(pc.params.y - pc.params.x, 1e-4), 0.0, 1.0);
  float horizon = smoothstep(0.0, 0.12, dir.y);
  v_alpha = pc.params.w * pow(t, pc.params.z + 2.5) * horizon * 0.42;
  if (v_alpha <= 0.0005) {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    v_alpha = 0.0;
    return;
  }
  vec4 clip = pc.view_proj_rot * vec4(dir, 0.0);
  if (clip.w <= 1e-4) {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    v_alpha = 0.0;
    return;
  }
  // Scale 1.0 px native 720p point size by viewport_height / 720.0 so stars preserve weight at 1440p/4K.
  float res_scale = clamp((1.0 / max(pc.viewport_inv.y, 1e-5)) / 720.0, 0.75, 6.0);
  float size_px = max(1.0, max(pc.viewport_inv.w, 1.0) * res_scale);
  vec2 ndc = clip.xy / clip.w;
  // Half-extent in NDC is (size_px * 0.5) * (2.0 / viewport) = size_px * viewport_inv.
  vec2 offset_ndc = corner * (size_px * pc.viewport_inv.xy);
  gl_Position = vec4(ndc + offset_ndc, kReverseZ ? 0.0 : 1.0, 1.0);
}
