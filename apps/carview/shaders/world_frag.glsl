// Shared body of world.frag and world_gpu.frag (GPU_DRIVEN defined by the latter).
#ifdef GPU_DRIVEN
#extension GL_EXT_nonuniform_qualifier : require
#endif
precision highp int;
// Keep UBO/push-constant/sampler/interface declarations highp so vertex-to-fragment
// stage precision matches world_vert.glsl and avoids an NVIDIA 621.14 nvgpucomp64
// RelaxedPrecision crash on interface/sampler bindings; helper functions and main()
// switch to mediump below for 2x FP16 ALU throughput on Adreno/mobile GPUs.
precision highp float;
#ifdef OPAQUE_NO_DISCARD
layout(early_fragment_tests) in;
#endif
// carview: Colorado's first-pass shading (WORLD-MATERIALS, "Minimal
// recipe"): slot 0's texture (sRGB when its format word says gamma) lit by
// the frame's sun and two-colour sky. Not the game's shading: no layer
// blends, AO, lightmaps or fog yet. Cut-outs (props, trees) write their
// diffuse alpha for alpha to coverage; decals and the lake blend with the
// texture's alpha times the vertex colour's (ours: which alpha the game
// uses is open). Output is encoded to sRGB here (UNORM targets) or linear
// for the drive's post chain (kLinearOut).

layout(set = 0, binding = 0) uniform Frame {
  highp mat4 view_projection;
  highp vec4 eye;
  vec4 key_light;
  vec4 fill_light;
  vec4 options;
  vec4 tint_light;
  vec4 reflect_tint;
  highp mat4 transparent_view_projection;
  vec4 stripe;
  highp mat4 shadow_matrix;  // the frame's space to the shadow map's clip
  highp vec4 shadow;
  highp vec4 shadow_bias;
  highp vec4 world_fade;  // prop LOD distance, its band; the edge fade's start and end
  vec4 drive;
  vec4 sun_color;      // rgb dynamic sun colour, w shadow_intensity [0..1] (<0 uses legacy noon)
  vec4 sky_color;      // rgb dynamic HLTopColour, w switch_on_lights [0..1]
  vec4 ground_color;   // rgb dynamic HLBottomColour, w day_night_post [0..1]
  highp vec4 fog_color;      // rgb dynamic FogColour, w fog_start
  vec4 fog_scatter;    // rgb dynamic FogSunScatterColour, w fog_scatter_power
  highp vec4 fog_params;     // x fog_density_scale, y height_start, z height_end, w height_fade_amount
  vec4 car_light_top;  // rgb CarHLColourTop, w ibl_ambient_scale
  highp vec4 car_light_bot;  // rgb CarHLColourBottom, w eye_game_y
  highp mat4 shadow_matrix_far;  // Far cascade orthographic sun shadow matrix
  highp vec4 shadow_far_bias;    // x far normal bias, y far on (>0.5), z dyn env cube on (>0.5), w mirror on (>0.5)
  highp vec4 env_basis_x;        // xyz game X in render space, w real_time_sec
  vec4 env_basis_y;        // xyz game Y in render space, w wind_dir_x
  vec4 env_basis_z;        // xyz game Z in render space, w wind_dir_z
  vec4 paint_two_tone;
  vec4 paint_finish;
  vec4 damage_dirt;
  vec4 damage_zones;
  vec4 car_sun_color;
  highp mat4 shadow_matrix_mid;  // Mid cascade orthographic sun shadow matrix (~90m)
  highp vec4 shadow_mid_bias;    // x mid bias, y 3-cascade (>0.5), z pcss (0/1/2), w cascades (2/3)
  highp vec4 phase_b_params;     // x car_detail, y rotor_glow, z frame_jitter, w ssr_active
  vec4 ambient_color;      // rgb TimeOfDayA AmbientColour (prop ambient), w ibl_ambient_scale
  vec4 cockpit_mfd;        // x speed_norm, y tach_norm, z fuel_norm, w boost_norm
  vec4 cockpit_mfd_ext;    // x gear (-1=R,0=N,1..8), y speed_display, z flags, w headlight_amt
  vec4 damage_corners;     // x corner_fl, y corner_fr, z corner_rl, w corner_rr
  vec4 paint_shader_a;     // x fresnel_index, y fresnel_scalar, z spec_cube_scalar, w spec_amount
  vec4 paint_shader_b;     // x spec_amount2, y spec_power2, z spec_amount3, w spec_power3
  vec4 paint_shader_c;     // xyz metal_color, w metal_power
  vec4 paint_shader_d;     // x metal_bias, y metal_scale, z spec_power, w gauge_emissive_scale
  vec4 region_two_tone[3]; // 0=hood, 1=wing, 2=mirrors: rgb secondary linear, w two_tone_power
  vec4 region_finish[3];   // 0=hood, 1=wing, 2=mirrors: x finish, y tt_scale, z tt_bias, w active
  vec4 rim_shader;         // x fresnel_index, y fresnel_scalar, z cube_scale, w has_override
  vec4 rim_tint_dirt;      // xyz rim_tint, w bit0=has_car_dirt_mask bit1=has_car_crush_weights
  highp vec4 dyn_light_pos[6];   // xyz render-space pos, w radius (m)
  vec4 dyn_light_col[6];   // rgb linear color * intensity, w specular_scale
  vec4 dyn_light_meta;     // x active_count [0..6], y rotor_glow_front, z rotor_glow_rear, w unused
} frame;
layout(set = 0, binding = 1) uniform samplerCube environment;
layout(set = 0, binding = 2) uniform sampler2DShadow shadow_map;
layout(set = 0, binding = 3) uniform sampler2D headlight_cookie;
layout(set = 0, binding = 11) uniform sampler2D shadow_depth_raw;

struct HeadlightBeam {
  highp mat4 proj;          // render-space pos -> headlight clip space
  highp vec4 origin_range;  // xyz origin in render space, w range (m)
  highp vec4 dir_power;     // xyz forward unit dir, w intensity
  vec4 color;         // rgb tint (xenon/halogen/HID), w unused
};
layout(set = 0, binding = 4) uniform Headlights {
  highp vec4 count_night;   // x active beam count (0..24), y night_scale (0..1), z time_sec, w unused
  HeadlightBeam beams[24];
} headlights;

#ifdef GPU_DRIVEN
// Bindless (world_gpu.cpp): shared REPEAT sampler + CLAMP_TO_EDGE sampler + array of sampled images
// (split descriptors keep per-stage sampler count well below MoltenVK/Android limits).
layout(set = 1, binding = 0) uniform sampler world_sampler;
layout(set = 1, binding = 1) uniform texture2D textures[];
layout(set = 1, binding = 2) uniform sampler world_clamp_sampler;
struct DrawGpu {
  highp vec4 tint;
  highp vec4 params;
  uvec4 tex0;  // albedo, layer_b, splat, light_map
  uvec4 tex1;  // normal_map, ao_map, layer_c, bit 0: fades in with the swap
  highp vec4 box_min;
  highp vec4 box_max;
  uvec4 draw;
  highp vec4 shift;
};
layout(std430, set = 2, binding = 0) readonly buffer Draws { DrawGpu items[]; };
layout(push_constant) uniform Push {
  highp mat4 model;
  vec4 sun;
  vec4 up;
  vec4 swap_pad;
  vec4 pad;
} push;
struct DrawView {
  highp mat4 model;
  vec4 sun;
  vec4 up;
  highp vec4 tint;
  highp vec4 params;
};
DrawView draw;
uvec4 g_tex0, g_tex1;
#define albedo sampler2D(textures[nonuniformEXT(g_tex0.x)], world_sampler)
#define layer_b sampler2D(textures[nonuniformEXT(g_tex0.y)], world_sampler)
#define splat_map sampler2D(textures[nonuniformEXT(g_tex0.z)], world_sampler)
#define light_map sampler2D(textures[nonuniformEXT(g_tex0.w)], world_sampler)
#define normal_map sampler2D(textures[nonuniformEXT(g_tex1.x)], world_sampler)
#define ao_map sampler2D(textures[nonuniformEXT(g_tex1.y)], world_clamp_sampler)
#define layer_c sampler2D(textures[nonuniformEXT(g_tex1.z)], world_sampler)
#define spec_map sampler2D(textures[nonuniformEXT(g_tex1.w >> 1u)], world_sampler)
vec4 sample_splat_clamp(highp vec2 uv) {
  return texture(sampler2D(textures[nonuniformEXT(g_tex0.z)], world_clamp_sampler), uv);
}
vec4 sample_light_map_clamp(highp vec2 uv) {
  return texture(sampler2D(textures[nonuniformEXT(g_tex0.w)], world_clamp_sampler), uv);
}
layout(location = 6) flat in uint v_draw;
#else
layout(set = 1, binding = 0) uniform sampler2D albedo;
layout(set = 1, binding = 1) uniform sampler2D layer_b;     // Blend_B
layout(set = 1, binding = 2) uniform sampler2D splat_map;   // Splat
layout(set = 1, binding = 3) uniform sampler2D light_map;   // Light_Map (night emissive spill)
layout(set = 1, binding = 4) uniform sampler2D normal_map;  // NormalMap (DXN/BC5, Sub-Milestone 3)
layout(set = 1, binding = 5) uniform sampler2D ao_map;      // AO / AOMap (Sub-Milestone 3)
layout(set = 1, binding = 6) uniform sampler2D layer_c;     // Blend_C (Sub-Milestone 3)
layout(set = 1, binding = 7) uniform sampler2D spec_map;    // SpecularMap
vec4 sample_splat_clamp(highp vec2 uv) { return texture(splat_map, uv); }
vec4 sample_light_map_clamp(highp vec2 uv) { return texture(light_map, uv); }

layout(push_constant) uniform Draw {
  highp mat4 model;
  vec4 sun;
  vec4 up;
  highp vec4 tint;
  highp vec4 params;
} draw;
#endif

layout(location = 0) in highp vec3 v_position;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in highp vec2 v_uv0;
layout(location = 3) in highp vec2 v_uv1;
layout(location = 4) in vec4 v_colour;
layout(location = 5) flat in vec2 v_fade;  // the instance's fade weights (world.vert)
layout(location = 7) in highp vec2 v_uv2;        // TEXCOORD2 lightmap / AO UV
layout(location = 8) flat in float v_emissive_thresh;

layout(location = 0) out mediump vec4 out_color;

precision mediump float;

const uint kOpaque = 0u, kCoverage = 1u, kAlpha = 2u, kAdditive = 3u;
const uint kFlagTextured = 1u, kFlagSky = 2u, kFlagVertexBlend = 4u, kFlagSplat = 8u, kFlagVertexFade = 16u,
           kFlagBillboard = 32u, kFlagAlphaTest = 64u, kFlagLodNear = 128u, kFlagLodFar = 256u, kFlagLodOne = 512u,
           kFlagUnlitVertexColor = 1024u, kFlagLightMap = 2048u, kFlagNormalMap = 4096u, kFlagAoMap = 8192u,
           kFlagLayerC = 16384u, kFlagWater = 32768u, kFlagVertexLit = 65536u, kFlagAnimFlag = 131072u,
           kFlagSpecMap = 524288u,
           kFlagRoad = 1048576u, kFlagDecalNoise = 2097152u, kFlagWaterNormalB = 4194304u,
           kFlagEmissiveMap = 8388608u;
const uint kFlagRoadNoise = kFlagDecalNoise;       // bit 21 when kFlagRoad is set (splat_map = H_ROAD Noise)
const uint kFlagRoadModulate = kFlagWaterNormalB;  // bit 22 when kFlagRoad is set (spec_map = H_ROAD Modulate)

// The screen-door threshold of this pixel (interleaved gradient noise): one
// pattern shared by every draw, so fades that split a pixel between two
// draws by it leave neither a gap nor a double (ours).
highp float dither_threshold() {
  highp vec2 k = vec2(0.06711056, 0.00583715);
  return fract(52.9829189 * fract(dot(gl_FragCoord.xy, k)));
}

// The sky gradient (ours, linear): pale haze at the horizon to blue above.
const vec3 kSkyHorizon = vec3(0.42, 0.56, 0.72);
const vec3 kSkyZenith = vec3(0.05, 0.16, 0.50);

const float kFogNear = 200.0, kFogFar = 4000.0, kFogMax = 0.9;

// The frame's lighting constants (daytime free-roam dump).
const vec3 kSunColour = vec3(0.9695, 0.8358, 0.584);
const vec3 kSkyColour = vec3(0.1687, 0.2229, 0.2746);
const vec3 kGroundColour = vec3(0.1788, 0.1729, 0.1024);

// The sky (ours, until a sky spec): the gradient, a warm glow and a disc
// around the sun, and two layers of value-noise clouds on a plane above
// the eye, thinning towards the horizon.
float sky_hash(vec2 p) {  // no sin: stable at large coordinates
  vec3 q = fract(vec3(p.xyx) * 0.1031);
  q += dot(q, q.yzx + 33.33);
  return fract((q.x + q.y) * q.z);
}
float sky_noise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(sky_hash(i), sky_hash(i + vec2(1, 0)), f.x), mix(sky_hash(i + vec2(0, 1)), sky_hash(i + vec2(1, 1)), f.x),
             f.y);
}
float sky_fbm(vec2 p) {
  float v = 0.0, a = 0.5;
  for (int i = 0; i < 5; ++i) {
    v += a * sky_noise(p);
    p = p * 2.03 + vec2(17.1, 9.2);
    a *= 0.5;
  }
  return v;
}
vec3 sky_colour(vec3 dir, vec3 up, vec3 sun) {
  float h = dot(dir, up);
  float hc = clamp(h, 0.0, 1.0);
  float toward = max(dot(dir, sun), 0.0);
  if (frame.sun_color.w >= 0.0) {
    // Dynamic Time-of-Day sky reflection & fallback (SPEC-SKY-AND-TOD §§3-4):
    // scales horizon, zenith, sun scatter, and clouds by actual TOD luminance and sun elevation
    // so midnight lakes and cockpit rearview mirrors reflect dark starlit night sky instead of noon cyan.
    float sun_elev = dot(sun, up);
    float day_vis = smoothstep(-0.08, 0.16, sun_elev);
    float night_amt = clamp(frame.sky_color.w, 0.0, 1.0);
    vec3 tod_horizon = mix(frame.fog_color.rgb * 1.45, frame.sky_color.rgb * 0.72, night_amt * 0.55);
    vec3 tod_zenith = frame.sky_color.rgb * mix(1.25, 0.45, night_amt);
    vec3 sky = mix(tod_horizon, tod_zenith, pow(hc, 0.55));
    // Warm horizon in-scattering only while sun is near or above horizon.
    sky = mix(sky, frame.fog_scatter.rgb, pow(toward, 6.0) * (1.0 - hc) * 0.55 * day_vis);
    sky += frame.sun_color.rgb * (pow(toward, 64.0) * 0.55 + pow(toward, 900.0) * 5.0) * day_vis;
    if (h > 0.02) {
      vec3 side = normalize(abs(up.y) < 0.9 ? cross(up, vec3(0, 1, 0)) : cross(up, vec3(1, 0, 0)));
      vec3 fwd = cross(side, up);
      vec2 uv = vec2(dot(dir, side), dot(dir, fwd)) / (h + 0.08);
      uv = clamp(uv, vec2(-40.0), vec2(40.0));
      float c = sky_fbm(uv * 1.6);
      float cover = smoothstep(0.48, 0.78, c) * smoothstep(0.02, 0.22, h);
      vec3 cloud_lit = frame.sky_color.rgb * mix(1.4, 0.55, night_amt) +
                       frame.sun_color.rgb * (0.65 * max(sun_elev, 0.0) * day_vis);
      vec3 cloud = mix(cloud_lit * 0.65, cloud_lit * 1.15, smoothstep(0.5, 0.9, c));
      cloud += frame.sun_color.rgb * pow(toward, 8.0) * 0.30 * day_vis;
      sky = mix(sky, cloud, cover * mix(0.82, 0.30, night_amt));
    }
    return max(sky, vec3(0.0)) * (h < 0.0 ? 0.65 : 1.0);
  }
  vec3 sky = mix(kSkyHorizon, kSkyZenith, pow(hc, 0.55));
  // Haze warms towards the sun, low down.
  sky = mix(sky, vec3(0.80, 0.70, 0.55), pow(toward, 6.0) * (1.0 - hc) * 0.55);
  sky += kSunColour * (pow(toward, 64.0) * 0.6 + pow(toward, 900.0) * 6.0);
  if (h > 0.02) {  // none lower: the clouds thin out to nothing there
    // A plane 1 unit above: its point along dir, in the up frame.
    vec3 side = normalize(abs(up.y) < 0.9 ? cross(up, vec3(0, 1, 0)) : cross(up, vec3(1, 0, 0)));
    vec3 fwd = cross(side, up);
    vec2 uv = vec2(dot(dir, side), dot(dir, fwd)) / (h + 0.08);
    uv = clamp(uv, vec2(-40.0), vec2(40.0));
    float c = sky_fbm(uv * 1.6);
    float cover = smoothstep(0.48, 0.78, c) * smoothstep(0.02, 0.22, h);
    vec3 cloud = mix(vec3(0.62, 0.65, 0.70), vec3(1.05, 1.0, 0.94), smoothstep(0.5, 0.9, c));
    cloud += kSunColour * pow(toward, 8.0) * 0.35;
    sky = mix(sky, cloud, cover * 0.85);
  }
  return sky * (h < 0.0 ? 0.85 : 1.0);
}

// The drive renders linear HDR for its post chain (post.frag), clipped at
// 4.0 as the game's resolve is; the showroom encodes sRGB here.
layout(constant_id = 0) const bool kLinearOut = false;
layout(constant_id = 2) const bool kMobileFast = false;
layout(constant_id = 3) const bool kEnablePcss = true;
layout(constant_id = 4) const bool kEnableHexTiling = true;
layout(constant_id = 6) const bool kEnvProbe = false;
layout(constant_id = 7) const int kWorldPassMode = 3;  // 0=opaque, 1=dither_opaque, 2=coverage/billboard, 3=all/alpha/water
layout(constant_id = 8) const bool kThreeCascades = true;
layout(constant_id = 9) const bool kEnableSsr = true;

// Distance haze (WORLD-MATERIALS, Lighting: FogConsts2 (200, 4000, 0.9) is
// start, end and the most fog; the ramp between and the colour are ours):
// an exponential rise from the start to most of the maximum at the end, towards the sky's own haze in
// that direction, so far scenery dissolves into the horizon, tinted warm
// towards the sun.
// The post chain's warm grade (showroom_main's kPostBalance, ours) is fitted
// to the lit ground and would tint the sky and haze pink: they are written
// pre-divided by it, so they reach the screen as designed (the drive only).
const vec3 kPostGrade = vec3(1.10, 0.88, 0.88);
vec3 sky_grade(vec3 c) { return kLinearOut ? c / kPostGrade : c; }

vec3 haze_colour(vec3 dir, vec3 up, vec3 sun) {
  float hc = clamp(dot(dir, up), 0.0, 1.0);
  vec3 c = mix(kSkyHorizon, kSkyZenith, pow(hc, 0.55));
  float toward = max(dot(dir, sun), 0.0);
  return sky_grade(mix(c, vec3(0.80, 0.70, 0.55), pow(toward, 6.0) * (1.0 - hc) * 0.55));
}
mediump float haze_transmittance(highp vec3 position, mediump vec3 up) {
  highp vec3 to = position - frame.eye.xyz;
  highp float d = length(to);
  if (frame.sun_color.w >= 0.0) {
    highp float fog_start = frame.fog_color.w;
    highp float fog_dens = max(frame.fog_params.x, 0.0);
    mediump float t_dist = exp2(-max(d - fog_start, 0.0) * fog_dens);
    mediump float fog_dist = 1.0 - t_dist;
    highp float world_y = dot(to, vec3(up)) + frame.car_light_bot.w;
    highp float h_span = max(frame.fog_params.z - frame.fog_params.y, 1.0);
    mediump float h_u = clamp((world_y - frame.fog_params.y) / h_span, 0.0, 1.0);
    mediump float h_smooth = h_u * h_u * (3.0 - 2.0 * h_u);
    mediump float fog_amt = clamp(fog_dist * (1.0 - h_smooth * frame.fog_params.w), 0.0, 1.0);
    return 1.0 - fog_amt;
  }
  mediump float f = kFogMax * (1.0 - exp(-max(d - kFogNear, 0.0) / ((kFogFar - kFogNear) * 0.47)));
  return 1.0 - f;
}
mediump vec3 apply_haze_dir(mediump vec3 colour, highp float d, mediump vec3 view_dir, mediump vec3 up, mediump vec3 sun) {
  if (frame.sun_color.w >= 0.0) {
    highp float fog_start = frame.fog_color.w;
    highp float fog_dens = max(frame.fog_params.x, 0.0);
    mediump float t_dist = exp2(-max(d - fog_start, 0.0) * fog_dens);
    mediump float fog_dist = 1.0 - t_dist;
    highp float world_y = d * dot(view_dir, up) + frame.car_light_bot.w;
    highp float h_span = max(frame.fog_params.z - frame.fog_params.y, 1.0);
    mediump float h_u = clamp((world_y - frame.fog_params.y) / h_span, 0.0, 1.0);
    mediump float h_smooth = h_u * h_u * (3.0 - 2.0 * h_u);
    mediump float fog_amt = clamp(fog_dist * (1.0 - h_smooth * frame.fog_params.w), 0.0, 1.0);
    // Single XML-aligned sun-scatter distance ramp (frame.fog_scatter.rgb carries un-attenuated scatter color).
    mediump float sc_dist = clamp(d / 10000.0, 0.0, 1.0);
    mediump float sc_ang = pow(clamp(dot(view_dir, sun), 0.0, 1.0), max(frame.fog_scatter.w, 1.0));
    mediump vec3 fog_col = mix(frame.fog_color.rgb, frame.fog_scatter.rgb, sc_dist * sc_ang);
    return colour * (1.0 - fog_amt) + fog_amt * fog_col;
  }
  mediump float f = kFogMax * (1.0 - exp(-max(d - kFogNear, 0.0) / ((kFogFar - kFogNear) * 0.47)));
  return mix(colour, haze_colour(view_dir, up, sun), f);
}
mediump vec3 apply_haze(mediump vec3 colour, highp vec3 position, mediump vec3 up, mediump vec3 sun) {
  highp vec3 to = position - frame.eye.xyz;
  highp float d = length(to);
  mediump vec3 view_dir = vec3(to / max(d, 1e-3));
  return apply_haze_dir(colour, d, view_dir, up, sun);
}

vec3 encode_srgb(vec3 c) {
  c = max(c, vec3(0.0));
  return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

vec3 out_rgb(vec3 c) { return kLinearOut ? min(max(c, vec3(0.0)), vec3(64.0)) : encode_srgb(c); }

// 3-cascade stabilized D16 CSM + Contact-Hardening PCSS (Near ~20m, Mid ~90m, Far ~320m)
// with fast 2-cascade PCF fallback on low/low-power presets.
float sample_cascade_pcf(highp vec4 s, highp float x_off, highp float inv_cascades, bool is_far) {
  highp vec2 uv = vec2((s.x * 0.5 + 0.5) * inv_cascades + x_off, s.y * 0.5 + 0.5);
  highp float u_lo = x_off + frame.shadow.y * inv_cascades;
  highp float u_hi = x_off + inv_cascades - frame.shadow.y * inv_cascades;
  if (!is_far && frame.shadow.w > 1.5) {
    highp float tx = frame.shadow.y * inv_cascades * 0.72;
    highp float ty = frame.shadow.y * 0.72;
    highp vec2 uv0 = vec2(clamp(uv.x - tx, u_lo, u_hi), clamp(uv.y - 0.5 * ty, 0.0005, 0.9995));
    highp vec2 uv1 = vec2(clamp(uv.x + 0.5 * tx, u_lo, u_hi), clamp(uv.y - ty, 0.0005, 0.9995));
    highp vec2 uv2 = vec2(clamp(uv.x + tx, u_lo, u_hi), clamp(uv.y + 0.5 * ty, 0.0005, 0.9995));
    highp vec2 uv3 = vec2(clamp(uv.x - 0.5 * tx, u_lo, u_hi), clamp(uv.y + ty, 0.0005, 0.9995));
    float acc = texture(shadow_map, vec3(uv0, s.z));
    acc += texture(shadow_map, vec3(uv1, s.z));
    acc += texture(shadow_map, vec3(uv2, s.z));
    acc += texture(shadow_map, vec3(uv3, s.z));
    return acc * 0.25;
  }
  highp vec2 uvc = vec2(clamp(uv.x, u_lo, u_hi), clamp(uv.y, 0.0005, 0.9995));
  return texture(shadow_map, vec3(uvc, s.z));
}

float sample_cascade_pcss(highp vec4 s, highp float x_off, highp float inv_cascades, float pcss_mode, float cascade_scale, bool is_far) {
  if (!kEnablePcss || kMobileFast || pcss_mode < 0.5) return sample_cascade_pcf(s, x_off, inv_cascades, is_far);
  highp vec2 uv = vec2((s.x * 0.5 + 0.5) * inv_cascades + x_off, s.y * 0.5 + 0.5);
  highp float texel_x = frame.shadow.y * inv_cascades;
  highp float texel_y = frame.shadow.y;
  highp float u_lo = x_off + texel_x;
  highp float u_hi = x_off + inv_cascades - texel_x;

  // Use smooth fixed Vogel rotation when temporal jitter is disabled (non-temporal upscalers)
  // so PCSS shadows never leave a static per-pixel IGN dirty grain overlay.
  float ang = (frame.phase_b_params.z > 0.0001)
                  ? (6.2831853 * fract(dither_threshold() + frame.phase_b_params.z * 0.61803399))
                  : 0.78539816;

  // 1. Blocker search on raw shadow depth (center + 8 rotated Vogel taps).
  highp float search_r = (pcss_mode > 1.5 ? 6.5 : 5.0) * cascade_scale;
  highp vec2 search_uv = vec2(texel_x, texel_y) * search_r;
  highp float blocker_sum = 0.0;
  int blockers = 0;
  highp float d_center = texture(shadow_depth_raw, vec2(clamp(uv.x, u_lo, u_hi), clamp(uv.y, 0.0005, 0.9995))).r;
  if (d_center < s.z - 0.00020) {
    blocker_sum += d_center;
    ++blockers;
  }
  for (int i = 0; i < 8; ++i) {
    highp float r = sqrt((float(i) + 0.5) * 0.125);
    highp float th = float(i) * 2.39996323 + ang;
    highp vec2 o = vec2(cos(th), sin(th)) * (r * search_uv);
    highp vec2 suv = vec2(clamp(uv.x + o.x, u_lo, u_hi), clamp(uv.y + o.y, 0.0005, 0.9995));
    highp float d = texture(shadow_depth_raw, suv).r;
    if (d < s.z - 0.00025) {
      blocker_sum += d;
      ++blockers;
    }
  }
  if (blockers == 0) {
    return texture(shadow_map, vec3(vec2(clamp(uv.x, u_lo, u_hi), clamp(uv.y, 0.0005, 0.9995)), s.z));
  }

  // 2. Contact-hardening penumbra radius (orthographic depth span = 2 * kDepth = 2 * 360 m = 720 m).
  highp float avg_blocker = blocker_sum / float(blockers);
  highp float blocker_dist_m = max(s.z - avg_blocker, 0.0) * 720.0;
  highp float max_r = pcss_mode > 1.5 ? 8.5 : 6.0;
  highp float penumbra = clamp(blocker_dist_m * 0.62 * cascade_scale, 0.85, max_r);
  highp vec2 filter_uv = vec2(texel_x, texel_y) * penumbra;

  // 3. Variable-radius IGN-rotated Vogel PCF (12-tap High / 16-tap Ultra).
  int taps = pcss_mode > 1.5 ? 16 : 12;
  float inv_taps = 1.0 / float(taps);
  float lit = 0.0;
  for (int i = 0; i < taps; ++i) {
    highp float r = sqrt((float(i) + 0.5) * inv_taps);
    highp float th = float(i) * 2.39996323 + ang;
    highp vec2 o = vec2(cos(th), sin(th)) * (r * filter_uv);
    highp vec2 suv = vec2(clamp(uv.x + o.x, u_lo, u_hi), clamp(uv.y + o.y, 0.0005, 0.9995));
    lit += texture(shadow_map, vec3(suv, s.z));
  }
  return lit * inv_taps;
}

vec3 decode_shadow_color() {
  uint bits = floatBitsToUint(frame.shadow_bias.w);
  if ((bits >> 24u) != 0x3Fu) return vec3(1.0);
  return vec3(float(bits & 255u), float((bits >> 8u) & 255u), float((bits >> 16u) & 255u)) * (1.0 / 255.0);
}

vec3 shadow_ambient_tint(float occluded) {
  if (occluded <= 0.001) return vec3(1.0);
  vec3 sc = decode_shadow_color();
  float luma = dot(sc, vec3(0.2126, 0.7152, 0.0722));
  vec3 chroma = luma > 0.01 ? clamp(sc / luma, vec3(0.65), vec3(1.35)) : vec3(1.0);
  float depth = mix(0.76, 1.0, clamp(luma, 0.0, 1.0));
  return mix(vec3(1.0), chroma * depth, clamp(occluded, 0.0, 1.0));
}

// Select primary cascade plus optional smooth secondary cascade blend across
// transition bands (no screen-space IGN dithering, while keeping a single
// sample_cascade_pcss() call site for low register pressure).
bool select_sun_cascade(highp vec3 p, vec3 n, out highp vec4 out_sc, out highp float out_x_off, out highp float out_inv_c,
                        out float out_c_scale, out float out_fade, out bool out_use_pcss,
                        out highp vec4 out_sc2, out highp float out_x_off2, out float out_blend) {
  out_sc = vec4(0.0);
  out_x_off = 0.0;
  out_inv_c = 0.5;
  out_c_scale = 1.0;
  out_fade = 0.0;
  out_use_pcss = true;
  out_sc2 = vec4(0.0);
  out_x_off2 = 0.0;
  out_blend = 0.0;
  if (frame.shadow.x < 0.5) return false;

  bool three_c = kThreeCascades && (frame.shadow_mid_bias.y > 0.5);
  highp float inv_c = three_c ? (1.0 / 3.0) : 0.5;
  out_inv_c = inv_c;
  highp vec3 nh = vec3(n);

  highp vec4 sn = frame.shadow_matrix * vec4(p + nh * frame.shadow_bias.x, 1.0);
  highp float edge_n = max(abs(sn.x), abs(sn.y));
  bool near_ok = edge_n < 1.0 && sn.z > 0.0 && sn.z < 1.0;

  if (three_c) {
    if (near_ok) {
      out_sc = sn;
      if (edge_n >= 0.80) {
        highp vec4 sm = frame.shadow_matrix_mid * vec4(p + nh * frame.shadow_mid_bias.x, 1.0);
        highp float edge_m = max(abs(sm.x), abs(sm.y));
        if (edge_m < 1.0 && sm.z > 0.0 && sm.z < 1.0) {
          out_sc2 = sm;
          out_x_off2 = inv_c;
          out_blend = smoothstep(0.80, 0.98, edge_n);
        }
      }
      return true;
    }
    highp vec4 sm = frame.shadow_matrix_mid * vec4(p + nh * frame.shadow_mid_bias.x, 1.0);
    highp float edge_m = max(abs(sm.x), abs(sm.y));
    bool mid_ok = edge_m < 1.0 && sm.z > 0.0 && sm.z < 1.0;
    if (mid_ok) {
      out_sc = sm;
      out_x_off = inv_c;
      out_c_scale = 0.35;
      if (edge_m >= 0.80) {
        highp vec4 sf = frame.shadow_matrix_far * vec4(p + nh * frame.shadow_far_bias.x, 1.0);
        highp float edge_f = max(abs(sf.x), abs(sf.y));
        if (edge_f < 1.0 && sf.z > 0.0 && sf.z < 1.0) {
          out_sc2 = sf;
          out_x_off2 = 2.0 * inv_c;
          out_blend = smoothstep(0.80, 0.98, edge_m);
        }
      }
      return true;
    }
    highp vec4 sf = frame.shadow_matrix_far * vec4(p + nh * frame.shadow_far_bias.x, 1.0);
    highp float edge_f = max(abs(sf.x), abs(sf.y));
    if (edge_f < 1.0 && sf.z > 0.0 && sf.z < 1.0) {
      out_sc = sf;
      out_x_off = 2.0 * inv_c;
      out_fade = smoothstep(0.84, 1.0, edge_f);
      out_use_pcss = false;
      return true;
    }
    return false;
  }

  if (frame.shadow_far_bias.y > 0.5) {
    if (near_ok) {
      out_sc = sn;
      if (edge_n >= 0.78) {
        highp vec4 sf = frame.shadow_matrix_far * vec4(p + nh * frame.shadow_far_bias.x, 1.0);
        highp float edge_f = max(abs(sf.x), abs(sf.y));
        if (edge_f < 1.0 && sf.z > 0.0 && sf.z < 1.0) {
          out_sc2 = sf;
          out_x_off2 = 0.5;
          out_blend = smoothstep(0.78, 0.98, edge_n);
        }
      }
      return true;
    }
    highp vec4 sf = frame.shadow_matrix_far * vec4(p + nh * frame.shadow_far_bias.x, 1.0);
    highp float edge_f = max(abs(sf.x), abs(sf.y));
    if (edge_f < 1.0 && sf.z > 0.0 && sf.z < 1.0) {
      out_sc = sf;
      out_x_off = 0.5;
      out_inv_c = 0.5;
      out_fade = smoothstep(0.82, 1.0, edge_f);
      out_use_pcss = false;
      return true;
    }
    return false;
  }

  if (!near_ok) return false;
  out_sc = sn;
  out_fade = smoothstep(0.8, 1.0, edge_n);
  return true;
}

float sun_shadow(highp vec3 p, vec3 n, bool allow_pcss, bool fast_1tap) {
  highp vec4 sc, sc2;
  highp float x_off, inv_c, x_off2;
  float c_scale, fade_out, blend;
  bool use_pcss;
  if (!select_sun_cascade(p, n, sc, x_off, inv_c, c_scale, fade_out, use_pcss, sc2, x_off2, blend)) return 1.0;
  float pcss_mode = (allow_pcss && use_pcss) ? frame.shadow_mid_bias.z : 0.0;
  float lit = sample_cascade_pcss(sc, x_off, inv_c, pcss_mode, c_scale, fast_1tap || !use_pcss);
  if (!fast_1tap && blend > 0.001) {
    lit = mix(lit, sample_cascade_pcf(sc2, x_off2, inv_c, true), blend);
  }
  return clamp(mix(lit, 1.0, fade_out), 0.0, 1.0);
}

#ifndef OPAQUE_NO_DISCARD
float sun_shadow_pcf(highp vec3 p, vec3 n) {
  highp vec4 sc, sc2;
  highp float x_off, inv_c, x_off2;
  float c_scale, fade_out, blend;
  bool use_pcss;
  if (!select_sun_cascade(p, n, sc, x_off, inv_c, c_scale, fade_out, use_pcss, sc2, x_off2, blend)) return 1.0;
  float lit = sample_cascade_pcf(sc, x_off, inv_c, !use_pcss);
  if (blend > 0.001) {
    lit = mix(lit, sample_cascade_pcf(sc2, x_off2, inv_c, true), blend);
  }
  return clamp(mix(lit, 1.0, fade_out), 0.0, 1.0);
}
#endif

// Cotangent-frame tangent-space normal perturbation from DXN/BC5 normal map slope dxy in [-1, 1],
// using precomputed uniform-quad position and UV derivatives (valid even after alpha/LOD discards).
vec3 perturb_normal_dxy_dp_duv(vec3 n, highp vec3 dp1, highp vec3 dp2, highp vec2 duv1, highp vec2 duv2, vec2 dxy) {
  float nz = sqrt(max(1.0 - dot(dxy, dxy), 0.01));
  highp vec3 nh = vec3(n);
  highp vec3 dp2perp = cross(dp2, nh);
  highp vec3 dp1perp = cross(nh, dp1);
  highp vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;
  highp vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;
  highp float invmax = inversesqrt(max(dot(T, T), dot(B, B)) + 1e-8);
  if (invmax > 1e3) return n;
  highp float sx = dxy.x * invmax;
  highp float sy = dxy.y * invmax;
  return normalize(vec3(T * sx + B * sy) + n * nz);
}

vec3 perturb_normal_dxy_dp(vec3 n, highp vec3 dp1, highp vec3 dp2, highp vec2 uv, vec2 dxy) {
  return perturb_normal_dxy_dp_duv(n, dp1, dp2, dFdx(uv), dFdy(uv), dxy);
}

vec3 perturb_normal_dxy(vec3 n, highp vec3 pos, highp vec2 uv, vec2 dxy) {
  return perturb_normal_dxy_dp(n, dFdx(pos), dFdy(pos), uv, dxy);
}

vec3 perturb_normal(vec3 n, highp vec3 pos, highp vec2 uv, vec2 nm_xy) {
  return perturb_normal_dxy(n, pos, uv, nm_xy * 2.0 - 1.0);
}

vec3 render_to_game_dir(vec3 d) {
  return normalize(vec3(dot(d, frame.env_basis_x.xyz), dot(d, frame.env_basis_y.xyz), dot(d, frame.env_basis_z.xyz)));
}

// Mikkelsen (JCGT 2022) Practical Real-Time Hex-Tiling with analytical derivative rotation
// (preserves 16x anisotropic filtering at grazing angles while breaking up macro terrain repetition).
vec2 hex_hash22(vec2 p) {
  vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
  p3 += dot(p3, p3.yzx + 33.33);
  return fract((p3.xx + p3.yz) * p3.zy);
}

vec2 hex_rot_v(vec2 cs, vec2 v) {
  return vec2(cs.x * v.x + cs.y * v.y, -cs.y * v.x + cs.x * v.y);
}

vec2 hex_rot_t(vec2 cs, vec2 v) {
  return vec2(cs.x * v.x - cs.y * v.y, cs.y * v.x + cs.x * v.y);
}

// Compact 12-float HexTileSample (down from 33 floats) to minimize live registers on TBDR/AGX.
struct HexTileSample {
  highp vec2 uv1, uv2, uv3;
  vec2 cs1, cs2, cs3;
};

HexTileSample hex_tile_setup(highp vec2 uv, out vec3 base_w) {
  // Skew UV onto simplex/hexagonal lattice (side length ~1.0 in UV tile space).
  const highp float kScale = 0.65;
  highp vec2 st = uv * kScale;
  highp mat2 to_grid = mat2(1.0, 0.0, -0.57735027, 1.15470054);
  highp vec2 g = to_grid * st;
  highp vec2 gi = floor(g);
  highp vec2 gf = fract(g);

  highp vec2 v1, v2, v3;
  float w1, w2, w3;
  if (gf.x > gf.y) {
    v1 = gi;
    v2 = gi + vec2(1.0, 0.0);
    v3 = gi + vec2(1.0, 1.0);
    w1 = float(1.0 - gf.x);
    w2 = float(gf.x - gf.y);
    w3 = float(gf.y);
  } else {
    v1 = gi;
    v2 = gi + vec2(0.0, 1.0);
    v3 = gi + vec2(1.0, 1.0);
    w1 = float(1.0 - gf.y);
    w2 = float(gf.y - gf.x);
    w3 = float(gf.x);
  }

  highp vec2 h1 = hex_hash22(v1);
  highp vec2 h2 = hex_hash22(v2);
  highp vec2 h3 = hex_hash22(v3);

  highp float a1 = h1.x * 6.2831853;
  highp float a2 = h2.x * 6.2831853;
  highp float a3 = h3.x * 6.2831853;

  HexTileSample s;
  s.cs1 = vec2(cos(a1), sin(a1));
  s.cs2 = vec2(cos(a2), sin(a2));
  s.cs3 = vec2(cos(a3), sin(a3));
  s.uv1 = hex_rot_v(s.cs1, uv) + h1;
  s.uv2 = hex_rot_v(s.cs2, uv) + h2;
  s.uv3 = hex_rot_v(s.cs3, uv) + h3;
  base_w = pow(max(vec3(w1, w2, w3), vec3(0.0)), vec3(5.0));
  return s;
}

vec3 hex_tile_weights(vec4 c1, vec4 c2, vec4 c3, vec3 base_w) {
  // Contrast-preserving soft-max weights prevent muddy grey blending across hex borders.
  vec3 lum = vec3(dot(c1.rgb, vec3(0.299, 0.587, 0.114)),
                  dot(c2.rgb, vec3(0.299, 0.587, 0.114)),
                  dot(c3.rgb, vec3(0.299, 0.587, 0.114)));
  vec3 w = base_w * exp2(lum * 0.5);
  return w / max(w.x + w.y + w.z, 1e-5);
}

#define SAMPLE_HEX_TILE_STATE_GRAD(TEX, UV, DDX, DDY, HS, W_OUT, DST)                                       \
  do {                                                                                                      \
    vec3 _bw;                                                                                               \
    HS = hex_tile_setup(UV, _bw);                                                                           \
    vec4 _c1 = textureGrad(TEX, HS.uv1, hex_rot_v(HS.cs1, DDX), hex_rot_v(HS.cs1, DDY));                    \
    vec4 _c2 = textureGrad(TEX, HS.uv2, hex_rot_v(HS.cs2, DDX), hex_rot_v(HS.cs2, DDY));                    \
    vec4 _c3 = textureGrad(TEX, HS.uv3, hex_rot_v(HS.cs3, DDX), hex_rot_v(HS.cs3, DDY));                    \
    W_OUT = hex_tile_weights(_c1, _c2, _c3, _bw);                                                           \
    DST = _c1 * W_OUT.x + _c2 * W_OUT.y + _c3 * W_OUT.z;                                                    \
  } while (false)

#define SAMPLE_HEX_TILE_GRAD(TEX, UV, DDX, DDY, DST)                                                        \
  do {                                                                                                      \
    HexTileSample _hs;                                                                                      \
    vec3 _hw;                                                                                               \
    SAMPLE_HEX_TILE_STATE_GRAD(TEX, UV, DDX, DDY, _hs, _hw, DST);                                           \
  } while (false)

#define SAMPLE_HEX_TILE_NORMAL_DXY(TEX, HS, DDX, DDY, W, DXY_OUT)                                           \
  do {                                                                                                      \
    vec2 _n1 = hex_rot_t(HS.cs1, textureGrad(TEX, HS.uv1, hex_rot_v(HS.cs1, DDX), hex_rot_v(HS.cs1, DDY)).xy * 2.0 - 1.0); \
    vec2 _n2 = hex_rot_t(HS.cs2, textureGrad(TEX, HS.uv2, hex_rot_v(HS.cs2, DDX), hex_rot_v(HS.cs2, DDY)).xy * 2.0 - 1.0); \
    vec2 _n3 = hex_rot_t(HS.cs3, textureGrad(TEX, HS.uv3, hex_rot_v(HS.cs3, DDX), hex_rot_v(HS.cs3, DDY)).xy * 2.0 - 1.0); \
    DXY_OUT = _n1 * W.x + _n2 * W.y + _n3 * W.z;                                                            \
  } while (false)

#define SAMPLE_HEX_TILE_WEIGHTED(TEX, HS, DDX, DDY, W, DST)                                                 \
  do {                                                                                                      \
    vec4 _s1 = textureGrad(TEX, HS.uv1, hex_rot_v(HS.cs1, DDX), hex_rot_v(HS.cs1, DDY));                    \
    vec4 _s2 = textureGrad(TEX, HS.uv2, hex_rot_v(HS.cs2, DDX), hex_rot_v(HS.cs2, DDY));                    \
    vec4 _s3 = textureGrad(TEX, HS.uv3, hex_rot_v(HS.cs3, DDX), hex_rot_v(HS.cs3, DDY));                    \
    DST = _s1 * W.x + _s2 * W.y + _s3 * W.z;                                                                \
  } while (false)

void main() {
#ifdef GPU_DRIVEN
  draw.model = push.model;
  draw.sun = push.sun;
  draw.up = push.up;
  draw.tint = items[v_draw].tint;
  draw.params = items[v_draw].params;
  g_tex0 = items[v_draw].tex0;
  g_tex1 = items[v_draw].tex1;
  // Draws new to this scenery fade in by the swap's progress; the rest are as they were (2: none).
  draw.sun.w = (g_tex1.w & 1u) != 0u ? push.swap_pad.x : 2.0;
#endif
  uint blend = uint(draw.params.x + 0.5);
  // Round-to-nearest without +0.5 so odd flag masks >= 2^23 (kFlagEmissiveMap | kFlagTextured)
  // decode bit-for-bit identically without flipping bit 0 into kFlagSky (bit 1).
  uint flags = uint(round(draw.params.y));
  // Compute uniform 2x2 quad derivatives BEFORE any per-pixel discard or divergent branch
  // so cotangent frames, flat normals, and textureGrad mips stay clean across discarded edges.
  highp vec3 dp1_quad = dFdx(v_position);
  highp vec3 dp2_quad = dFdy(v_position);
  highp vec2 uv0_dx_quad = dFdx(v_uv0);
  highp vec2 uv0_dy_quad = dFdy(v_uv0);
  // Guard early-exit branches via structured if/else (avoiding OpReturn inside dead
  // specialization-constant branches, which crashes NVIDIA nvgpucomp64.dll 621.x).
#ifndef OPAQUE_NO_DISCARD
  if (kWorldPassMode != 2 && (flags & kFlagSky) != 0u) {
    out_color = vec4(out_rgb(sky_grade(sky_colour(normalize(v_position), normalize(draw.up.xyz), normalize(draw.sun.xyz)))), 1.0);
  } else {
#endif
#ifndef OPAQUE_NO_DISCARD
  // Cross-fades by the screen door (ours). A swapped-in scenery takes the
  // pixels under t, the one it replaces the rest (sun.w: 2 none, t, 3 + t).
  // A prop's LOD00 gives way to its LOD02 over the LOD band, and the far
  // levels fade out before the gather's edge, by distance from the eye.
  float door = dither_threshold();
  float swap = draw.sun.w;
  if (swap < 1.5 ? door >= swap : swap > 2.5 && door < swap - 3.0) discard;
  if ((flags & kFlagBillboard) != 0u && frame.world_fade.y > 0.0) {
    // Complementary 3D-to-billboard distance dither cross-fade band (v_fade.x = fade-in, v_fade.y = far fade-out)
    // checked BEFORE kFlagLod* so proxy billboards tagged (kFlagBillboard | kFlagLodFar) use billboard fades.
    if (door >= v_fade.x || door < v_fade.y) discard;
  } else if ((flags & (kFlagLodNear | kFlagLodFar | kFlagLodOne)) != 0u && frame.world_fade.y > 0.0) {
    float s = v_fade.x, e = v_fade.y;
    if ((flags & kFlagLodNear) != 0u ? door < s : door < e || ((flags & kFlagLodFar) != 0u && door >= s)) discard;
  }
#endif
  // Terrain layers (WORLD-MATERIALS, Terrain shading): tint holds the
  // tilings, Blend_A's in xy and Blend_B's in zw; the weight is the vertex
  // colour's R (H_VBLND, baked from c4) or Splat's R (H_BLND2/3, uv1
  // pre-tiled). Blend_C is not drawn (its weight is not settled).
  // Unlit premultiplied-alpha vertex colour overlay (e.g. 3D driving/braking line ribbon),
  // OR animated unlit emissive LED gantry countdown / 8x2 flipbook display when kFlagTextured is set.
#ifndef OPAQUE_NO_DISCARD
  if (kWorldPassMode != 2 && (flags & kFlagUnlitVertexColor) != 0u) {
    if ((flags & kFlagTextured) != 0u) {
      vec3 up_led = normalize(draw.up.xyz);
      vec3 sun_led = normalize(draw.sun.xyz);
      highp float t_led = max(frame.env_basis_x.w, 0.0);
      float mask_rep = clamp(draw.tint.z, 4.0, 128.0);
      highp vec2 anim_uv = v_uv0;
      float emissive_boost = 1.35;
      if (draw.tint.w < 1.5) {
        // 8-row vertical race start gantry countdown atlas:
        // rows 0..4 = 0:05..0:01, rows 5..6 = green GO!, row 7 = Horizon Festival TV.
        // Synced to the 6.0 s race start sequence (vehicle.time() starts at 0.0 on race entry).
        int row_idx = 7;
        float beat = 1.0;
        if (t_led < 1.5) {
          row_idx = 0;
          beat = 1.0 + 0.30 * exp(-fract(t_led / 1.5) * 4.0);
        } else if (t_led < 3.0) {
          row_idx = 1;
          beat = 1.0 + 0.30 * exp(-fract((t_led - 1.5) / 1.5) * 4.0);
        } else if (t_led < 4.0) {
          row_idx = 2;  // 0:03
          beat = 1.05 + 0.38 * exp(-fract(t_led) * 4.5);
        } else if (t_led < 5.0) {
          row_idx = 3;  // 0:02
          beat = 1.10 + 0.42 * exp(-fract(t_led) * 4.5);
        } else if (t_led < 6.0) {
          row_idx = 4;  // 0:01
          beat = 1.15 + 0.48 * exp(-fract(t_led) * 4.5);
        } else if (t_led < 10.5) {
          // Energetic pulsing green GO banner for 4.5 s after launch.
          row_idx = 5 + int(floor(fract(t_led * 2.5) * 2.0));
          beat = 1.25 + 0.30 * sin(t_led * 15.707963);
        } else {
          // Live race / free-roam state: show Horizon Festival TV logo banner.
          row_idx = 7;
          beat = 0.95 + 0.08 * sin(t_led * 2.2);
        }
        anim_uv = vec2(v_uv0.x, fract(v_uv0.y + float(row_idx) * 0.125));
        emissive_boost = 1.55 * beat;
      } else {
        // 8x2 (16-frame) animated festival TV / billboard flipbook display.
        int frame_idx = int(mod(floor(t_led * 0.75), 16.0));
        int col_i = frame_idx % 8;
        int row_i = frame_idx / 8;
        anim_uv = vec2(fract(v_uv0.x + float(col_i) * 0.125), fract(v_uv0.y + float(row_i) * 0.5));
        emissive_boost = 1.30;
      }
      vec3 led_rgb = texture(albedo, anim_uv).rgb;
      if ((flags & kFlagVertexBlend) != 0u) {
        vec3 mask_rgb = texture(layer_b, v_uv0 * mask_rep).rgb;
        float mask_luma = clamp(dot(mask_rgb, vec3(0.3333)), 0.0, 1.0);
        led_rgb *= mix(0.62, 1.18, mask_luma);
      }
      vec3 led_col = led_rgb * emissive_boost * draw.up.w;
      led_col = apply_haze(led_col, v_position, up_led, sun_led);
      out_color = vec4(out_rgb(led_col), kLinearOut ? 0.0 : 1.0);
    } else if (draw.params.w > 1.5) {
      // 1:1 Forza Horizon 1 3D driving/braking line:
      // Sleek continuous feathered translucent ribbon with subtle world-locked forward chevrons.
      // v_uv0.x = lateral coordinate u in [-1, 1], v_uv0.y = world-locked arc length s (meters).

      // Recover a single monotonic, continuous braking-heat scalar u_heat in [0, 1] from
      // drive::driving_line_color() (Green {44,147,44} -> Yellow {192,164,52} -> Red {192,39,52}),
      // staying smooth and artifact-free across GPU-interpolated quads.
      float t_lo = clamp((v_colour.r - 0.17255) / (0.75294 - 0.17255), 0.0, 1.0);
      float g_expected = 0.57647 + 0.06667 * t_lo;
      float t_hi = clamp((g_expected - v_colour.g) / (0.64314 - 0.15294), 0.0, 1.0);
      float u_heat = 0.5 * (t_lo + t_hi);

      // Perceptually smooth 4-stop sRGB gradient matching retail FH1:
      //   0.00 = vivid FH1 cyan-emerald throttle
      //   0.48 = bright golden yellow coast/lift
      //   0.74 = rich amber-orange early braking
      //   1.00 = vivid crimson red full braking
      vec3 srgb_green  = vec3(0.08, 0.84, 0.56);
      vec3 srgb_yellow = vec3(0.98, 0.84, 0.16);
      vec3 srgb_orange = vec3(1.00, 0.44, 0.08);
      vec3 srgb_red    = vec3(0.96, 0.10, 0.14);

      vec3 srgb_col = mix(srgb_green, srgb_yellow, smoothstep(0.00, 0.48, u_heat));
      srgb_col = mix(srgb_col, srgb_orange, smoothstep(0.46, 0.76, u_heat));
      srgb_col = mix(srgb_col, srgb_red,    smoothstep(0.72, 1.00, u_heat));

      const highp float kChevronPitch = 2.6;   // meters between successive chevrons
      const highp float kChevronSweep = 1.05;  // bold FH1 V-wing sweep matched to 0.56 m half-width
      highp float au = abs(v_uv0.x);
      highp float chev_s = v_uv0.y + au * kChevronSweep;
      highp float cell_u = chev_s / kChevronPitch;
      float phase = float(fract(cell_u));

      highp float aa_s = max(fwidth(cell_u), 0.012);
      float aa_u = float(max(fwidth(v_uv0.x), 0.014));

      // Continuous feathered translucent underlay + subtle dark outer edge framing
      // for crisp readability against both bright sandstone/dirt and dark asphalt.
      float lat_ribbon = 1.0 - smoothstep(0.60 - aa_u, 0.96 + aa_u, au);
      float spine_soft = 1.0 - smoothstep(0.0, 0.72, au);
      float edge_frame = smoothstep(0.76 - aa_u, 0.88, au) * (1.0 - smoothstep(0.90, 0.98 + aa_u, au));

      // Bold, crisp interlocking forward-pointing directional chevrons.
      float wing_taper = au * 0.055;
      float back_edge = smoothstep(0.46 + wing_taper - aa_s * 0.85, 0.51 + wing_taper + aa_s * 0.85, phase);
      float front_edge = 1.0 - smoothstep(0.84 - aa_s * 0.85, 0.89 + aa_s * 0.85, phase);
      float chev_raw = back_edge * front_edge;
      // Smoothly filter chevrons in the far distance so arrows dissolve cleanly into the ribbon.
      float far_filter = smoothstep(0.18, 0.48, aa_s);
      float chev_mask = mix(chev_raw, 0.38, far_filter);
      float chev_lat = 1.0 - smoothstep(0.74 - aa_u, 0.94 + aa_u, au);
      float chev = chev_mask * chev_lat;

      // Crisp leading-edge chevron sheen + subtle dark edge framing.
      float lead_rim = smoothstep(0.68, 0.85, phase) * front_edge * (1.0 - far_filter) * chev_lat;
      float highlight = clamp(lead_rim * 0.42 + chev * 0.18 + spine_soft * 0.10, 0.0, 0.55);
      vec3 srgb_lit = mix(srgb_col, min(srgb_col + vec3(0.18, 0.18, 0.16), vec3(1.0)), highlight);
      srgb_lit *= (1.0 - 0.35 * edge_frame);
      vec3 lin_col = pow(max(srgb_lit, vec3(0.0)), vec3(2.2));
      // Exposure-aware HDR compensation: bright sunlit Colorado roads pull auto-exposure down,
      // while night/tunnels boost EV — scale emissive inversely with night factor so perceived
      // readability stays vivid and consistent across noon, dusk, tunnels, and midnight.
      float night_k = clamp(frame.sky_color.w, 0.0, 1.0);
      float tod_gain = mix(2.15, 0.92, night_k);

      float brake_presence = mix(1.0, 1.18, smoothstep(0.45, 0.90, u_heat));
      float ribbon_a = lat_ribbon * (0.34 + 0.12 * spine_soft) + edge_frame * 0.22;
      float chev_a = chev * 0.56;
      float shape_a = clamp((ribbon_a + chev_a) * brake_presence, 0.0, 0.90);
      float a = shape_a * v_colour.a;
      vec3 encoded = a > 0.004 ? out_rgb(lin_col * draw.up.w * tod_gain) : vec3(0.0);
      out_color = vec4(encoded * a, a);
    } else {
      vec3 c = pow(v_colour.rgb, vec3(2.2));
      vec3 encoded = out_rgb(c * draw.up.w);
      float a = v_colour.a;
      out_color = vec4(encoded * a, a);
    }
  } else {
#endif
  vec3 up = normalize(draw.up.xyz);
  vec3 sun = normalize(draw.sun.xyz);
  highp vec3 to_eye = frame.eye.xyz - v_position;
  highp float eye_dist = length(to_eye);
  vec3 view = vec3(to_eye / max(eye_dist, 1e-4));
  vec3 n_geom;
  if (dot(v_normal, v_normal) > 1e-8) {
    n_geom = normalize(v_normal);
  } else {
    // Zero-normal stride-16/32 meshes (cloth flags, un-normaled props): derive flat face normal safely.
    highp vec3 fn = cross(dp1_quad, dp2_quad);
    n_geom = dot(fn, fn) > 1e-10 ? vec3(normalize(fn)) : up;
  }
  // Two-sided cloth flags & alpha-cutout props flip their shading normal when viewed from behind.
  if ((blend == kCoverage || (flags & kFlagAnimFlag) != 0u) && (flags & kFlagBillboard) == 0u &&
      dot(n_geom, view) < 0.0) {
    n_geom = -n_geom;
  }
  vec3 sun_col = frame.sun_color.w >= 0.0 ? frame.sun_color.rgb : kSunColour;
  vec3 sky_col = frame.sun_color.w >= 0.0 ? frame.sky_color.rgb : kSkyColour;
  vec3 gnd_col = frame.sun_color.w >= 0.0 ? frame.ground_color.rgb : kGroundColour;
  float shadow_scale = frame.sun_color.w >= 0.0 ? clamp(frame.sun_color.w, 0.0, 1.0) : clamp(frame.shadow.z, 0.0, 1.0);

  // LAKE / WATER shader (kFlagWater):
#ifndef OPAQUE_NO_DISCARD
  if (kWorldPassMode == 3 && (flags & kFlagWater) != 0u) {
    highp float t_sec = frame.env_basis_x.w;
    highp float wind = clamp(max(length(vec2(frame.env_basis_y.w, frame.env_basis_z.w)), 0.85), 0.65, 2.2);
    // Stable world-space horizontal coordinates in meters (passed via v_uv2 from world_vert).
    highp vec2 wp = v_uv2;
    // Exact horizontal world tangent frame in render space.
    vec3 t_x = normalize(frame.env_basis_x.xyz);
    vec3 t_z = normalize(frame.env_basis_z.xyz);

    float dist_atten = 1.0 / (1.0 + eye_dist * 0.010);
    float micro_atten = 1.0 / (1.0 + eye_dist * 0.048);

    // Gentle directional river-current / alpine breeze flow with subtle spatial meander.
    highp float meander = 0.24 * sin(wp.x * 0.014 + wp.y * 0.011);
    highp float f_ang = 0.60 + meander;
    highp vec2 flow_a = vec2(cos(f_ang), sin(f_ang));
    highp vec2 flow_b = vec2(-flow_a.y, flow_a.x);
    vec2 grad = vec2(0.0);
    float crest = 0.0;

    // Primary wave detail: preserve authored river/lake flow UVs (v_uv0) when non-degenerate,
    // falling back to world-space meters (wp) on UV-less lake sheets.
    bool has_authored_flow_uv = (length(uv0_dx_quad) + length(uv0_dy_quad)) > 1e-5;
    if ((flags & kFlagNormalMap) != 0u) {
      highp vec2 wuv_a;
      highp vec2 wuv_b;
      if (has_authored_flow_uv) {
        highp vec2 tile_w = (dot(draw.tint.xy, draw.tint.xy) > 1e-4) ? draw.tint.xy : vec2(1.0);
        highp vec2 flow_uv = v_uv0 * tile_w;
        wuv_a = flow_uv + vec2(0.0, t_sec * 0.055 * wind);
        highp vec2 flow_rot = mat2(0.80, -0.60, 0.60, 0.80) * flow_uv;
        wuv_b = flow_rot * 1.45 + vec2(0.32, 0.85) * (t_sec * 0.042 * wind);
      } else {
        wuv_a = wp * 0.145 + flow_a * (t_sec * 0.044 * wind);
        highp vec2 wp_rot = mat2(0.80, -0.60, 0.60, 0.80) * wp;
        wuv_b = wp_rot * 0.225 + (flow_a * 0.42 + flow_b * 0.78) * (t_sec * 0.036 * wind);
      }
      vec2 nm_a = texture(normal_map, wuv_a).xy * 2.0 - 1.0;
      vec2 nm_b = ((flags & kFlagWaterNormalB) != 0u)
                      ? (texture(layer_b, wuv_b).xy * 2.0 - 1.0)
                      : (texture(normal_map, wuv_b).xy * 2.0 - 1.0);
      grad += (nm_a * 0.36 + nm_b * 0.28) * dist_atten;
      crest += clamp(dot(nm_a, vec2(0.62, 0.78)) + dot(nm_b, vec2(-0.52, 0.74)), -1.0, 1.0) * 0.72;
    } else {
      // Compact 2-swell analytical fallback when a water material has no file-backed normal map.
      highp vec2 k0 = flow_a * 0.82 + flow_b * 0.28;
      highp vec2 k1 = flow_b * 1.18 - flow_a * 0.44;
      highp float s0 = dot(wp, k0) - t_sec * 1.35 * wind;
      highp float s1 = dot(wp, k1) - t_sec * 1.78 * wind;
      grad += vec2(k0 * cos(s0) * 0.11 + k1 * cos(s1) * 0.088) * dist_atten;
      crest += float(sin(s0) * 0.45 + sin(s1) * 0.32);
    }

    // 2-octave crisp analytical micro-ripples for lively capillary sun glints near the camera.
    highp vec2 m1_k = flow_a * 4.8 + flow_b * 2.1;
    highp vec2 m2_k = flow_b * 11.5 - flow_a * 6.4;
    highp float p1 = dot(wp, m1_k) - t_sec * (2.65 * wind);
    highp float p2 = dot(wp, m2_k) + t_sec * (3.85 * wind);
    grad += vec2(m1_k * (cos(p1) * 0.013) + m2_k * (cos(p2) * 0.0068)) * micro_atten;
    crest += float(sin(p1) * 0.28 + sin(p2) * 0.18);

    vec3 nw = normalize(n_geom + (t_x * grad.x + t_z * grad.y));
    // Preserve clear wave relief across Fresnel while avoiding high-frequency shimmer.
    vec3 nw_fres = normalize(mix(n_geom, nw, 0.72));
    float nv = clamp(dot(nw_fres, view), 0.001, 1.0);

    // Physically-based Schlick Fresnel for air-water interface (IOR 1.333 -> F0 = 0.02).
    float fresnel = 0.02 + 0.98 * pow(1.0 - nv, 5.0);

    // Crisp dynamic cubemap reflections with smooth horizon lift so ripples never sample dark mud.
    vec3 nw_refl = normalize(mix(n_geom, nw, 0.88));
    vec3 r_dir = reflect(-view, nw_refl);
    float r_up = dot(r_dir, up);
    if (r_up < 0.06) {
      r_dir = normalize(r_dir + up * (0.06 - r_up));
    }
    float refl_mip = mix(0.15, 1.10, smoothstep(14.0, 220.0, eye_dist));
    vec3 refl;
    if (frame.shadow_far_bias.z > 0.5) {
      vec3 env_c = textureLod(environment, render_to_game_dir(r_dir), refl_mip).rgb;
      vec3 sky_r = sky_colour(r_dir, up, sun);
      float hor_lift = smoothstep(0.05, 0.22, dot(r_dir, up));
      refl = mix(mix(sky_r * 0.72, env_c, 0.68), env_c, hor_lift);
    } else {
      refl = sky_colour(r_dir, up, sun);
    }

    // Beer-Lambert Colorado mountain-river & lake depth absorption using vertex shoreline alpha.
    float shore_a = clamp(v_colour.a, 0.0, 1.0);
    float depth_m = mix(0.22, 6.2, smoothstep(0.02, 0.85, shore_a)) / max(nv, 0.24);
    vec3 extinction = vec3(0.42, 0.14, 0.095);
    vec3 transmittance = exp(-depth_m * extinction);
    float sun_elev = dot(up, sun);
    float sun_above = smoothstep(-0.04, 0.14, sun_elev);
    vec3 water_illum = max(sun_col * (max(sun_elev, 0.0) * sun_above * 0.85) + sky_col * 1.45, vec3(0.0015));
    vec3 shallow_tint = vec3(0.065, 0.215, 0.195) * water_illum + gnd_col * 0.10;
    vec3 deep_tint = vec3(0.015, 0.088, 0.135) * water_illum + sky_col * 0.12;
    vec3 body_col = mix(deep_tint, shallow_tint, transmittance);

    // Subtle subsurface turquoise scatter on sunlit wave crests (gated on sun above horizon).
    float sss_ang = pow(clamp(dot(view, -sun + nw * 0.35), 0.0, 1.0), 3.2);
    float crest_mask = clamp(crest * 0.5 + 0.5, 0.0, 1.0);
    body_col += vec3(0.024, 0.115, 0.112) * sun_col * (sss_ang * crest_mask * 0.42 * sun_above);

    // Sparkling dual-lobe GGX sun specular (FP32 avoids FP16 FTZ +INF at a1 = 0.024^2).
    vec3 h_w = normalize(view + sun);
    highp float nh = max(dot(nw, h_w), 0.0);
    float nl_w = max(dot(nw, sun), 0.0);
    highp float a1 = 0.024 * 0.024;
    highp float d_g1 = nh * nh * (a1 - 1.0) + 1.0;
    float ggx_glint = float((a1 / max(3.14159265 * d_g1 * d_g1, 1e-5)) * 0.135);
    highp float a2 = 0.15 * 0.15;
    highp float d_g2 = nh * nh * (a2 - 1.0) + 1.0;
    float ggx_sheen = float((a2 / max(3.14159265 * d_g2 * d_g2, 1e-5)) * 0.055);
    float shade_w = (shadow_scale > 0.001) ? mix(1.0, sun_shadow_pcf(v_position, n_geom), shadow_scale) : 1.0;
    vec3 spec_col = sun_col * (ggx_glint + ggx_sheen) * nl_w * shade_w * sun_above;

    // Combine refracted depth body + Fresnel sky/mountain reflection + sparkling sun glints.
    vec3 w_col = mix(body_col, refl, clamp(fresnel * 0.78 + 0.06, 0.06, 0.84)) + spec_col;

    // Animated shoreline + sloped river-rapids whitewater foam.
    float shore_zone = (1.0 - smoothstep(0.05, 0.58, shore_a)) * smoothstep(0.0, 0.04, shore_a);
    float rapids_slope = 1.0 - smoothstep(0.945, 0.992, abs(dot(n_geom, up)));
    float foam_drive = max(shore_zone, rapids_slope * 0.95);
    float foam_band = 0.0;
    if (foam_drive > 0.005) {
      highp vec2 flow_uv = wp * 0.45 + flow_a * (t_sec * 1.15);
      float lap = float(0.5 + 0.5 * sin(t_sec * 2.4 - shore_a * 14.0 + dot(wp, flow_a) * 0.85));
      float foam_a = sky_noise(flow_uv * 4.5);
      float foam_b = sky_noise(wp * 1.65 + flow_a * (t_sec * 1.85) + vec2(3.1, 7.4));
      float foam_tex = foam_a * 0.58 + foam_b * 0.42;
      foam_band = smoothstep(0.40, 0.74, foam_tex * 0.66 + lap * 0.22 + foam_drive * 0.36 + crest * 0.12) *
                  foam_drive;
      vec3 foam_col = (sky_col * 0.90 + sun_col * (0.48 * shade_w * sun_above)) * 1.15;
      w_col = mix(w_col, foam_col, clamp(foam_band * 0.72, 0.0, 0.82));
    }

    // Night vehicle headlight illumination & wave specular shimmer on water surfaces (WLD-15).
    int hl_cap_w = kMobileFast ? 6 : 24;
    int hl_count_w = min(int(headlights.count_night.x + 0.5), hl_cap_w);
    mediump float hl_night_w = headlights.count_night.y;
    if (!kEnvProbe && hl_count_w > 0 && hl_night_w > 0.004) {
      mediump vec3 hl_w_sum = vec3(0.0);
      for (int i = 0; i < hl_count_w; ++i) {
        highp vec3 origin = headlights.beams[i].origin_range.xyz;
        highp float range = headlights.beams[i].origin_range.w;
        highp vec3 to_p = v_position - origin;
        highp float d2 = dot(to_p, to_p);
        if (d2 >= range * range || d2 < 0.04) continue;
        highp vec3 bdir = headlights.beams[i].dir_power.xyz;
        if (dot(to_p, bdir) <= 0.15) continue;
        highp vec4 c = headlights.beams[i].proj * vec4(v_position, 1.0);
        if (c.w <= 0.05) continue;
        highp vec2 buv = c.xy / c.w * 0.5 + 0.5;
        if (buv.x <= 0.0 || buv.x >= 1.0 || buv.y <= 0.0 || buv.y >= 1.0) continue;
        vec4 ck = texture(headlight_cookie, buv);
        float pattern = max(max(ck.r, ck.g), ck.b) * max(ck.a, 0.25);
        highp float dist = sqrt(d2);
        float att = pow(clamp(1.0 - dist / range, 0.0, 1.0), 1.35);
        float edge = smoothstep(0.0, 0.08, buv.x) * (1.0 - smoothstep(0.92, 1.0, buv.x)) *
                     smoothstep(0.0, 0.08, buv.y) * (1.0 - smoothstep(0.92, 1.0, buv.y));
        vec3 l_w = vec3(-to_p / dist);
        float nl_hl = max(dot(nw, l_w), 0.0);
        float facing = smoothstep(-0.05, 0.02, dot(n_geom, l_w)) * mix(0.28, 1.0, nl_hl);
        vec3 h_hl = normalize(view + l_w);
        float spec_hl = pow(max(dot(nw, h_hl), 0.0), 48.0) * 0.65;
        vec3 beam_c = headlights.beams[i].color.rgb * (pattern * att * edge * headlights.beams[i].dir_power.w);
        hl_w_sum += beam_c * (vec3(0.08, 0.14, 0.15) * facing + vec3(spec_hl) * (0.35 + 0.65 * fresnel) +
                              vec3(foam_band * 0.55 * facing));
      }
      w_col += hl_w_sum * hl_night_w;
    }

    w_col *= draw.up.w;
    w_col = apply_haze(w_col, v_position, up, sun);
    vec3 w_enc = out_rgb(w_col);
    // Smooth shoreline transparency: preserve zero-alpha bank edges (fresnel must never lift shore_a==0).
    float depth_opac = 1.0 - transmittance.r;
    float edge_feather = (shore_a < 0.985) ? smoothstep(0.0, 0.18, shore_a) : 1.0;
    float wa = clamp(mix(shore_a * 0.72, 0.94, clamp(fresnel * 0.55 + depth_opac * 0.65 + foam_band * 0.45, 0.0, 1.0)) *
                         edge_feather,
                     0.0, 0.96);
#ifndef OPAQUE_NO_DISCARD
    // Avoid overwriting shore terrain depth with invisible shoreline margin triangles now that world_water_ writes depth.
    if (blend == kAlpha && wa < 0.02) discard;
#endif
    out_color = blend == kAlpha ? vec4(w_enc * wa, wa) : vec4(w_enc, 1.0);
  } else {
#endif

  vec4 t;
  bool use_hex = false;
  float hex_blend = 0.0;
  HexTileSample hex_a;
  vec3 hex_w_a = vec3(1.0, 0.0, 0.0);
  HexTileSample hex_b;
  vec3 hex_w_b = vec3(1.0, 0.0, 0.0);
  highp vec2 uv_b_saved = v_uv0 * draw.tint.zw;
  float layer_b_w = 0.0;
  float layer_c_w = 0.0;
  float road_spec_mod = 1.0;
  float road_noise_luma = -1.0;
  float a2c_alpha = 1.0;
  if ((flags & kFlagTextured) != 0u) {
    const bool hex_global = kEnableHexTiling && (kWorldPassMode != 2) && !kEnvProbe && !kMobileFast && (frame.shadow_bias.z > 0.5);
    if (hex_global && (flags & (kFlagVertexBlend | kFlagSplat)) != 0u && (flags & (kFlagRoad | kFlagBillboard)) == 0u) {
      float ny_w = smoothstep(0.72, 0.84, abs(dot(n_geom, up)));
      float dist_w = 1.0 - smoothstep(180.0, 220.0, float(eye_dist));
      hex_blend = ny_w * dist_w;
    }
    use_hex = hex_blend > 0.001;
    highp vec2 uv_a = v_uv0 * draw.tint.xy;
    if (hex_global) {
      highp vec2 uv_a_dx = uv0_dx_quad * draw.tint.xy;
      highp vec2 uv_a_dy = uv0_dy_quad * draw.tint.xy;
      if (use_hex) {
        SAMPLE_HEX_TILE_STATE_GRAD(albedo, uv_a, uv_a_dx, uv_a_dy, hex_a, hex_w_a, t);
        if (hex_blend < 0.999) {
          t = mix(textureGrad(albedo, uv_a, uv_a_dx, uv_a_dy), t, hex_blend);
        }
      } else {
        t = textureGrad(albedo, uv_a, uv_a_dx, uv_a_dy);
      }
    } else {
      t = texture(albedo, uv_a);
    }
    if (kWorldPassMode != 2 && (flags & (kFlagVertexBlend | kFlagSplat)) != 0u) {
      highp vec2 uv_b = v_uv0 * draw.tint.zw;
      uv_b_saved = uv_b;
      vec4 b;
      if (hex_global) {
        highp vec2 uv_b_dx = uv0_dx_quad * draw.tint.zw;
        highp vec2 uv_b_dy = uv0_dy_quad * draw.tint.zw;
        if (use_hex) {
          SAMPLE_HEX_TILE_STATE_GRAD(layer_b, uv_b, uv_b_dx, uv_b_dy, hex_b, hex_w_b, b);
          if (hex_blend < 0.999) {
            b = mix(textureGrad(layer_b, uv_b, uv_b_dx, uv_b_dy), b, hex_blend);
          }
        } else {
          b = textureGrad(layer_b, uv_b, uv_b_dx, uv_b_dy);
        }
      } else {
        b = texture(layer_b, uv_b);
      }
      if ((flags & kFlagSplat) != 0u) {
        vec4 sp = sample_splat_clamp(v_uv1);
        layer_b_w = clamp(sp.r, 0.0, 1.0);
        t = mix(t, b, layer_b_w);
        if ((flags & kFlagLayerC) != 0u) {
          highp vec2 tc = unpackHalf2x16(floatBitsToUint(draw.params.w));
          if (abs(tc.x) < 1e-4) tc.x = draw.tint.z;
          if (abs(tc.y) < 1e-4) tc.y = draw.tint.w;
          highp vec2 uv_c = v_uv0 * tc;
          vec4 c;
          if (hex_global) {
            highp vec2 uv_c_dx = uv0_dx_quad * tc;
            highp vec2 uv_c_dy = uv0_dy_quad * tc;
            if (use_hex) {
              SAMPLE_HEX_TILE_GRAD(layer_c, uv_c, uv_c_dx, uv_c_dy, c);
              if (hex_blend < 0.999) {
                c = mix(textureGrad(layer_c, uv_c, uv_c_dx, uv_c_dy), c, hex_blend);
              }
            } else {
              c = textureGrad(layer_c, uv_c, uv_c_dx, uv_c_dy);
            }
          } else {
            c = texture(layer_c, uv_c);
          }
          float wc = clamp(sp.g * mix(0.45, 1.0, c.a), 0.0, 1.0);
          layer_c_w = wc;
          t = mix(t, c, wc);
        }
      } else {
        float noise_edge = 0.0;
        if (!kEnvProbe && (!kMobileFast || eye_dist < 50.0) && (flags & kFlagRoad) != 0u && (flags & kFlagRoadNoise) != 0u) {
          road_noise_luma = dot(texture(splat_map, v_uv0 * 0.5).rgb, vec3(0.299, 0.587, 0.114));
          noise_edge = (road_noise_luma - 0.5) * 0.30;
        }
        float raw_b = clamp(v_colour.r, 0.0, 1.0);
        float edge_mask_b = smoothstep(0.0, 0.12, raw_b) * (1.0 - smoothstep(0.88, 1.0, raw_b));
        layer_b_w = clamp(raw_b + noise_edge * edge_mask_b, 0.0, 1.0);
        t = mix(t, b, layer_b_w);
        if ((flags & kFlagRoad) != 0u && (flags & kFlagLayerC) != 0u) {
          highp vec2 tc = unpackHalf2x16(floatBitsToUint(draw.params.w));
          if (abs(tc.x) < 1e-4) tc.x = draw.tint.z;
          if (abs(tc.y) < 1e-4) tc.y = draw.tint.w;
          vec4 c = texture(layer_c, v_uv0 * tc);
          float raw_c = clamp(v_colour.g, 0.0, 1.0);
          float edge_mask_c = smoothstep(0.0, 0.12, raw_c) * (1.0 - smoothstep(0.88, 1.0, raw_c));
          layer_c_w = clamp(raw_c + noise_edge * edge_mask_c, 0.0, 1.0);
          t = mix(t, c, layer_c_w);
        }
      }
    }
    if (kWorldPassMode != 2 && !kEnvProbe && (flags & kFlagRoad) != 0u) {
      if ((flags & kFlagRoadNoise) != 0u && (!kMobileFast || eye_dist < 50.0)) {
        float rn_spec = (road_noise_luma >= 0.0)
                            ? road_noise_luma
                            : dot(texture(splat_map, v_uv0 * 0.5).rgb, vec3(0.299, 0.587, 0.114));
        road_spec_mod *= mix(0.88, 1.12, rn_spec);
      }
      if ((flags & kFlagRoadModulate) != 0u && (!kMobileFast || eye_dist < 85.0)) {
        vec3 r_mod = texture(spec_map, v_uv1).rgb;
        t.rgb *= clamp(mix(vec3(0.82), vec3(1.16), r_mod), vec3(0.75), vec3(1.22));
        road_spec_mod *= mix(0.86, 1.14, dot(r_mod, vec3(0.3333)));
      }
    }
  } else if ((flags & kFlagVertexLit) != 0u) {
    t = vec4(pow(v_colour.rgb, vec3(2.2)) * draw.tint.rgb, v_colour.a);
  } else {
    t = vec4(draw.tint.rgb, 1.0);
  }
#ifndef OPAQUE_NO_DISCARD
  // Additive world effects: ADD_DIFF_OPAC_RGBA waterfalls/foam (tagged kFlagVertexBlend) scroll
  // vertically and react to TOD sky/sun light, while DIFF_GLOW_* glow cards stay static & unlit.
  // Additive blending (SRC + DST) attenuates by fog transmittance only—never adds in-scattered fog.
  if (kWorldPassMode == 3 && blend == kAdditive) {
    vec4 add_col = t;
    if ((flags & kFlagTextured) != 0u && (flags & kFlagVertexBlend) != 0u && (flags & kFlagBillboard) == 0u) {
      highp float t_sec = frame.env_basis_x.w;
      highp vec2 base_uv = v_uv0 * draw.tint.xy;
      vec4 f1 = texture(albedo, base_uv + vec2(0.0, -t_sec * 0.78));
      vec4 f2 = texture(albedo, base_uv * vec2(1.12, 0.92) + vec2(0.17, -t_sec * 1.24));
      add_col = vec4(mix(f1.rgb, f2.rgb, 0.42), clamp(max(f1.a, f2.a * 0.85), 0.0, 1.0));
      vec4 op = texture(layer_b, v_uv0 * draw.tint.zw + vec2(0.0, -t_sec * 0.45));
      add_col.a *= clamp(op.a < 0.99 ? op.a : dot(op.rgb, vec3(0.3333)), 0.0, 1.0);
      float sun_above_a = smoothstep(-0.04, 0.16, dot(up, sun));
      vec3 foam_lit = sky_col * 0.78 + sun_col * (0.48 * sun_above_a);
      add_col.rgb *= clamp(foam_lit, vec3(0.04), vec3(1.15));
    }
    vec3 add_lin = add_col.rgb * add_col.a * v_colour.a * draw.up.w * haze_transmittance(v_position, up);
    out_color = vec4(out_rgb(add_lin), 0.0);
  } else {
  // Execute cutout alpha-test & exact A2C zero-coverage discard BEFORE normal mapping, shadows,
  // specular, SSS, headlights, and fog (cuts ~30-40% of transparent foliage/tree fringe shading
  // with bit-identical final coverage). Compute fwidth(t.a) BEFORE discard for valid 2x2 derivatives.
  if ((kWorldPassMode == 2 || kWorldPassMode == 3) && blend == kCoverage) {
    float a_fw = clamp(max(fwidth(t.a), 1e-4), 0.015, 0.16);
    a2c_alpha = (t.a >= 0.85) ? 1.0 : clamp((t.a - 0.42) / a_fw + 0.5, 0.0, 1.0);
    if (((flags & kFlagAlphaTest) != 0u && t.a < 0.42) || a2c_alpha <= 0.004) discard;
  }
  // Tree sprites: soft linearize vertex tint without crushing distant conifers to black silhouettes.
  if ((flags & kFlagBillboard) != 0u) t.rgb *= 1.85 * pow(max(v_colour.rgb, vec3(0.0)), vec3(1.35));
#endif

  vec3 n = n_geom;
  bool spec_slot_is_norm_b = false;
  // Detect Layer B BC5 normal map carried in spec_map: explicit flag (bit 22 on non-water/non-road
  // multi-layer materials) or uniform coarsest-mip BC5 signature (b == 0, a == 1, rg centered near 0.5)
  // so yellow/warm specular maps are never misclassified per pixel.
  if (!kEnvProbe && !kMobileFast && (flags & kFlagNormalMap) != 0u && (flags & kFlagBillboard) == 0u &&
      (flags & (kFlagVertexBlend | kFlagSplat)) != 0u && (flags & kFlagRoadModulate) == 0u) {
    bool explicit_norm_b = ((flags & (kFlagWater | kFlagRoad)) == 0u) && ((flags & kFlagWaterNormalB) != 0u);
    if (explicit_norm_b) {
      spec_slot_is_norm_b = true;
    } else if ((flags & kFlagSpecMap) != 0u) {
      vec4 sp_avg = textureLod(spec_map, vec2(0.5), 10.0);
      if (sp_avg.b < 0.001 && sp_avg.a > 0.995 &&
          abs(sp_avg.r - 0.5) < 0.20 && abs(sp_avg.g - 0.5) < 0.20) {
        spec_slot_is_norm_b = true;
      }
    }
  }
  if (!kEnvProbe && (flags & kFlagNormalMap) != 0u && (flags & kFlagBillboard) == 0u && draw.params.z < 0.5) {
    highp float nm_near = kMobileFast ? ((flags & kFlagRoad) != 0u ? 55.0 : 45.0)
                                      : ((flags & kFlagRoad) != 0u ? 95.0 : 75.0);
    highp float nm_far = kMobileFast ? ((flags & kFlagRoad) != 0u ? 95.0 : 80.0)
                                     : ((flags & kFlagRoad) != 0u ? 165.0 : 130.0);
    float fade_nm = 1.0 - smoothstep(nm_near, nm_far, eye_dist);
    if (fade_nm > 0.001) {
      const bool hex_global_nm = kEnableHexTiling && (kWorldPassMode != 2) && !kMobileFast && (frame.shadow_bias.z > 0.5);
      highp vec2 nm_uv = v_uv0 * draw.tint.xy;
      highp vec2 nm_dx = uv0_dx_quad * draw.tint.xy;
      highp vec2 nm_dy = uv0_dy_quad * draw.tint.xy;
      vec2 nm_dxy;
      if (hex_global_nm) {
        if (use_hex) {
          SAMPLE_HEX_TILE_NORMAL_DXY(normal_map, hex_a, nm_dx, nm_dy, hex_w_a, nm_dxy);
          if (hex_blend < 0.999) {
            nm_dxy = mix(textureGrad(normal_map, nm_uv, nm_dx, nm_dy).xy * 2.0 - 1.0, nm_dxy, hex_blend);
          }
        } else {
          nm_dxy = textureGrad(normal_map, nm_uv, nm_dx, nm_dy).xy * 2.0 - 1.0;
        }
      } else {
        nm_dxy = textureGrad(normal_map, nm_uv, nm_dx, nm_dy).xy * 2.0 - 1.0;
      }
      vec3 np = perturb_normal_dxy_dp_duv(n_geom, dp1_quad, dp2_quad, nm_dx, nm_dy, nm_dxy);
      float nm_strength = 0.78;
      if (spec_slot_is_norm_b && layer_b_w > 0.01) {
        highp vec2 sb_dx = uv0_dx_quad * draw.tint.zw;
        highp vec2 sb_dy = uv0_dy_quad * draw.tint.zw;
        vec2 nm_b_dxy;
        if (hex_global_nm && use_hex) {
          SAMPLE_HEX_TILE_NORMAL_DXY(spec_map, hex_b, sb_dx, sb_dy, hex_w_b, nm_b_dxy);
          if (hex_blend < 0.999) {
            nm_b_dxy = mix(textureGrad(spec_map, uv_b_saved, sb_dx, sb_dy).xy * 2.0 - 1.0, nm_b_dxy, hex_blend);
          }
        } else {
          nm_b_dxy = textureGrad(spec_map, uv_b_saved, sb_dx, sb_dy).xy * 2.0 - 1.0;
        }
        vec3 np_b = perturb_normal_dxy_dp_duv(n_geom, dp1_quad, dp2_quad, sb_dx, sb_dy, nm_b_dxy);
        np = normalize(mix(np, np_b, layer_b_w));
      }
      if (!spec_slot_is_norm_b && (flags & kFlagRoad) != 0u && (layer_b_w > 0.01 || layer_c_w > 0.01)) {
        nm_strength *= mix(1.0, 0.58, layer_b_w) * mix(1.0, 0.45, layer_c_w);
      }
      n = normalize(mix(n_geom, np, fade_nm * nm_strength));
    }
  }

  float spec_mask = 1.0;
  bool has_real_spec = !kEnvProbe && (flags & kFlagSpecMap) != 0u && !spec_slot_is_norm_b && (flags & kFlagBillboard) == 0u &&
                       !(kMobileFast && (flags & (kFlagVertexBlend | kFlagSplat)) != 0u && (flags & kFlagNormalMap) != 0u);
  if (has_real_spec) {
    highp vec2 sp_uv = v_uv0 * draw.tint.xy;
    highp vec2 sp_dx = uv0_dx_quad * draw.tint.xy;
    highp vec2 sp_dy = uv0_dy_quad * draw.tint.xy;
    vec4 sp_sample;
    if (kEnableHexTiling && !kMobileFast && (frame.shadow_bias.z > 0.5) && use_hex) {
      SAMPLE_HEX_TILE_WEIGHTED(spec_map, hex_a, sp_dx, sp_dy, hex_w_a, sp_sample);
      if (hex_blend < 0.999) {
        sp_sample = mix(textureGrad(spec_map, sp_uv, sp_dx, sp_dy), sp_sample, hex_blend);
      }
    } else {
      sp_sample = textureGrad(spec_map, sp_uv, sp_dx, sp_dy);
    }
    spec_mask = dot(sp_sample.rgb, vec3(0.3333));
  }

  // TrackSettings.xml TrackLightMapParams (scale & AO floor) on _LM draws, and
  // negative decal_noise_c4.y sentinel carrying authored c2.x reflection strength on
  // H_DIFF_SPEC_REFL_* props (such as Horizon Festival hub arches).
  float lm_scale = 1.4;
  float ao_floor = 0.05;
  float refl_strength = 0.0;
  if ((flags & (kFlagLayerC | kFlagRoad | kFlagVertexFade | kFlagWater | kFlagBillboard)) == 0u) {
    vec2 lmp = unpackHalf2x16(floatBitsToUint(draw.params.w));
    if (lmp.y < -0.01 && lmp.y >= -4.5) {
      refl_strength = -lmp.y;
      if ((flags & kFlagLightMap) != 0u && lmp.x > 0.01 && lmp.x <= 6.0) lm_scale = lmp.x;
    } else if ((flags & kFlagLightMap) != 0u && lmp.x > 0.01 && lmp.x <= 6.0) {
      lm_scale = lmp.x;
      if (lmp.y >= 0.0 && lmp.y <= 0.5) ao_floor = lmp.y;
    }
  }

  // FH1 terrain/world AO at TEXCOORD2 (v_uv2, separate from Splat uv1): ao_floor + (1 - ao_floor) * AO.
  float ao = 1.0;
  if ((flags & kFlagAoMap) != 0u && (flags & kFlagBillboard) == 0u) {
    vec3 ao_s = texture(ao_map, v_uv2).rgb;
    ao = ao_floor + (1.0 - ao_floor) * dot(ao_s, vec3(0.3333));
  }

  float ndl = max(dot(n, sun), 0.0);
  float raw_shade = 1.0;
  bool is_bb_shadow = (flags & kFlagBillboard) != 0u;
  if (shadow_scale > 0.001 && (is_bb_shadow || ndl > 0.0)) {
    // Tree billboard cards and alpha-cutout foliage (world_coverage_, kWorldPassMode == 2) use
    // 1-tap hardware bilinear compare (4x fewer shadow fetches, visually identical on leafy
    // silhouettes); solid world opaque geometry uses full 4-tap PCF.
    float s_val = sun_shadow(v_position, is_bb_shadow ? up : n_geom, !is_bb_shadow && blend != kCoverage,
                             (kWorldPassMode == 2) || (blend == kCoverage) || is_bb_shadow ||
                                 (kMobileFast && eye_dist > 45.0));
    raw_shade = is_bb_shadow ? mix(0.32, 1.0, s_val) : s_val;
  }
  mediump float shade = mix(1.0, raw_shade, shadow_scale);
  mediump float ibl_amb = frame.sun_color.w >= 0.0 ? max(frame.car_light_top.w, 0.01) : 1.0;
  mediump vec3 hemi_amb = mix(gnd_col, sky_col, 0.5 + 0.5 * dot(n, up)) * ibl_amb;
  if (frame.sun_color.w >= 0.0) {
    mediump vec3 tod_amb = frame.ambient_color.rgb * ibl_amb;
    if ((flags & (kFlagLodNear | kFlagLodFar | kFlagLodOne)) != 0u && (flags & kFlagBillboard) == 0u) {
      // SKY_AND_TOD §2.4: blend props toward AmbientColour without stacking atop full hemisphere ambient.
      hemi_amb = mix(hemi_amb, tod_amb, 0.35);
    } else if ((flags & (kFlagRoad | kFlagSky)) == 0u) {
      hemi_amb = mix(hemi_amb, tod_amb, 0.18);
    }
  }
  hemi_amb *= shadow_ambient_tint((1.0 - shade) * shadow_scale);
  mediump vec3 light = (sun_col * ndl * shade + hemi_amb) * ao;
  mediump vec3 colour = t.rgb * light * draw.up.w;

  // Soft view-dependent backlit subsurface translucency on tree billboards and 3D cutout foliage.
#ifndef OPAQUE_NO_DISCARD
  bool is_foliage_sss = ((flags & kFlagBillboard) != 0u) ||
                        (blend == kCoverage && (flags & (kFlagLodNear | kFlagLodFar | kFlagLodOne)) != 0u &&
                         (flags & kFlagAnimFlag) == 0u);
  if (is_foliage_sss) {
    float sun_elev_fol = clamp(dot(up, sun), 0.0, 1.0);
    float sss_vis = smoothstep(0.02, 0.22, sun_elev_fol);
    if (sss_vis > 0.001) {
      mediump float bs_d = clamp(dot(view, -sun), 0.0, 1.0);
      mediump float back_scatter = bs_d * bs_d * bs_d;
      mediump float rim_wrap = clamp(dot(-n, sun) * 0.5 + 0.5, 0.0, 1.0);
      mediump float sss_gain = ((flags & kFlagBillboard) != 0u ? 0.42 : 0.30) * sss_vis;
      mediump vec3 fol_sss = t.rgb * vec3(1.12, 1.24, 0.76) * sun_col * (back_scatter * 0.72 + rim_wrap * 0.28) *
                             mix(0.25, 1.0, shade) * sss_gain * ao;
      colour += fol_sss * draw.up.w;
    }
  }
#endif

  // Per-material Blinn-Phong sun specular: H_ROAD asphalt glossiness & SpecularMap modulation,
  // preserving distinct Layer B/C roughness/specular contrast on H_ROAD_DIFF2/3 and H_BLND2/3.
  // Only evaluate road/refl/terrain specular helpers inside their respective guards (zero wasted
  // divisions or sqrt on matte rocks, buildings, foliage, and billboards).
  float surf_gloss = 0.0;
  float road_layer_spec = 0.0;
  float road_layer_gloss = 1.0;
  bool is_road_pix = (kWorldPassMode != 2) && (flags & kFlagRoad) != 0u && (flags & kFlagBillboard) == 0u;
  if (is_road_pix) {
    // Earthy ochre/tan dirt road has R > G > B without saturated red curb/rumble-strip chroma (R >> G),
    // and is damped when an explicit asphalt SpecularMap is bound.
    float rb_ratio = t.r / max(t.b, 0.02);
    float gb_ratio = t.g / max(t.b, 0.02);
    float rg_ratio = t.r / max(t.g, 0.02);
    float ochre_mask = smoothstep(1.35, 1.90, rb_ratio) * smoothstep(1.12, 1.45, gb_ratio) *
                       (1.0 - smoothstep(1.75, 2.35, rg_ratio));
    float dirt_road = has_real_spec ? (ochre_mask * 0.35) : ochre_mask;
    float road_asphalt_w = 1.0 - 0.85 * dirt_road;
    road_layer_spec = mix(1.0, 0.40, layer_b_w) * mix(1.0, 0.26, layer_c_w) * road_asphalt_w;
    road_layer_gloss = mix(1.0, 0.34, layer_b_w) * mix(1.0, 0.22, layer_c_w) * mix(1.0, 0.35, dirt_road);
    if (kEnableSsr) surf_gloss = clamp((0.18 + 0.24 * spec_mask) * road_spec_mod * road_layer_spec, 0.02, 0.44);
    mediump float road_day = smoothstep(-0.04, 0.16, dot(up, sun)) * (1.0 - clamp(frame.sky_color.w, 0.0, 1.0));
    if (road_day > 0.001) {
      mediump float nv_road = clamp(dot(n, view), 0.0, 1.0);
      mediump vec3 road_refl_dir = reflect(-view, n);
      mediump float rs_dot = max(dot(road_refl_dir, sun), 0.0);
      mediump float rs2 = rs_dot * rs_dot;
      mediump float road_sun_align = kMobileFast ? (rs2 * rs2) : pow(rs_dot, 4.5);
      mediump vec3 road_env_col = mix(sky_col * ibl_amb * 1.15 + frame.fog_color.rgb * 0.35,
                                      max(frame.fog_scatter.rgb * 1.45, sun_col * 0.85),
                                      road_sun_align);
      mediump float omv_rd = 1.0 - nv_road;
      mediump float omv_rd2 = omv_rd * omv_rd;
      mediump float road_env_fres = (0.04 + 0.28 * (omv_rd2 * omv_rd2)) * road_layer_spec * road_spec_mod *
                                    mix(0.45, 1.0, shade) * ao * road_day;
      colour += road_env_col * road_env_fres * draw.up.w;
    }
  }
  float refl_mask = 1.0;
  if ((kWorldPassMode != 2) && refl_strength > 0.01 && (flags & kFlagBillboard) == 0u) {
    refl_mask = mix(0.75, 1.0, sqrt(clamp(spec_mask, 0.0, 1.0)));
    if (kEnableSsr && !is_road_pix) surf_gloss = clamp(0.32 + 0.36 * refl_mask, 0.30, 0.68);
    float nv_r = clamp(dot(n, view), 0.0, 1.0);
    vec3 r_dir = reflect(-view, n);
    float r_up = dot(r_dir, up);
    if (r_up < 0.04) r_dir = normalize(r_dir + up * (0.04 - r_up));
    float refl_mip = mix(2.5, 1.2, clamp(refl_strength * 0.45, 0.0, 1.0));
    vec3 env_refl = (frame.shadow_far_bias.z > 0.5)
                        ? textureLod(environment, render_to_game_dir(r_dir), refl_mip).rgb
                        : mix(gnd_col, sky_col, smoothstep(-0.08, 0.35, dot(r_dir, up))) * ibl_amb;
    float up_fac = clamp(dot(n, up) * 0.5 + 0.5, 0.0, 1.0);
    vec3 bounce_floor = mix(gnd_col, sky_col, 0.25 + 0.55 * up_fac) * ibl_amb * 0.72;
    env_refl = max(env_refl, bounce_floor);
    mediump float omv_r = 1.0 - nv_r;
    mediump float fres_refl = (0.15 + 0.65 * (omv_r * omv_r * omv_r)) * refl_mask *
                              clamp(refl_strength * 0.42, 0.18, 0.88);
    mediump vec3 satin_sheen = hemi_amb * (0.07 + 0.08 * up_fac) * refl_mask;
    colour += (env_refl * fres_refl * mix(0.62, 1.0, shade) + satin_sheen) * ao * draw.up.w;
  }
  if (ndl > 0.0 && (flags & kFlagBillboard) == 0u) {
    mediump vec3 h_v = normalize(view + sun);
    mediump float nv_s = clamp(dot(n, view), 0.0, 1.0);
    mediump float omv_s = 1.0 - nv_s;
    mediump float omv_s2 = omv_s * omv_s;
    if (is_road_pix) {
      mediump float road_spec_scale = 0.60;
      mediump float road_gloss = 24.0;
      if ((flags & (kFlagLayerC | kFlagVertexFade)) == 0u) {
        vec2 rp = unpackHalf2x16(floatBitsToUint(draw.params.w));
        if (rp.x > 0.01 && rp.x <= 4.0 && rp.y >= 4.0 && rp.y <= 256.0) {
          road_spec_scale = rp.x;
          road_gloss = rp.y;
        }
      }
      mediump float eff_gloss = max(road_gloss * road_layer_gloss, 6.0);
      mediump float fres_r = 0.05 + 0.42 * (kMobileFast ? (omv_s2 * omv_s2) : pow(omv_s, 3.5));
      mediump float nh_r = max(dot(n, h_v), 0.0);
      mediump float road_sun_vis = smoothstep(0.0, 0.14, ndl) * mix(0.55, 1.0, ndl);
      mediump float spec_r = (pow(nh_r, eff_gloss) * 0.68 + pow(nh_r, max(eff_gloss * 0.18, 3.5)) * 0.26) *
                             (road_spec_scale / 0.72) * road_layer_spec * fres_r * spec_mask * road_spec_mod *
                             road_sun_vis * shade * ao;
      colour += sun_col * spec_r * draw.up.w;
    } else if ((kWorldPassMode != 2) && refl_strength > 0.01) {
      mediump float nh_g = max(dot(n, h_v), 0.0);
      mediump float fres_g = 0.14 + 0.48 * (omv_s2 * omv_s);
      mediump float spec_g = (pow(nh_g, 6.5) * 0.42 + pow(nh_g, 36.0) * 0.48) *
                             fres_g * refl_mask * ndl * shade * ao;
      colour += sun_col * spec_g * draw.up.w;
    } else if (has_real_spec) {
      float terrain_layer_spec = mix(1.0, 0.50, layer_b_w) * mix(1.0, 0.36, layer_c_w);
      float terrain_layer_gloss = mix(14.0, 8.0, clamp(layer_b_w * 0.72 + layer_c_w * 0.88, 0.0, 1.0));
      if (kEnableSsr) surf_gloss = clamp((0.05 + 0.08 * spec_mask) * terrain_layer_spec, 0.0, 0.13);
      mediump float fres = 0.03 + 0.12 * (omv_s2 * omv_s2);
      mediump float spec = pow(max(dot(n, h_v), 0.0), terrain_layer_gloss) * fres * spec_mask * terrain_layer_spec *
                           ndl * shade * ao * 0.22;
      colour += sun_col * spec * draw.up.w;
    }
  }

  // Projected vehicle road headlight cones (CAR_LAMPS.md §5): cookie spotlight
  // evaluated in world space, scaled by SwitchOnLights night factor.
  int hl_cap = kMobileFast ? 6 : 24;
  int hl_count = min(int(headlights.count_night.x + 0.5), hl_cap);
  mediump float hl_night = headlights.count_night.y;
  if (!kEnvProbe && hl_count > 0 && hl_night > 0.004) {
    mediump vec3 hl_sum = vec3(0.0);
    for (int i = 0; i < hl_count; ++i) {
      highp vec3 origin = headlights.beams[i].origin_range.xyz;
      highp float range = headlights.beams[i].origin_range.w;
      highp vec3 to_p = v_position - origin;
      highp float d2 = dot(to_p, to_p);
      if (d2 >= range * range || d2 < 0.04) continue;
      highp vec3 bdir = headlights.beams[i].dir_power.xyz;
      highp float fwd_dot = dot(to_p, bdir);
      if (fwd_dot <= 0.15) continue;
      highp vec4 c = headlights.beams[i].proj * vec4(v_position, 1.0);
      if (c.w <= 0.05) continue;
      highp vec2 buv = c.xy / c.w * 0.5 + 0.5;
      if (buv.x <= 0.0 || buv.x >= 1.0 || buv.y <= 0.0 || buv.y >= 1.0) continue;
      vec4 ck = texture(headlight_cookie, buv);
      float pattern = max(max(ck.r, ck.g), ck.b) * max(ck.a, 0.25);
      highp float dist = sqrt(d2);
      float att = pow(clamp(1.0 - dist / range, 0.0, 1.0), 1.35);
      float edge = smoothstep(0.0, 0.08, buv.x) * (1.0 - smoothstep(0.92, 1.0, buv.x)) *
                   smoothstep(0.0, 0.08, buv.y) * (1.0 - smoothstep(0.92, 1.0, buv.y));
      float nl_hl = dot(n, vec3(-to_p / dist));
      float facing = smoothstep(-0.05, 0.02, nl_hl) * mix(0.35, 1.0, clamp(nl_hl, 0.0, 1.0));
      hl_sum += headlights.beams[i].color.rgb * pattern * att * edge * facing * headlights.beams[i].dir_power.w;
    }
    colour += t.rgb * hl_sum * hl_night * draw.up.w;
  }

  // Dynamic vehicle point lights (brake, reverse, backfire spill) on nearby roads, walls & tunnels (WLD-07).
  int dyn_cap = kMobileFast ? 2 : 6;
  int dyn_count = clamp(int(frame.dyn_light_meta.x + 0.5), 0, dyn_cap);
  if (!kEnvProbe && dyn_count > 0 && (flags & kFlagBillboard) == 0u) {
    mediump vec3 dyn_diff = vec3(0.0);
    mediump vec3 dyn_spec = vec3(0.0);
    mediump float w_spec_pow = is_road_pix ? 24.0 : 14.0;
    mediump float w_spec_gain =
        is_road_pix ? (0.28 * road_layer_spec * road_spec_mod * spec_mask)
                    : (refl_strength > 0.01 ? (0.35 * refl_mask) : (has_real_spec ? (0.12 * spec_mask) : 0.0));
    for (int i = 0; i < dyn_count; ++i) {
      highp vec3 lpos = frame.dyn_light_pos[i].xyz;
      highp float radius = max(frame.dyn_light_pos[i].w, 0.5);
      highp vec3 to_l = lpos - v_position;
      highp float d2 = dot(to_l, to_l);
      highp float r2 = radius * radius;
      if (d2 >= r2 || d2 < 1e-4) continue;
      highp float dist = sqrt(d2);
      vec3 L = vec3(to_l / dist);
      mediump float ndl_l = max(dot(n, L), 0.0);
      if (ndl_l <= 0.001) continue;
      mediump float ratio = float(d2 / r2);
      mediump float win = clamp(1.0 - ratio * ratio, 0.0, 1.0);
      mediump float att = (win * win) / float(1.0 + 0.28 * d2);
      mediump vec3 lcol = frame.dyn_light_col[i].rgb * att;
      dyn_diff += lcol * ndl_l;
      if (!kMobileFast && w_spec_gain > 0.005) {
        vec3 H_l = normalize(L + view);
        mediump float nh_l = max(dot(n, H_l), 0.0);
        mediump float spec_s = max(frame.dyn_light_col[i].w, 0.0);
        dyn_spec += lcol * pow(nh_l, w_spec_pow) * (w_spec_gain * ndl_l * spec_s);
      }
    }
    colour += (t.rgb * dyn_diff + dyn_spec) * ao * draw.up.w;
  }

  // World night Light_Map (slot 7) & staggered dusk/dawn EmissiveMapSampler (slot 3) (SKY_AND_TOD §6.1-6.2):
  // Outdoor Colorado _LM shaders add baked Light_Map radiance directly (already albedo-baked in
  // the offline lightmap). Spectator synthetic irradiance atlas draws (flags == kFlagTextured | kFlagLightMap
  // with raw params.w == 1.0) and hub room interiors (frame.ground_color.w < -0.5 below) modulate by t.rgb.
  // EmissiveMap (slot 3) is self-emission (lit windows / neon signs), stepped on at constant brightness.
  // Dual _EMIS + _LM building props set BOTH flags, reading Light_Map from light_map_clamp and EmissiveMap from layer_c.
  // c3.w (emissive_force) encoded in fractional part of draw.params.z enables daytime interior/sign glow.
  float emissive_force = clamp((draw.params.z - floor(draw.params.z + 0.01)) / 0.45, 0.0, 1.0);
  bool has_lm = (flags & kFlagLightMap) != 0u;
  bool has_em = (flags & kFlagEmissiveMap) != 0u;
  if (has_lm) {
    float lm_gain = max(frame.sky_color.w, emissive_force);
    if (lm_gain > 0.002) {
      vec4 lm_tex = sample_light_map_clamp(v_uv2);
      vec3 lm = lm_tex.rgb;
      bool is_spectator_irrad =
          (lm_tex.a < 0.5) ||
          ((flags == (kFlagTextured | kFlagLightMap)) && (floatBitsToUint(draw.params.w) == 0x3F800000u));
      vec3 lm_term = is_spectator_irrad ? (t.rgb * lm) : lm;
      colour += lm_term * lm_gain * lm_scale * draw.up.w;
    }
  }
  if (has_em) {
    float lit_flag = step(v_emissive_thresh, frame.sky_color.w);
    float em_gain = max(lit_flag, emissive_force);
    if (em_gain > 0.002) {
      highp vec2 em_uv = v_uv0 * draw.tint.xy;
      vec3 em = has_lm ? texture(layer_c, em_uv).rgb : texture(light_map, em_uv).rgb;
      colour += em * em_gain * 1.6 * draw.up.w;
    }
  }

  // The hub rooms' interiors (day_night_post -1; Q222, decoded H_INT_*
  // pixel shaders): no sun, the light baked in the Light_Map at TEXCOORD2
  // over the AO's green channel lifting the room's LightAmbient,
  // albedo x c0.z x (LM + (AO + 0.05) x ambient); the emissive surfaces add
  // their EmissiveMap (at the diffuse's UV) x c0.z. params.w holds (c0.z,
  // c2.x); the cube reflection (c2.x, lit by the absent sun and the
  // ambient) is left out. H_INT_ROAD (the paint shop's floor) lifts by a
  // sky / ground hemisphere instead; both take the frame's ambient here.
  if ((kWorldPassMode != 2) && frame.ground_color.w < -0.5 && (has_lm || has_em)) {
    vec2 ip = unpackHalf2x16(floatBitsToUint(draw.params.w));
    vec3 amb = frame.ambient_color.rgb;
    if (has_lm) {
      float ao_i = (flags & kFlagAoMap) != 0u ? texture(ao_map, v_uv2).g : 1.0;
      colour = t.rgb * ip.x * (sample_light_map_clamp(v_uv2).rgb + (ao_i + 0.05) * amb);
      if (has_em) colour += texture(layer_c, v_uv0 * draw.tint.xy).rgb * ip.x;
    } else {
      colour = t.rgb * ip.x * amb + texture(light_map, v_uv0 * draw.tint.xy).rgb * ip.x;
    }
    colour *= draw.up.w;
  }

  colour = apply_haze_dir(colour, eye_dist, -view, up, sun);

  float alpha = 1.0;
#ifndef OPAQUE_NO_DISCARD
  if (kWorldPassMode == 2 || (kWorldPassMode == 3 && blend == kCoverage)) {
    alpha = a2c_alpha;
  } else if (kWorldPassMode == 3 && blend == kAlpha) {
    // H_VBLND_DECAL with Noise_Sampler (c4.y >= 0) or Mask (c4.y < 0):
    if ((flags & kFlagVertexFade) != 0u && (flags & kFlagDecalNoise) != 0u) {
      vec2 c4 = unpackHalf2x16(floatBitsToUint(draw.params.w));
      vec4 mask_s = texture(splat_map, v_uv0 * draw.tint.zw);
      if (c4.y < 0.0) {
        // H_VBLND_DECAL*_MASK*: modulate decal alpha by mask texture (alpha when shaped, else RGB luma) * vertex fade.
        float mask_val = (mask_s.a < 0.99) ? mask_s.a : dot(mask_s.rgb, vec3(0.3333));
        alpha = t.a * mask_val * smoothstep(0.02, 0.98, clamp(v_colour.a, 0.0, 1.0));
      } else {
        float noise_v = (mask_s.a < 0.99) ? mask_s.a : dot(mask_s.rgb, vec3(0.3333));
        float gain = min(abs(c4.x), 3.5);
        float namp = min(abs(c4.y), 2.5);
        float fade = clamp(0.5 + gain * (v_colour.a - 0.5) - namp * (noise_v - 0.5), 0.0, 1.0);
        alpha = t.a * fade;
      }
    } else if ((flags & kFlagRoad) != 0u) {
      // Retail H_ROAD_*_BLEND_* stores constant 255 in v_colour.a (byte 0) and
      // the actual 0..255 road-to-dirt shoulder fade in v_colour.b (byte 3).
      // Modulate intermediate edge values organically with splat noise when present
      // while keeping outer polygon edges (0) at exact 0 and inner edges (1) at 1.
      float raw_a = clamp(v_colour.b, 0.0, 1.0);
      if ((flags & kFlagRoadNoise) != 0u) {
        float rn = (road_noise_luma >= 0.0)
                       ? road_noise_luma
                       : dot(texture(splat_map, v_uv0 * 0.5).rgb, vec3(0.299, 0.587, 0.114));
        float mid_mask = smoothstep(0.0, 0.18, raw_a) * (1.0 - smoothstep(0.82, 1.0, raw_a));
        raw_a = clamp(raw_a + (rn - 0.5) * 0.38 * mid_mask, 0.0, 1.0);
      }
      alpha = smoothstep(0.02, 0.98, raw_a);
    } else if ((flags & kFlagVertexLit) != 0u) {
      // kFlagVertexLit already stores v_colour.a in t.a; do not square alpha.
      alpha = clamp(t.a, 0.0, 1.0);
    } else {
      alpha = t.a * ((flags & kFlagVertexFade) != 0u ? v_colour.r : v_colour.a);
    }
  }
#endif
  vec3 encoded = out_rgb(colour);
  // Blended draws are premultiplied (ONE, ONE_MINUS_SRC_ALPHA); opaque HDR encodes surface gloss in .a for Hi-Z SSR.
  if (blend == kAlpha) {
    out_color = vec4(encoded * alpha, alpha);
  } else if (blend == kOpaque && kLinearOut) {
    out_color = vec4(encoded, surf_gloss);
  } else {
    out_color = vec4(encoded, alpha);
  }
#ifndef OPAQUE_NO_DISCARD
  }  // !kAdditive
  }  // !kFlagWater
  }  // !kFlagUnlitVertexColor
  }  // !kFlagSky
#endif
}
