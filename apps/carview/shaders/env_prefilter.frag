#version 450
precision highp int;
precision mediump float;
// Cross-face GGX importance-sampled cubemap prefilter pass for dynamic reflections.
// Samples mip 0 of the dynamic cubemap across all 6 faces seamlessly (zero cube seams)
// and writes roughness-convolved mip levels 1..kDynEnvMips-1 for metallic basecoat & diffuse IBL.

layout(set = 0, binding = 0) uniform samplerCube src_cube;

layout(push_constant) uniform Prefilter {
  highp vec4 params;  // x face [0..5], y roughness [0..1], z mip_level, w inv_size
} p;

layout(location = 0) in highp vec2 v_uv;
layout(location = 0) out mediump vec4 out_color;

const float kPi = 3.14159265359;

vec3 cube_dir(int face, highp vec2 uv) {
  vec2 st = vec2(uv * 2.0 - 1.0);
  float u = st.x, v = st.y;
  if (face == 0) return normalize(vec3( 1.0, -v, -u));
  if (face == 1) return normalize(vec3(-1.0, -v,  u));
  if (face == 2) return normalize(vec3(   u,  1.0,  v));
  if (face == 3) return normalize(vec3(   u, -1.0, -v));
  if (face == 4) return normalize(vec3(   u, -v,  1.0));
  return normalize(vec3(-u, -v, -1.0));
}

highp float radical_inverse_vdc(uint bits) {
  bits = (bits << 16u) | (bits >> 16u);
  bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
  bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
  bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
  bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
  highp float bits_f = float(bits);
  return bits_f * 2.3283064365386963e-10;
}

highp vec2 hammersley(uint i, uint n) {
  highp float fi = float(i);
  highp float fn = float(n);
  return vec2(fi / fn, radical_inverse_vdc(i));
}

vec3 importance_sample_ggx(highp vec2 xi, vec3 n, highp float roughness) {
  highp float a = roughness * roughness;
  highp float phi = 2.0 * kPi * xi.x;
  highp float cos_theta = sqrt((1.0 - xi.y) / max(1.0 + (a * a - 1.0) * xi.y, 1e-5));
  highp float sin_theta = sqrt(max(1.0 - cos_theta * cos_theta, 0.0));
  vec3 h = vec3(float(cos(phi) * sin_theta), float(sin(phi) * sin_theta), float(cos_theta));
  vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
  vec3 t = normalize(cross(up, n));
  vec3 b = cross(n, t);
  return normalize(t * h.x + b * h.y + n * h.z);
}

void main() {
  int face = int(p.params.x + 0.5);
  highp float roughness = clamp(float(p.params.y), 0.04, 1.0);
  vec3 N = cube_dir(face, v_uv);
  vec3 R = N;
  vec3 V = R;

  uint sample_count = (p.params.z >= 3.5) ? 24u : 32u;
  highp float a = roughness * roughness;
  highp float a2 = a * a;
  highp float base_res = max(1.0 / max(float(p.params.w), 1e-4) * exp2(float(p.params.z)), 64.0);
  highp float sa_texel = 4.0 * kPi / (6.0 * base_res * base_res);

  vec3 acc = vec3(0.0);
  float wsum = 0.0;
  for (uint i = 0u; i < sample_count; ++i) {
    highp vec2 xi = hammersley(i, sample_count);
    vec3 H = importance_sample_ggx(xi, N, roughness);
    vec3 L = normalize(2.0 * dot(V, H) * H - V);
    float ndl = max(dot(N, L), 0.0);
    if (ndl > 0.0) {
      // Filtered importance sampling on mip-0 cubemap (no read-write mip aliasing):
      // estimate per-sample solid-angle footprint and prefilter a 4-tap cross around L
      // on rougher mips so intense sun discs never produce GGX firefly polka-dots.
      highp float ndh = max(dot(N, H), 0.0);
      highp float denom = ndh * ndh * (a2 - 1.0) + 1.0;
      highp float pdf = max((a2 / (kPi * denom * denom)) * 0.25, 1e-4);
      highp float sa_sample = 1.0 / (float(sample_count) * pdf);
      float spread = (p.params.z < 0.5)
                         ? 0.0
                         : clamp(float(sqrt(sa_sample / max(sa_texel, 1e-7))) * (0.45 / float(base_res)), 0.0, 0.14);
      vec3 c;
      if (spread > 0.0035) {
        vec3 up_l = abs(L.y) < 0.95 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
        vec3 t_l = normalize(cross(up_l, L)) * spread;
        vec3 b_l = normalize(cross(L, t_l)) * spread;
        vec3 c0 = max(textureLod(src_cube, normalize(L + t_l), 0.0).rgb, vec3(0.0));
        vec3 c1 = max(textureLod(src_cube, normalize(L - t_l), 0.0).rgb, vec3(0.0));
        vec3 c2 = max(textureLod(src_cube, normalize(L + b_l), 0.0).rgb, vec3(0.0));
        vec3 c3 = max(textureLod(src_cube, normalize(L - b_l), 0.0).rgb, vec3(0.0));
        c = 0.25 * (c0 + c1 + c2 + c3);
      } else {
        c = max(textureLod(src_cube, L, 0.0).rgb, vec3(0.0));
      }
      // Luminance-preserving soft HDR firefly shoulder (prevents single-sample sun spikes).
      float peak = max(max(c.r, c.g), c.b);
      if (peak > 12.0) {
        c *= (12.0 + (peak - 12.0) / (1.0 + (peak - 12.0) / 20.0)) / peak;
      }
      acc += c * ndl;
      wsum += ndl;
    }
  }
  vec3 col = wsum > 1e-4 ? acc / wsum : textureLod(src_cube, N, 0.0).rgb;
  out_color = vec4(col, 1.0);
}
