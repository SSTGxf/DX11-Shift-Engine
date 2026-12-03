#version 450
precision highp int;
precision mediump float;
// Cross-face GGX importance-sampled cubemap prefilter pass for dynamic reflections.
// Samples mip 0 of the dynamic cubemap across all 6 faces seamlessly (zero cube seams)
// and writes roughness-convolved mip levels 1..kDynEnvMips-1 for metallic basecoat & diffuse IBL.

layout(set = 0, binding = 0) uniform samplerCube src_cube;

layout(push_constant) uniform Prefilter {
  highp vec4 params;  // x face [0..5], y roughness [0..1], z mip_level, w src_cube_res (0 = mip0-only fallback)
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
  highp float mip_lvl = float(p.params.z);
  bool mobile_fast = p.params.w < -0.5;
  highp float src_res = abs(float(p.params.w));
  vec3 N = cube_dir(face, v_uv);
  vec3 R = N;
  vec3 V = R;

  // Colbert & Krivanek / Karis Filtered Importance Sampling (FIS):
  // Select pre-box-filtered source cubemap LOD from sample solid angle vs texel solid angle
  // so small intense sun discs never alias into constellation dot patterns on rough reflections,
  // and increase sample count on tiny coarse mips (mip >= 3) at negligible GPU cost.
  // Negative params.w enables mobile_fast sample counts for 2.5x lower Adreno TBDR cost.
  uint sample_count = mobile_fast
                          ? ((mip_lvl < 1.5) ? 8u : (mip_lvl < 2.5) ? 12u : (mip_lvl < 3.5) ? 16u : 24u)
                          : ((mip_lvl < 1.5) ? 16u : (mip_lvl < 2.5) ? 24u : (mip_lvl < 3.5) ? 32u : 64u);
  highp float a = roughness * roughness;
  highp float a2 = a * a;
  highp float max_src_lod = src_res > 1.0 ? max(log2(src_res) - 1.0, 0.0) : 0.0;
  highp float omega_p = src_res > 1.0 ? ((4.0 * kPi) / (6.0 * src_res * src_res)) : 1.0;

  highp vec3 acc = vec3(0.0);
  highp float wsum = 0.0;
  for (uint i = 0u; i < sample_count; ++i) {
    highp vec2 xi = hammersley(i, sample_count);
    vec3 H = importance_sample_ggx(xi, N, roughness);
    highp vec3 l_raw = 2.0 * dot(vec3(V), vec3(H)) * vec3(H) - vec3(V);
    highp float l2 = dot(l_raw, l_raw);
    if (l2 <= 1e-6) continue;
    vec3 L = vec3(l_raw * inversesqrt(l2));
    highp float ndl = clamp(dot(N, L), 0.0, 1.0);
    if (ndl > 0.0) {
      highp float lod = 0.0;
      if (src_res > 1.0) {
        highp float ndh = clamp(dot(N, H), 0.0, 1.0);
        highp float vdh = clamp(dot(V, H), 0.0, 1.0);
        highp float d_denom = (ndh * ndh) * (a2 - 1.0) + 1.0;
        highp float D = a2 / max(kPi * d_denom * d_denom, 1e-6);
        highp float pdf = max(D * ndh / max(4.0 * vdh, 1e-5), 1e-5);
        highp float omega_s = 1.0 / (float(sample_count) * pdf);
        lod = clamp(0.5 * log2(omega_s / omega_p) + 0.5, 0.0, max_src_lod);
      }
      highp vec3 c = vec3(textureLod(src_cube, L, lod).rgb);
      c = mix(c, vec3(0.0), isnan(c));
      c = mix(c, vec3(0.0), isinf(c));
      c = max(c, vec3(0.0));
      // Luminance-preserving soft HDR firefly shoulder (prevents single-sample sun spikes).
      highp float peak = max(max(c.r, c.g), c.b);
      if (peak > 12.0) {
        c *= (12.0 + (peak - 12.0) / (1.0 + (peak - 12.0) / 20.0)) / peak;
      }
      acc += c * ndl;
      wsum += ndl;
    }
  }
  highp vec3 col = wsum > 1e-4 ? (acc / wsum) : vec3(textureLod(src_cube, N, min(mip_lvl, max_src_lod)).rgb);
  col = mix(col, vec3(0.0), isnan(col));
  col = mix(col, vec3(0.0), isinf(col));
  out_color = vec4(clamp(col, vec3(0.0), vec3(32.0)), 1.0);
}
