diagnostic(off, derivative_uniformity);

struct Frame {
    view_projection: mat4x4<f32>,
    eye: vec4<f32>,
    key_light: vec4<f32>,
    fill_light: vec4<f32>,
    options: vec4<f32>,
    tint_light: vec4<f32>,
    reflect_tint: vec4<f32>,
    transparent_view_projection: mat4x4<f32>,
    stripe: vec4<f32>,
    shadow_matrix: mat4x4<f32>,
    shadow: vec4<f32>,
    shadow_bias: vec4<f32>,
    world_fade: vec4<f32>,
    drive: vec4<f32>,
    sun_color: vec4<f32>,
    sky_color: vec4<f32>,
    ground_color: vec4<f32>,
    fog_color: vec4<f32>,
    fog_scatter: vec4<f32>,
    fog_params: vec4<f32>,
    car_light_top: vec4<f32>,
    car_light_bot: vec4<f32>,
    shadow_matrix_far: mat4x4<f32>,
    shadow_far_bias: vec4<f32>,
    env_basis_x: vec4<f32>,
    env_basis_y: vec4<f32>,
    env_basis_z: vec4<f32>,
    paint_two_tone: vec4<f32>,
    paint_finish: vec4<f32>,
    damage_dirt: vec4<f32>,
    damage_zones: vec4<f32>,
    car_sun_color: vec4<f32>,
    shadow_matrix_mid: mat4x4<f32>,
    shadow_mid_bias: vec4<f32>,
    phase_b_params: vec4<f32>,
    ambient_color: vec4<f32>,
    cockpit_mfd: vec4<f32>,
    cockpit_mfd_ext: vec4<f32>,
    damage_corners: vec4<f32>,
    paint_shader_a: vec4<f32>,
    paint_shader_b: vec4<f32>,
    paint_shader_c: vec4<f32>,
    paint_shader_d: vec4<f32>,
    region_two_tone: array<vec4<f32>, 3>,
    region_finish: array<vec4<f32>, 3>,
    rim_shader: vec4<f32>,
    rim_tint_dirt: vec4<f32>,
    dyn_light_pos: array<vec4<f32>, 6>,
    dyn_light_col: array<vec4<f32>, 6>,
    dyn_light_meta: vec4<f32>,
}

struct HeadlightBeam {
    proj: mat4x4<f32>,
    origin_range: vec4<f32>,
    dir_power: vec4<f32>,
    color: vec4<f32>,
}

struct Headlights {
    count_night: vec4<f32>,
    beams: array<HeadlightBeam, 24>,
}

struct Draw {
    model: mat4x4<f32>,
    sun: vec4<f32>,
    up: vec4<f32>,
    tint: vec4<f32>,
    params: vec4<f32>,
}

struct HexTileSample {
    uv1_: vec2<f32>,
    uv2_: vec2<f32>,
    uv3_: vec2<f32>,
    cs1_: vec2<f32>,
    cs2_: vec2<f32>,
    cs3_: vec2<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

const kOpaque: u32 = 0u;
const kCoverage: u32 = 1u;
const kAlpha: u32 = 2u;
const kAdditive: u32 = 3u;
const kFlagTextured: u32 = 1u;
const kFlagSky: u32 = 2u;
const kFlagVertexBlend: u32 = 4u;
const kFlagSplat: u32 = 8u;
const kFlagVertexFade: u32 = 16u;
const kFlagBillboard: u32 = 32u;
const kFlagAlphaTest: u32 = 64u;
const kFlagLodNear: u32 = 128u;
const kFlagLodFar: u32 = 256u;
const kFlagLodOne: u32 = 512u;
const kFlagUnlitVertexColor: u32 = 1024u;
const kFlagLightMap: u32 = 2048u;
const kFlagNormalMap: u32 = 4096u;
const kFlagAoMap: u32 = 8192u;
const kFlagLayerC: u32 = 16384u;
const kFlagWater: u32 = 32768u;
const kFlagVertexLit: u32 = 65536u;
const kFlagAnimFlag: u32 = 131072u;
const kFlagSpecMap: u32 = 524288u;
const kFlagRoad: u32 = 1048576u;
const kFlagDecalNoise: u32 = 2097152u;
const kFlagWaterNormalB: u32 = 4194304u;
const kFlagEmissiveMap: u32 = 8388608u;
const kFlagRoadNoise: u32 = 2097152u;
const kFlagRoadModulate: u32 = 4194304u;
const kSkyHorizon: vec3<f32> = vec3<f32>(0.42f, 0.56f, 0.72f);
const kSkyZenith: vec3<f32> = vec3<f32>(0.05f, 0.16f, 0.5f);
const kFogNear: f32 = 200f;
const kFogFar: f32 = 4000f;
const kFogMax: f32 = 0.9f;
const kSunColour: vec3<f32> = vec3<f32>(0.9695f, 0.8358f, 0.584f);
const kSkyColour: vec3<f32> = vec3<f32>(0.1687f, 0.2229f, 0.2746f);
const kGroundColour: vec3<f32> = vec3<f32>(0.1788f, 0.1729f, 0.1024f);
const kPostGrade: vec3<f32> = vec3<f32>(1.1f, 0.88f, 0.88f);

@id(0) override kLinearOut: bool = false;
@id(2) override kMobileFast: bool = false;
@id(3) override kEnablePcss: bool = true;
@id(4) override kEnableHexTiling: bool = true;
@id(6) override kEnvProbe: bool = false;
@id(7) override kWorldPassMode: i32 = 3i;
@id(8) override kThreeCascades: bool = true;
@id(9) override kEnableSsr: bool = true;

@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(0) @binding(1) 
var environment_tex: texture_cube<f32>;
@group(0) @binding(17) 
var environment_smp: sampler;
@group(0) @binding(2) 
var shadow_map_tex: texture_depth_2d;
@group(0) @binding(18) 
var shadow_map_smp: sampler_comparison;
@group(0) @binding(3) 
var headlight_cookie_tex: texture_2d<f32>;
@group(0) @binding(19) 
var headlight_cookie_smp: sampler;
@group(0) @binding(11) 
var shadow_depth_raw_tex: texture_2d<f32>;
@group(0) @binding(27) 
var shadow_depth_raw_smp: sampler;
@group(0) @binding(4) 
var<uniform> headlights: Headlights;
@group(1) @binding(0) 
var albedo_tex: texture_2d<f32>;
@group(1) @binding(16) 
var albedo_smp: sampler;
@group(1) @binding(1) 
var layer_b_tex: texture_2d<f32>;
@group(1) @binding(17) 
var layer_b_smp: sampler;
@group(1) @binding(2) 
var splat_map_tex: texture_2d<f32>;
@group(1) @binding(18) 
var splat_map_smp: sampler;
@group(1) @binding(3) 
var light_map_tex: texture_2d<f32>;
@group(1) @binding(19) 
var light_map_smp: sampler;
@group(1) @binding(4) 
var normal_map_tex: texture_2d<f32>;
@group(1) @binding(20) 
var normal_map_smp: sampler;
@group(1) @binding(5) 
var ao_map_tex: texture_2d<f32>;
@group(1) @binding(21) 
var ao_map_smp: sampler;
@group(1) @binding(6) 
var layer_c_tex: texture_2d<f32>;
@group(1) @binding(22) 
var layer_c_smp: sampler;
@group(1) @binding(7) 
var spec_map_tex: texture_2d<f32>;
@group(1) @binding(23) 
var spec_map_smp: sampler;
@group(2) @binding(0) 
var<uniform> draw: Draw;
var<private> v_position_1: vec3<f32>;
var<private> v_normal_1: vec3<f32>;
var<private> v_uv0_1: vec2<f32>;
var<private> v_uv1_1: vec2<f32>;
var<private> v_colour_1: vec4<f32>;
var<private> v_fade_1: vec2<f32>;
var<private> v_uv2_1: vec2<f32>;
var<private> v_emissive_thresh_1: f32;
var<private> out_color: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn sample_light_map_clamp(uv: vec2<f32>) -> vec4<f32> {
    var uv_1: vec2<f32>;

    uv_1 = uv;
    let _e132 = uv_1;
    let _e133 = textureSample(light_map_tex, light_map_smp, _e132);
    return _e133;
}

fn dither_threshold() -> f32 {
    var k: vec2<f32> = vec2<f32>(0.06711056f, 0.00583715f);

    let _e185 = gl_FragCoord_1;
    let _e187 = k;
    return fract((52.982918f * fract(dot(_e185.xy, _e187))));
}

fn sky_hash(p: vec2<f32>) -> f32 {
    var p_1: vec2<f32>;
    var q: vec3<f32>;

    p_1 = p;
    let _e190 = p_1;
    q = fract((vec3<f32>(_e190.xyx) * 0.1031f));
    let _e197 = q;
    let _e198 = q;
    let _e199 = q;
    q = (_e197 + vec3(dot(_e198, (_e199.yzx + vec3(33.33f)))));
    let _e207 = q;
    let _e209 = q;
    let _e212 = q;
    return fract(((_e207.x + _e209.y) * _e212.z));
}

fn sky_noise(p_2: vec2<f32>) -> f32 {
    var p_3: vec2<f32>;
    var i: vec2<f32>;
    var f: vec2<f32>;

    p_3 = p_2;
    let _e190 = p_3;
    i = floor(_e190);
    let _e193 = p_3;
    f = fract(_e193);
    let _e196 = f;
    let _e197 = f;
    let _e201 = f;
    f = ((_e196 * _e197) * (vec2(3f) - (2f * _e201)));
    let _e206 = i;
    let _e207 = sky_hash(_e206);
    let _e208 = i;
    let _e215 = sky_hash((_e208 + vec2<f32>(1f, 0f)));
    let _e216 = f;
    let _e219 = i;
    let _e226 = sky_hash((_e219 + vec2<f32>(0f, 1f)));
    let _e227 = i;
    let _e234 = sky_hash((_e227 + vec2<f32>(1f, 1f)));
    let _e235 = f;
    let _e238 = f;
    return mix(mix(_e207, _e215, _e216.x), mix(_e226, _e234, _e235.x), _e238.y);
}

fn sky_fbm(p_4: vec2<f32>) -> f32 {
    var p_5: vec2<f32>;
    var v: f32 = 0f;
    var a: f32 = 0.5f;
    var i_1: i32 = 0i;

    p_5 = p_4;
    loop {
        let _e196 = i_1;
        if !((_e196 < 5i)) {
            break;
        }
        {
            let _e203 = v;
            let _e204 = a;
            let _e205 = p_5;
            let _e206 = sky_noise(_e205);
            v = (_e203 + (_e204 * _e206));
            let _e209 = p_5;
            p_5 = ((_e209 * 2.03f) + vec2<f32>(17.1f, 9.2f));
            let _e216 = a;
            a = (_e216 * 0.5f);
        }
        continuing {
            let _e200 = i_1;
            i_1 = (_e200 + 1i);
        }
    }
    let _e219 = v;
    return _e219;
}

fn sky_colour(dir: vec3<f32>, up: vec3<f32>, sun: vec3<f32>) -> vec3<f32> {
    var dir_1: vec3<f32>;
    var up_1: vec3<f32>;
    var sun_1: vec3<f32>;
    var h: f32;
    var hc: f32;
    var toward: f32;
    var sun_elev: f32;
    var day_vis: f32;
    var night_amt: f32;
    var tod_horizon: vec3<f32>;
    var tod_zenith: vec3<f32>;
    var sky: vec3<f32>;
    var local: vec3<f32>;
    var side: vec3<f32>;
    var fwd: vec3<f32>;
    var uv_2: vec2<f32>;
    var c: f32;
    var cover: f32;
    var cloud_lit: vec3<f32>;
    var cloud: vec3<f32>;
    var local_1: f32;
    var sky_1: vec3<f32>;
    var local_2: vec3<f32>;
    var side_1: vec3<f32>;
    var fwd_1: vec3<f32>;
    var uv_3: vec2<f32>;
    var c_1: f32;
    var cover_1: f32;
    var cloud_1: vec3<f32>;
    var local_3: f32;

    dir_1 = dir;
    up_1 = up;
    sun_1 = sun;
    let _e194 = dir_1;
    let _e195 = up_1;
    h = dot(_e194, _e195);
    let _e198 = h;
    hc = clamp(_e198, 0f, 1f);
    let _e203 = dir_1;
    let _e204 = sun_1;
    toward = max(dot(_e203, _e204), 0f);
    let _e209 = frame;
    if (_e209.sun_color.w >= 0f) {
        {
            let _e214 = sun_1;
            let _e215 = up_1;
            sun_elev = dot(_e214, _e215);
            let _e221 = sun_elev;
            day_vis = smoothstep(-0.08f, 0.16f, _e221);
            let _e224 = frame;
            night_amt = clamp(_e224.sky_color.w, 0f, 1f);
            let _e231 = frame;
            let _e236 = frame;
            let _e241 = night_amt;
            tod_horizon = mix((_e231.fog_color.xyz * 1.45f), (_e236.sky_color.xyz * 0.72f), vec3((_e241 * 0.55f)));
            let _e247 = frame;
            let _e252 = night_amt;
            tod_zenith = (_e247.sky_color.xyz * mix(1.25f, 0.45f, _e252));
            let _e256 = tod_horizon;
            let _e257 = tod_zenith;
            let _e258 = hc;
            sky = mix(_e256, _e257, vec3(pow(_e258, 0.55f)));
            let _e264 = sky;
            let _e265 = frame;
            let _e268 = toward;
            let _e272 = hc;
            let _e277 = day_vis;
            sky = mix(_e264, _e265.fog_scatter.xyz, vec3((((pow(_e268, 6f) * (1f - _e272)) * 0.55f) * _e277)));
            let _e281 = sky;
            let _e282 = frame;
            let _e285 = toward;
            let _e290 = toward;
            let _e297 = day_vis;
            sky = (_e281 + ((_e282.sun_color.xyz * ((pow(_e285, 64f) * 0.55f) + (pow(_e290, 900f) * 5f))) * _e297));
            let _e300 = h;
            if (_e300 > 0.02f) {
                {
                    let _e303 = up_1;
                    if (abs(_e303.y) < 0.9f) {
                        let _e308 = up_1;
                        local = cross(_e308, vec3<f32>(0f, 1f, 0f));
                    } else {
                        let _e317 = up_1;
                        local = cross(_e317, vec3<f32>(1f, 0f, 0f));
                    }
                    let _e327 = local;
                    side = normalize(_e327);
                    let _e330 = side;
                    let _e331 = up_1;
                    fwd = cross(_e330, _e331);
                    let _e334 = dir_1;
                    let _e335 = side;
                    let _e337 = dir_1;
                    let _e338 = fwd;
                    let _e341 = h;
                    uv_2 = (vec2<f32>(dot(_e334, _e335), dot(_e337, _e338)) / vec2((_e341 + 0.08f)));
                    let _e347 = uv_2;
                    uv_2 = clamp(_e347, vec2(-40f), vec2(40f));
                    let _e354 = uv_2;
                    let _e357 = sky_fbm((_e354 * 1.6f));
                    c = _e357;
                    let _e361 = c;
                    let _e365 = h;
                    cover = (smoothstep(0.48f, 0.78f, _e361) * smoothstep(0.02f, 0.22f, _e365));
                    let _e369 = frame;
                    let _e374 = night_amt;
                    let _e377 = frame;
                    let _e381 = sun_elev;
                    let _e385 = day_vis;
                    cloud_lit = ((_e369.sky_color.xyz * mix(1.4f, 0.55f, _e374)) + (_e377.sun_color.xyz * ((0.65f * max(_e381, 0f)) * _e385)));
                    let _e390 = cloud_lit;
                    let _e393 = cloud_lit;
                    let _e398 = c;
                    cloud = mix((_e390 * 0.65f), (_e393 * 1.15f), vec3(smoothstep(0.5f, 0.9f, _e398)));
                    let _e403 = cloud;
                    let _e404 = frame;
                    let _e407 = toward;
                    let _e413 = day_vis;
                    cloud = (_e403 + (((_e404.sun_color.xyz * pow(_e407, 8f)) * 0.3f) * _e413));
                    let _e416 = sky;
                    let _e417 = cloud;
                    let _e418 = cover;
                    let _e421 = night_amt;
                    sky = mix(_e416, _e417, vec3((_e418 * mix(0.82f, 0.3f, _e421))));
                }
            }
            let _e426 = sky;
            let _e430 = h;
            if (_e430 < 0f) {
                local_1 = 0.65f;
            } else {
                local_1 = 1f;
            }
            let _e436 = local_1;
            return (max(_e426, vec3(0f)) * _e436);
        }
    }
    let _e438 = hc;
    sky_1 = mix(kSkyHorizon, kSkyZenith, vec3(pow(_e438, 0.55f)));
    let _e444 = sky_1;
    let _e449 = toward;
    let _e453 = hc;
    sky_1 = mix(_e444, vec3<f32>(0.8f, 0.7f, 0.55f), vec3(((pow(_e449, 6f) * (1f - _e453)) * 0.55f)));
    let _e460 = sky_1;
    let _e461 = toward;
    let _e466 = toward;
    sky_1 = (_e460 + (kSunColour * ((pow(_e461, 64f) * 0.6f) + (pow(_e466, 900f) * 6f))));
    let _e474 = h;
    if (_e474 > 0.02f) {
        {
            let _e477 = up_1;
            if (abs(_e477.y) < 0.9f) {
                let _e482 = up_1;
                local_2 = cross(_e482, vec3<f32>(0f, 1f, 0f));
            } else {
                let _e491 = up_1;
                local_2 = cross(_e491, vec3<f32>(1f, 0f, 0f));
            }
            let _e501 = local_2;
            side_1 = normalize(_e501);
            let _e504 = side_1;
            let _e505 = up_1;
            fwd_1 = cross(_e504, _e505);
            let _e508 = dir_1;
            let _e509 = side_1;
            let _e511 = dir_1;
            let _e512 = fwd_1;
            let _e515 = h;
            uv_3 = (vec2<f32>(dot(_e508, _e509), dot(_e511, _e512)) / vec2((_e515 + 0.08f)));
            let _e521 = uv_3;
            uv_3 = clamp(_e521, vec2(-40f), vec2(40f));
            let _e528 = uv_3;
            let _e531 = sky_fbm((_e528 * 1.6f));
            c_1 = _e531;
            let _e535 = c_1;
            let _e539 = h;
            cover_1 = (smoothstep(0.48f, 0.78f, _e535) * smoothstep(0.02f, 0.22f, _e539));
            let _e553 = c_1;
            cloud_1 = mix(vec3<f32>(0.62f, 0.65f, 0.7f), vec3<f32>(1.05f, 1f, 0.94f), vec3(smoothstep(0.5f, 0.9f, _e553)));
            let _e558 = cloud_1;
            let _e559 = toward;
            cloud_1 = (_e558 + ((kSunColour * pow(_e559, 8f)) * 0.35f));
            let _e566 = sky_1;
            let _e567 = cloud_1;
            let _e568 = cover_1;
            sky_1 = mix(_e566, _e567, vec3((_e568 * 0.85f)));
        }
    }
    let _e573 = sky_1;
    let _e574 = h;
    if (_e574 < 0f) {
        local_3 = 0.85f;
    } else {
        local_3 = 1f;
    }
    let _e580 = local_3;
    return (_e573 * _e580);
}

fn sky_grade(c_2: vec3<f32>) -> vec3<f32> {
    var c_3: vec3<f32>;
    var local_4: vec3<f32>;

    c_3 = c_2;
    if kLinearOut {
        let _e199 = c_3;
        local_4 = (_e199 / kPostGrade);
    } else {
        let _e201 = c_3;
        local_4 = _e201;
    }
    let _e203 = local_4;
    return _e203;
}

fn haze_colour(dir_2: vec3<f32>, up_2: vec3<f32>, sun_2: vec3<f32>) -> vec3<f32> {
    var dir_3: vec3<f32>;
    var up_3: vec3<f32>;
    var sun_3: vec3<f32>;
    var hc_1: f32;
    var c_4: vec3<f32>;
    var toward_1: f32;

    dir_3 = dir_2;
    up_3 = up_2;
    sun_3 = sun_2;
    let _e203 = dir_3;
    let _e204 = up_3;
    hc_1 = clamp(dot(_e203, _e204), 0f, 1f);
    let _e210 = hc_1;
    c_4 = mix(kSkyHorizon, kSkyZenith, vec3(pow(_e210, 0.55f)));
    let _e216 = dir_3;
    let _e217 = sun_3;
    toward_1 = max(dot(_e216, _e217), 0f);
    let _e222 = c_4;
    let _e227 = toward_1;
    let _e231 = hc_1;
    let _e238 = sky_grade(mix(_e222, vec3<f32>(0.8f, 0.7f, 0.55f), vec3(((pow(_e227, 6f) * (1f - _e231)) * 0.55f))));
    return _e238;
}

fn haze_transmittance(position: vec3<f32>, up_4: vec3<f32>) -> f32 {
    var position_1: vec3<f32>;
    var up_5: vec3<f32>;
    var to: vec3<f32>;
    var d: f32;
    var fog_start: f32;
    var fog_dens: f32;
    var t_dist: f32;
    var fog_dist: f32;
    var world_y: f32;
    var h_span: f32;
    var h_u: f32;
    var h_smooth: f32;
    var fog_amt: f32;
    var f_1: f32;

    position_1 = position;
    up_5 = up_4;
    let _e201 = position_1;
    let _e202 = frame;
    to = (_e201 - _e202.eye.xyz);
    let _e207 = to;
    d = length(_e207);
    let _e210 = frame;
    if (_e210.sun_color.w >= 0f) {
        {
            let _e215 = frame;
            fog_start = _e215.fog_color.w;
            let _e219 = frame;
            fog_dens = max(_e219.fog_params.x, 0f);
            let _e225 = d;
            let _e226 = fog_start;
            let _e231 = fog_dens;
            t_dist = exp2((-(max((_e225 - _e226), 0f)) * _e231));
            let _e236 = t_dist;
            fog_dist = (1f - _e236);
            let _e239 = to;
            let _e240 = up_5;
            let _e243 = frame;
            world_y = (dot(_e239, vec3<f32>(_e240)) + _e243.car_light_bot.w);
            let _e248 = frame;
            let _e251 = frame;
            h_span = max((_e248.fog_params.z - _e251.fog_params.y), 1f);
            let _e258 = world_y;
            let _e259 = frame;
            let _e263 = h_span;
            h_u = clamp(((_e258 - _e259.fog_params.y) / _e263), 0f, 1f);
            let _e269 = h_u;
            let _e270 = h_u;
            let _e274 = h_u;
            h_smooth = ((_e269 * _e270) * (3f - (2f * _e274)));
            let _e279 = fog_dist;
            let _e281 = h_smooth;
            let _e282 = frame;
            fog_amt = clamp((_e279 * (1f - (_e281 * _e282.fog_params.w))), 0f, 1f);
            let _e293 = fog_amt;
            return (1f - _e293);
        }
    }
    let _e296 = d;
    f_1 = (kFogMax * (1f - exp((-(max((_e296 - kFogNear), 0f)) / 1786f))));
    let _e312 = f_1;
    return (1f - _e312);
}

fn apply_haze_dir(colour: vec3<f32>, d_1: f32, view_dir: vec3<f32>, up_6: vec3<f32>, sun_4: vec3<f32>) -> vec3<f32> {
    var colour_1: vec3<f32>;
    var d_2: f32;
    var view_dir_1: vec3<f32>;
    var up_7: vec3<f32>;
    var sun_5: vec3<f32>;
    var fog_start_1: f32;
    var fog_dens_1: f32;
    var t_dist_1: f32;
    var fog_dist_1: f32;
    var world_y_1: f32;
    var h_span_1: f32;
    var h_u_1: f32;
    var h_smooth_1: f32;
    var fog_amt_1: f32;
    var sc_dist: f32;
    var sc_ang: f32;
    var fog_col: vec3<f32>;
    var f_2: f32;

    colour_1 = colour;
    d_2 = d_1;
    view_dir_1 = view_dir;
    up_7 = up_6;
    sun_5 = sun_4;
    let _e207 = frame;
    if (_e207.sun_color.w >= 0f) {
        {
            let _e212 = frame;
            fog_start_1 = _e212.fog_color.w;
            let _e216 = frame;
            fog_dens_1 = max(_e216.fog_params.x, 0f);
            let _e222 = d_2;
            let _e223 = fog_start_1;
            let _e228 = fog_dens_1;
            t_dist_1 = exp2((-(max((_e222 - _e223), 0f)) * _e228));
            let _e233 = t_dist_1;
            fog_dist_1 = (1f - _e233);
            let _e236 = d_2;
            let _e237 = view_dir_1;
            let _e238 = up_7;
            let _e241 = frame;
            world_y_1 = ((_e236 * dot(_e237, _e238)) + _e241.car_light_bot.w);
            let _e246 = frame;
            let _e249 = frame;
            h_span_1 = max((_e246.fog_params.z - _e249.fog_params.y), 1f);
            let _e256 = world_y_1;
            let _e257 = frame;
            let _e261 = h_span_1;
            h_u_1 = clamp(((_e256 - _e257.fog_params.y) / _e261), 0f, 1f);
            let _e267 = h_u_1;
            let _e268 = h_u_1;
            let _e272 = h_u_1;
            h_smooth_1 = ((_e267 * _e268) * (3f - (2f * _e272)));
            let _e277 = fog_dist_1;
            let _e279 = h_smooth_1;
            let _e280 = frame;
            fog_amt_1 = clamp((_e277 * (1f - (_e279 * _e280.fog_params.w))), 0f, 1f);
            let _e290 = d_2;
            sc_dist = clamp((_e290 / 10000f), 0f, 1f);
            let _e297 = view_dir_1;
            let _e298 = sun_5;
            let _e303 = frame;
            sc_ang = pow(clamp(dot(_e297, _e298), 0f, 1f), max(_e303.fog_scatter.w, 1f));
            let _e310 = frame;
            let _e313 = frame;
            let _e316 = sc_dist;
            let _e317 = sc_ang;
            fog_col = mix(_e310.fog_color.xyz, _e313.fog_scatter.xyz, vec3((_e316 * _e317)));
            let _e322 = colour_1;
            let _e324 = fog_amt_1;
            let _e327 = fog_amt_1;
            let _e328 = fog_col;
            return ((_e322 * (1f - _e324)) + (_e327 * _e328));
        }
    }
    let _e332 = d_2;
    f_2 = (kFogMax * (1f - exp((-(max((_e332 - kFogNear), 0f)) / 1786f))));
    let _e347 = colour_1;
    let _e348 = view_dir_1;
    let _e349 = up_7;
    let _e350 = sun_5;
    let _e351 = haze_colour(_e348, _e349, _e350);
    let _e352 = f_2;
    return mix(_e347, _e351, vec3(_e352));
}

fn apply_haze(colour_2: vec3<f32>, position_2: vec3<f32>, up_8: vec3<f32>, sun_6: vec3<f32>) -> vec3<f32> {
    var colour_3: vec3<f32>;
    var position_3: vec3<f32>;
    var up_9: vec3<f32>;
    var sun_7: vec3<f32>;
    var to_1: vec3<f32>;
    var d_3: f32;
    var view_dir_2: vec3<f32>;

    colour_3 = colour_2;
    position_3 = position_2;
    up_9 = up_8;
    sun_7 = sun_6;
    let _e205 = position_3;
    let _e206 = frame;
    to_1 = (_e205 - _e206.eye.xyz);
    let _e211 = to_1;
    d_3 = length(_e211);
    let _e214 = to_1;
    let _e215 = d_3;
    view_dir_2 = vec3<f32>((_e214 / vec3(max(_e215, 0.001f))));
    let _e222 = colour_3;
    let _e223 = d_3;
    let _e224 = view_dir_2;
    let _e225 = up_9;
    let _e226 = sun_7;
    let _e227 = apply_haze_dir(_e222, _e223, _e224, _e225, _e226);
    return _e227;
}

fn encode_srgb(c_5: vec3<f32>) -> vec3<f32> {
    var c_6: vec3<f32>;

    c_6 = c_5;
    let _e199 = c_6;
    c_6 = max(_e199, vec3(0f));
    let _e203 = c_6;
    let _e207 = c_6;
    let _e219 = c_6;
    return mix((_e203 * 12.92f), ((1.055f * pow(_e207, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e219));
}

fn out_rgb(c_7: vec3<f32>) -> vec3<f32> {
    var c_8: vec3<f32>;
    var local_5: vec3<f32>;

    c_8 = c_7;
    if kLinearOut {
        let _e199 = c_8;
        local_5 = min(max(_e199, vec3(0f)), vec3(64f));
    } else {
        let _e206 = c_8;
        let _e207 = encode_srgb(_e206);
        local_5 = _e207;
    }
    let _e209 = local_5;
    return _e209;
}

fn sample_cascade_pcf(s: vec4<f32>, x_off: f32, inv_cascades: f32, is_far: bool) -> f32 {
    var s_1: vec4<f32>;
    var x_off_1: f32;
    var inv_cascades_1: f32;
    var is_far_1: bool;
    var uv_4: vec2<f32>;
    var u_lo: f32;
    var u_hi: f32;
    var tx: f32;
    var ty: f32;
    var uv0_: vec2<f32>;
    var uv1_: vec2<f32>;
    var uv2_: vec2<f32>;
    var uv3_: vec2<f32>;
    var acc: f32;
    var uvc: vec2<f32>;

    s_1 = s;
    x_off_1 = x_off;
    inv_cascades_1 = inv_cascades;
    is_far_1 = is_far;
    let _e205 = s_1;
    let _e211 = inv_cascades_1;
    let _e213 = x_off_1;
    let _e215 = s_1;
    uv_4 = vec2<f32>(((((_e205.x * 0.5f) + 0.5f) * _e211) + _e213), ((_e215.y * 0.5f) + 0.5f));
    let _e223 = x_off_1;
    let _e224 = frame;
    let _e227 = inv_cascades_1;
    u_lo = (_e223 + (_e224.shadow.y * _e227));
    let _e231 = x_off_1;
    let _e232 = inv_cascades_1;
    let _e234 = frame;
    let _e237 = inv_cascades_1;
    u_hi = ((_e231 + _e232) - (_e234.shadow.y * _e237));
    let _e241 = is_far_1;
    let _e243 = frame;
    if (!(_e241) && (_e243.shadow.w > 1.5f)) {
        {
            let _e249 = frame;
            let _e252 = inv_cascades_1;
            tx = ((_e249.shadow.y * _e252) * 0.72f);
            let _e257 = frame;
            ty = (_e257.shadow.y * 0.72f);
            let _e263 = uv_4;
            let _e265 = tx;
            let _e267 = u_lo;
            let _e268 = u_hi;
            let _e270 = uv_4;
            let _e273 = ty;
            uv0_ = vec2<f32>(clamp((_e263.x - _e265), _e267, _e268), clamp((_e270.y - (0.5f * _e273)), 0.0005f, 0.9995f));
            let _e281 = uv_4;
            let _e284 = tx;
            let _e287 = u_lo;
            let _e288 = u_hi;
            let _e290 = uv_4;
            let _e292 = ty;
            uv1_ = vec2<f32>(clamp((_e281.x + (0.5f * _e284)), _e287, _e288), clamp((_e290.y - _e292), 0.0005f, 0.9995f));
            let _e299 = uv_4;
            let _e301 = tx;
            let _e303 = u_lo;
            let _e304 = u_hi;
            let _e306 = uv_4;
            let _e309 = ty;
            uv2_ = vec2<f32>(clamp((_e299.x + _e301), _e303, _e304), clamp((_e306.y + (0.5f * _e309)), 0.0005f, 0.9995f));
            let _e317 = uv_4;
            let _e320 = tx;
            let _e323 = u_lo;
            let _e324 = u_hi;
            let _e326 = uv_4;
            let _e328 = ty;
            uv3_ = vec2<f32>(clamp((_e317.x - (0.5f * _e320)), _e323, _e324), clamp((_e326.y + _e328), 0.0005f, 0.9995f));
            let _e335 = uv0_;
            let _e336 = s_1;
            let _e340 = vec3<f32>(_e335.x, _e335.y, _e336.z);
            let _e343 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e340.xy, _e340.z);
            acc = _e343;
            let _e345 = acc;
            let _e346 = uv1_;
            let _e347 = s_1;
            let _e351 = vec3<f32>(_e346.x, _e346.y, _e347.z);
            let _e354 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e351.xy, _e351.z);
            acc = (_e345 + _e354);
            let _e356 = acc;
            let _e357 = uv2_;
            let _e358 = s_1;
            let _e362 = vec3<f32>(_e357.x, _e357.y, _e358.z);
            let _e365 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e362.xy, _e362.z);
            acc = (_e356 + _e365);
            let _e367 = acc;
            let _e368 = uv3_;
            let _e369 = s_1;
            let _e373 = vec3<f32>(_e368.x, _e368.y, _e369.z);
            let _e376 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e373.xy, _e373.z);
            acc = (_e367 + _e376);
            let _e378 = acc;
            return (_e378 * 0.25f);
        }
    }
    let _e381 = uv_4;
    let _e383 = u_lo;
    let _e384 = u_hi;
    let _e386 = uv_4;
    uvc = vec2<f32>(clamp(_e381.x, _e383, _e384), clamp(_e386.y, 0.0005f, 0.9995f));
    let _e393 = uvc;
    let _e394 = s_1;
    let _e398 = vec3<f32>(_e393.x, _e393.y, _e394.z);
    let _e401 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e398.xy, _e398.z);
    return _e401;
}

fn sample_cascade_pcss(s_2: vec4<f32>, x_off_2: f32, inv_cascades_2: f32, pcss_mode: f32, cascade_scale: f32, is_far_2: bool) -> f32 {
    var s_3: vec4<f32>;
    var x_off_3: f32;
    var inv_cascades_3: f32;
    var pcss_mode_1: f32;
    var cascade_scale_1: f32;
    var is_far_3: bool;
    var uv_5: vec2<f32>;
    var texel_x: f32;
    var texel_y: f32;
    var u_lo_1: f32;
    var u_hi_1: f32;
    var local_6: f32;
    var ang: f32;
    var local_7: f32;
    var search_r: f32;
    var search_uv: vec2<f32>;
    var blocker_sum: f32 = 0f;
    var blockers: i32 = 0i;
    var d_center: f32;
    var i_2: i32 = 0i;
    var r: f32;
    var th: f32;
    var o: vec2<f32>;
    var suv: vec2<f32>;
    var d_4: f32;
    var avg_blocker: f32;
    var inv_depth_span: f32;
    var local_8: f32;
    var depth_span_m: f32;
    var blocker_dist_m: f32;
    var local_9: f32;
    var max_r: f32;
    var penumbra: f32;
    var filter_uv: vec2<f32>;
    var local_10: i32;
    var taps: i32;
    var inv_taps: f32;
    var lit: f32 = 0f;
    var i_3: i32 = 0i;
    var r_1: f32;
    var th_1: f32;
    var o_1: vec2<f32>;
    var suv_1: vec2<f32>;

    s_3 = s_2;
    x_off_3 = x_off_2;
    inv_cascades_3 = inv_cascades_2;
    pcss_mode_1 = pcss_mode;
    cascade_scale_1 = cascade_scale;
    is_far_3 = is_far_2;
    let _e211 = pcss_mode_1;
    if ((!(kEnablePcss) || kMobileFast) || (_e211 < 0.5f)) {
        let _e215 = s_3;
        let _e216 = x_off_3;
        let _e217 = inv_cascades_3;
        let _e218 = is_far_3;
        let _e219 = sample_cascade_pcf(_e215, _e216, _e217, _e218);
        return _e219;
    }
    let _e220 = s_3;
    let _e226 = inv_cascades_3;
    let _e228 = x_off_3;
    let _e230 = s_3;
    uv_5 = vec2<f32>(((((_e220.x * 0.5f) + 0.5f) * _e226) + _e228), ((_e230.y * 0.5f) + 0.5f));
    let _e238 = frame;
    let _e241 = inv_cascades_3;
    texel_x = (_e238.shadow.y * _e241);
    let _e244 = frame;
    texel_y = _e244.shadow.y;
    let _e248 = x_off_3;
    let _e249 = texel_x;
    u_lo_1 = (_e248 + _e249);
    let _e252 = x_off_3;
    let _e253 = inv_cascades_3;
    let _e255 = texel_x;
    u_hi_1 = ((_e252 + _e253) - _e255);
    let _e258 = frame;
    if (_e258.phase_b_params.z > 0.0001f) {
        let _e264 = dither_threshold();
        let _e265 = frame;
        local_6 = (6.2831855f * fract((_e264 + (_e265.phase_b_params.z * 0.618034f))));
    } else {
        local_6 = 0.7853982f;
    }
    let _e275 = local_6;
    ang = _e275;
    let _e277 = pcss_mode_1;
    if (_e277 > 1.5f) {
        local_7 = 6.5f;
    } else {
        local_7 = 5f;
    }
    let _e283 = local_7;
    let _e284 = cascade_scale_1;
    search_r = (_e283 * _e284);
    let _e287 = texel_x;
    let _e288 = texel_y;
    let _e290 = search_r;
    search_uv = (vec2<f32>(_e287, _e288) * _e290);
    let _e297 = uv_5;
    let _e299 = u_lo_1;
    let _e300 = u_hi_1;
    let _e302 = uv_5;
    let _e308 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, vec2<f32>(clamp(_e297.x, _e299, _e300), clamp(_e302.y, 0.0005f, 0.9995f)));
    d_center = _e308.x;
    let _e311 = d_center;
    let _e312 = s_3;
    if (_e311 < (_e312.z - 0.0002f)) {
        {
            let _e317 = blocker_sum;
            let _e318 = d_center;
            blocker_sum = (_e317 + _e318);
            let _e320 = blockers;
            blockers = (_e320 + 1i);
        }
    }
    loop {
        let _e325 = i_2;
        if !((_e325 < 8i)) {
            break;
        }
        {
            let _e332 = i_2;
            r = sqrt(((f32(_e332) + 0.5f) * 0.125f));
            let _e340 = i_2;
            let _e344 = ang;
            th = ((f32(_e340) * 2.3999631f) + _e344);
            let _e347 = th;
            let _e349 = th;
            let _e352 = r;
            let _e353 = search_uv;
            o = (vec2<f32>(cos(_e347), sin(_e349)) * (_e352 * _e353));
            let _e357 = uv_5;
            let _e359 = o;
            let _e362 = u_lo_1;
            let _e363 = u_hi_1;
            let _e365 = uv_5;
            let _e367 = o;
            suv = vec2<f32>(clamp((_e357.x + _e359.x), _e362, _e363), clamp((_e365.y + _e367.y), 0.0005f, 0.9995f));
            let _e375 = suv;
            let _e376 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, _e375);
            d_4 = _e376.x;
            let _e379 = d_4;
            let _e380 = s_3;
            if (_e379 < (_e380.z - 0.00025f)) {
                {
                    let _e385 = blocker_sum;
                    let _e386 = d_4;
                    blocker_sum = (_e385 + _e386);
                    let _e388 = blockers;
                    blockers = (_e388 + 1i);
                }
            }
        }
        continuing {
            let _e329 = i_2;
            i_2 = (_e329 + 1i);
        }
    }
    let _e391 = blockers;
    if (_e391 == 0i) {
        {
            let _e394 = uv_5;
            let _e396 = u_lo_1;
            let _e397 = u_hi_1;
            let _e399 = uv_5;
            let _e404 = vec2<f32>(clamp(_e394.x, _e396, _e397), clamp(_e399.y, 0.0005f, 0.9995f));
            let _e405 = s_3;
            let _e409 = vec3<f32>(_e404.x, _e404.y, _e405.z);
            let _e412 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e409.xy, _e409.z);
            return _e412;
        }
    }
    let _e413 = blocker_sum;
    let _e414 = blockers;
    avg_blocker = (_e413 / f32(_e414));
    let _e421 = frame.shadow_matrix[0];
    let _e426 = frame.shadow_matrix[1];
    let _e431 = frame.shadow_matrix[2];
    inv_depth_span = length(vec3<f32>(_e421.z, _e426.z, _e431.z));
    let _e436 = inv_depth_span;
    if (_e436 > 0.000001f) {
        let _e440 = inv_depth_span;
        local_8 = (1f / _e440);
    } else {
        local_8 = 720f;
    }
    let _e444 = local_8;
    depth_span_m = _e444;
    let _e446 = s_3;
    let _e448 = avg_blocker;
    let _e452 = depth_span_m;
    blocker_dist_m = (max((_e446.z - _e448), 0f) * _e452);
    let _e455 = pcss_mode_1;
    if (_e455 > 1.5f) {
        local_9 = 8.5f;
    } else {
        local_9 = 6f;
    }
    let _e461 = local_9;
    max_r = _e461;
    let _e463 = blocker_dist_m;
    let _e466 = cascade_scale_1;
    let _e469 = max_r;
    penumbra = clamp(((_e463 * 0.62f) * _e466), 0.85f, _e469);
    let _e472 = texel_x;
    let _e473 = texel_y;
    let _e475 = penumbra;
    filter_uv = (vec2<f32>(_e472, _e473) * _e475);
    let _e478 = pcss_mode_1;
    if (_e478 > 1.5f) {
        local_10 = 16i;
    } else {
        local_10 = 12i;
    }
    let _e484 = local_10;
    taps = _e484;
    let _e487 = taps;
    inv_taps = (1f / f32(_e487));
    loop {
        let _e495 = i_3;
        let _e496 = taps;
        if !((_e495 < _e496)) {
            break;
        }
        {
            let _e502 = i_3;
            let _e506 = inv_taps;
            r_1 = sqrt(((f32(_e502) + 0.5f) * _e506));
            let _e510 = i_3;
            let _e514 = ang;
            th_1 = ((f32(_e510) * 2.3999631f) + _e514);
            let _e517 = th_1;
            let _e519 = th_1;
            let _e522 = r_1;
            let _e523 = filter_uv;
            o_1 = (vec2<f32>(cos(_e517), sin(_e519)) * (_e522 * _e523));
            let _e527 = uv_5;
            let _e529 = o_1;
            let _e532 = u_lo_1;
            let _e533 = u_hi_1;
            let _e535 = uv_5;
            let _e537 = o_1;
            suv_1 = vec2<f32>(clamp((_e527.x + _e529.x), _e532, _e533), clamp((_e535.y + _e537.y), 0.0005f, 0.9995f));
            let _e545 = lit;
            let _e546 = suv_1;
            let _e547 = s_3;
            let _e551 = vec3<f32>(_e546.x, _e546.y, _e547.z);
            let _e554 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e551.xy, _e551.z);
            lit = (_e545 + _e554);
        }
        continuing {
            let _e499 = i_3;
            i_3 = (_e499 + 1i);
        }
    }
    let _e556 = lit;
    let _e557 = inv_taps;
    return (_e556 * _e557);
}

fn decode_shadow_color() -> vec3<f32> {
    var bits: u32;

    let _e197 = frame;
    bits = bitcast<u32>(_e197.shadow_bias.w);
    let _e202 = bits;
    if ((_e202 >> 24u) != 63u) {
        return vec3(1f);
    }
    let _e209 = bits;
    let _e213 = bits;
    let _e219 = bits;
    return (vec3<f32>(f32((_e209 & 255u)), f32(((_e213 >> 8u) & 255u)), f32(((_e219 >> 16u) & 255u))) * 0.003921569f);
}

fn shadow_ambient_tint(occluded: f32) -> vec3<f32> {
    var occluded_1: f32;
    var sc: vec3<f32>;
    var luma: f32;
    var local_11: vec3<f32>;
    var chroma: vec3<f32>;
    var depth: f32;

    occluded_1 = occluded;
    let _e199 = occluded_1;
    if (_e199 <= 0.001f) {
        return vec3(1f);
    }
    let _e204 = decode_shadow_color();
    sc = _e204;
    let _e206 = sc;
    luma = dot(_e206, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e213 = luma;
    if (_e213 > 0.01f) {
        let _e216 = sc;
        let _e217 = luma;
        local_11 = clamp((_e216 / vec3(_e217)), vec3(0.65f), vec3(1.35f));
    } else {
        local_11 = vec3(1f);
    }
    let _e228 = local_11;
    chroma = _e228;
    let _e232 = luma;
    depth = mix(0.76f, 1f, clamp(_e232, 0f, 1f));
    let _e240 = chroma;
    let _e241 = depth;
    let _e243 = occluded_1;
    return mix(vec3(1f), (_e240 * _e241), vec3(clamp(_e243, 0f, 1f)));
}

fn select_sun_cascade(p_6: vec3<f32>, n: vec3<f32>, out_sc: ptr<function, vec4<f32>>, out_x_off: ptr<function, f32>, out_inv_c: ptr<function, f32>, out_c_scale: ptr<function, f32>, out_fade: ptr<function, f32>, out_use_pcss: ptr<function, bool>, out_sc2_: ptr<function, vec4<f32>>, out_x_off2_: ptr<function, f32>, out_blend: ptr<function, f32>) -> bool {
    var p_7: vec3<f32>;
    var n_1: vec3<f32>;
    var three_c: bool;
    var local_12: f32;
    var inv_c: f32;
    var nh: vec3<f32>;
    var sn: vec4<f32>;
    var edge_n: f32;
    var near_ok: bool;
    var sm: vec4<f32>;
    var edge_m: f32;
    var sm_1: vec4<f32>;
    var edge_m_1: f32;
    var mid_ok: bool;
    var sf: vec4<f32>;
    var edge_f: f32;
    var sf_1: vec4<f32>;
    var edge_f_1: f32;
    var sf_2: vec4<f32>;
    var edge_f_2: f32;
    var sf_3: vec4<f32>;
    var edge_f_3: f32;

    p_7 = p_6;
    n_1 = n;
    (*out_sc) = vec4(0f);
    (*out_x_off) = 0f;
    (*out_inv_c) = 0.5f;
    (*out_c_scale) = 1f;
    (*out_fade) = 0f;
    (*out_use_pcss) = true;
    (*out_sc2_) = vec4(0f);
    (*out_x_off2_) = 0f;
    (*out_blend) = 0f;
    let _e221 = frame;
    if (_e221.shadow.x < 0.5f) {
        return false;
    }
    let _e227 = frame;
    three_c = (kThreeCascades && (_e227.shadow_mid_bias.y > 0.5f));
    let _e234 = three_c;
    if _e234 {
        local_12 = 0.33333334f;
    } else {
        local_12 = 0.5f;
    }
    let _e240 = local_12;
    inv_c = _e240;
    let _e242 = inv_c;
    (*out_inv_c) = _e242;
    let _e243 = n_1;
    nh = vec3<f32>(_e243);
    let _e246 = frame;
    let _e248 = p_7;
    let _e249 = nh;
    let _e250 = frame;
    let _e254 = (_e248 + (_e249 * _e250.shadow_bias.x));
    sn = (_e246.shadow_matrix * vec4<f32>(_e254.x, _e254.y, _e254.z, 1f));
    let _e262 = sn;
    let _e265 = sn;
    edge_n = max(abs(_e262.x), abs(_e265.y));
    let _e270 = edge_n;
    let _e273 = sn;
    let _e278 = sn;
    near_ok = (((_e270 < 1f) && (_e273.z > 0f)) && (_e278.z < 1f));
    let _e284 = three_c;
    if _e284 {
        {
            let _e285 = near_ok;
            if _e285 {
                {
                    let _e286 = sn;
                    (*out_sc) = _e286;
                    let _e287 = edge_n;
                    if (_e287 >= 0.8f) {
                        {
                            let _e290 = frame;
                            let _e292 = p_7;
                            let _e293 = nh;
                            let _e294 = frame;
                            let _e298 = (_e292 + (_e293 * _e294.shadow_mid_bias.x));
                            sm = (_e290.shadow_matrix_mid * vec4<f32>(_e298.x, _e298.y, _e298.z, 1f));
                            let _e306 = sm;
                            let _e309 = sm;
                            edge_m = max(abs(_e306.x), abs(_e309.y));
                            let _e314 = edge_m;
                            let _e317 = sm;
                            let _e322 = sm;
                            if (((_e314 < 1f) && (_e317.z > 0f)) && (_e322.z < 1f)) {
                                {
                                    let _e327 = sm;
                                    (*out_sc2_) = _e327;
                                    let _e328 = inv_c;
                                    (*out_x_off2_) = _e328;
                                    let _e331 = edge_n;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e331);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e334 = frame;
            let _e336 = p_7;
            let _e337 = nh;
            let _e338 = frame;
            let _e342 = (_e336 + (_e337 * _e338.shadow_mid_bias.x));
            sm_1 = (_e334.shadow_matrix_mid * vec4<f32>(_e342.x, _e342.y, _e342.z, 1f));
            let _e350 = sm_1;
            let _e353 = sm_1;
            edge_m_1 = max(abs(_e350.x), abs(_e353.y));
            let _e358 = edge_m_1;
            let _e361 = sm_1;
            let _e366 = sm_1;
            mid_ok = (((_e358 < 1f) && (_e361.z > 0f)) && (_e366.z < 1f));
            let _e372 = mid_ok;
            if _e372 {
                {
                    let _e373 = sm_1;
                    (*out_sc) = _e373;
                    let _e374 = inv_c;
                    (*out_x_off) = _e374;
                    (*out_c_scale) = 0.35f;
                    let _e376 = edge_m_1;
                    if (_e376 >= 0.8f) {
                        {
                            let _e379 = frame;
                            let _e381 = p_7;
                            let _e382 = nh;
                            let _e383 = frame;
                            let _e387 = (_e381 + (_e382 * _e383.shadow_far_bias.x));
                            sf = (_e379.shadow_matrix_far * vec4<f32>(_e387.x, _e387.y, _e387.z, 1f));
                            let _e395 = sf;
                            let _e398 = sf;
                            edge_f = max(abs(_e395.x), abs(_e398.y));
                            let _e403 = edge_f;
                            let _e406 = sf;
                            let _e411 = sf;
                            if (((_e403 < 1f) && (_e406.z > 0f)) && (_e411.z < 1f)) {
                                {
                                    let _e416 = sf;
                                    (*out_sc2_) = _e416;
                                    let _e418 = inv_c;
                                    (*out_x_off2_) = (2f * _e418);
                                    let _e422 = edge_m_1;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e422);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e425 = frame;
            let _e427 = p_7;
            let _e428 = nh;
            let _e429 = frame;
            let _e433 = (_e427 + (_e428 * _e429.shadow_far_bias.x));
            sf_1 = (_e425.shadow_matrix_far * vec4<f32>(_e433.x, _e433.y, _e433.z, 1f));
            let _e441 = sf_1;
            let _e444 = sf_1;
            edge_f_1 = max(abs(_e441.x), abs(_e444.y));
            let _e449 = edge_f_1;
            let _e452 = sf_1;
            let _e457 = sf_1;
            if (((_e449 < 1f) && (_e452.z > 0f)) && (_e457.z < 1f)) {
                {
                    let _e462 = sf_1;
                    (*out_sc) = _e462;
                    let _e464 = inv_c;
                    (*out_x_off) = (2f * _e464);
                    let _e468 = edge_f_1;
                    (*out_fade) = smoothstep(0.88f, 1f, _e468);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e473 = frame;
    if (_e473.shadow_far_bias.y > 0.5f) {
        {
            let _e478 = near_ok;
            if _e478 {
                {
                    let _e479 = sn;
                    (*out_sc) = _e479;
                    let _e480 = edge_n;
                    if (_e480 >= 0.78f) {
                        {
                            let _e483 = frame;
                            let _e485 = p_7;
                            let _e486 = nh;
                            let _e487 = frame;
                            let _e491 = (_e485 + (_e486 * _e487.shadow_far_bias.x));
                            sf_2 = (_e483.shadow_matrix_far * vec4<f32>(_e491.x, _e491.y, _e491.z, 1f));
                            let _e499 = sf_2;
                            let _e502 = sf_2;
                            edge_f_2 = max(abs(_e499.x), abs(_e502.y));
                            let _e507 = edge_f_2;
                            let _e510 = sf_2;
                            let _e515 = sf_2;
                            if (((_e507 < 1f) && (_e510.z > 0f)) && (_e515.z < 1f)) {
                                {
                                    let _e520 = sf_2;
                                    (*out_sc2_) = _e520;
                                    (*out_x_off2_) = 0.5f;
                                    let _e524 = edge_n;
                                    (*out_blend) = smoothstep(0.78f, 0.98f, _e524);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e527 = frame;
            let _e529 = p_7;
            let _e530 = nh;
            let _e531 = frame;
            let _e535 = (_e529 + (_e530 * _e531.shadow_far_bias.x));
            sf_3 = (_e527.shadow_matrix_far * vec4<f32>(_e535.x, _e535.y, _e535.z, 1f));
            let _e543 = sf_3;
            let _e546 = sf_3;
            edge_f_3 = max(abs(_e543.x), abs(_e546.y));
            let _e551 = edge_f_3;
            let _e554 = sf_3;
            let _e559 = sf_3;
            if (((_e551 < 1f) && (_e554.z > 0f)) && (_e559.z < 1f)) {
                {
                    let _e564 = sf_3;
                    (*out_sc) = _e564;
                    (*out_x_off) = 0.5f;
                    (*out_inv_c) = 0.5f;
                    let _e569 = edge_f_3;
                    (*out_fade) = smoothstep(0.88f, 1f, _e569);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e574 = near_ok;
    if !(_e574) {
        return false;
    }
    let _e577 = sn;
    (*out_sc) = _e577;
    let _e580 = edge_n;
    (*out_fade) = smoothstep(0.8f, 1f, _e580);
    return true;
}

fn sun_shadow(p_8: vec3<f32>, n_2: vec3<f32>, allow_pcss: bool, fast_1tap: bool) -> f32 {
    var p_9: vec3<f32>;
    var n_3: vec3<f32>;
    var allow_pcss_1: bool;
    var fast_1tap_1: bool;
    var sc_1: vec4<f32>;
    var sc2_: vec4<f32>;
    var x_off_4: f32;
    var inv_c_1: f32;
    var x_off2_: f32;
    var c_scale: f32;
    var fade_out: f32;
    var blend: f32;
    var use_pcss: bool;
    var local_13: f32;
    var pcss_mode_2: f32;
    var lit_1: f32;

    p_9 = p_8;
    n_3 = n_2;
    allow_pcss_1 = allow_pcss;
    fast_1tap_1 = fast_1tap;
    let _e214 = p_9;
    let _e215 = n_3;
    let _e234 = select_sun_cascade(_e214, _e215, (&sc_1), (&x_off_4), (&inv_c_1), (&c_scale), (&fade_out), (&use_pcss), (&sc2_), (&x_off2_), (&blend));
    if !(_e234) {
        return 1f;
    }
    let _e237 = allow_pcss_1;
    let _e238 = use_pcss;
    if (_e237 && _e238) {
        let _e240 = frame;
        local_13 = _e240.shadow_mid_bias.z;
    } else {
        local_13 = 0f;
    }
    let _e245 = local_13;
    pcss_mode_2 = _e245;
    let _e247 = sc_1;
    let _e248 = x_off_4;
    let _e249 = inv_c_1;
    let _e250 = pcss_mode_2;
    let _e251 = c_scale;
    let _e252 = fast_1tap_1;
    let _e253 = use_pcss;
    let _e256 = sample_cascade_pcss(_e247, _e248, _e249, _e250, _e251, (_e252 || !(_e253)));
    lit_1 = _e256;
    let _e258 = fast_1tap_1;
    let _e260 = blend;
    if (!(_e258) && (_e260 > 0.001f)) {
        {
            let _e264 = lit_1;
            let _e265 = sc2_;
            let _e266 = x_off2_;
            let _e267 = inv_c_1;
            let _e269 = sample_cascade_pcf(_e265, _e266, _e267, true);
            let _e270 = blend;
            lit_1 = mix(_e264, _e269, _e270);
        }
    }
    let _e272 = lit_1;
    let _e274 = fade_out;
    return clamp(mix(_e272, 1f, _e274), 0f, 1f);
}

fn sun_shadow_pcf(p_10: vec3<f32>, n_4: vec3<f32>) -> f32 {
    var p_11: vec3<f32>;
    var n_5: vec3<f32>;
    var sc_2: vec4<f32>;
    var sc2_1: vec4<f32>;
    var x_off_5: f32;
    var inv_c_2: f32;
    var x_off2_1: f32;
    var c_scale_1: f32;
    var fade_out_1: f32;
    var blend_1: f32;
    var use_pcss_1: bool;
    var lit_2: f32;

    p_11 = p_10;
    n_5 = n_4;
    let _e210 = p_11;
    let _e211 = n_5;
    let _e230 = select_sun_cascade(_e210, _e211, (&sc_2), (&x_off_5), (&inv_c_2), (&c_scale_1), (&fade_out_1), (&use_pcss_1), (&sc2_1), (&x_off2_1), (&blend_1));
    if !(_e230) {
        return 1f;
    }
    let _e233 = sc_2;
    let _e234 = x_off_5;
    let _e235 = inv_c_2;
    let _e236 = use_pcss_1;
    let _e238 = sample_cascade_pcf(_e233, _e234, _e235, !(_e236));
    lit_2 = _e238;
    let _e240 = blend_1;
    if (_e240 > 0.001f) {
        {
            let _e243 = lit_2;
            let _e244 = sc2_1;
            let _e245 = x_off2_1;
            let _e246 = inv_c_2;
            let _e248 = sample_cascade_pcf(_e244, _e245, _e246, true);
            let _e249 = blend_1;
            lit_2 = mix(_e243, _e248, _e249);
        }
    }
    let _e251 = lit_2;
    let _e253 = fade_out_1;
    return clamp(mix(_e251, 1f, _e253), 0f, 1f);
}

fn perturb_normal_dxy_dp_duv(n_6: vec3<f32>, dp1_: vec3<f32>, dp2_: vec3<f32>, duv1_: vec2<f32>, duv2_: vec2<f32>, dxy: vec2<f32>) -> vec3<f32> {
    var n_7: vec3<f32>;
    var dp1_1: vec3<f32>;
    var dp2_1: vec3<f32>;
    var duv1_1: vec2<f32>;
    var duv2_1: vec2<f32>;
    var dxy_1: vec2<f32>;
    var nz: f32;
    var nh_1: vec3<f32>;
    var dp2perp: vec3<f32>;
    var dp1perp: vec3<f32>;
    var T: vec3<f32>;
    var B: vec3<f32>;
    var invmax: f32;
    var sx: f32;
    var sy: f32;

    n_7 = n_6;
    dp1_1 = dp1_;
    dp2_1 = dp2_;
    duv1_1 = duv1_;
    duv2_1 = duv2_;
    dxy_1 = dxy;
    let _e210 = dxy_1;
    let _e211 = dxy_1;
    nz = sqrt(max((1f - dot(_e210, _e211)), 0.01f));
    let _e218 = n_7;
    nh_1 = vec3<f32>(_e218);
    let _e221 = dp2_1;
    let _e222 = nh_1;
    dp2perp = cross(_e221, _e222);
    let _e225 = nh_1;
    let _e226 = dp1_1;
    dp1perp = cross(_e225, _e226);
    let _e229 = dp2perp;
    let _e230 = duv1_1;
    let _e233 = dp1perp;
    let _e234 = duv2_1;
    T = ((_e229 * _e230.x) + (_e233 * _e234.x));
    let _e239 = dp2perp;
    let _e240 = duv1_1;
    let _e243 = dp1perp;
    let _e244 = duv2_1;
    B = ((_e239 * _e240.y) + (_e243 * _e244.y));
    let _e249 = T;
    let _e250 = T;
    let _e252 = B;
    let _e253 = B;
    invmax = inverseSqrt((max(dot(_e249, _e250), dot(_e252, _e253)) + 0.00000001f));
    let _e260 = invmax;
    if (_e260 > 1000f) {
        let _e263 = n_7;
        return _e263;
    }
    let _e264 = dxy_1;
    let _e266 = invmax;
    sx = (_e264.x * _e266);
    let _e269 = dxy_1;
    let _e271 = invmax;
    sy = (_e269.y * _e271);
    let _e274 = T;
    let _e275 = sx;
    let _e277 = B;
    let _e278 = sy;
    let _e282 = n_7;
    let _e283 = nz;
    return normalize((vec3<f32>(((_e274 * _e275) + (_e277 * _e278))) + (_e282 * _e283)));
}

fn perturb_normal_dxy_dp(n_8: vec3<f32>, dp1_2: vec3<f32>, dp2_2: vec3<f32>, uv_6: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var dp1_3: vec3<f32>;
    var dp2_3: vec3<f32>;
    var uv_7: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_9 = n_8;
    dp1_3 = dp1_2;
    dp2_3 = dp2_2;
    uv_7 = uv_6;
    dxy_3 = dxy_2;
    let _e207 = n_9;
    let _e208 = dp1_3;
    let _e209 = dp2_3;
    let _e210 = uv_7;
    let _e211 = dpdx(_e210);
    let _e212 = uv_7;
    let _e213 = dpdy(_e212);
    let _e214 = dxy_3;
    let _e215 = perturb_normal_dxy_dp_duv(_e207, _e208, _e209, _e211, _e213, _e214);
    return _e215;
}

fn perturb_normal_dxy(n_10: vec3<f32>, pos: vec3<f32>, uv_8: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_9: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_11 = n_10;
    pos_1 = pos;
    uv_9 = uv_8;
    dxy_5 = dxy_4;
    let _e205 = n_11;
    let _e206 = pos_1;
    let _e207 = dpdx(_e206);
    let _e208 = pos_1;
    let _e209 = dpdy(_e208);
    let _e210 = uv_9;
    let _e211 = dxy_5;
    let _e212 = perturb_normal_dxy_dp(_e205, _e207, _e209, _e210, _e211);
    return _e212;
}

fn perturb_normal(n_12: vec3<f32>, pos_2: vec3<f32>, uv_10: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_13: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_11: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_13 = n_12;
    pos_3 = pos_2;
    uv_11 = uv_10;
    nm_xy_1 = nm_xy;
    let _e205 = n_13;
    let _e206 = pos_3;
    let _e207 = uv_11;
    let _e208 = nm_xy_1;
    let _e214 = perturb_normal_dxy(_e205, _e206, _e207, ((_e208 * 2f) - vec2(1f)));
    return _e214;
}

fn render_to_game_dir(d_5: vec3<f32>) -> vec3<f32> {
    var d_6: vec3<f32>;

    d_6 = d_5;
    let _e199 = d_6;
    let _e200 = frame;
    let _e204 = d_6;
    let _e205 = frame;
    let _e209 = d_6;
    let _e210 = frame;
    return normalize(vec3<f32>(dot(_e199, _e200.env_basis_x.xyz), dot(_e204, _e205.env_basis_y.xyz), dot(_e209, _e210.env_basis_z.xyz)));
}

fn hex_hash22_(p_12: vec2<f32>) -> vec2<f32> {
    var p_13: vec2<f32>;
    var p3_: vec3<f32>;

    p_13 = p_12;
    let _e199 = p_13;
    p3_ = fract((vec3<f32>(_e199.xyx) * vec3<f32>(0.1031f, 0.103f, 0.0973f)));
    let _e209 = p3_;
    let _e210 = p3_;
    let _e211 = p3_;
    p3_ = (_e209 + vec3(dot(_e210, (_e211.yzx + vec3(33.33f)))));
    let _e219 = p3_;
    let _e221 = p3_;
    let _e224 = p3_;
    return fract(((_e219.xx + _e221.yz) * _e224.zy));
}

fn hex_rot_v(cs: vec2<f32>, v_1: vec2<f32>) -> vec2<f32> {
    var cs_1: vec2<f32>;
    var v_2: vec2<f32>;

    cs_1 = cs;
    v_2 = v_1;
    let _e201 = cs_1;
    let _e203 = v_2;
    let _e206 = cs_1;
    let _e208 = v_2;
    let _e212 = cs_1;
    let _e215 = v_2;
    let _e218 = cs_1;
    let _e220 = v_2;
    return vec2<f32>(((_e201.x * _e203.x) + (_e206.y * _e208.y)), ((-(_e212.y) * _e215.x) + (_e218.x * _e220.y)));
}

fn hex_rot_t(cs_2: vec2<f32>, v_3: vec2<f32>) -> vec2<f32> {
    var cs_3: vec2<f32>;
    var v_4: vec2<f32>;

    cs_3 = cs_2;
    v_4 = v_3;
    let _e201 = cs_3;
    let _e203 = v_4;
    let _e206 = cs_3;
    let _e208 = v_4;
    let _e212 = cs_3;
    let _e214 = v_4;
    let _e217 = cs_3;
    let _e219 = v_4;
    return vec2<f32>(((_e201.x * _e203.x) - (_e206.y * _e208.y)), ((_e212.y * _e214.x) + (_e217.x * _e219.y)));
}

fn hex_tile_setup(uv_12: vec2<f32>, base_w: ptr<function, vec3<f32>>) -> HexTileSample {
    var uv_13: vec2<f32>;
    var kScale: f32 = 0.65f;
    var st: vec2<f32>;
    var to_grid: mat2x2<f32> = mat2x2<f32>(vec2<f32>(1f, 0f), vec2<f32>(-0.57735026f, 1.1547005f));
    var g: vec2<f32>;
    var gi: vec2<f32>;
    var gf: vec2<f32>;
    var v1_: vec2<f32>;
    var v2_: vec2<f32>;
    var v3_: vec2<f32>;
    var w1_: f32;
    var w2_: f32;
    var w3_: f32;
    var h1_: vec2<f32>;
    var h2_: vec2<f32>;
    var h3_: vec2<f32>;
    var a1_: f32;
    var a2_: f32;
    var a3_: f32;
    var s_4: HexTileSample;

    uv_13 = uv_12;
    let _e202 = uv_13;
    let _e203 = kScale;
    st = (_e202 * _e203);
    let _e215 = to_grid;
    let _e216 = st;
    g = (_e215 * _e216);
    let _e219 = g;
    gi = floor(_e219);
    let _e222 = g;
    gf = fract(_e222);
    let _e231 = gf;
    let _e233 = gf;
    if (_e231.x > _e233.y) {
        {
            let _e236 = gi;
            v1_ = _e236;
            let _e237 = gi;
            v2_ = (_e237 + vec2<f32>(1f, 0f));
            let _e242 = gi;
            v3_ = (_e242 + vec2<f32>(1f, 1f));
            let _e248 = gf;
            w1_ = f32((1f - _e248.x));
            let _e252 = gf;
            let _e254 = gf;
            w2_ = f32((_e252.x - _e254.y));
            let _e258 = gf;
            w3_ = f32(_e258.y);
        }
    } else {
        {
            let _e261 = gi;
            v1_ = _e261;
            let _e262 = gi;
            v2_ = (_e262 + vec2<f32>(0f, 1f));
            let _e267 = gi;
            v3_ = (_e267 + vec2<f32>(1f, 1f));
            let _e273 = gf;
            w1_ = f32((1f - _e273.y));
            let _e277 = gf;
            let _e279 = gf;
            w2_ = f32((_e277.y - _e279.x));
            let _e283 = gf;
            w3_ = f32(_e283.x);
        }
    }
    let _e286 = v1_;
    let _e287 = hex_hash22_(_e286);
    h1_ = _e287;
    let _e289 = v2_;
    let _e290 = hex_hash22_(_e289);
    h2_ = _e290;
    let _e292 = v3_;
    let _e293 = hex_hash22_(_e292);
    h3_ = _e293;
    let _e295 = h1_;
    a1_ = (_e295.x * 6.2831855f);
    let _e300 = h2_;
    a2_ = (_e300.x * 6.2831855f);
    let _e305 = h3_;
    a3_ = (_e305.x * 6.2831855f);
    let _e312 = a1_;
    let _e314 = a1_;
    s_4.cs1_ = vec2<f32>(cos(_e312), sin(_e314));
    let _e318 = a2_;
    let _e320 = a2_;
    s_4.cs2_ = vec2<f32>(cos(_e318), sin(_e320));
    let _e324 = a3_;
    let _e326 = a3_;
    s_4.cs3_ = vec2<f32>(cos(_e324), sin(_e326));
    let _e330 = s_4;
    let _e332 = uv_13;
    let _e333 = hex_rot_v(_e330.cs1_, _e332);
    let _e334 = h1_;
    s_4.uv1_ = (_e333 + _e334);
    let _e337 = s_4;
    let _e339 = uv_13;
    let _e340 = hex_rot_v(_e337.cs2_, _e339);
    let _e341 = h2_;
    s_4.uv2_ = (_e340 + _e341);
    let _e344 = s_4;
    let _e346 = uv_13;
    let _e347 = hex_rot_v(_e344.cs3_, _e346);
    let _e348 = h3_;
    s_4.uv3_ = (_e347 + _e348);
    let _e350 = w1_;
    let _e351 = w2_;
    let _e352 = w3_;
    (*base_w) = pow(max(vec3<f32>(_e350, _e351, _e352), vec3(0f)), vec3(5f));
    let _e360 = s_4;
    return _e360;
}

fn hex_tile_weights(c1_: vec4<f32>, c2_: vec4<f32>, c3_: vec4<f32>, base_w_1: vec3<f32>) -> vec3<f32> {
    var c1_1: vec4<f32>;
    var c2_1: vec4<f32>;
    var c3_1: vec4<f32>;
    var base_w_2: vec3<f32>;
    var lum: vec3<f32>;
    var w: vec3<f32>;

    c1_1 = c1_;
    c2_1 = c2_;
    c3_1 = c3_;
    base_w_2 = base_w_1;
    let _e205 = c1_1;
    let _e212 = c2_1;
    let _e219 = c3_1;
    lum = vec3<f32>(dot(_e205.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e212.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e219.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)));
    let _e228 = base_w_2;
    let _e229 = lum;
    w = (_e228 * exp2((_e229 * 0.5f)));
    let _e235 = w;
    let _e236 = w;
    let _e238 = w;
    let _e241 = w;
    return (_e235 / vec3(max(((_e236.x + _e238.y) + _e241.z), 0.00001f)));
}

fn water_overlay(base_v: vec2<f32>, blend_v: vec2<f32>) -> vec2<f32> {
    var base_v_1: vec2<f32>;
    var blend_v_1: vec2<f32>;

    base_v_1 = base_v;
    blend_v_1 = blend_v;
    let _e202 = base_v_1;
    let _e204 = blend_v_1;
    let _e211 = base_v_1;
    let _e216 = blend_v_1;
    let _e222 = base_v_1;
    return mix(((2f * _e202) * _e204), (vec2(1f) - ((2f * (vec2(1f) - _e211)) * (vec2(1f) - _e216))), step(vec2(0.5f), _e222));
}

fn main_1() {
    var blend_2: u32;
    var flags: u32;
    var dp1_quad: vec3<f32>;
    var dp2_quad: vec3<f32>;
    var uv0_dx_quad: vec2<f32>;
    var uv0_dy_quad: vec2<f32>;
    var door: f32;
    var swap: f32;
    var local_14: bool;
    var s_5: f32;
    var e: f32;
    var local_15: bool;
    var up_led: vec3<f32>;
    var sun_led: vec3<f32>;
    var t_led: f32;
    var mask_rep: f32;
    var anim_uv: vec2<f32>;
    var emissive_boost: f32 = 1.35f;
    var row_idx: i32 = 7i;
    var beat: f32 = 1f;
    var frame_idx: i32;
    var col_i: i32;
    var row_i: i32;
    var led_rgb: vec3<f32>;
    var mask_rgb: vec3<f32>;
    var mask_luma: f32;
    var led_col: vec3<f32>;
    var local_16: f32;
    var t_lo: f32;
    var g_expected: f32;
    var t_hi: f32;
    var u_heat: f32;
    var srgb_green: vec3<f32> = vec3<f32>(0.08f, 0.84f, 0.56f);
    var srgb_yellow: vec3<f32> = vec3<f32>(0.98f, 0.84f, 0.16f);
    var srgb_orange: vec3<f32> = vec3<f32>(1f, 0.44f, 0.08f);
    var srgb_red: vec3<f32> = vec3<f32>(0.96f, 0.1f, 0.14f);
    var srgb_col: vec3<f32>;
    var kChevronPitch: f32 = 2.6f;
    var kChevronSweep: f32 = 1.05f;
    var au: f32;
    var chev_s: f32;
    var cell_u: f32;
    var phase: f32;
    var aa_s: f32;
    var aa_u: f32;
    var lat_ribbon: f32;
    var spine_soft: f32;
    var edge_frame: f32;
    var wing_taper: f32;
    var back_edge: f32;
    var front_edge: f32;
    var chev_raw: f32;
    var far_filter: f32;
    var chev_mask: f32;
    var chev_lat: f32;
    var chev: f32;
    var lead_rim: f32;
    var highlight: f32;
    var srgb_lit: vec3<f32>;
    var lin_col: vec3<f32>;
    var night_k: f32;
    var tod_gain: f32;
    var brake_presence: f32;
    var ribbon_a: f32;
    var chev_a: f32;
    var shape_a: f32;
    var a_1: f32;
    var local_17: vec3<f32>;
    var encoded: vec3<f32>;
    var c_9: vec3<f32>;
    var encoded_1: vec3<f32>;
    var a_2: f32;
    var up_10: vec3<f32>;
    var sun_8: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var fn_: vec3<f32>;
    var local_18: vec3<f32>;
    var local_19: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_20: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_21: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_22: f32;
    var shadow_scale: f32;
    var t_sec: f32;
    var wp: vec2<f32>;
    var t_x: vec3<f32>;
    var t_z: vec3<f32>;
    var t_proj: vec3<f32>;
    var local_23: vec3<f32>;
    var t_hat: vec3<f32>;
    var b_hat: vec3<f32>;
    var has_authored_flow_uv: bool;
    var nw: vec3<f32>;
    var wuv_a: vec2<f32>;
    var wuv_b: vec2<f32>;
    var na: vec2<f32>;
    var local_24: vec2<f32>;
    var nb: vec2<f32>;
    var nm: vec2<f32>;
    var t_xy: vec2<f32>;
    var t_zn: f32;
    var n_ts: vec3<f32>;
    var s0_: f32;
    var s1_: f32;
    var grad: vec2<f32>;
    var fresnel: f32;
    var r_dir: vec3<f32>;
    var r_up: f32;
    var local_25: vec3<f32>;
    var refl: vec3<f32>;
    var amb_w: vec3<f32>;
    var e_lit: vec3<f32>;
    var c_body: vec3<f32>;
    var c_base: vec3<f32>;
    var sun_above: f32;
    var h_w: vec3<f32>;
    var nh_2: f32;
    var local_26: f32;
    var shade_w: f32;
    var spec_col: vec3<f32>;
    var w_col: vec3<f32>;
    var local_27: i32;
    var hl_cap_w: i32;
    var hl_count_w: i32;
    var hl_night_w: f32;
    var hl_w_sum: vec3<f32> = vec3(0f);
    var i_4: i32 = 0i;
    var origin: vec3<f32>;
    var range: f32;
    var to_p: vec3<f32>;
    var d2_: f32;
    var bdir: vec3<f32>;
    var c_10: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pattern: f32;
    var dist: f32;
    var att: f32;
    var edge: f32;
    var l_w: vec3<f32>;
    var nl_hl: f32;
    var facing: f32;
    var h_hl: vec3<f32>;
    var spec_hl: f32;
    var beam_c: vec3<f32>;
    var w_enc: vec3<f32>;
    var is_fallback_water: bool;
    var local_28: f32;
    var base_opac: f32;
    var wa: f32;
    var local_29: vec4<f32>;
    var t: vec4<f32>;
    var use_hex: bool = false;
    var hex_blend: f32 = 0f;
    var hex_a: HexTileSample;
    var hex_w_a: vec3<f32> = vec3<f32>(1f, 0f, 0f);
    var hex_b: HexTileSample;
    var hex_w_b: vec3<f32> = vec3<f32>(1f, 0f, 0f);
    var uv_b_saved: vec2<f32>;
    var layer_b_w: f32 = 0f;
    var layer_c_w: f32 = 0f;
    var road_spec_mod: f32 = 1f;
    var road_noise_luma: f32 = -1f;
    var a2c_alpha: f32 = 1f;
    var hex_global: bool;
    var ny_w: f32;
    var dist_w: f32;
    var uv_a: vec2<f32>;
    var uv_a_dx: vec2<f32>;
    var uv_a_dy: vec2<f32>;
    var _bw: vec3<f32>;
    var _c1_: vec4<f32>;
    var _c2_: vec4<f32>;
    var _c3_: vec4<f32>;
    var uv_b: vec2<f32>;
    var b: vec4<f32>;
    var uv_b_dx: vec2<f32>;
    var uv_b_dy: vec2<f32>;
    var _bw_1: vec3<f32>;
    var _c1_1: vec4<f32>;
    var _c2_1: vec4<f32>;
    var _c3_1: vec4<f32>;
    var sp: vec4<f32>;
    var tc: vec2<f32>;
    var uv_c: vec2<f32>;
    var c_11: vec4<f32>;
    var uv_c_dx: vec2<f32>;
    var uv_c_dy: vec2<f32>;
    var _hs: HexTileSample;
    var _hw: vec3<f32>;
    var _bw_2: vec3<f32>;
    var _c1_2: vec4<f32>;
    var _c2_2: vec4<f32>;
    var _c3_2: vec4<f32>;
    var wc: f32;
    var noise_edge: f32 = 0f;
    var raw_b: f32;
    var edge_mask_b: f32;
    var tc_1: vec2<f32>;
    var c_12: vec4<f32>;
    var raw_c: f32;
    var edge_mask_c: f32;
    var local_30: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var add_col: vec4<f32>;
    var t_sec_1: f32;
    var base_uv: vec2<f32>;
    var f1_: vec4<f32>;
    var f2_: vec4<f32>;
    var op: vec4<f32>;
    var local_31: f32;
    var sun_above_a: f32;
    var foam_lit: vec3<f32>;
    var add_lin: vec3<f32>;
    var a_fw: f32;
    var local_32: f32;
    var n_14: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_33: f32;
    var local_34: f32;
    var local_35: f32;
    var nm_near: f32;
    var local_36: f32;
    var local_37: f32;
    var local_38: f32;
    var nm_far: f32;
    var fade_nm: f32;
    var hex_global_nm: bool;
    var nm_uv: vec2<f32>;
    var nm_dx: vec2<f32>;
    var nm_dy: vec2<f32>;
    var nm_dxy: vec2<f32>;
    var _n1_: vec2<f32>;
    var _n2_: vec2<f32>;
    var _n3_: vec2<f32>;
    var np: vec3<f32>;
    var nm_strength: f32 = 0.78f;
    var sb_dx: vec2<f32>;
    var sb_dy: vec2<f32>;
    var nm_b_dxy: vec2<f32>;
    var _n1_1: vec2<f32>;
    var _n2_1: vec2<f32>;
    var _n3_1: vec2<f32>;
    var np_b: vec3<f32>;
    var spec_mask: f32 = 1f;
    var has_real_spec: bool;
    var sp_uv: vec2<f32>;
    var sp_dx: vec2<f32>;
    var sp_dy: vec2<f32>;
    var sp_sample: vec4<f32>;
    var _s1_: vec4<f32>;
    var _s2_: vec4<f32>;
    var _s3_: vec4<f32>;
    var lm_scale: f32 = 1.4f;
    var ao_floor: f32 = 0.05f;
    var refl_strength: f32 = 0f;
    var lmp: vec2<f32>;
    var ao: f32 = 1f;
    var ndl: f32;
    var raw_shade: f32 = 1f;
    var is_bb_shadow: bool;
    var local_39: vec3<f32>;
    var s_val: f32;
    var local_40: f32;
    var shade: f32;
    var local_41: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_42: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_43: f32;
    var vcol_a_dark: f32;
    var albedo_shaded: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var is_foliage_sss: bool;
    var sun_elev_fol: f32;
    var sss_vis: f32;
    var bs_d: f32;
    var back_scatter: f32;
    var rim_wrap: f32;
    var local_44: f32;
    var sss_gain: f32;
    var fol_sss: vec3<f32>;
    var surf_gloss: f32 = 0f;
    var road_layer_spec: f32 = 0f;
    var road_layer_gloss: f32 = 1f;
    var is_road_pix: bool;
    var rb_ratio: f32;
    var gb_ratio: f32;
    var rg_ratio: f32;
    var ochre_mask: f32;
    var local_45: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_46: f32;
    var road_sun_align: f32;
    var road_env_col: vec3<f32>;
    var omv_rd: f32;
    var omv_rd2_: f32;
    var road_env_fres: f32;
    var refl_mask: f32 = 1f;
    var nv_r: f32;
    var r_dir_1: vec3<f32>;
    var r_up_1: f32;
    var refl_mip: f32;
    var local_47: vec3<f32>;
    var env_refl: vec3<f32>;
    var up_fac: f32;
    var bounce_floor: vec3<f32>;
    var omv_r: f32;
    var fres_refl: f32;
    var satin_sheen: vec3<f32>;
    var h_v: vec3<f32>;
    var nv_s: f32;
    var omv_s: f32;
    var omv_s2_: f32;
    var road_spec_scale: f32 = 0.6f;
    var road_gloss: f32 = 24f;
    var rp: vec2<f32>;
    var eff_gloss: f32;
    var local_48: f32;
    var fres_r: f32;
    var nh_r: f32;
    var road_sun_vis: f32;
    var spec_r: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_49: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var hl_sum: vec3<f32> = vec3(0f);
    var i_5: i32 = 0i;
    var origin_1: vec3<f32>;
    var range_1: f32;
    var to_p_1: vec3<f32>;
    var d2_1: f32;
    var bdir_1: vec3<f32>;
    var fwd_dot: f32;
    var c_13: vec4<f32>;
    var buv_1: vec2<f32>;
    var ck_1: vec4<f32>;
    var pattern_1: f32;
    var dist_1: f32;
    var att_1: f32;
    var edge_1: f32;
    var nl_hl_1: f32;
    var facing_1: f32;
    var local_50: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_51: f32;
    var w_spec_pow: f32;
    var local_52: f32;
    var local_53: f32;
    var local_54: f32;
    var w_spec_gain: f32;
    var i_6: i32 = 0i;
    var lpos: vec3<f32>;
    var radius: f32;
    var to_l: vec3<f32>;
    var d2_2: f32;
    var r2_: f32;
    var dist_2: f32;
    var L: vec3<f32>;
    var ndl_l: f32;
    var ratio: f32;
    var win: f32;
    var att_2: f32;
    var lcol: vec3<f32>;
    var H_l: vec3<f32>;
    var nh_l: f32;
    var spec_s: f32;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv: vec2<f32>;
    var local_55: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_56: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_57: f32;
    var mask_val: f32;
    var local_58: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var local_59: f32;
    var encoded_2: vec3<f32>;

    let _e197 = draw;
    blend_2 = u32((_e197.params.x + 0.5f));
    let _e204 = draw;
    flags = u32(round(_e204.params.y));
    let _e210 = v_position_1;
    let _e211 = dpdx(_e210);
    dp1_quad = _e211;
    let _e213 = v_position_1;
    let _e214 = dpdy(_e213);
    dp2_quad = _e214;
    let _e216 = v_uv0_1;
    let _e217 = dpdx(_e216);
    uv0_dx_quad = _e217;
    let _e219 = v_uv0_1;
    let _e220 = dpdy(_e219);
    uv0_dy_quad = _e220;
    let _e224 = flags;
    if ((kWorldPassMode != 2i) && ((_e224 & kFlagSky) != 0u)) {
        {
            let _e229 = v_position_1;
            let _e231 = draw;
            let _e235 = draw;
            let _e239 = sky_colour(normalize(_e229), normalize(_e231.up.xyz), normalize(_e235.sun.xyz));
            let _e240 = sky_grade(_e239);
            let _e241 = out_rgb(_e240);
            out_color = vec4<f32>(_e241.x, _e241.y, _e241.z, 1f);
            return;
        }
    } else {
        {
            let _e247 = dither_threshold();
            door = _e247;
            let _e249 = draw;
            swap = _e249.sun.w;
            let _e253 = swap;
            if (_e253 < 1.5f) {
                let _e256 = door;
                let _e257 = swap;
                local_14 = (_e256 >= _e257);
            } else {
                let _e259 = swap;
                let _e262 = door;
                let _e263 = swap;
                local_14 = ((_e259 > 2.5f) && (_e262 < (_e263 - 3f)));
            }
            let _e269 = local_14;
            if _e269 {
                discard;
            }
            let _e270 = flags;
            let _e274 = frame;
            if (((_e270 & kFlagBillboard) != 0u) && (_e274.world_fade.y > 0f)) {
                {
                    let _e280 = door;
                    let _e281 = v_fade_1;
                    let _e284 = door;
                    let _e285 = v_fade_1;
                    if ((_e280 >= _e281.x) || (_e284 < _e285.y)) {
                        discard;
                    }
                }
            } else {
                let _e289 = flags;
                let _e298 = frame;
                if (((_e289 & 896u) != 0u) && (_e298.world_fade.y > 0f)) {
                    {
                        let _e304 = v_fade_1;
                        s_5 = _e304.x;
                        let _e307 = v_fade_1;
                        e = _e307.y;
                        let _e310 = flags;
                        if ((_e310 & kFlagLodNear) != 0u) {
                            let _e314 = door;
                            let _e315 = s_5;
                            local_15 = (_e314 < _e315);
                        } else {
                            let _e317 = door;
                            let _e318 = e;
                            let _e320 = flags;
                            let _e324 = door;
                            let _e325 = s_5;
                            local_15 = ((_e317 < _e318) || (((_e320 & kFlagLodFar) != 0u) && (_e324 >= _e325)));
                        }
                        let _e330 = local_15;
                        if _e330 {
                            discard;
                        }
                    }
                }
            }
            let _e333 = flags;
            if ((kWorldPassMode != 2i) && ((_e333 & kFlagUnlitVertexColor) != 0u)) {
                {
                    let _e338 = flags;
                    if ((_e338 & kFlagTextured) != 0u) {
                        {
                            let _e342 = draw;
                            up_led = normalize(_e342.up.xyz);
                            let _e347 = draw;
                            sun_led = normalize(_e347.sun.xyz);
                            let _e352 = frame;
                            t_led = max(_e352.env_basis_x.w, 0f);
                            let _e358 = draw;
                            mask_rep = clamp(_e358.tint.z, 4f, 128f);
                            let _e365 = v_uv0_1;
                            anim_uv = _e365;
                            let _e369 = draw;
                            if (_e369.tint.w < 1.5f) {
                                {
                                    let _e378 = t_led;
                                    if (_e378 < 1.5f) {
                                        {
                                            row_idx = 0i;
                                            let _e384 = t_led;
                                            beat = (1f + (0.3f * exp((-(fract((_e384 / 1.5f))) * 4f))));
                                        }
                                    } else {
                                        let _e394 = t_led;
                                        if (_e394 < 3f) {
                                            {
                                                row_idx = 1i;
                                                let _e400 = t_led;
                                                beat = (1f + (0.3f * exp((-(fract(((_e400 - 1.5f) / 1.5f))) * 4f))));
                                            }
                                        } else {
                                            let _e412 = t_led;
                                            if (_e412 < 4f) {
                                                {
                                                    row_idx = 2i;
                                                    let _e418 = t_led;
                                                    beat = (1.05f + (0.38f * exp((-(fract(_e418)) * 4.5f))));
                                                }
                                            } else {
                                                let _e426 = t_led;
                                                if (_e426 < 5f) {
                                                    {
                                                        row_idx = 3i;
                                                        let _e432 = t_led;
                                                        beat = (1.1f + (0.42f * exp((-(fract(_e432)) * 4.5f))));
                                                    }
                                                } else {
                                                    let _e440 = t_led;
                                                    if (_e440 < 6f) {
                                                        {
                                                            row_idx = 4i;
                                                            let _e446 = t_led;
                                                            beat = (1.15f + (0.48f * exp((-(fract(_e446)) * 4.5f))));
                                                        }
                                                    } else {
                                                        let _e454 = t_led;
                                                        if (_e454 < 10.5f) {
                                                            {
                                                                let _e458 = t_led;
                                                                row_idx = (5i + i32(floor((fract((_e458 * 2.5f)) * 2f))));
                                                                let _e469 = t_led;
                                                                beat = (1.25f + (0.3f * sin((_e469 * 15.707963f))));
                                                            }
                                                        } else {
                                                            {
                                                                row_idx = 7i;
                                                                let _e478 = t_led;
                                                                beat = (0.95f + (0.08f * sin((_e478 * 2.2f))));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e484 = v_uv0_1;
                                    let _e486 = v_uv0_1;
                                    let _e488 = row_idx;
                                    anim_uv = vec2<f32>(_e484.x, fract((_e486.y + (f32(_e488) * 0.125f))));
                                    let _e496 = beat;
                                    emissive_boost = (1.55f * _e496);
                                }
                            } else {
                                {
                                    let _e498 = t_led;
                                    let _e501 = floor((_e498 * 0.75f));
                                    frame_idx = i32((_e501 - (floor((_e501 / 16f)) * 16f)));
                                    let _e509 = frame_idx;
                                    col_i = (_e509 % 8i);
                                    let _e513 = frame_idx;
                                    row_i = (_e513 / 8i);
                                    let _e517 = v_uv0_1;
                                    let _e519 = col_i;
                                    let _e525 = v_uv0_1;
                                    let _e527 = row_i;
                                    anim_uv = vec2<f32>(fract((_e517.x + (f32(_e519) * 0.125f))), fract((_e525.y + (f32(_e527) * 0.5f))));
                                    emissive_boost = 1.3f;
                                }
                            }
                            let _e535 = anim_uv;
                            let _e536 = textureSample(albedo_tex, albedo_smp, _e535);
                            led_rgb = _e536.xyz;
                            let _e539 = flags;
                            if ((_e539 & kFlagVertexBlend) != 0u) {
                                {
                                    let _e543 = v_uv0_1;
                                    let _e544 = mask_rep;
                                    let _e546 = textureSample(layer_b_tex, layer_b_smp, (_e543 * _e544));
                                    mask_rgb = _e546.xyz;
                                    let _e549 = mask_rgb;
                                    mask_luma = clamp(dot(_e549, vec3(0.3333f)), 0f, 1f);
                                    let _e557 = led_rgb;
                                    let _e560 = mask_luma;
                                    led_rgb = (_e557 * mix(0.62f, 1.18f, _e560));
                                }
                            }
                            let _e563 = led_rgb;
                            let _e564 = emissive_boost;
                            let _e566 = draw;
                            led_col = ((_e563 * _e564) * _e566.up.w);
                            let _e571 = led_col;
                            let _e572 = v_position_1;
                            let _e573 = up_led;
                            let _e574 = sun_led;
                            let _e575 = apply_haze(_e571, _e572, _e573, _e574);
                            led_col = _e575;
                            let _e576 = led_col;
                            let _e577 = out_rgb(_e576);
                            if kLinearOut {
                                local_16 = 0f;
                            } else {
                                local_16 = 1f;
                            }
                            let _e581 = local_16;
                            out_color = vec4<f32>(_e577.x, _e577.y, _e577.z, _e581);
                            return;
                        }
                    } else {
                        let _e586 = draw;
                        if (_e586.params.w > 1.5f) {
                            {
                                let _e591 = v_colour_1;
                                t_lo = clamp(((_e591.x - 0.17255f) / 0.58039f), 0f, 1f);
                                let _e605 = t_lo;
                                g_expected = (0.57647f + (0.06667f * _e605));
                                let _e609 = g_expected;
                                let _e610 = v_colour_1;
                                t_hi = clamp(((_e609 - _e610.y) / 0.4902f), 0f, 1f);
                                let _e622 = t_lo;
                                let _e623 = t_hi;
                                u_heat = (0.5f * (_e622 + _e623));
                                let _e647 = srgb_green;
                                let _e648 = srgb_yellow;
                                let _e651 = u_heat;
                                srgb_col = mix(_e647, _e648, vec3(smoothstep(0f, 0.48f, _e651)));
                                let _e656 = srgb_col;
                                let _e657 = srgb_orange;
                                let _e660 = u_heat;
                                srgb_col = mix(_e656, _e657, vec3(smoothstep(0.46f, 0.76f, _e660)));
                                let _e664 = srgb_col;
                                let _e665 = srgb_red;
                                let _e668 = u_heat;
                                srgb_col = mix(_e664, _e665, vec3(smoothstep(0.72f, 1f, _e668)));
                                let _e676 = v_uv0_1;
                                au = abs(_e676.x);
                                let _e680 = v_uv0_1;
                                let _e682 = au;
                                let _e683 = kChevronSweep;
                                chev_s = (_e680.y + (_e682 * _e683));
                                let _e687 = chev_s;
                                let _e688 = kChevronPitch;
                                cell_u = (_e687 / _e688);
                                let _e691 = cell_u;
                                phase = f32(fract(_e691));
                                let _e695 = cell_u;
                                let _e696 = fwidth(_e695);
                                aa_s = max(_e696, 0.012f);
                                let _e700 = v_uv0_1;
                                let _e702 = fwidth(_e700.x);
                                aa_u = f32(max(_e702, 0.014f));
                                let _e709 = aa_u;
                                let _e712 = aa_u;
                                let _e714 = au;
                                lat_ribbon = (1f - smoothstep((0.6f - _e709), (0.96f + _e712), _e714));
                                let _e721 = au;
                                spine_soft = (1f - smoothstep(0f, 0.72f, _e721));
                                let _e726 = aa_u;
                                let _e729 = au;
                                let _e734 = aa_u;
                                let _e736 = au;
                                edge_frame = (smoothstep((0.76f - _e726), 0.88f, _e729) * (1f - smoothstep(0.9f, (0.98f + _e734), _e736)));
                                let _e741 = au;
                                wing_taper = (_e741 * 0.055f);
                                let _e746 = wing_taper;
                                let _e748 = aa_s;
                                let _e753 = wing_taper;
                                let _e755 = aa_s;
                                let _e759 = phase;
                                back_edge = smoothstep(((0.46f + _e746) - (_e748 * 0.85f)), ((0.51f + _e753) + (_e755 * 0.85f)), _e759);
                                let _e764 = aa_s;
                                let _e769 = aa_s;
                                let _e773 = phase;
                                front_edge = (1f - smoothstep((0.84f - (_e764 * 0.85f)), (0.89f + (_e769 * 0.85f)), _e773));
                                let _e777 = back_edge;
                                let _e778 = front_edge;
                                chev_raw = (_e777 * _e778);
                                let _e783 = aa_s;
                                far_filter = smoothstep(0.18f, 0.48f, _e783);
                                let _e786 = chev_raw;
                                let _e788 = far_filter;
                                chev_mask = mix(_e786, 0.38f, _e788);
                                let _e793 = aa_u;
                                let _e796 = aa_u;
                                let _e798 = au;
                                chev_lat = (1f - smoothstep((0.74f - _e793), (0.94f + _e796), _e798));
                                let _e802 = chev_mask;
                                let _e803 = chev_lat;
                                chev = (_e802 * _e803);
                                let _e808 = phase;
                                let _e810 = front_edge;
                                let _e813 = far_filter;
                                let _e816 = chev_lat;
                                lead_rim = (((smoothstep(0.68f, 0.85f, _e808) * _e810) * (1f - _e813)) * _e816);
                                let _e819 = lead_rim;
                                let _e822 = chev;
                                let _e826 = spine_soft;
                                highlight = clamp((((_e819 * 0.42f) + (_e822 * 0.18f)) + (_e826 * 0.1f)), 0f, 0.55f);
                                let _e834 = srgb_col;
                                let _e835 = srgb_col;
                                let _e844 = highlight;
                                srgb_lit = mix(_e834, min((_e835 + vec3<f32>(0.18f, 0.18f, 0.16f)), vec3(1f)), vec3(_e844));
                                let _e848 = srgb_lit;
                                let _e851 = edge_frame;
                                srgb_lit = (_e848 * (1f - (0.35f * _e851)));
                                let _e855 = srgb_lit;
                                lin_col = pow(max(_e855, vec3(0f)), vec3(2.2f));
                                let _e863 = frame;
                                night_k = clamp(_e863.sky_color.w, 0f, 1f);
                                let _e872 = night_k;
                                tod_gain = mix(2.15f, 0.92f, _e872);
                                let _e879 = u_heat;
                                brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e879));
                                let _e883 = lat_ribbon;
                                let _e886 = spine_soft;
                                let _e890 = edge_frame;
                                ribbon_a = ((_e883 * (0.34f + (0.12f * _e886))) + (_e890 * 0.22f));
                                let _e895 = chev;
                                chev_a = (_e895 * 0.56f);
                                let _e899 = ribbon_a;
                                let _e900 = chev_a;
                                let _e902 = brake_presence;
                                shape_a = clamp(((_e899 + _e900) * _e902), 0f, 0.9f);
                                let _e908 = shape_a;
                                let _e909 = v_colour_1;
                                a_1 = (_e908 * _e909.w);
                                let _e913 = a_1;
                                if (_e913 > 0.004f) {
                                    let _e916 = lin_col;
                                    let _e917 = draw;
                                    let _e921 = tod_gain;
                                    let _e923 = out_rgb(((_e916 * _e917.up.w) * _e921));
                                    local_17 = _e923;
                                } else {
                                    local_17 = vec3(0f);
                                }
                                let _e927 = local_17;
                                encoded = _e927;
                                let _e929 = encoded;
                                let _e930 = a_1;
                                let _e931 = (_e929 * _e930);
                                let _e932 = a_1;
                                out_color = vec4<f32>(_e931.x, _e931.y, _e931.z, _e932);
                                return;
                            }
                        } else {
                            {
                                let _e937 = v_colour_1;
                                c_9 = pow(_e937.xyz, vec3(2.2f));
                                let _e943 = c_9;
                                let _e944 = draw;
                                let _e948 = out_rgb((_e943 * _e944.up.w));
                                encoded_1 = _e948;
                                let _e950 = v_colour_1;
                                a_2 = _e950.w;
                                let _e953 = encoded_1;
                                let _e954 = a_2;
                                let _e955 = (_e953 * _e954);
                                let _e956 = a_2;
                                out_color = vec4<f32>(_e955.x, _e955.y, _e955.z, _e956);
                                return;
                            }
                        }
                    }
                }
            } else {
                {
                    let _e961 = draw;
                    up_10 = normalize(_e961.up.xyz);
                    let _e966 = draw;
                    sun_8 = normalize(_e966.sun.xyz);
                    let _e971 = frame;
                    let _e974 = v_position_1;
                    to_eye = (_e971.eye.xyz - _e974);
                    let _e977 = to_eye;
                    eye_dist = length(_e977);
                    let _e980 = to_eye;
                    let _e981 = eye_dist;
                    view = vec3<f32>((_e980 / vec3(max(_e981, 0.0001f))));
                    let _e989 = v_normal_1;
                    let _e990 = v_normal_1;
                    if (dot(_e989, _e990) > 0.00000001f) {
                        {
                            let _e994 = v_normal_1;
                            n_geom = normalize(_e994);
                        }
                    } else {
                        {
                            let _e996 = dp1_quad;
                            let _e997 = dp2_quad;
                            fn_ = cross(_e996, _e997);
                            let _e1000 = fn_;
                            let _e1001 = fn_;
                            if (dot(_e1000, _e1001) > 0.0000000001f) {
                                let _e1005 = fn_;
                                local_18 = vec3<f32>(normalize(_e1005));
                            } else {
                                let _e1008 = up_10;
                                local_18 = _e1008;
                            }
                            let _e1010 = local_18;
                            n_geom = _e1010;
                        }
                    }
                    let _e1011 = blend_2;
                    let _e1013 = flags;
                    let _e1018 = flags;
                    let _e1023 = n_geom;
                    let _e1024 = view;
                    if ((((_e1011 == kCoverage) || ((_e1013 & kFlagAnimFlag) != 0u)) && ((_e1018 & kFlagBillboard) == 0u)) && (dot(_e1023, _e1024) < 0f)) {
                        {
                            let _e1029 = n_geom;
                            n_geom = -(_e1029);
                        }
                    }
                    let _e1031 = frame;
                    if (_e1031.sun_color.w >= 0f) {
                        let _e1036 = frame;
                        local_19 = _e1036.sun_color.xyz;
                    } else {
                        local_19 = kSunColour;
                    }
                    let _e1040 = local_19;
                    sun_col = _e1040;
                    let _e1042 = frame;
                    if (_e1042.sun_color.w >= 0f) {
                        let _e1047 = frame;
                        local_20 = _e1047.sky_color.xyz;
                    } else {
                        local_20 = kSkyColour;
                    }
                    let _e1051 = local_20;
                    sky_col = _e1051;
                    let _e1053 = frame;
                    if (_e1053.sun_color.w >= 0f) {
                        let _e1058 = frame;
                        local_21 = _e1058.ground_color.xyz;
                    } else {
                        local_21 = kGroundColour;
                    }
                    let _e1062 = local_21;
                    gnd_col = _e1062;
                    let _e1064 = frame;
                    if (_e1064.sun_color.w >= 0f) {
                        let _e1069 = frame;
                        local_22 = clamp(_e1069.sun_color.w, 0f, 1f);
                    } else {
                        let _e1075 = frame;
                        local_22 = clamp(_e1075.shadow.z, 0f, 1f);
                    }
                    let _e1082 = local_22;
                    shadow_scale = _e1082;
                    let _e1086 = flags;
                    if ((kWorldPassMode == 3i) && ((_e1086 & kFlagWater) != 0u)) {
                        {
                            let _e1091 = frame;
                            t_sec = _e1091.env_basis_x.w;
                            let _e1095 = v_uv2_1;
                            wp = _e1095;
                            let _e1097 = frame;
                            t_x = normalize(_e1097.env_basis_x.xyz);
                            let _e1102 = frame;
                            t_z = normalize(_e1102.env_basis_z.xyz);
                            let _e1107 = t_x;
                            let _e1108 = n_geom;
                            let _e1109 = t_x;
                            let _e1110 = n_geom;
                            t_proj = (_e1107 - (_e1108 * dot(_e1109, _e1110)));
                            let _e1115 = t_proj;
                            let _e1116 = t_proj;
                            if (dot(_e1115, _e1116) > 0.0001f) {
                                let _e1120 = t_proj;
                                local_23 = normalize(_e1120);
                            } else {
                                let _e1122 = t_z;
                                local_23 = _e1122;
                            }
                            let _e1124 = local_23;
                            t_hat = _e1124;
                            let _e1126 = n_geom;
                            let _e1127 = t_hat;
                            b_hat = normalize(cross(_e1126, _e1127));
                            let _e1131 = uv0_dx_quad;
                            let _e1133 = uv0_dy_quad;
                            has_authored_flow_uv = ((length(_e1131) + length(_e1133)) > 0.00001f);
                            let _e1139 = n_geom;
                            nw = _e1139;
                            let _e1141 = flags;
                            if ((_e1141 & kFlagNormalMap) != 0u) {
                                {
                                    let _e1147 = has_authored_flow_uv;
                                    if _e1147 {
                                        {
                                            let _e1148 = v_uv0_1;
                                            let _e1151 = t_sec;
                                            wuv_a = ((_e1148 * 50f) + (_e1151 * vec2<f32>(0.1f, 0.01f)));
                                            let _e1157 = v_uv0_1;
                                            let _e1160 = t_sec;
                                            wuv_b = ((_e1157 * 30f) + (_e1160 * vec2<f32>(0.1f, 0.015f)));
                                        }
                                    } else {
                                        {
                                            let _e1166 = wp;
                                            let _e1169 = t_sec;
                                            wuv_a = ((_e1166 * 0.145f) + (_e1169 * vec2<f32>(0.1f, 0.01f)));
                                            let _e1175 = wp;
                                            let _e1178 = t_sec;
                                            wuv_b = ((_e1175 * 0.09f) + (_e1178 * vec2<f32>(0.1f, 0.015f)));
                                        }
                                    }
                                    let _e1184 = wuv_a;
                                    let _e1185 = textureSample(normal_map_tex, normal_map_smp, _e1184);
                                    na = _e1185.xy;
                                    let _e1188 = flags;
                                    if ((_e1188 & kFlagWaterNormalB) != 0u) {
                                        let _e1192 = wuv_b;
                                        let _e1193 = textureSample(layer_b_tex, layer_b_smp, _e1192);
                                        local_24 = _e1193.xy;
                                    } else {
                                        let _e1195 = wuv_b;
                                        let _e1196 = textureSample(normal_map_tex, normal_map_smp, _e1195);
                                        local_24 = _e1196.xy;
                                    }
                                    let _e1199 = local_24;
                                    nb = _e1199;
                                    let _e1201 = nb;
                                    let _e1202 = na;
                                    let _e1203 = water_overlay(_e1201, _e1202);
                                    nm = _e1203;
                                    let _e1206 = nm;
                                    t_xy = ((2f * _e1206) - vec2(1f));
                                    let _e1213 = t_xy;
                                    let _e1214 = t_xy;
                                    t_zn = sqrt(max((1f - dot(_e1213, _e1214)), 0f));
                                    let _e1221 = t_hat;
                                    let _e1223 = t_xy;
                                    let _e1226 = b_hat;
                                    let _e1227 = t_xy;
                                    let _e1231 = n_geom;
                                    let _e1232 = t_zn;
                                    n_ts = normalize((((-(_e1221) * _e1223.x) + (_e1226 * _e1227.y)) + (_e1231 * _e1232)));
                                    let _e1237 = n_geom;
                                    let _e1238 = n_ts;
                                    nw = normalize(mix(_e1237, _e1238, vec3(0.1f)));
                                }
                            } else {
                                {
                                    let _e1243 = wp;
                                    let _e1248 = t_sec;
                                    s0_ = (dot(_e1243, vec2<f32>(0.82f, 0.28f)) - (_e1248 * 1.25f));
                                    let _e1253 = wp;
                                    let _e1259 = t_sec;
                                    s1_ = (dot(_e1253, vec2<f32>(-0.44f, 1.18f)) - (_e1259 * 1.65f));
                                    let _e1265 = s0_;
                                    let _e1271 = s1_;
                                    let _e1278 = s0_;
                                    let _e1284 = s1_;
                                    grad = vec2<f32>((((0.82f * cos(_e1265)) * 0.08f) - ((0.44f * cos(_e1271)) * 0.06f)), (((0.28f * cos(_e1278)) * 0.08f) + ((1.18f * cos(_e1284)) * 0.06f)));
                                    let _e1292 = n_geom;
                                    let _e1293 = t_hat;
                                    let _e1294 = grad;
                                    let _e1297 = b_hat;
                                    let _e1298 = grad;
                                    nw = normalize((_e1292 + ((_e1293 * _e1294.x) + (_e1297 * _e1298.y))));
                                }
                            }
                            let _e1306 = view;
                            let _e1307 = nw;
                            fresnel = clamp((0.6f * (1f - abs(dot(_e1306, _e1307)))), 0f, 1f);
                            let _e1316 = view;
                            let _e1318 = nw;
                            r_dir = reflect(-(_e1316), _e1318);
                            let _e1321 = r_dir;
                            let _e1322 = up_10;
                            r_up = dot(_e1321, _e1322);
                            let _e1325 = r_up;
                            if (_e1325 < 0.02f) {
                                {
                                    let _e1328 = r_dir;
                                    let _e1329 = up_10;
                                    let _e1331 = r_up;
                                    r_dir = normalize((_e1328 + (_e1329 * (0.02f - _e1331))));
                                }
                            }
                            let _e1336 = frame;
                            if (_e1336.shadow_far_bias.z > 0.5f) {
                                let _e1341 = r_dir;
                                let _e1342 = render_to_game_dir(_e1341);
                                let _e1344 = textureSampleLevel(environment_tex, environment_smp, _e1342, 0.25f);
                                local_25 = _e1344.xyz;
                            } else {
                                let _e1346 = r_dir;
                                let _e1347 = up_10;
                                let _e1348 = sun_8;
                                let _e1349 = sky_colour(_e1346, _e1347, _e1348);
                                local_25 = _e1349;
                            }
                            let _e1351 = local_25;
                            refl = _e1351;
                            let _e1354 = sky_col;
                            let _e1357 = gnd_col;
                            amb_w = ((0.7f * _e1354) + (0.3f * _e1357));
                            let _e1361 = amb_w;
                            let _e1362 = sun_col;
                            e_lit = clamp((_e1361 + _e1362), vec3(0f), vec3(1f));
                            let _e1378 = fresnel;
                            c_body = mix(vec3<f32>(0.00121f, 0.00121f, 0.00182f), vec3<f32>(0.04971f, 0.05448f, 0.0648f), vec3(_e1378));
                            let _e1382 = e_lit;
                            let _e1383 = c_body;
                            let _e1384 = refl;
                            let _e1385 = fresnel;
                            c_base = (_e1382 * (_e1383 + ((_e1384 * _e1385) * 0.9f)));
                            let _e1395 = up_10;
                            let _e1396 = sun_8;
                            sun_above = smoothstep(-0.04f, 0.14f, dot(_e1395, _e1396));
                            let _e1400 = view;
                            let _e1401 = sun_8;
                            h_w = normalize((_e1400 + _e1401));
                            let _e1405 = nw;
                            let _e1406 = h_w;
                            nh_2 = clamp(dot(_e1405, _e1406), 0f, 1f);
                            let _e1412 = shadow_scale;
                            if (_e1412 > 0.001f) {
                                let _e1416 = v_position_1;
                                let _e1417 = n_geom;
                                let _e1418 = sun_shadow_pcf(_e1416, _e1417);
                                let _e1419 = shadow_scale;
                                local_26 = mix(1f, _e1418, _e1419);
                            } else {
                                local_26 = 1f;
                            }
                            let _e1423 = local_26;
                            shade_w = _e1423;
                            let _e1425 = sun_col;
                            let _e1426 = nh_2;
                            let _e1432 = fresnel;
                            let _e1437 = shade_w;
                            let _e1439 = sun_above;
                            spec_col = ((((_e1425 * f32(pow(_e1426, 1300f))) * ((0.2f * _e1432) * 8f)) * _e1437) * _e1439);
                            let _e1442 = c_base;
                            let _e1443 = spec_col;
                            w_col = (_e1442 + _e1443);
                            if kMobileFast {
                                local_27 = 6i;
                            } else {
                                local_27 = 24i;
                            }
                            let _e1449 = local_27;
                            hl_cap_w = _e1449;
                            let _e1451 = headlights;
                            let _e1457 = hl_cap_w;
                            hl_count_w = min(i32((_e1451.count_night.x + 0.5f)), _e1457);
                            let _e1460 = headlights;
                            hl_night_w = _e1460.count_night.y;
                            let _e1465 = hl_count_w;
                            let _e1469 = hl_night_w;
                            if ((!(kEnvProbe) && (_e1465 > 0i)) && (_e1469 > 0.004f)) {
                                {
                                    loop {
                                        let _e1478 = i_4;
                                        let _e1479 = hl_count_w;
                                        if !((_e1478 < _e1479)) {
                                            break;
                                        }
                                        {
                                            let _e1485 = i_4;
                                            let _e1488 = headlights.beams[_e1485];
                                            origin = _e1488.origin_range.xyz;
                                            let _e1492 = i_4;
                                            let _e1495 = headlights.beams[_e1492];
                                            range = _e1495.origin_range.w;
                                            let _e1499 = v_position_1;
                                            let _e1500 = origin;
                                            to_p = (_e1499 - _e1500);
                                            let _e1503 = to_p;
                                            let _e1504 = to_p;
                                            d2_ = dot(_e1503, _e1504);
                                            let _e1507 = d2_;
                                            let _e1508 = range;
                                            let _e1509 = range;
                                            let _e1512 = d2_;
                                            if ((_e1507 >= (_e1508 * _e1509)) || (_e1512 < 0.04f)) {
                                                continue;
                                            }
                                            let _e1516 = i_4;
                                            let _e1519 = headlights.beams[_e1516];
                                            bdir = _e1519.dir_power.xyz;
                                            let _e1523 = to_p;
                                            let _e1524 = bdir;
                                            if (dot(_e1523, _e1524) <= 0.15f) {
                                                continue;
                                            }
                                            let _e1528 = i_4;
                                            let _e1531 = headlights.beams[_e1528];
                                            let _e1533 = v_position_1;
                                            c_10 = (_e1531.proj * vec4<f32>(_e1533.x, _e1533.y, _e1533.z, 1f));
                                            let _e1541 = c_10;
                                            if (_e1541.w <= 0.05f) {
                                                continue;
                                            }
                                            let _e1545 = c_10;
                                            let _e1547 = c_10;
                                            buv = (((_e1545.xy / vec2(_e1547.w)) * 0.5f) + vec2(0.5f));
                                            let _e1557 = buv;
                                            let _e1561 = buv;
                                            let _e1566 = buv;
                                            let _e1571 = buv;
                                            if ((((_e1557.x <= 0f) || (_e1561.x >= 1f)) || (_e1566.y <= 0f)) || (_e1571.y >= 1f)) {
                                                continue;
                                            }
                                            let _e1576 = buv;
                                            let _e1577 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e1576);
                                            ck = _e1577;
                                            let _e1579 = ck;
                                            let _e1581 = ck;
                                            let _e1584 = ck;
                                            let _e1587 = ck;
                                            pattern = (max(max(_e1579.x, _e1581.y), _e1584.z) * max(_e1587.w, 0.25f));
                                            let _e1593 = d2_;
                                            dist = sqrt(_e1593);
                                            let _e1597 = dist;
                                            let _e1598 = range;
                                            att = pow(clamp((1f - (_e1597 / _e1598)), 0f, 1f), 1.35f);
                                            let _e1609 = buv;
                                            let _e1615 = buv;
                                            let _e1622 = buv;
                                            let _e1629 = buv;
                                            edge = (((smoothstep(0f, 0.08f, _e1609.x) * (1f - smoothstep(0.92f, 1f, _e1615.x))) * smoothstep(0f, 0.08f, _e1622.y)) * (1f - smoothstep(0.92f, 1f, _e1629.y)));
                                            let _e1635 = to_p;
                                            let _e1637 = dist;
                                            l_w = vec3<f32>((-(_e1635) / vec3(_e1637)));
                                            let _e1642 = nw;
                                            let _e1643 = l_w;
                                            nl_hl = max(dot(_e1642, _e1643), 0f);
                                            let _e1651 = n_geom;
                                            let _e1652 = l_w;
                                            let _e1657 = nl_hl;
                                            facing = (smoothstep(-0.05f, 0.02f, dot(_e1651, _e1652)) * mix(0.28f, 1f, _e1657));
                                            let _e1661 = view;
                                            let _e1662 = l_w;
                                            h_hl = normalize((_e1661 + _e1662));
                                            let _e1666 = nw;
                                            let _e1667 = h_hl;
                                            spec_hl = (pow(max(dot(_e1666, _e1667), 0f), 48f) * 0.65f);
                                            let _e1676 = i_4;
                                            let _e1679 = headlights.beams[_e1676];
                                            let _e1682 = pattern;
                                            let _e1683 = att;
                                            let _e1685 = edge;
                                            let _e1687 = i_4;
                                            let _e1690 = headlights.beams[_e1687];
                                            beam_c = (_e1679.color.xyz * (((_e1682 * _e1683) * _e1685) * _e1690.dir_power.w));
                                            let _e1696 = hl_w_sum;
                                            let _e1697 = beam_c;
                                            let _e1702 = facing;
                                            let _e1704 = spec_hl;
                                            let _e1708 = fresnel;
                                            hl_w_sum = (_e1696 + (_e1697 * ((vec3<f32>(0.08f, 0.14f, 0.15f) * _e1702) + (vec3(_e1704) * (0.35f + (0.65f * _e1708))))));
                                        }
                                        continuing {
                                            let _e1482 = i_4;
                                            i_4 = (_e1482 + 1i);
                                        }
                                    }
                                    let _e1715 = w_col;
                                    let _e1716 = hl_w_sum;
                                    let _e1717 = hl_night_w;
                                    w_col = (_e1715 + (_e1716 * _e1717));
                                }
                            }
                            let _e1720 = w_col;
                            let _e1721 = draw;
                            w_col = (_e1720 * _e1721.up.w);
                            let _e1725 = w_col;
                            let _e1726 = v_position_1;
                            let _e1727 = up_10;
                            let _e1728 = sun_8;
                            let _e1729 = apply_haze(_e1725, _e1726, _e1727, _e1728);
                            w_col = _e1729;
                            let _e1730 = w_col;
                            let _e1731 = out_rgb(_e1730);
                            w_enc = _e1731;
                            let _e1733 = has_authored_flow_uv;
                            let _e1735 = v_colour_1;
                            let _e1740 = v_colour_1;
                            let _e1745 = v_colour_1;
                            let _e1750 = v_colour_1;
                            is_fallback_water = ((((!(_e1733) && (_e1735.x > 0.995f)) && (_e1740.y > 0.995f)) && (_e1745.z > 0.995f)) && (_e1750.w > 0.995f));
                            let _e1756 = is_fallback_water;
                            if _e1756 {
                                local_28 = 0.72f;
                            } else {
                                let _e1758 = v_colour_1;
                                local_28 = clamp(_e1758.y, 0f, 1f);
                            }
                            let _e1764 = local_28;
                            base_opac = _e1764;
                            let _e1766 = base_opac;
                            let _e1768 = fresnel;
                            wa = clamp(mix(_e1766, 1f, _e1768), 0f, 1f);
                            let _e1774 = blend_2;
                            let _e1776 = wa;
                            if ((_e1774 == kAlpha) && (_e1776 < 0.004f)) {
                                discard;
                            }
                            let _e1780 = blend_2;
                            if (_e1780 == kAlpha) {
                                let _e1782 = w_enc;
                                let _e1783 = wa;
                                let _e1784 = (_e1782 * _e1783);
                                let _e1785 = wa;
                                local_29 = vec4<f32>(_e1784.x, _e1784.y, _e1784.z, _e1785);
                            } else {
                                let _e1790 = w_enc;
                                local_29 = vec4<f32>(_e1790.x, _e1790.y, _e1790.z, 1f);
                            }
                            let _e1797 = local_29;
                            out_color = _e1797;
                            return;
                        }
                    } else {
                        {
                            let _e1815 = v_uv0_1;
                            let _e1816 = draw;
                            uv_b_saved = (_e1815 * _e1816.tint.zw);
                            let _e1832 = flags;
                            if ((_e1832 & kFlagTextured) != 0u) {
                                {
                                    let _e1843 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e1843.shadow_bias.z > 0.5f));
                                    let _e1850 = hex_global;
                                    let _e1851 = flags;
                                    let _e1859 = flags;
                                    if ((_e1850 && ((_e1851 & 12u) != 0u)) && ((_e1859 & 1048608u) == 0u)) {
                                        {
                                            let _e1869 = n_geom;
                                            let _e1870 = up_10;
                                            ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e1869, _e1870)));
                                            let _e1878 = eye_dist;
                                            dist_w = (1f - smoothstep(180f, 220f, f32(_e1878)));
                                            let _e1883 = ny_w;
                                            let _e1884 = dist_w;
                                            hex_blend = (_e1883 * _e1884);
                                        }
                                    }
                                    let _e1886 = hex_blend;
                                    use_hex = (_e1886 > 0.001f);
                                    let _e1889 = v_uv0_1;
                                    let _e1890 = draw;
                                    uv_a = (_e1889 * _e1890.tint.xy);
                                    let _e1895 = hex_global;
                                    if _e1895 {
                                        {
                                            let _e1896 = uv0_dx_quad;
                                            let _e1897 = draw;
                                            uv_a_dx = (_e1896 * _e1897.tint.xy);
                                            let _e1902 = uv0_dy_quad;
                                            let _e1903 = draw;
                                            uv_a_dy = (_e1902 * _e1903.tint.xy);
                                            let _e1908 = use_hex;
                                            if _e1908 {
                                                {
                                                    loop {
                                                        {
                                                            let _e1910 = uv_a;
                                                            let _e1913 = hex_tile_setup(_e1910, (&_bw));
                                                            hex_a = _e1913;
                                                            let _e1914 = hex_a;
                                                            let _e1916 = hex_a;
                                                            let _e1918 = uv_a_dx;
                                                            let _e1919 = hex_rot_v(_e1916.cs1_, _e1918);
                                                            let _e1920 = hex_a;
                                                            let _e1922 = uv_a_dy;
                                                            let _e1923 = hex_rot_v(_e1920.cs1_, _e1922);
                                                            let _e1924 = textureSampleGrad(albedo_tex, albedo_smp, _e1914.uv1_, _e1919, _e1923);
                                                            _c1_ = _e1924;
                                                            let _e1926 = hex_a;
                                                            let _e1928 = hex_a;
                                                            let _e1930 = uv_a_dx;
                                                            let _e1931 = hex_rot_v(_e1928.cs2_, _e1930);
                                                            let _e1932 = hex_a;
                                                            let _e1934 = uv_a_dy;
                                                            let _e1935 = hex_rot_v(_e1932.cs2_, _e1934);
                                                            let _e1936 = textureSampleGrad(albedo_tex, albedo_smp, _e1926.uv2_, _e1931, _e1935);
                                                            _c2_ = _e1936;
                                                            let _e1938 = hex_a;
                                                            let _e1940 = hex_a;
                                                            let _e1942 = uv_a_dx;
                                                            let _e1943 = hex_rot_v(_e1940.cs3_, _e1942);
                                                            let _e1944 = hex_a;
                                                            let _e1946 = uv_a_dy;
                                                            let _e1947 = hex_rot_v(_e1944.cs3_, _e1946);
                                                            let _e1948 = textureSampleGrad(albedo_tex, albedo_smp, _e1938.uv3_, _e1943, _e1947);
                                                            _c3_ = _e1948;
                                                            let _e1950 = _c1_;
                                                            let _e1951 = _c2_;
                                                            let _e1952 = _c3_;
                                                            let _e1953 = _bw;
                                                            let _e1954 = hex_tile_weights(_e1950, _e1951, _e1952, _e1953);
                                                            hex_w_a = _e1954;
                                                            let _e1955 = _c1_;
                                                            let _e1956 = hex_w_a;
                                                            let _e1959 = _c2_;
                                                            let _e1960 = hex_w_a;
                                                            let _e1964 = _c3_;
                                                            let _e1965 = hex_w_a;
                                                            t = (((_e1955 * _e1956.x) + (_e1959 * _e1960.y)) + (_e1964 * _e1965.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e1971 = hex_blend;
                                                    if (_e1971 < 0.999f) {
                                                        {
                                                            let _e1974 = uv_a;
                                                            let _e1975 = uv_a_dx;
                                                            let _e1976 = uv_a_dy;
                                                            let _e1977 = textureSampleGrad(albedo_tex, albedo_smp, _e1974, _e1975, _e1976);
                                                            let _e1978 = t;
                                                            let _e1979 = hex_blend;
                                                            t = mix(_e1977, _e1978, vec4(_e1979));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e1982 = uv_a;
                                                    let _e1983 = uv_a_dx;
                                                    let _e1984 = uv_a_dy;
                                                    let _e1985 = textureSampleGrad(albedo_tex, albedo_smp, _e1982, _e1983, _e1984);
                                                    t = _e1985;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e1986 = uv_a;
                                            let _e1987 = textureSample(albedo_tex, albedo_smp, _e1986);
                                            t = _e1987;
                                        }
                                    }
                                    let _e1990 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e1990 & 12u) != 0u)) {
                                        {
                                            let _e1998 = v_uv0_1;
                                            let _e1999 = draw;
                                            uv_b = (_e1998 * _e1999.tint.zw);
                                            let _e2004 = uv_b;
                                            uv_b_saved = _e2004;
                                            let _e2006 = hex_global;
                                            if _e2006 {
                                                {
                                                    let _e2007 = uv0_dx_quad;
                                                    let _e2008 = draw;
                                                    uv_b_dx = (_e2007 * _e2008.tint.zw);
                                                    let _e2013 = uv0_dy_quad;
                                                    let _e2014 = draw;
                                                    uv_b_dy = (_e2013 * _e2014.tint.zw);
                                                    let _e2019 = use_hex;
                                                    if _e2019 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2021 = uv_b;
                                                                    let _e2024 = hex_tile_setup(_e2021, (&_bw_1));
                                                                    hex_b = _e2024;
                                                                    let _e2025 = hex_b;
                                                                    let _e2027 = hex_b;
                                                                    let _e2029 = uv_b_dx;
                                                                    let _e2030 = hex_rot_v(_e2027.cs1_, _e2029);
                                                                    let _e2031 = hex_b;
                                                                    let _e2033 = uv_b_dy;
                                                                    let _e2034 = hex_rot_v(_e2031.cs1_, _e2033);
                                                                    let _e2035 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2025.uv1_, _e2030, _e2034);
                                                                    _c1_1 = _e2035;
                                                                    let _e2037 = hex_b;
                                                                    let _e2039 = hex_b;
                                                                    let _e2041 = uv_b_dx;
                                                                    let _e2042 = hex_rot_v(_e2039.cs2_, _e2041);
                                                                    let _e2043 = hex_b;
                                                                    let _e2045 = uv_b_dy;
                                                                    let _e2046 = hex_rot_v(_e2043.cs2_, _e2045);
                                                                    let _e2047 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2037.uv2_, _e2042, _e2046);
                                                                    _c2_1 = _e2047;
                                                                    let _e2049 = hex_b;
                                                                    let _e2051 = hex_b;
                                                                    let _e2053 = uv_b_dx;
                                                                    let _e2054 = hex_rot_v(_e2051.cs3_, _e2053);
                                                                    let _e2055 = hex_b;
                                                                    let _e2057 = uv_b_dy;
                                                                    let _e2058 = hex_rot_v(_e2055.cs3_, _e2057);
                                                                    let _e2059 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2049.uv3_, _e2054, _e2058);
                                                                    _c3_1 = _e2059;
                                                                    let _e2061 = _c1_1;
                                                                    let _e2062 = _c2_1;
                                                                    let _e2063 = _c3_1;
                                                                    let _e2064 = _bw_1;
                                                                    let _e2065 = hex_tile_weights(_e2061, _e2062, _e2063, _e2064);
                                                                    hex_w_b = _e2065;
                                                                    let _e2066 = _c1_1;
                                                                    let _e2067 = hex_w_b;
                                                                    let _e2070 = _c2_1;
                                                                    let _e2071 = hex_w_b;
                                                                    let _e2075 = _c3_1;
                                                                    let _e2076 = hex_w_b;
                                                                    b = (((_e2066 * _e2067.x) + (_e2070 * _e2071.y)) + (_e2075 * _e2076.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                            let _e2082 = hex_blend;
                                                            if (_e2082 < 0.999f) {
                                                                {
                                                                    let _e2085 = uv_b;
                                                                    let _e2086 = uv_b_dx;
                                                                    let _e2087 = uv_b_dy;
                                                                    let _e2088 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2085, _e2086, _e2087);
                                                                    let _e2089 = b;
                                                                    let _e2090 = hex_blend;
                                                                    b = mix(_e2088, _e2089, vec4(_e2090));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2093 = uv_b;
                                                            let _e2094 = uv_b_dx;
                                                            let _e2095 = uv_b_dy;
                                                            let _e2096 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2093, _e2094, _e2095);
                                                            b = _e2096;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2097 = uv_b;
                                                    let _e2098 = textureSample(layer_b_tex, layer_b_smp, _e2097);
                                                    b = _e2098;
                                                }
                                            }
                                            let _e2099 = flags;
                                            if ((_e2099 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2103 = v_uv1_1;
                                                    let _e2104 = textureSample(splat_map_tex, splat_map_smp, _e2103);
                                                    sp = _e2104;
                                                    let _e2106 = sp;
                                                    layer_b_w = clamp(_e2106.x, 0f, 1f);
                                                    let _e2111 = t;
                                                    let _e2112 = b;
                                                    let _e2113 = layer_b_w;
                                                    t = mix(_e2111, _e2112, vec4(_e2113));
                                                    let _e2116 = flags;
                                                    if ((_e2116 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2120 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2120.params.w));
                                                            let _e2126 = tc;
                                                            if (abs(_e2126.x) < 0.0001f) {
                                                                let _e2132 = draw;
                                                                tc.x = _e2132.tint.z;
                                                            }
                                                            let _e2135 = tc;
                                                            if (abs(_e2135.y) < 0.0001f) {
                                                                let _e2141 = draw;
                                                                tc.y = _e2141.tint.w;
                                                            }
                                                            let _e2144 = v_uv0_1;
                                                            let _e2145 = tc;
                                                            uv_c = (_e2144 * _e2145);
                                                            let _e2149 = hex_global;
                                                            if _e2149 {
                                                                {
                                                                    let _e2150 = uv0_dx_quad;
                                                                    let _e2151 = tc;
                                                                    uv_c_dx = (_e2150 * _e2151);
                                                                    let _e2154 = uv0_dy_quad;
                                                                    let _e2155 = tc;
                                                                    uv_c_dy = (_e2154 * _e2155);
                                                                    let _e2158 = use_hex;
                                                                    if _e2158 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2162 = uv_c;
                                                                                            let _e2165 = hex_tile_setup(_e2162, (&_bw_2));
                                                                                            _hs = _e2165;
                                                                                            let _e2166 = _hs;
                                                                                            let _e2168 = _hs;
                                                                                            let _e2170 = uv_c_dx;
                                                                                            let _e2171 = hex_rot_v(_e2168.cs1_, _e2170);
                                                                                            let _e2172 = _hs;
                                                                                            let _e2174 = uv_c_dy;
                                                                                            let _e2175 = hex_rot_v(_e2172.cs1_, _e2174);
                                                                                            let _e2176 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2166.uv1_, _e2171, _e2175);
                                                                                            _c1_2 = _e2176;
                                                                                            let _e2178 = _hs;
                                                                                            let _e2180 = _hs;
                                                                                            let _e2182 = uv_c_dx;
                                                                                            let _e2183 = hex_rot_v(_e2180.cs2_, _e2182);
                                                                                            let _e2184 = _hs;
                                                                                            let _e2186 = uv_c_dy;
                                                                                            let _e2187 = hex_rot_v(_e2184.cs2_, _e2186);
                                                                                            let _e2188 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2178.uv2_, _e2183, _e2187);
                                                                                            _c2_2 = _e2188;
                                                                                            let _e2190 = _hs;
                                                                                            let _e2192 = _hs;
                                                                                            let _e2194 = uv_c_dx;
                                                                                            let _e2195 = hex_rot_v(_e2192.cs3_, _e2194);
                                                                                            let _e2196 = _hs;
                                                                                            let _e2198 = uv_c_dy;
                                                                                            let _e2199 = hex_rot_v(_e2196.cs3_, _e2198);
                                                                                            let _e2200 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2190.uv3_, _e2195, _e2199);
                                                                                            _c3_2 = _e2200;
                                                                                            let _e2202 = _c1_2;
                                                                                            let _e2203 = _c2_2;
                                                                                            let _e2204 = _c3_2;
                                                                                            let _e2205 = _bw_2;
                                                                                            let _e2206 = hex_tile_weights(_e2202, _e2203, _e2204, _e2205);
                                                                                            _hw = _e2206;
                                                                                            let _e2207 = _c1_2;
                                                                                            let _e2208 = _hw;
                                                                                            let _e2211 = _c2_2;
                                                                                            let _e2212 = _hw;
                                                                                            let _e2216 = _c3_2;
                                                                                            let _e2217 = _hw;
                                                                                            c_11 = (((_e2207 * _e2208.x) + (_e2211 * _e2212.y)) + (_e2216 * _e2217.z));
                                                                                        }
                                                                                        if true {
                                                                                            break;
                                                                                        }
                                                                                    }
                                                                                }
                                                                                if true {
                                                                                    break;
                                                                                }
                                                                            }
                                                                            let _e2225 = hex_blend;
                                                                            if (_e2225 < 0.999f) {
                                                                                {
                                                                                    let _e2228 = uv_c;
                                                                                    let _e2229 = uv_c_dx;
                                                                                    let _e2230 = uv_c_dy;
                                                                                    let _e2231 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2228, _e2229, _e2230);
                                                                                    let _e2232 = c_11;
                                                                                    let _e2233 = hex_blend;
                                                                                    c_11 = mix(_e2231, _e2232, vec4(_e2233));
                                                                                }
                                                                            }
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2236 = uv_c;
                                                                            let _e2237 = uv_c_dx;
                                                                            let _e2238 = uv_c_dy;
                                                                            let _e2239 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2236, _e2237, _e2238);
                                                                            c_11 = _e2239;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2240 = uv_c;
                                                                    let _e2241 = textureSample(layer_c_tex, layer_c_smp, _e2240);
                                                                    c_11 = _e2241;
                                                                }
                                                            }
                                                            let _e2242 = sp;
                                                            let _e2244 = c_11;
                                                            wc = clamp((_e2242.y * _e2244.w), 0f, 1f);
                                                            let _e2251 = wc;
                                                            layer_c_w = _e2251;
                                                            let _e2252 = t;
                                                            let _e2253 = c_11;
                                                            let _e2254 = wc;
                                                            t = mix(_e2252, _e2253, vec4(_e2254));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2261 = eye_dist;
                                                    let _e2266 = flags;
                                                    let _e2271 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2261 < 50f))) && ((_e2266 & kFlagRoad) != 0u)) && ((_e2271 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2276 = v_uv0_1;
                                                            let _e2279 = textureSample(splat_map_tex, splat_map_smp, (_e2276 * 0.5f));
                                                            road_noise_luma = dot(_e2279.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2286 = road_noise_luma;
                                                            noise_edge = ((_e2286 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2291 = v_colour_1;
                                                    raw_b = clamp(_e2291.x, 0f, 1f);
                                                    let _e2299 = raw_b;
                                                    let _e2304 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2299) * (1f - smoothstep(0.88f, 1f, _e2304)));
                                                    let _e2309 = raw_b;
                                                    let _e2310 = noise_edge;
                                                    let _e2311 = edge_mask_b;
                                                    layer_b_w = clamp((_e2309 + (_e2310 * _e2311)), 0f, 1f);
                                                    let _e2317 = t;
                                                    let _e2318 = b;
                                                    let _e2319 = layer_b_w;
                                                    t = mix(_e2317, _e2318, vec4(_e2319));
                                                    let _e2322 = flags;
                                                    let _e2326 = flags;
                                                    if (((_e2322 & kFlagRoad) != 0u) && ((_e2326 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2331 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2331.params.w));
                                                            let _e2337 = tc_1;
                                                            if (abs(_e2337.x) < 0.0001f) {
                                                                let _e2343 = draw;
                                                                tc_1.x = _e2343.tint.z;
                                                            }
                                                            let _e2346 = tc_1;
                                                            if (abs(_e2346.y) < 0.0001f) {
                                                                let _e2352 = draw;
                                                                tc_1.y = _e2352.tint.w;
                                                            }
                                                            let _e2355 = v_uv0_1;
                                                            let _e2356 = tc_1;
                                                            let _e2358 = textureSample(layer_c_tex, layer_c_smp, (_e2355 * _e2356));
                                                            c_12 = _e2358;
                                                            let _e2360 = v_colour_1;
                                                            raw_c = clamp(_e2360.y, 0f, 1f);
                                                            let _e2368 = raw_c;
                                                            let _e2373 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2368) * (1f - smoothstep(0.88f, 1f, _e2373)));
                                                            let _e2378 = raw_c;
                                                            let _e2379 = noise_edge;
                                                            let _e2380 = edge_mask_c;
                                                            layer_c_w = clamp((_e2378 + (_e2379 * _e2380)), 0f, 1f);
                                                            let _e2386 = t;
                                                            let _e2387 = c_12;
                                                            let _e2388 = layer_c_w;
                                                            t = mix(_e2386, _e2387, vec4(_e2388));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2395 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2395 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2400 = flags;
                                            let _e2405 = eye_dist;
                                            if (((_e2400 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2405 < 50f))) {
                                                {
                                                    let _e2410 = road_noise_luma;
                                                    if (_e2410 >= 0f) {
                                                        let _e2413 = road_noise_luma;
                                                        local_30 = _e2413;
                                                    } else {
                                                        let _e2414 = v_uv0_1;
                                                        let _e2417 = textureSample(splat_map_tex, splat_map_smp, (_e2414 * 0.5f));
                                                        local_30 = dot(_e2417.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2425 = local_30;
                                                    rn_spec = _e2425;
                                                    let _e2427 = road_spec_mod;
                                                    let _e2430 = rn_spec;
                                                    road_spec_mod = (_e2427 * mix(0.88f, 1.12f, _e2430));
                                                }
                                            }
                                            let _e2433 = flags;
                                            let _e2438 = eye_dist;
                                            if (((_e2433 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2438 < 85f))) {
                                                {
                                                    let _e2443 = v_uv1_1;
                                                    let _e2444 = textureSample(spec_map_tex, spec_map_smp, _e2443);
                                                    r_mod = _e2444.xyz;
                                                    let _e2447 = t;
                                                    let _e2449 = t;
                                                    let _e2455 = r_mod;
                                                    let _e2462 = (_e2449.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2455), vec3(0.75f), vec3(1.22f)));
                                                    t.x = _e2462.x;
                                                    t.y = _e2462.y;
                                                    t.z = _e2462.z;
                                                    let _e2469 = road_spec_mod;
                                                    let _e2472 = r_mod;
                                                    road_spec_mod = (_e2469 * mix(0.86f, 1.14f, dot(_e2472, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                let _e2478 = flags;
                                if ((_e2478 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2482 = v_colour_1;
                                        let _e2487 = draw;
                                        let _e2490 = (pow(_e2482.xyz, vec3(2.2f)) * _e2487.tint.xyz);
                                        let _e2491 = v_colour_1;
                                        t = vec4<f32>(_e2490.x, _e2490.y, _e2490.z, _e2491.w);
                                    }
                                } else {
                                    {
                                        let _e2497 = draw;
                                        let _e2499 = _e2497.tint.xyz;
                                        t = vec4<f32>(_e2499.x, _e2499.y, _e2499.z, 1f);
                                    }
                                }
                            }
                            let _e2507 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2507 == kAdditive)) {
                                {
                                    let _e2510 = t;
                                    add_col = _e2510;
                                    let _e2512 = flags;
                                    let _e2516 = flags;
                                    let _e2521 = flags;
                                    if ((((_e2512 & kFlagTextured) != 0u) && ((_e2516 & kFlagVertexBlend) != 0u)) && ((_e2521 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2526 = frame;
                                            t_sec_1 = _e2526.env_basis_x.w;
                                            let _e2530 = v_uv0_1;
                                            let _e2531 = draw;
                                            base_uv = (_e2530 * _e2531.tint.xy);
                                            let _e2536 = base_uv;
                                            let _e2538 = t_sec_1;
                                            let _e2544 = textureSample(albedo_tex, albedo_smp, (_e2536 + vec2<f32>(0f, (-(_e2538) * 0.78f))));
                                            f1_ = _e2544;
                                            let _e2546 = base_uv;
                                            let _e2552 = t_sec_1;
                                            let _e2558 = textureSample(albedo_tex, albedo_smp, ((_e2546 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2552) * 1.24f))));
                                            f2_ = _e2558;
                                            let _e2560 = f1_;
                                            let _e2562 = f2_;
                                            let _e2566 = mix(_e2560.xyz, _e2562.xyz, vec3(0.42f));
                                            let _e2567 = f1_;
                                            let _e2569 = f2_;
                                            add_col = vec4<f32>(_e2566.x, _e2566.y, _e2566.z, clamp(max(_e2567.w, (_e2569.w * 0.85f)), 0f, 1f));
                                            let _e2581 = v_uv0_1;
                                            let _e2582 = draw;
                                            let _e2587 = t_sec_1;
                                            let _e2593 = textureSample(layer_b_tex, layer_b_smp, ((_e2581 * _e2582.tint.zw) + vec2<f32>(0f, (-(_e2587) * 0.45f))));
                                            op = _e2593;
                                            let _e2596 = add_col;
                                            let _e2598 = op;
                                            if (_e2598.w < 0.99f) {
                                                let _e2602 = op;
                                                local_31 = _e2602.w;
                                            } else {
                                                let _e2604 = op;
                                                local_31 = dot(_e2604.xyz, vec3(0.3333f));
                                            }
                                            let _e2610 = local_31;
                                            add_col.w = (_e2596.w * clamp(_e2610, 0f, 1f));
                                            let _e2618 = up_10;
                                            let _e2619 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2618, _e2619));
                                            let _e2623 = sky_col;
                                            let _e2626 = sun_col;
                                            let _e2628 = sun_above_a;
                                            foam_lit = ((_e2623 * 0.78f) + (_e2626 * (0.48f * _e2628)));
                                            let _e2633 = add_col;
                                            let _e2635 = add_col;
                                            let _e2637 = foam_lit;
                                            let _e2643 = (_e2635.xyz * clamp(_e2637, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2643.x;
                                            add_col.y = _e2643.y;
                                            add_col.z = _e2643.z;
                                        }
                                    }
                                    let _e2650 = add_col;
                                    let _e2652 = add_col;
                                    let _e2655 = v_colour_1;
                                    let _e2658 = draw;
                                    let _e2662 = v_position_1;
                                    let _e2663 = up_10;
                                    let _e2664 = haze_transmittance(_e2662, _e2663);
                                    add_lin = ((((_e2650.xyz * _e2652.w) * _e2655.w) * _e2658.up.w) * _e2664);
                                    let _e2667 = add_lin;
                                    let _e2668 = out_rgb(_e2667);
                                    out_color = vec4<f32>(_e2668.x, _e2668.y, _e2668.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2679 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2679 == kCoverage)) {
                                        {
                                            let _e2682 = t;
                                            let _e2684 = fwidth(_e2682.w);
                                            a_fw = clamp(max(_e2684, 0.0001f), 0.015f, 0.16f);
                                            let _e2691 = t;
                                            if (_e2691.w >= 0.85f) {
                                                local_32 = 1f;
                                            } else {
                                                let _e2696 = t;
                                                let _e2700 = a_fw;
                                                local_32 = clamp((((_e2696.w - 0.42f) / _e2700) + 0.5f), 0f, 1f);
                                            }
                                            let _e2708 = local_32;
                                            a2c_alpha = _e2708;
                                            let _e2709 = flags;
                                            let _e2713 = t;
                                            let _e2718 = a2c_alpha;
                                            if ((((_e2709 & kFlagAlphaTest) != 0u) && (_e2713.w < 0.42f)) || (_e2718 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e2722 = flags;
                                    if ((_e2722 & kFlagBillboard) != 0u) {
                                        let _e2726 = t;
                                        let _e2728 = t;
                                        let _e2731 = v_colour_1;
                                        let _e2740 = (_e2728.xyz * (1.85f * pow(max(_e2731.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e2740.x;
                                        t.y = _e2740.y;
                                        t.z = _e2740.z;
                                    }
                                    let _e2747 = n_geom;
                                    n_14 = _e2747;
                                    let _e2754 = flags;
                                    let _e2759 = flags;
                                    let _e2764 = flags;
                                    let _e2772 = flags;
                                    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e2754 & kFlagNormalMap) != 0u)) && ((_e2759 & kFlagBillboard) == 0u)) && ((_e2764 & 12u) != 0u)) && ((_e2772 & kFlagRoadModulate) == 0u)) {
                                        {
                                            let _e2777 = flags;
                                            let _e2784 = flags;
                                            explicit_norm_b = (((_e2777 & 1081344u) == 0u) && ((_e2784 & kFlagWaterNormalB) != 0u));
                                            let _e2790 = explicit_norm_b;
                                            if _e2790 {
                                                {
                                                    spec_slot_is_norm_b = true;
                                                }
                                            } else {
                                                let _e2792 = flags;
                                                if ((_e2792 & kFlagSpecMap) != 0u) {
                                                    {
                                                        let _e2799 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                        sp_avg = _e2799;
                                                        let _e2801 = sp_avg;
                                                        let _e2805 = sp_avg;
                                                        let _e2810 = sp_avg;
                                                        let _e2818 = sp_avg;
                                                        if ((((_e2801.z < 0.001f) && (_e2805.w > 0.995f)) && (abs((_e2810.x - 0.5f)) < 0.2f)) && (abs((_e2818.y - 0.5f)) < 0.2f)) {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2828 = flags;
                                    let _e2833 = flags;
                                    let _e2838 = draw;
                                    if (((!(kEnvProbe) && ((_e2828 & kFlagNormalMap) != 0u)) && ((_e2833 & kFlagBillboard) == 0u)) && (_e2838.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e2844 = flags;
                                                if ((_e2844 & kFlagRoad) != 0u) {
                                                    local_33 = 55f;
                                                } else {
                                                    local_33 = 45f;
                                                }
                                                let _e2851 = local_33;
                                                local_35 = _e2851;
                                            } else {
                                                let _e2852 = flags;
                                                if ((_e2852 & kFlagRoad) != 0u) {
                                                    local_34 = 95f;
                                                } else {
                                                    local_34 = 75f;
                                                }
                                                let _e2859 = local_34;
                                                local_35 = _e2859;
                                            }
                                            let _e2861 = local_35;
                                            nm_near = _e2861;
                                            if kMobileFast {
                                                let _e2863 = flags;
                                                if ((_e2863 & kFlagRoad) != 0u) {
                                                    local_36 = 95f;
                                                } else {
                                                    local_36 = 80f;
                                                }
                                                let _e2870 = local_36;
                                                local_38 = _e2870;
                                            } else {
                                                let _e2871 = flags;
                                                if ((_e2871 & kFlagRoad) != 0u) {
                                                    local_37 = 165f;
                                                } else {
                                                    local_37 = 130f;
                                                }
                                                let _e2878 = local_37;
                                                local_38 = _e2878;
                                            }
                                            let _e2880 = local_38;
                                            nm_far = _e2880;
                                            let _e2883 = nm_near;
                                            let _e2884 = nm_far;
                                            let _e2885 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e2883, _e2884, _e2885));
                                            let _e2889 = fade_nm;
                                            if (_e2889 > 0.001f) {
                                                {
                                                    let _e2897 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e2897.shadow_bias.z > 0.5f));
                                                    let _e2904 = v_uv0_1;
                                                    let _e2905 = draw;
                                                    nm_uv = (_e2904 * _e2905.tint.xy);
                                                    let _e2910 = uv0_dx_quad;
                                                    let _e2911 = draw;
                                                    nm_dx = (_e2910 * _e2911.tint.xy);
                                                    let _e2916 = uv0_dy_quad;
                                                    let _e2917 = draw;
                                                    nm_dy = (_e2916 * _e2917.tint.xy);
                                                    let _e2923 = hex_global_nm;
                                                    if _e2923 {
                                                        {
                                                            let _e2924 = use_hex;
                                                            if _e2924 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e2925 = hex_a;
                                                                            let _e2927 = hex_a;
                                                                            let _e2929 = hex_a;
                                                                            let _e2931 = nm_dx;
                                                                            let _e2932 = hex_rot_v(_e2929.cs1_, _e2931);
                                                                            let _e2933 = hex_a;
                                                                            let _e2935 = nm_dy;
                                                                            let _e2936 = hex_rot_v(_e2933.cs1_, _e2935);
                                                                            let _e2937 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2927.uv1_, _e2932, _e2936);
                                                                            let _e2944 = hex_rot_t(_e2925.cs1_, ((_e2937.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e2944;
                                                                            let _e2946 = hex_a;
                                                                            let _e2948 = hex_a;
                                                                            let _e2950 = hex_a;
                                                                            let _e2952 = nm_dx;
                                                                            let _e2953 = hex_rot_v(_e2950.cs2_, _e2952);
                                                                            let _e2954 = hex_a;
                                                                            let _e2956 = nm_dy;
                                                                            let _e2957 = hex_rot_v(_e2954.cs2_, _e2956);
                                                                            let _e2958 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2948.uv2_, _e2953, _e2957);
                                                                            let _e2965 = hex_rot_t(_e2946.cs2_, ((_e2958.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e2965;
                                                                            let _e2967 = hex_a;
                                                                            let _e2969 = hex_a;
                                                                            let _e2971 = hex_a;
                                                                            let _e2973 = nm_dx;
                                                                            let _e2974 = hex_rot_v(_e2971.cs3_, _e2973);
                                                                            let _e2975 = hex_a;
                                                                            let _e2977 = nm_dy;
                                                                            let _e2978 = hex_rot_v(_e2975.cs3_, _e2977);
                                                                            let _e2979 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2969.uv3_, _e2974, _e2978);
                                                                            let _e2986 = hex_rot_t(_e2967.cs3_, ((_e2979.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e2986;
                                                                            let _e2988 = _n1_;
                                                                            let _e2989 = hex_w_a;
                                                                            let _e2992 = _n2_;
                                                                            let _e2993 = hex_w_a;
                                                                            let _e2997 = _n3_;
                                                                            let _e2998 = hex_w_a;
                                                                            nm_dxy = (((_e2988 * _e2989.x) + (_e2992 * _e2993.y)) + (_e2997 * _e2998.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3004 = hex_blend;
                                                                    if (_e3004 < 0.999f) {
                                                                        {
                                                                            let _e3007 = nm_uv;
                                                                            let _e3008 = nm_dx;
                                                                            let _e3009 = nm_dy;
                                                                            let _e3010 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3007, _e3008, _e3009);
                                                                            let _e3017 = nm_dxy;
                                                                            let _e3018 = hex_blend;
                                                                            nm_dxy = mix(((_e3010.xy * 2f) - vec2(1f)), _e3017, vec2(_e3018));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3021 = nm_uv;
                                                                    let _e3022 = nm_dx;
                                                                    let _e3023 = nm_dy;
                                                                    let _e3024 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3021, _e3022, _e3023);
                                                                    nm_dxy = ((_e3024.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3031 = nm_uv;
                                                            let _e3032 = nm_dx;
                                                            let _e3033 = nm_dy;
                                                            let _e3034 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3031, _e3032, _e3033);
                                                            nm_dxy = ((_e3034.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3041 = n_geom;
                                                    let _e3042 = dp1_quad;
                                                    let _e3043 = dp2_quad;
                                                    let _e3044 = nm_dx;
                                                    let _e3045 = nm_dy;
                                                    let _e3046 = nm_dxy;
                                                    let _e3047 = perturb_normal_dxy_dp_duv(_e3041, _e3042, _e3043, _e3044, _e3045, _e3046);
                                                    np = _e3047;
                                                    let _e3051 = spec_slot_is_norm_b;
                                                    let _e3052 = layer_b_w;
                                                    if (_e3051 && (_e3052 > 0.01f)) {
                                                        {
                                                            let _e3056 = uv0_dx_quad;
                                                            let _e3057 = draw;
                                                            sb_dx = (_e3056 * _e3057.tint.zw);
                                                            let _e3062 = uv0_dy_quad;
                                                            let _e3063 = draw;
                                                            sb_dy = (_e3062 * _e3063.tint.zw);
                                                            let _e3069 = hex_global_nm;
                                                            let _e3070 = use_hex;
                                                            if (_e3069 && _e3070) {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3072 = hex_b;
                                                                            let _e3074 = hex_b;
                                                                            let _e3076 = hex_b;
                                                                            let _e3078 = sb_dx;
                                                                            let _e3079 = hex_rot_v(_e3076.cs1_, _e3078);
                                                                            let _e3080 = hex_b;
                                                                            let _e3082 = sb_dy;
                                                                            let _e3083 = hex_rot_v(_e3080.cs1_, _e3082);
                                                                            let _e3084 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3074.uv1_, _e3079, _e3083);
                                                                            let _e3091 = hex_rot_t(_e3072.cs1_, ((_e3084.xy * 2f) - vec2(1f)));
                                                                            _n1_1 = _e3091;
                                                                            let _e3093 = hex_b;
                                                                            let _e3095 = hex_b;
                                                                            let _e3097 = hex_b;
                                                                            let _e3099 = sb_dx;
                                                                            let _e3100 = hex_rot_v(_e3097.cs2_, _e3099);
                                                                            let _e3101 = hex_b;
                                                                            let _e3103 = sb_dy;
                                                                            let _e3104 = hex_rot_v(_e3101.cs2_, _e3103);
                                                                            let _e3105 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3095.uv2_, _e3100, _e3104);
                                                                            let _e3112 = hex_rot_t(_e3093.cs2_, ((_e3105.xy * 2f) - vec2(1f)));
                                                                            _n2_1 = _e3112;
                                                                            let _e3114 = hex_b;
                                                                            let _e3116 = hex_b;
                                                                            let _e3118 = hex_b;
                                                                            let _e3120 = sb_dx;
                                                                            let _e3121 = hex_rot_v(_e3118.cs3_, _e3120);
                                                                            let _e3122 = hex_b;
                                                                            let _e3124 = sb_dy;
                                                                            let _e3125 = hex_rot_v(_e3122.cs3_, _e3124);
                                                                            let _e3126 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3116.uv3_, _e3121, _e3125);
                                                                            let _e3133 = hex_rot_t(_e3114.cs3_, ((_e3126.xy * 2f) - vec2(1f)));
                                                                            _n3_1 = _e3133;
                                                                            let _e3135 = _n1_1;
                                                                            let _e3136 = hex_w_b;
                                                                            let _e3139 = _n2_1;
                                                                            let _e3140 = hex_w_b;
                                                                            let _e3144 = _n3_1;
                                                                            let _e3145 = hex_w_b;
                                                                            nm_b_dxy = (((_e3135 * _e3136.x) + (_e3139 * _e3140.y)) + (_e3144 * _e3145.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3151 = hex_blend;
                                                                    if (_e3151 < 0.999f) {
                                                                        {
                                                                            let _e3154 = uv_b_saved;
                                                                            let _e3155 = sb_dx;
                                                                            let _e3156 = sb_dy;
                                                                            let _e3157 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3154, _e3155, _e3156);
                                                                            let _e3164 = nm_b_dxy;
                                                                            let _e3165 = hex_blend;
                                                                            nm_b_dxy = mix(((_e3157.xy * 2f) - vec2(1f)), _e3164, vec2(_e3165));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3168 = uv_b_saved;
                                                                    let _e3169 = sb_dx;
                                                                    let _e3170 = sb_dy;
                                                                    let _e3171 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3168, _e3169, _e3170);
                                                                    nm_b_dxy = ((_e3171.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                            let _e3178 = n_geom;
                                                            let _e3179 = dp1_quad;
                                                            let _e3180 = dp2_quad;
                                                            let _e3181 = sb_dx;
                                                            let _e3182 = sb_dy;
                                                            let _e3183 = nm_b_dxy;
                                                            let _e3184 = perturb_normal_dxy_dp_duv(_e3178, _e3179, _e3180, _e3181, _e3182, _e3183);
                                                            np_b = _e3184;
                                                            let _e3186 = np;
                                                            let _e3187 = np_b;
                                                            let _e3188 = layer_b_w;
                                                            np = normalize(mix(_e3186, _e3187, vec3(_e3188)));
                                                        }
                                                    }
                                                    let _e3192 = spec_slot_is_norm_b;
                                                    let _e3194 = flags;
                                                    let _e3199 = layer_b_w;
                                                    let _e3202 = layer_c_w;
                                                    if ((!(_e3192) && ((_e3194 & kFlagRoad) != 0u)) && ((_e3199 > 0.01f) || (_e3202 > 0.01f))) {
                                                        {
                                                            let _e3207 = nm_strength;
                                                            let _e3210 = layer_b_w;
                                                            let _e3214 = layer_c_w;
                                                            nm_strength = (_e3207 * (mix(1f, 0.58f, _e3210) * mix(1f, 0.45f, _e3214)));
                                                        }
                                                    }
                                                    let _e3218 = n_geom;
                                                    let _e3219 = np;
                                                    let _e3220 = fade_nm;
                                                    let _e3221 = nm_strength;
                                                    n_14 = normalize(mix(_e3218, _e3219, vec3((_e3220 * _e3221))));
                                                }
                                            }
                                        }
                                    }
                                    let _e3229 = flags;
                                    let _e3234 = spec_slot_is_norm_b;
                                    let _e3237 = flags;
                                    let _e3242 = flags;
                                    let _e3250 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3229 & kFlagSpecMap) != 0u)) && !(_e3234)) && ((_e3237 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3242 & 12u) != 0u)) && ((_e3250 & kFlagNormalMap) != 0u))));
                                    let _e3258 = has_real_spec;
                                    if _e3258 {
                                        {
                                            let _e3259 = v_uv0_1;
                                            let _e3260 = draw;
                                            sp_uv = (_e3259 * _e3260.tint.xy);
                                            let _e3265 = uv0_dx_quad;
                                            let _e3266 = draw;
                                            sp_dx = (_e3265 * _e3266.tint.xy);
                                            let _e3271 = uv0_dy_quad;
                                            let _e3272 = draw;
                                            sp_dy = (_e3271 * _e3272.tint.xy);
                                            let _e3280 = frame;
                                            let _e3286 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3280.shadow_bias.z > 0.5f)) && _e3286) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3288 = hex_a;
                                                            let _e3290 = hex_a;
                                                            let _e3292 = sp_dx;
                                                            let _e3293 = hex_rot_v(_e3290.cs1_, _e3292);
                                                            let _e3294 = hex_a;
                                                            let _e3296 = sp_dy;
                                                            let _e3297 = hex_rot_v(_e3294.cs1_, _e3296);
                                                            let _e3298 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3288.uv1_, _e3293, _e3297);
                                                            _s1_ = _e3298;
                                                            let _e3300 = hex_a;
                                                            let _e3302 = hex_a;
                                                            let _e3304 = sp_dx;
                                                            let _e3305 = hex_rot_v(_e3302.cs2_, _e3304);
                                                            let _e3306 = hex_a;
                                                            let _e3308 = sp_dy;
                                                            let _e3309 = hex_rot_v(_e3306.cs2_, _e3308);
                                                            let _e3310 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3300.uv2_, _e3305, _e3309);
                                                            _s2_ = _e3310;
                                                            let _e3312 = hex_a;
                                                            let _e3314 = hex_a;
                                                            let _e3316 = sp_dx;
                                                            let _e3317 = hex_rot_v(_e3314.cs3_, _e3316);
                                                            let _e3318 = hex_a;
                                                            let _e3320 = sp_dy;
                                                            let _e3321 = hex_rot_v(_e3318.cs3_, _e3320);
                                                            let _e3322 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3312.uv3_, _e3317, _e3321);
                                                            _s3_ = _e3322;
                                                            let _e3324 = _s1_;
                                                            let _e3325 = hex_w_a;
                                                            let _e3328 = _s2_;
                                                            let _e3329 = hex_w_a;
                                                            let _e3333 = _s3_;
                                                            let _e3334 = hex_w_a;
                                                            sp_sample = (((_e3324 * _e3325.x) + (_e3328 * _e3329.y)) + (_e3333 * _e3334.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e3340 = hex_blend;
                                                    if (_e3340 < 0.999f) {
                                                        {
                                                            let _e3343 = sp_uv;
                                                            let _e3344 = sp_dx;
                                                            let _e3345 = sp_dy;
                                                            let _e3346 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3343, _e3344, _e3345);
                                                            let _e3347 = sp_sample;
                                                            let _e3348 = hex_blend;
                                                            sp_sample = mix(_e3346, _e3347, vec4(_e3348));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3351 = sp_uv;
                                                    let _e3352 = sp_dx;
                                                    let _e3353 = sp_dy;
                                                    let _e3354 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3351, _e3352, _e3353);
                                                    sp_sample = _e3354;
                                                }
                                            }
                                            let _e3355 = sp_sample;
                                            spec_mask = dot(_e3355.xyz, vec3(0.3333f));
                                        }
                                    }
                                    let _e3366 = flags;
                                    if ((_e3366 & 1097776u) == 0u) {
                                        {
                                            let _e3379 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3379.params.w));
                                            let _e3385 = lmp;
                                            let _e3390 = lmp;
                                            if ((_e3385.y < -0.01f) && (_e3390.y >= -4.5f)) {
                                                {
                                                    let _e3396 = lmp;
                                                    refl_strength = -(_e3396.y);
                                                    let _e3399 = flags;
                                                    let _e3403 = lmp;
                                                    let _e3408 = lmp;
                                                    if ((((_e3399 & kFlagLightMap) != 0u) && (_e3403.x > 0.01f)) && (_e3408.x <= 6f)) {
                                                        let _e3413 = lmp;
                                                        lm_scale = _e3413.x;
                                                    }
                                                }
                                            } else {
                                                let _e3415 = flags;
                                                let _e3419 = lmp;
                                                let _e3424 = lmp;
                                                if ((((_e3415 & kFlagLightMap) != 0u) && (_e3419.x > 0.01f)) && (_e3424.x <= 6f)) {
                                                    {
                                                        let _e3429 = lmp;
                                                        lm_scale = _e3429.x;
                                                        let _e3431 = lmp;
                                                        let _e3435 = lmp;
                                                        if ((_e3431.y >= 0f) && (_e3435.y <= 0.5f)) {
                                                            let _e3440 = lmp;
                                                            ao_floor = _e3440.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3444 = flags;
                                    let _e3448 = flags;
                                    if (((_e3444 & kFlagAoMap) != 0u) && ((_e3448 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3453 = ao_floor;
                                            let _e3455 = ao_floor;
                                            let _e3457 = v_uv2_1;
                                            let _e3458 = textureSample(ao_map_tex, ao_map_smp, _e3457);
                                            ao = (_e3453 + ((1f - _e3455) * _e3458.y));
                                        }
                                    }
                                    let _e3462 = n_14;
                                    let _e3463 = sun_8;
                                    ndl = max(dot(_e3462, _e3463), 0f);
                                    let _e3470 = flags;
                                    is_bb_shadow = ((_e3470 & kFlagBillboard) != 0u);
                                    let _e3475 = shadow_scale;
                                    let _e3478 = is_bb_shadow;
                                    let _e3479 = ndl;
                                    if ((_e3475 > 0.001f) && (_e3478 || (_e3479 > 0f))) {
                                        {
                                            let _e3484 = v_position_1;
                                            let _e3485 = is_bb_shadow;
                                            if _e3485 {
                                                let _e3486 = up_10;
                                                local_39 = _e3486;
                                            } else {
                                                let _e3487 = n_geom;
                                                local_39 = _e3487;
                                            }
                                            let _e3489 = local_39;
                                            let _e3490 = is_bb_shadow;
                                            let _e3492 = blend_2;
                                            let _e3497 = blend_2;
                                            let _e3500 = is_bb_shadow;
                                            let _e3502 = eye_dist;
                                            let _e3507 = sun_shadow(_e3484, _e3489, (!(_e3490) && (_e3492 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3497 == kCoverage)) || _e3500) || (kMobileFast && (_e3502 > 45f))));
                                            s_val = _e3507;
                                            let _e3509 = is_bb_shadow;
                                            if _e3509 {
                                                let _e3512 = s_val;
                                                local_40 = mix(0.32f, 1f, _e3512);
                                            } else {
                                                let _e3514 = s_val;
                                                local_40 = _e3514;
                                            }
                                            let _e3516 = local_40;
                                            raw_shade = _e3516;
                                        }
                                    }
                                    let _e3518 = raw_shade;
                                    let _e3519 = shadow_scale;
                                    shade = mix(1f, _e3518, _e3519);
                                    let _e3522 = frame;
                                    if (_e3522.sun_color.w >= 0f) {
                                        let _e3527 = frame;
                                        local_41 = max(_e3527.car_light_top.w, 0.01f);
                                    } else {
                                        local_41 = 1f;
                                    }
                                    let _e3534 = local_41;
                                    ibl_amb = _e3534;
                                    let _e3536 = flags;
                                    let _e3545 = flags;
                                    is_prop_pix = (((_e3536 & 896u) != 0u) && ((_e3545 & kFlagBillboard) == 0u));
                                    let _e3551 = is_prop_pix;
                                    if _e3551 {
                                        let _e3553 = sky_col;
                                        let _e3556 = gnd_col;
                                        local_42 = ((0.7f * _e3553) + (0.3f * _e3556));
                                    } else {
                                        let _e3559 = gnd_col;
                                        let _e3560 = sky_col;
                                        let _e3563 = n_14;
                                        let _e3564 = up_10;
                                        local_42 = mix(_e3559, _e3560, vec3((0.5f + (0.5f * dot(_e3563, _e3564)))));
                                    }
                                    let _e3571 = local_42;
                                    hemi_amb = _e3571;
                                    let _e3573 = draw;
                                    let _e3576 = draw;
                                    emissive_force = clamp(((_e3573.params.z - floor((_e3576.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e3589 = flags;
                                    has_lm = ((_e3589 & kFlagLightMap) != 0u);
                                    let _e3594 = flags;
                                    has_em = ((_e3594 & kFlagEmissiveMap) != 0u);
                                    let _e3602 = has_lm;
                                    if _e3602 {
                                        {
                                            let _e3603 = frame;
                                            let _e3606 = emissive_force;
                                            lm_gain = max(_e3603.sky_color.w, _e3606);
                                            let _e3609 = lm_gain;
                                            if (_e3609 > 0.002f) {
                                                {
                                                    let _e3612 = v_uv2_1;
                                                    let _e3613 = sample_light_map_clamp(_e3612);
                                                    let _e3615 = lm_gain;
                                                    let _e3616 = lm_scale;
                                                    lm_irrad = (_e3613.xyz * (_e3615 * _e3616));
                                                }
                                            }
                                        }
                                    }
                                    let _e3619 = blend_2;
                                    let _e3621 = flags;
                                    let _e3631 = flags;
                                    is_terrain_or_road = (((_e3619 == kOpaque) && ((_e3621 & 1048588u) != 0u)) && ((_e3631 & 229424u) == 0u));
                                    let _e3646 = is_terrain_or_road;
                                    let _e3647 = v_colour_1;
                                    if (_e3646 && (_e3647.w < 0.995f)) {
                                        let _e3652 = v_colour_1;
                                        let _e3654 = v_colour_1;
                                        local_43 = (_e3652.w * _e3654.w);
                                    } else {
                                        local_43 = 1f;
                                    }
                                    let _e3659 = local_43;
                                    vcol_a_dark = _e3659;
                                    let _e3661 = t;
                                    let _e3663 = vcol_a_dark;
                                    albedo_shaded = (_e3661.xyz * _e3663);
                                    let _e3666 = sun_col;
                                    let _e3667 = ndl;
                                    let _e3669 = shade;
                                    let _e3671 = hemi_amb;
                                    let _e3673 = ao;
                                    let _e3675 = lm_irrad;
                                    light = (((((_e3666 * _e3667) * _e3669) + _e3671) * _e3673) + _e3675);
                                    let _e3678 = albedo_shaded;
                                    let _e3679 = light;
                                    let _e3681 = draw;
                                    colour_4 = ((_e3678 * _e3679) * _e3681.up.w);
                                    let _e3686 = flags;
                                    let _e3690 = blend_2;
                                    let _e3692 = flags;
                                    let _e3702 = flags;
                                    is_foliage_sss = (((_e3686 & kFlagBillboard) != 0u) || (((_e3690 == kCoverage) && ((_e3692 & 896u) != 0u)) && ((_e3702 & kFlagAnimFlag) == 0u)));
                                    let _e3709 = is_foliage_sss;
                                    if _e3709 {
                                        {
                                            let _e3710 = up_10;
                                            let _e3711 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3710, _e3711), 0f, 1f);
                                            let _e3719 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3719);
                                            let _e3722 = sss_vis;
                                            if (_e3722 > 0.001f) {
                                                {
                                                    let _e3725 = view;
                                                    let _e3726 = sun_8;
                                                    bs_d = clamp(dot(_e3725, -(_e3726)), 0f, 1f);
                                                    let _e3733 = bs_d;
                                                    let _e3734 = bs_d;
                                                    let _e3736 = bs_d;
                                                    back_scatter = ((_e3733 * _e3734) * _e3736);
                                                    let _e3739 = n_14;
                                                    let _e3741 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3739), _e3741) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3751 = flags;
                                                    if ((_e3751 & kFlagBillboard) != 0u) {
                                                        local_44 = 0.42f;
                                                    } else {
                                                        local_44 = 0.3f;
                                                    }
                                                    let _e3758 = local_44;
                                                    let _e3759 = sss_vis;
                                                    sss_gain = (_e3758 * _e3759);
                                                    let _e3762 = t;
                                                    let _e3769 = sun_col;
                                                    let _e3771 = back_scatter;
                                                    let _e3774 = rim_wrap;
                                                    let _e3781 = shade;
                                                    let _e3784 = sss_gain;
                                                    let _e3786 = ao;
                                                    fol_sss = ((((((_e3762.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3769) * ((_e3771 * 0.72f) + (_e3774 * 0.28f))) * mix(0.25f, 1f, _e3781)) * _e3784) * _e3786);
                                                    let _e3789 = colour_4;
                                                    let _e3790 = fol_sss;
                                                    let _e3791 = draw;
                                                    colour_4 = (_e3789 + (_e3790 * _e3791.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3804 = flags;
                                    let _e3809 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e3804 & kFlagRoad) != 0u)) && ((_e3809 & kFlagBillboard) == 0u));
                                    let _e3815 = is_road_pix;
                                    if _e3815 {
                                        {
                                            let _e3816 = t;
                                            let _e3818 = t;
                                            rb_ratio = (_e3816.x / max(_e3818.z, 0.02f));
                                            let _e3824 = t;
                                            let _e3826 = t;
                                            gb_ratio = (_e3824.y / max(_e3826.z, 0.02f));
                                            let _e3832 = t;
                                            let _e3834 = t;
                                            rg_ratio = (_e3832.x / max(_e3834.y, 0.02f));
                                            let _e3842 = rb_ratio;
                                            let _e3846 = gb_ratio;
                                            let _e3852 = rg_ratio;
                                            ochre_mask = ((smoothstep(1.35f, 1.9f, _e3842) * smoothstep(1.12f, 1.45f, _e3846)) * (1f - smoothstep(1.75f, 2.35f, _e3852)));
                                            let _e3857 = has_real_spec;
                                            if _e3857 {
                                                let _e3858 = ochre_mask;
                                                local_45 = (_e3858 * 0.35f);
                                            } else {
                                                let _e3861 = ochre_mask;
                                                local_45 = _e3861;
                                            }
                                            let _e3863 = local_45;
                                            dirt_road = _e3863;
                                            let _e3867 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e3867));
                                            let _e3873 = layer_b_w;
                                            let _e3877 = layer_c_w;
                                            let _e3880 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e3873) * mix(1f, 0.26f, _e3877)) * _e3880);
                                            let _e3884 = layer_b_w;
                                            let _e3888 = layer_c_w;
                                            let _e3893 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e3884) * mix(1f, 0.22f, _e3888)) * mix(1f, 0.35f, _e3893));
                                            if kEnableSsr {
                                                let _e3898 = spec_mask;
                                                let _e3901 = road_spec_mod;
                                                let _e3903 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e3898)) * _e3901) * _e3903), 0.02f, 0.44f);
                                            }
                                            let _e3911 = up_10;
                                            let _e3912 = sun_8;
                                            let _e3916 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e3911, _e3912)) * (1f - clamp(_e3916.sky_color.w, 0f, 1f)));
                                            let _e3925 = road_day;
                                            if (_e3925 > 0.001f) {
                                                {
                                                    let _e3928 = n_14;
                                                    let _e3929 = view;
                                                    nv_road = clamp(dot(_e3928, _e3929), 0f, 1f);
                                                    let _e3935 = view;
                                                    let _e3937 = n_14;
                                                    road_refl_dir = reflect(-(_e3935), _e3937);
                                                    let _e3940 = road_refl_dir;
                                                    let _e3941 = sun_8;
                                                    rs_dot = max(dot(_e3940, _e3941), 0f);
                                                    let _e3946 = rs_dot;
                                                    let _e3947 = rs_dot;
                                                    rs2_ = (_e3946 * _e3947);
                                                    if kMobileFast {
                                                        let _e3950 = rs2_;
                                                        let _e3951 = rs2_;
                                                        local_46 = (_e3950 * _e3951);
                                                    } else {
                                                        let _e3953 = rs_dot;
                                                        local_46 = pow(_e3953, 4.5f);
                                                    }
                                                    let _e3957 = local_46;
                                                    road_sun_align = _e3957;
                                                    let _e3959 = sky_col;
                                                    let _e3960 = ibl_amb;
                                                    let _e3964 = frame;
                                                    let _e3970 = frame;
                                                    let _e3975 = sun_col;
                                                    let _e3979 = road_sun_align;
                                                    road_env_col = mix((((_e3959 * _e3960) * 1.15f) + (_e3964.fog_color.xyz * 0.35f)), max((_e3970.fog_scatter.xyz * 1.45f), (_e3975 * 0.85f)), vec3(_e3979));
                                                    let _e3984 = nv_road;
                                                    omv_rd = (1f - _e3984);
                                                    let _e3987 = omv_rd;
                                                    let _e3988 = omv_rd;
                                                    omv_rd2_ = (_e3987 * _e3988);
                                                    let _e3993 = omv_rd2_;
                                                    let _e3994 = omv_rd2_;
                                                    let _e3998 = road_layer_spec;
                                                    let _e4000 = road_spec_mod;
                                                    let _e4004 = shade;
                                                    let _e4007 = ao;
                                                    let _e4009 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e3993 * _e3994))) * _e3998) * _e4000) * mix(0.45f, 1f, _e4004)) * _e4007) * _e4009);
                                                    let _e4012 = colour_4;
                                                    let _e4013 = road_env_col;
                                                    let _e4014 = road_env_fres;
                                                    let _e4016 = draw;
                                                    colour_4 = (_e4012 + ((_e4013 * _e4014) * _e4016.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4025 = refl_strength;
                                    let _e4029 = flags;
                                    if (((kWorldPassMode != 2i) && (_e4025 > 0.01f)) && ((_e4029 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4036 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e4036, 0f, 1f)));
                                            let _e4042 = is_road_pix;
                                            if (kEnableSsr && !(_e4042)) {
                                                let _e4047 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e4047)), 0.3f, 0.68f);
                                            }
                                            let _e4053 = n_14;
                                            let _e4054 = view;
                                            nv_r = clamp(dot(_e4053, _e4054), 0f, 1f);
                                            let _e4060 = view;
                                            let _e4062 = n_14;
                                            r_dir_1 = reflect(-(_e4060), _e4062);
                                            let _e4065 = r_dir_1;
                                            let _e4066 = up_10;
                                            r_up_1 = dot(_e4065, _e4066);
                                            let _e4069 = r_up_1;
                                            if (_e4069 < 0.04f) {
                                                let _e4072 = r_dir_1;
                                                let _e4073 = up_10;
                                                let _e4075 = r_up_1;
                                                r_dir_1 = normalize((_e4072 + (_e4073 * (0.04f - _e4075))));
                                            }
                                            let _e4082 = refl_strength;
                                            refl_mip = mix(2.5f, 1.2f, clamp((_e4082 * 0.45f), 0f, 1f));
                                            let _e4090 = frame;
                                            if (_e4090.shadow_far_bias.z > 0.5f) {
                                                let _e4095 = r_dir_1;
                                                let _e4096 = render_to_game_dir(_e4095);
                                                let _e4097 = refl_mip;
                                                let _e4098 = textureSampleLevel(environment_tex, environment_smp, _e4096, _e4097);
                                                local_47 = _e4098.xyz;
                                            } else {
                                                let _e4100 = gnd_col;
                                                let _e4101 = sky_col;
                                                let _e4105 = r_dir_1;
                                                let _e4106 = up_10;
                                                let _e4111 = ibl_amb;
                                                local_47 = (mix(_e4100, _e4101, vec3(smoothstep(-0.08f, 0.35f, dot(_e4105, _e4106)))) * _e4111);
                                            }
                                            let _e4114 = local_47;
                                            env_refl = _e4114;
                                            let _e4116 = n_14;
                                            let _e4117 = up_10;
                                            up_fac = clamp(((dot(_e4116, _e4117) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4127 = gnd_col;
                                            let _e4128 = sky_col;
                                            let _e4131 = up_fac;
                                            let _e4136 = ibl_amb;
                                            bounce_floor = ((mix(_e4127, _e4128, vec3((0.25f + (0.55f * _e4131)))) * _e4136) * 0.72f);
                                            let _e4141 = env_refl;
                                            let _e4142 = bounce_floor;
                                            env_refl = max(_e4141, _e4142);
                                            let _e4145 = nv_r;
                                            omv_r = (1f - _e4145);
                                            let _e4150 = omv_r;
                                            let _e4151 = omv_r;
                                            let _e4153 = omv_r;
                                            let _e4157 = refl_mask;
                                            let _e4159 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4150 * _e4151) * _e4153))) * _e4157) * clamp((_e4159 * 0.42f), 0.18f, 0.88f));
                                            let _e4167 = hemi_amb;
                                            let _e4170 = up_fac;
                                            let _e4174 = refl_mask;
                                            satin_sheen = ((_e4167 * (0.07f + (0.08f * _e4170))) * _e4174);
                                            let _e4177 = colour_4;
                                            let _e4178 = env_refl;
                                            let _e4179 = fres_refl;
                                            let _e4183 = shade;
                                            let _e4186 = satin_sheen;
                                            let _e4188 = ao;
                                            let _e4190 = draw;
                                            colour_4 = (_e4177 + (((((_e4178 * _e4179) * mix(0.62f, 1f, _e4183)) + _e4186) * _e4188) * _e4190.up.w));
                                        }
                                    }
                                    let _e4195 = ndl;
                                    let _e4198 = flags;
                                    if ((_e4195 > 0f) && ((_e4198 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4203 = view;
                                            let _e4204 = sun_8;
                                            h_v = normalize((_e4203 + _e4204));
                                            let _e4208 = n_14;
                                            let _e4209 = view;
                                            nv_s = clamp(dot(_e4208, _e4209), 0f, 1f);
                                            let _e4216 = nv_s;
                                            omv_s = (1f - _e4216);
                                            let _e4219 = omv_s;
                                            let _e4220 = omv_s;
                                            omv_s2_ = (_e4219 * _e4220);
                                            let _e4223 = is_road_pix;
                                            if _e4223 {
                                                {
                                                    let _e4228 = flags;
                                                    if ((_e4228 & 16400u) == 0u) {
                                                        {
                                                            let _e4235 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4235.params.w));
                                                            let _e4241 = rp;
                                                            let _e4245 = rp;
                                                            let _e4250 = rp;
                                                            let _e4255 = rp;
                                                            if ((((_e4241.x > 0.01f) && (_e4245.x <= 4f)) && (_e4250.y >= 4f)) && (_e4255.y <= 256f)) {
                                                                {
                                                                    let _e4260 = rp;
                                                                    road_spec_scale = _e4260.x;
                                                                    let _e4262 = rp;
                                                                    road_gloss = _e4262.y;
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e4264 = road_gloss;
                                                    let _e4265 = road_layer_gloss;
                                                    eff_gloss = max((_e4264 * _e4265), 6f);
                                                    if kMobileFast {
                                                        let _e4272 = omv_s2_;
                                                        let _e4273 = omv_s2_;
                                                        local_48 = (_e4272 * _e4273);
                                                    } else {
                                                        let _e4275 = omv_s;
                                                        local_48 = pow(_e4275, 3.5f);
                                                    }
                                                    let _e4279 = local_48;
                                                    fres_r = (0.05f + (0.42f * _e4279));
                                                    let _e4283 = n_14;
                                                    let _e4284 = h_v;
                                                    nh_r = max(dot(_e4283, _e4284), 0f);
                                                    let _e4291 = ndl;
                                                    let _e4295 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4291) * mix(0.55f, 1f, _e4295));
                                                    let _e4299 = nh_r;
                                                    let _e4300 = eff_gloss;
                                                    let _e4304 = nh_r;
                                                    let _e4305 = eff_gloss;
                                                    let _e4314 = road_spec_scale;
                                                    let _e4318 = road_layer_spec;
                                                    let _e4320 = fres_r;
                                                    let _e4322 = spec_mask;
                                                    let _e4324 = road_spec_mod;
                                                    let _e4326 = road_sun_vis;
                                                    let _e4328 = shade;
                                                    spec_r = (((((((((pow(_e4299, _e4300) * 0.68f) + (pow(_e4304, max((_e4305 * 0.18f), 3.5f)) * 0.26f)) * (_e4314 / 0.72f)) * _e4318) * _e4320) * _e4322) * _e4324) * _e4326) * _e4328);
                                                    let _e4331 = colour_4;
                                                    let _e4332 = sun_col;
                                                    let _e4333 = spec_r;
                                                    let _e4335 = draw;
                                                    colour_4 = (_e4331 + ((_e4332 * _e4333) * _e4335.up.w));
                                                }
                                            } else {
                                                let _e4342 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4342 > 0.01f)) {
                                                    {
                                                        let _e4346 = n_14;
                                                        let _e4347 = h_v;
                                                        nh_g = max(dot(_e4346, _e4347), 0f);
                                                        let _e4354 = omv_s2_;
                                                        let _e4355 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4354 * _e4355)));
                                                        let _e4360 = nh_g;
                                                        let _e4365 = nh_g;
                                                        let _e4371 = fres_g;
                                                        let _e4373 = refl_mask;
                                                        let _e4375 = ndl;
                                                        let _e4377 = shade;
                                                        spec_g = ((((((pow(_e4360, 6.5f) * 0.42f) + (pow(_e4365, 36f) * 0.48f)) * _e4371) * _e4373) * _e4375) * _e4377);
                                                        let _e4380 = colour_4;
                                                        let _e4381 = sun_col;
                                                        let _e4382 = spec_g;
                                                        let _e4384 = draw;
                                                        colour_4 = (_e4380 + ((_e4381 * _e4382) * _e4384.up.w));
                                                    }
                                                } else {
                                                    let _e4389 = has_real_spec;
                                                    if _e4389 {
                                                        {
                                                            let _e4392 = layer_b_w;
                                                            let _e4396 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4392) * mix(1f, 0.36f, _e4396));
                                                            let _e4402 = layer_b_w;
                                                            let _e4405 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4402 * 0.72f) + (_e4405 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4416 = spec_mask;
                                                                let _e4419 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4416)) * _e4419), 0f, 0.13f);
                                                            }
                                                            let _e4426 = omv_s2_;
                                                            let _e4427 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4426 * _e4427)));
                                                            let _e4432 = n_14;
                                                            let _e4433 = h_v;
                                                            let _e4437 = terrain_layer_gloss;
                                                            let _e4439 = fres;
                                                            let _e4441 = spec_mask;
                                                            let _e4443 = terrain_layer_spec;
                                                            let _e4445 = ndl;
                                                            let _e4447 = shade;
                                                            spec = ((((((pow(max(dot(_e4432, _e4433), 0f), _e4437) * _e4439) * _e4441) * _e4443) * _e4445) * _e4447) * 0.22f);
                                                            let _e4452 = colour_4;
                                                            let _e4453 = sun_col;
                                                            let _e4454 = spec;
                                                            let _e4456 = draw;
                                                            colour_4 = (_e4452 + ((_e4453 * _e4454) * _e4456.up.w));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if kMobileFast {
                                        local_49 = 6i;
                                    } else {
                                        local_49 = 24i;
                                    }
                                    let _e4464 = local_49;
                                    hl_cap = _e4464;
                                    let _e4466 = headlights;
                                    let _e4472 = hl_cap;
                                    hl_count = min(i32((_e4466.count_night.x + 0.5f)), _e4472);
                                    let _e4475 = headlights;
                                    hl_night = _e4475.count_night.y;
                                    let _e4480 = hl_count;
                                    let _e4484 = hl_night;
                                    if ((!(kEnvProbe) && (_e4480 > 0i)) && (_e4484 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4493 = i_5;
                                                let _e4494 = hl_count;
                                                if !((_e4493 < _e4494)) {
                                                    break;
                                                }
                                                {
                                                    let _e4500 = i_5;
                                                    let _e4503 = headlights.beams[_e4500];
                                                    origin_1 = _e4503.origin_range.xyz;
                                                    let _e4507 = i_5;
                                                    let _e4510 = headlights.beams[_e4507];
                                                    range_1 = _e4510.origin_range.w;
                                                    let _e4514 = v_position_1;
                                                    let _e4515 = origin_1;
                                                    to_p_1 = (_e4514 - _e4515);
                                                    let _e4518 = to_p_1;
                                                    let _e4519 = to_p_1;
                                                    d2_1 = dot(_e4518, _e4519);
                                                    let _e4522 = d2_1;
                                                    let _e4523 = range_1;
                                                    let _e4524 = range_1;
                                                    let _e4527 = d2_1;
                                                    if ((_e4522 >= (_e4523 * _e4524)) || (_e4527 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4531 = i_5;
                                                    let _e4534 = headlights.beams[_e4531];
                                                    bdir_1 = _e4534.dir_power.xyz;
                                                    let _e4538 = to_p_1;
                                                    let _e4539 = bdir_1;
                                                    fwd_dot = dot(_e4538, _e4539);
                                                    let _e4542 = fwd_dot;
                                                    if (_e4542 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4545 = i_5;
                                                    let _e4548 = headlights.beams[_e4545];
                                                    let _e4550 = v_position_1;
                                                    c_13 = (_e4548.proj * vec4<f32>(_e4550.x, _e4550.y, _e4550.z, 1f));
                                                    let _e4558 = c_13;
                                                    if (_e4558.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4562 = c_13;
                                                    let _e4564 = c_13;
                                                    buv_1 = (((_e4562.xy / vec2(_e4564.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4574 = buv_1;
                                                    let _e4578 = buv_1;
                                                    let _e4583 = buv_1;
                                                    let _e4588 = buv_1;
                                                    if ((((_e4574.x <= 0f) || (_e4578.x >= 1f)) || (_e4583.y <= 0f)) || (_e4588.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4593 = buv_1;
                                                    let _e4594 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4593);
                                                    ck_1 = _e4594;
                                                    let _e4596 = ck_1;
                                                    let _e4598 = ck_1;
                                                    let _e4601 = ck_1;
                                                    let _e4604 = ck_1;
                                                    pattern_1 = (max(max(_e4596.x, _e4598.y), _e4601.z) * max(_e4604.w, 0.25f));
                                                    let _e4610 = d2_1;
                                                    dist_1 = sqrt(_e4610);
                                                    let _e4614 = dist_1;
                                                    let _e4615 = range_1;
                                                    att_1 = pow(clamp((1f - (_e4614 / _e4615)), 0f, 1f), 1.35f);
                                                    let _e4626 = buv_1;
                                                    let _e4632 = buv_1;
                                                    let _e4639 = buv_1;
                                                    let _e4646 = buv_1;
                                                    edge_1 = (((smoothstep(0f, 0.08f, _e4626.x) * (1f - smoothstep(0.92f, 1f, _e4632.x))) * smoothstep(0f, 0.08f, _e4639.y)) * (1f - smoothstep(0.92f, 1f, _e4646.y)));
                                                    let _e4652 = n_14;
                                                    let _e4653 = to_p_1;
                                                    let _e4655 = dist_1;
                                                    nl_hl_1 = dot(_e4652, vec3<f32>((-(_e4653) / vec3(_e4655))));
                                                    let _e4664 = nl_hl_1;
                                                    let _e4668 = nl_hl_1;
                                                    facing_1 = (smoothstep(-0.05f, 0.02f, _e4664) * mix(0.35f, 1f, clamp(_e4668, 0f, 1f)));
                                                    let _e4675 = hl_sum;
                                                    let _e4676 = i_5;
                                                    let _e4679 = headlights.beams[_e4676];
                                                    let _e4682 = pattern_1;
                                                    let _e4684 = att_1;
                                                    let _e4686 = edge_1;
                                                    let _e4688 = facing_1;
                                                    let _e4690 = i_5;
                                                    let _e4693 = headlights.beams[_e4690];
                                                    hl_sum = (_e4675 + (((((_e4679.color.xyz * _e4682) * _e4684) * _e4686) * _e4688) * _e4693.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4497 = i_5;
                                                    i_5 = (_e4497 + 1i);
                                                }
                                            }
                                            let _e4698 = colour_4;
                                            let _e4699 = albedo_shaded;
                                            let _e4700 = hl_sum;
                                            let _e4702 = hl_night;
                                            let _e4704 = draw;
                                            colour_4 = (_e4698 + (((_e4699 * _e4700) * _e4702) * _e4704.up.w));
                                        }
                                    }
                                    if kMobileFast {
                                        local_50 = 2i;
                                    } else {
                                        local_50 = 6i;
                                    }
                                    let _e4712 = local_50;
                                    dyn_cap = _e4712;
                                    let _e4714 = frame;
                                    let _e4721 = dyn_cap;
                                    dyn_count = clamp(i32((_e4714.dyn_light_meta.x + 0.5f)), 0i, _e4721);
                                    let _e4725 = dyn_count;
                                    let _e4729 = flags;
                                    if ((!(kEnvProbe) && (_e4725 > 0i)) && ((_e4729 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4740 = is_road_pix;
                                            if _e4740 {
                                                local_51 = 24f;
                                            } else {
                                                local_51 = 14f;
                                            }
                                            let _e4744 = local_51;
                                            w_spec_pow = _e4744;
                                            let _e4746 = is_road_pix;
                                            if _e4746 {
                                                let _e4748 = road_layer_spec;
                                                let _e4750 = road_spec_mod;
                                                let _e4752 = spec_mask;
                                                local_54 = (((0.28f * _e4748) * _e4750) * _e4752);
                                            } else {
                                                let _e4754 = refl_strength;
                                                if (_e4754 > 0.01f) {
                                                    let _e4758 = refl_mask;
                                                    local_53 = (0.35f * _e4758);
                                                } else {
                                                    let _e4760 = has_real_spec;
                                                    if _e4760 {
                                                        let _e4762 = spec_mask;
                                                        local_52 = (0.12f * _e4762);
                                                    } else {
                                                        local_52 = 0f;
                                                    }
                                                    let _e4766 = local_52;
                                                    local_53 = _e4766;
                                                }
                                                let _e4768 = local_53;
                                                local_54 = _e4768;
                                            }
                                            let _e4770 = local_54;
                                            w_spec_gain = _e4770;
                                            loop {
                                                let _e4774 = i_6;
                                                let _e4775 = dyn_count;
                                                if !((_e4774 < _e4775)) {
                                                    break;
                                                }
                                                {
                                                    let _e4781 = i_6;
                                                    let _e4784 = frame.dyn_light_pos[_e4781];
                                                    lpos = _e4784.xyz;
                                                    let _e4787 = i_6;
                                                    let _e4790 = frame.dyn_light_pos[_e4787];
                                                    radius = max(_e4790.w, 0.5f);
                                                    let _e4795 = lpos;
                                                    let _e4796 = v_position_1;
                                                    to_l = (_e4795 - _e4796);
                                                    let _e4799 = to_l;
                                                    let _e4800 = to_l;
                                                    d2_2 = dot(_e4799, _e4800);
                                                    let _e4803 = radius;
                                                    let _e4804 = radius;
                                                    r2_ = (_e4803 * _e4804);
                                                    let _e4807 = d2_2;
                                                    let _e4808 = r2_;
                                                    let _e4810 = d2_2;
                                                    if ((_e4807 >= _e4808) || (_e4810 < 0.0001f)) {
                                                        continue;
                                                    }
                                                    let _e4814 = d2_2;
                                                    dist_2 = sqrt(_e4814);
                                                    let _e4817 = to_l;
                                                    let _e4818 = dist_2;
                                                    L = vec3<f32>((_e4817 / vec3(_e4818)));
                                                    let _e4823 = n_14;
                                                    let _e4824 = L;
                                                    ndl_l = max(dot(_e4823, _e4824), 0f);
                                                    let _e4829 = ndl_l;
                                                    if (_e4829 <= 0.001f) {
                                                        continue;
                                                    }
                                                    let _e4832 = d2_2;
                                                    let _e4833 = r2_;
                                                    ratio = f32((_e4832 / _e4833));
                                                    let _e4838 = ratio;
                                                    let _e4839 = ratio;
                                                    win = clamp((1f - (_e4838 * _e4839)), 0f, 1f);
                                                    let _e4846 = win;
                                                    let _e4847 = win;
                                                    let _e4851 = d2_2;
                                                    att_2 = ((_e4846 * _e4847) / f32((1f + (0.28f * _e4851))));
                                                    let _e4857 = i_6;
                                                    let _e4860 = frame.dyn_light_col[_e4857];
                                                    let _e4862 = att_2;
                                                    lcol = (_e4860.xyz * _e4862);
                                                    let _e4865 = dyn_diff;
                                                    let _e4866 = lcol;
                                                    let _e4867 = ndl_l;
                                                    dyn_diff = (_e4865 + (_e4866 * _e4867));
                                                    let _e4871 = w_spec_gain;
                                                    if (!(kMobileFast) && (_e4871 > 0.005f)) {
                                                        {
                                                            let _e4875 = L;
                                                            let _e4876 = view;
                                                            H_l = normalize((_e4875 + _e4876));
                                                            let _e4880 = n_14;
                                                            let _e4881 = H_l;
                                                            nh_l = max(dot(_e4880, _e4881), 0f);
                                                            let _e4886 = i_6;
                                                            let _e4889 = frame.dyn_light_col[_e4886];
                                                            spec_s = max(_e4889.w, 0f);
                                                            let _e4894 = dyn_spec;
                                                            let _e4895 = lcol;
                                                            let _e4896 = nh_l;
                                                            let _e4897 = w_spec_pow;
                                                            let _e4900 = w_spec_gain;
                                                            let _e4901 = ndl_l;
                                                            let _e4903 = spec_s;
                                                            dyn_spec = (_e4894 + ((_e4895 * pow(_e4896, _e4897)) * ((_e4900 * _e4901) * _e4903)));
                                                        }
                                                    }
                                                }
                                                continuing {
                                                    let _e4778 = i_6;
                                                    i_6 = (_e4778 + 1i);
                                                }
                                            }
                                            let _e4907 = colour_4;
                                            let _e4908 = albedo_shaded;
                                            let _e4909 = dyn_diff;
                                            let _e4911 = dyn_spec;
                                            let _e4913 = ao;
                                            let _e4915 = draw;
                                            colour_4 = (_e4907 + ((((_e4908 * _e4909) + _e4911) * _e4913) * _e4915.up.w));
                                        }
                                    }
                                    let _e4920 = has_em;
                                    if _e4920 {
                                        {
                                            let _e4921 = v_emissive_thresh_1;
                                            let _e4922 = frame;
                                            lit_flag = step(_e4921, _e4922.sky_color.w);
                                            let _e4927 = lit_flag;
                                            let _e4928 = emissive_force;
                                            em_gain = max(_e4927, _e4928);
                                            let _e4931 = em_gain;
                                            if (_e4931 > 0.002f) {
                                                {
                                                    let _e4934 = v_uv0_1;
                                                    let _e4935 = draw;
                                                    em_uv = (_e4934 * _e4935.tint.xy);
                                                    let _e4940 = has_lm;
                                                    if _e4940 {
                                                        let _e4941 = em_uv;
                                                        let _e4942 = textureSample(layer_c_tex, layer_c_smp, _e4941);
                                                        local_55 = _e4942.xyz;
                                                    } else {
                                                        let _e4944 = em_uv;
                                                        let _e4945 = textureSample(light_map_tex, light_map_smp, _e4944);
                                                        local_55 = _e4945.xyz;
                                                    }
                                                    let _e4948 = local_55;
                                                    em = _e4948;
                                                    let _e4950 = colour_4;
                                                    let _e4951 = em;
                                                    let _e4952 = em_gain;
                                                    let _e4956 = draw;
                                                    colour_4 = (_e4950 + (((_e4951 * _e4952) * 1.6f) * _e4956.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4963 = frame;
                                    let _e4970 = has_lm;
                                    let _e4971 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e4963.ground_color.w < -0.5f)) && (_e4970 || _e4971)) {
                                        {
                                            let _e4974 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e4974.params.w));
                                            let _e4980 = frame;
                                            amb = _e4980.ambient_color.xyz;
                                            let _e4984 = has_lm;
                                            if _e4984 {
                                                {
                                                    let _e4985 = flags;
                                                    if ((_e4985 & kFlagAoMap) != 0u) {
                                                        let _e4989 = v_uv2_1;
                                                        let _e4990 = textureSample(ao_map_tex, ao_map_smp, _e4989);
                                                        local_56 = _e4990.y;
                                                    } else {
                                                        local_56 = 1f;
                                                    }
                                                    let _e4994 = local_56;
                                                    ao_i = _e4994;
                                                    let _e4996 = t;
                                                    let _e4998 = ip;
                                                    let _e5001 = v_uv2_1;
                                                    let _e5002 = sample_light_map_clamp(_e5001);
                                                    let _e5004 = ao_i;
                                                    let _e5007 = amb;
                                                    colour_4 = ((_e4996.xyz * _e4998.x) * (_e5002.xyz + ((_e5004 + 0.05f) * _e5007)));
                                                    let _e5011 = has_em;
                                                    if _e5011 {
                                                        let _e5012 = colour_4;
                                                        let _e5013 = v_uv0_1;
                                                        let _e5014 = draw;
                                                        let _e5018 = textureSample(layer_c_tex, layer_c_smp, (_e5013 * _e5014.tint.xy));
                                                        let _e5020 = ip;
                                                        colour_4 = (_e5012 + (_e5018.xyz * _e5020.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e5024 = t;
                                                    let _e5026 = ip;
                                                    let _e5029 = amb;
                                                    let _e5031 = v_uv0_1;
                                                    let _e5032 = draw;
                                                    let _e5036 = textureSample(light_map_tex, light_map_smp, (_e5031 * _e5032.tint.xy));
                                                    let _e5038 = ip;
                                                    colour_4 = (((_e5024.xyz * _e5026.x) * _e5029) + (_e5036.xyz * _e5038.x));
                                                }
                                            }
                                            let _e5042 = colour_4;
                                            let _e5043 = draw;
                                            colour_4 = (_e5042 * _e5043.up.w);
                                        }
                                    }
                                    let _e5047 = colour_4;
                                    let _e5048 = eye_dist;
                                    let _e5049 = view;
                                    let _e5051 = up_10;
                                    let _e5052 = sun_8;
                                    let _e5053 = apply_haze_dir(_e5047, _e5048, -(_e5049), _e5051, _e5052);
                                    colour_4 = _e5053;
                                    let _e5060 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e5060 == kCoverage))) {
                                        {
                                            let _e5064 = a2c_alpha;
                                            alpha = _e5064;
                                        }
                                    } else {
                                        let _e5067 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e5067 == kAlpha)) {
                                            {
                                                let _e5070 = flags;
                                                let _e5074 = flags;
                                                if (((_e5070 & kFlagVertexFade) != 0u) && ((_e5074 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e5079 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e5079.params.w));
                                                        let _e5085 = v_uv0_1;
                                                        let _e5086 = draw;
                                                        let _e5090 = textureSample(splat_map_tex, splat_map_smp, (_e5085 * _e5086.tint.zw));
                                                        mask_s = _e5090;
                                                        let _e5092 = c4_;
                                                        if (_e5092.y < 0f) {
                                                            {
                                                                let _e5096 = mask_s;
                                                                if (_e5096.w < 0.99f) {
                                                                    let _e5100 = mask_s;
                                                                    local_57 = _e5100.w;
                                                                } else {
                                                                    let _e5102 = mask_s;
                                                                    local_57 = dot(_e5102.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5108 = local_57;
                                                                mask_val = _e5108;
                                                                let _e5110 = t;
                                                                let _e5112 = mask_val;
                                                                let _e5116 = v_colour_1;
                                                                alpha = ((_e5110.w * _e5112) * smoothstep(0.02f, 0.98f, clamp(_e5116.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e5123 = mask_s;
                                                                if (_e5123.w < 0.99f) {
                                                                    let _e5127 = mask_s;
                                                                    local_58 = _e5127.w;
                                                                } else {
                                                                    let _e5129 = mask_s;
                                                                    local_58 = dot(_e5129.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5135 = local_58;
                                                                noise_v = _e5135;
                                                                let _e5137 = c4_;
                                                                gain = min(abs(_e5137.x), 3.5f);
                                                                let _e5143 = c4_;
                                                                namp = min(abs(_e5143.y), 2.5f);
                                                                let _e5150 = gain;
                                                                let _e5151 = v_colour_1;
                                                                let _e5157 = namp;
                                                                let _e5158 = noise_v;
                                                                fade = clamp(((0.5f + (_e5150 * (_e5151.w - 0.5f))) - (_e5157 * (_e5158 - 0.5f))), 0f, 1f);
                                                                let _e5167 = t;
                                                                let _e5169 = fade;
                                                                alpha = (_e5167.w * _e5169);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e5171 = flags;
                                                    if ((_e5171 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e5176 = v_colour_1;
                                                            let _e5185 = eye_dist;
                                                            alpha = ((1f - clamp(_e5176.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e5185))));
                                                        }
                                                    } else {
                                                        let _e5190 = flags;
                                                        if ((_e5190 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e5194 = t;
                                                                alpha = clamp(_e5194.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e5199 = t;
                                                                let _e5201 = flags;
                                                                if ((_e5201 & kFlagVertexFade) != 0u) {
                                                                    let _e5205 = v_colour_1;
                                                                    local_59 = _e5205.x;
                                                                } else {
                                                                    let _e5207 = v_colour_1;
                                                                    local_59 = _e5207.w;
                                                                }
                                                                let _e5210 = local_59;
                                                                alpha = (_e5199.w * _e5210);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5212 = colour_4;
                                    let _e5213 = out_rgb(_e5212);
                                    encoded_2 = _e5213;
                                    let _e5215 = blend_2;
                                    if (_e5215 == kAlpha) {
                                        {
                                            let _e5217 = encoded_2;
                                            let _e5218 = alpha;
                                            let _e5219 = (_e5217 * _e5218);
                                            let _e5220 = alpha;
                                            out_color = vec4<f32>(_e5219.x, _e5219.y, _e5219.z, _e5220);
                                            return;
                                        }
                                    } else {
                                        let _e5225 = blend_2;
                                        if ((_e5225 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5228 = encoded_2;
                                                let _e5229 = surf_gloss;
                                                out_color = vec4<f32>(_e5228.x, _e5228.y, _e5228.z, _e5229);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5234 = encoded_2;
                                                let _e5235 = alpha;
                                                out_color = vec4<f32>(_e5234.x, _e5234.y, _e5234.z, _e5235);
                                                return;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@fragment 
fn main(@location(0) v_position: vec3<f32>, @location(1) v_normal: vec3<f32>, @location(2) v_uv0_: vec2<f32>, @location(3) v_uv1_: vec2<f32>, @location(4) v_colour: vec4<f32>, @location(5) @interpolate(flat) v_fade: vec2<f32>, @location(7) v_uv2_: vec2<f32>, @location(8) @interpolate(flat) v_emissive_thresh: f32, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_position_1 = v_position;
    v_normal_1 = v_normal;
    v_uv0_1 = v_uv0_;
    v_uv1_1 = v_uv1_;
    v_colour_1 = v_colour;
    v_fade_1 = v_fade;
    v_uv2_1 = v_uv2_;
    v_emissive_thresh_1 = v_emissive_thresh;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e294 = out_color;
    return FragmentOutput(_e294);
}
