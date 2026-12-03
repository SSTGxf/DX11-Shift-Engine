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

fn perturb_normal_dxy_dp_duv(n_4: vec3<f32>, dp1_: vec3<f32>, dp2_: vec3<f32>, duv1_: vec2<f32>, duv2_: vec2<f32>, dxy: vec2<f32>) -> vec3<f32> {
    var n_5: vec3<f32>;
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

    n_5 = n_4;
    dp1_1 = dp1_;
    dp2_1 = dp2_;
    duv1_1 = duv1_;
    duv2_1 = duv2_;
    dxy_1 = dxy;
    let _e210 = dxy_1;
    let _e211 = dxy_1;
    nz = sqrt(max((1f - dot(_e210, _e211)), 0.01f));
    let _e218 = n_5;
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
        let _e263 = n_5;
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
    let _e282 = n_5;
    let _e283 = nz;
    return normalize((vec3<f32>(((_e274 * _e275) + (_e277 * _e278))) + (_e282 * _e283)));
}

fn perturb_normal_dxy_dp(n_6: vec3<f32>, dp1_2: vec3<f32>, dp2_2: vec3<f32>, uv_6: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_7: vec3<f32>;
    var dp1_3: vec3<f32>;
    var dp2_3: vec3<f32>;
    var uv_7: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_7 = n_6;
    dp1_3 = dp1_2;
    dp2_3 = dp2_2;
    uv_7 = uv_6;
    dxy_3 = dxy_2;
    let _e207 = n_7;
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

fn perturb_normal_dxy(n_8: vec3<f32>, pos: vec3<f32>, uv_8: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_9: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_9 = n_8;
    pos_1 = pos;
    uv_9 = uv_8;
    dxy_5 = dxy_4;
    let _e205 = n_9;
    let _e206 = pos_1;
    let _e207 = dpdx(_e206);
    let _e208 = pos_1;
    let _e209 = dpdy(_e208);
    let _e210 = uv_9;
    let _e211 = dxy_5;
    let _e212 = perturb_normal_dxy_dp(_e205, _e207, _e209, _e210, _e211);
    return _e212;
}

fn perturb_normal(n_10: vec3<f32>, pos_2: vec3<f32>, uv_10: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_11: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_11 = n_10;
    pos_3 = pos_2;
    uv_11 = uv_10;
    nm_xy_1 = nm_xy;
    let _e205 = n_11;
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

fn hex_hash22_(p_10: vec2<f32>) -> vec2<f32> {
    var p_11: vec2<f32>;
    var p3_: vec3<f32>;

    p_11 = p_10;
    let _e199 = p_11;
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
    var blend_1: u32;
    var flags: u32;
    var dp1_quad: vec3<f32>;
    var dp2_quad: vec3<f32>;
    var uv0_dx_quad: vec2<f32>;
    var uv0_dy_quad: vec2<f32>;
    var up_10: vec3<f32>;
    var sun_8: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var fn_: vec3<f32>;
    var local_14: vec3<f32>;
    var local_15: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_16: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_17: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_18: f32;
    var shadow_scale: f32;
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
    var c_9: vec4<f32>;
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
    var c_10: vec4<f32>;
    var raw_c: f32;
    var edge_mask_c: f32;
    var local_19: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var n_12: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_20: f32;
    var local_21: f32;
    var local_22: f32;
    var nm_near: f32;
    var local_23: f32;
    var local_24: f32;
    var local_25: f32;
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
    var local_26: vec3<f32>;
    var s_val: f32;
    var local_27: f32;
    var shade: f32;
    var local_28: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_29: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_30: f32;
    var vcol_a_dark: f32;
    var albedo_shaded: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var surf_gloss: f32 = 0f;
    var road_layer_spec: f32 = 0f;
    var road_layer_gloss: f32 = 1f;
    var is_road_pix: bool;
    var rb_ratio: f32;
    var gb_ratio: f32;
    var rg_ratio: f32;
    var ochre_mask: f32;
    var local_31: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_32: f32;
    var road_sun_align: f32;
    var road_env_col: vec3<f32>;
    var omv_rd: f32;
    var omv_rd2_: f32;
    var road_env_fres: f32;
    var refl_mask: f32 = 1f;
    var nv_r: f32;
    var r_dir: vec3<f32>;
    var r_up: f32;
    var refl_mip: f32;
    var local_33: vec3<f32>;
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
    var local_34: f32;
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
    var local_35: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var hl_sum: vec3<f32> = vec3(0f);
    var i_4: i32 = 0i;
    var origin: vec3<f32>;
    var range: f32;
    var to_p: vec3<f32>;
    var d2_: f32;
    var bdir: vec3<f32>;
    var fwd_dot: f32;
    var c_11: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pattern: f32;
    var dist: f32;
    var att: f32;
    var edge: f32;
    var nl_hl: f32;
    var facing: f32;
    var local_36: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_37: f32;
    var w_spec_pow: f32;
    var local_38: f32;
    var local_39: f32;
    var local_40: f32;
    var w_spec_gain: f32;
    var i_5: i32 = 0i;
    var lpos: vec3<f32>;
    var radius: f32;
    var to_l: vec3<f32>;
    var d2_1: f32;
    var r2_: f32;
    var dist_1: f32;
    var L: vec3<f32>;
    var ndl_l: f32;
    var ratio: f32;
    var win: f32;
    var att_1: f32;
    var lcol: vec3<f32>;
    var H_l: vec3<f32>;
    var nh_l: f32;
    var spec_s: f32;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv: vec2<f32>;
    var local_41: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_42: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var encoded: vec3<f32>;

    let _e197 = draw;
    blend_1 = u32((_e197.params.x + 0.5f));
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
    let _e222 = draw;
    up_10 = normalize(_e222.up.xyz);
    let _e227 = draw;
    sun_8 = normalize(_e227.sun.xyz);
    let _e232 = frame;
    let _e235 = v_position_1;
    to_eye = (_e232.eye.xyz - _e235);
    let _e238 = to_eye;
    eye_dist = length(_e238);
    let _e241 = to_eye;
    let _e242 = eye_dist;
    view = vec3<f32>((_e241 / vec3(max(_e242, 0.0001f))));
    let _e250 = v_normal_1;
    let _e251 = v_normal_1;
    if (dot(_e250, _e251) > 0.00000001f) {
        {
            let _e255 = v_normal_1;
            n_geom = normalize(_e255);
        }
    } else {
        {
            let _e257 = dp1_quad;
            let _e258 = dp2_quad;
            fn_ = cross(_e257, _e258);
            let _e261 = fn_;
            let _e262 = fn_;
            if (dot(_e261, _e262) > 0.0000000001f) {
                let _e266 = fn_;
                local_14 = vec3<f32>(normalize(_e266));
            } else {
                let _e269 = up_10;
                local_14 = _e269;
            }
            let _e271 = local_14;
            n_geom = _e271;
        }
    }
    let _e272 = blend_1;
    let _e274 = flags;
    let _e279 = flags;
    let _e284 = n_geom;
    let _e285 = view;
    if ((((_e272 == kCoverage) || ((_e274 & kFlagAnimFlag) != 0u)) && ((_e279 & kFlagBillboard) == 0u)) && (dot(_e284, _e285) < 0f)) {
        {
            let _e290 = n_geom;
            n_geom = -(_e290);
        }
    }
    let _e292 = frame;
    if (_e292.sun_color.w >= 0f) {
        let _e297 = frame;
        local_15 = _e297.sun_color.xyz;
    } else {
        local_15 = kSunColour;
    }
    let _e301 = local_15;
    sun_col = _e301;
    let _e303 = frame;
    if (_e303.sun_color.w >= 0f) {
        let _e308 = frame;
        local_16 = _e308.sky_color.xyz;
    } else {
        local_16 = kSkyColour;
    }
    let _e312 = local_16;
    sky_col = _e312;
    let _e314 = frame;
    if (_e314.sun_color.w >= 0f) {
        let _e319 = frame;
        local_17 = _e319.ground_color.xyz;
    } else {
        local_17 = kGroundColour;
    }
    let _e323 = local_17;
    gnd_col = _e323;
    let _e325 = frame;
    if (_e325.sun_color.w >= 0f) {
        let _e330 = frame;
        local_18 = clamp(_e330.sun_color.w, 0f, 1f);
    } else {
        let _e336 = frame;
        local_18 = clamp(_e336.shadow.z, 0f, 1f);
    }
    let _e343 = local_18;
    shadow_scale = _e343;
    let _e362 = v_uv0_1;
    let _e363 = draw;
    uv_b_saved = (_e362 * _e363.tint.zw);
    let _e379 = flags;
    if ((_e379 & kFlagTextured) != 0u) {
        {
            let _e390 = frame;
            hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e390.shadow_bias.z > 0.5f));
            let _e397 = hex_global;
            let _e398 = flags;
            let _e406 = flags;
            if ((_e397 && ((_e398 & 12u) != 0u)) && ((_e406 & 1048608u) == 0u)) {
                {
                    let _e416 = n_geom;
                    let _e417 = up_10;
                    ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e416, _e417)));
                    let _e425 = eye_dist;
                    dist_w = (1f - smoothstep(180f, 220f, f32(_e425)));
                    let _e430 = ny_w;
                    let _e431 = dist_w;
                    hex_blend = (_e430 * _e431);
                }
            }
            let _e433 = hex_blend;
            use_hex = (_e433 > 0.001f);
            let _e436 = v_uv0_1;
            let _e437 = draw;
            uv_a = (_e436 * _e437.tint.xy);
            let _e442 = hex_global;
            if _e442 {
                {
                    let _e443 = uv0_dx_quad;
                    let _e444 = draw;
                    uv_a_dx = (_e443 * _e444.tint.xy);
                    let _e449 = uv0_dy_quad;
                    let _e450 = draw;
                    uv_a_dy = (_e449 * _e450.tint.xy);
                    let _e455 = use_hex;
                    if _e455 {
                        {
                            loop {
                                {
                                    let _e457 = uv_a;
                                    let _e460 = hex_tile_setup(_e457, (&_bw));
                                    hex_a = _e460;
                                    let _e461 = hex_a;
                                    let _e463 = hex_a;
                                    let _e465 = uv_a_dx;
                                    let _e466 = hex_rot_v(_e463.cs1_, _e465);
                                    let _e467 = hex_a;
                                    let _e469 = uv_a_dy;
                                    let _e470 = hex_rot_v(_e467.cs1_, _e469);
                                    let _e471 = textureSampleGrad(albedo_tex, albedo_smp, _e461.uv1_, _e466, _e470);
                                    _c1_ = _e471;
                                    let _e473 = hex_a;
                                    let _e475 = hex_a;
                                    let _e477 = uv_a_dx;
                                    let _e478 = hex_rot_v(_e475.cs2_, _e477);
                                    let _e479 = hex_a;
                                    let _e481 = uv_a_dy;
                                    let _e482 = hex_rot_v(_e479.cs2_, _e481);
                                    let _e483 = textureSampleGrad(albedo_tex, albedo_smp, _e473.uv2_, _e478, _e482);
                                    _c2_ = _e483;
                                    let _e485 = hex_a;
                                    let _e487 = hex_a;
                                    let _e489 = uv_a_dx;
                                    let _e490 = hex_rot_v(_e487.cs3_, _e489);
                                    let _e491 = hex_a;
                                    let _e493 = uv_a_dy;
                                    let _e494 = hex_rot_v(_e491.cs3_, _e493);
                                    let _e495 = textureSampleGrad(albedo_tex, albedo_smp, _e485.uv3_, _e490, _e494);
                                    _c3_ = _e495;
                                    let _e497 = _c1_;
                                    let _e498 = _c2_;
                                    let _e499 = _c3_;
                                    let _e500 = _bw;
                                    let _e501 = hex_tile_weights(_e497, _e498, _e499, _e500);
                                    hex_w_a = _e501;
                                    let _e502 = _c1_;
                                    let _e503 = hex_w_a;
                                    let _e506 = _c2_;
                                    let _e507 = hex_w_a;
                                    let _e511 = _c3_;
                                    let _e512 = hex_w_a;
                                    t = (((_e502 * _e503.x) + (_e506 * _e507.y)) + (_e511 * _e512.z));
                                }
                                if true {
                                    break;
                                }
                            }
                            let _e518 = hex_blend;
                            if (_e518 < 0.999f) {
                                {
                                    let _e521 = uv_a;
                                    let _e522 = uv_a_dx;
                                    let _e523 = uv_a_dy;
                                    let _e524 = textureSampleGrad(albedo_tex, albedo_smp, _e521, _e522, _e523);
                                    let _e525 = t;
                                    let _e526 = hex_blend;
                                    t = mix(_e524, _e525, vec4(_e526));
                                }
                            }
                        }
                    } else {
                        {
                            let _e529 = uv_a;
                            let _e530 = uv_a_dx;
                            let _e531 = uv_a_dy;
                            let _e532 = textureSampleGrad(albedo_tex, albedo_smp, _e529, _e530, _e531);
                            t = _e532;
                        }
                    }
                }
            } else {
                {
                    let _e533 = uv_a;
                    let _e534 = textureSample(albedo_tex, albedo_smp, _e533);
                    t = _e534;
                }
            }
            let _e537 = flags;
            if ((kWorldPassMode != 2i) && ((_e537 & 12u) != 0u)) {
                {
                    let _e545 = v_uv0_1;
                    let _e546 = draw;
                    uv_b = (_e545 * _e546.tint.zw);
                    let _e551 = uv_b;
                    uv_b_saved = _e551;
                    let _e553 = hex_global;
                    if _e553 {
                        {
                            let _e554 = uv0_dx_quad;
                            let _e555 = draw;
                            uv_b_dx = (_e554 * _e555.tint.zw);
                            let _e560 = uv0_dy_quad;
                            let _e561 = draw;
                            uv_b_dy = (_e560 * _e561.tint.zw);
                            let _e566 = use_hex;
                            if _e566 {
                                {
                                    loop {
                                        {
                                            let _e568 = uv_b;
                                            let _e571 = hex_tile_setup(_e568, (&_bw_1));
                                            hex_b = _e571;
                                            let _e572 = hex_b;
                                            let _e574 = hex_b;
                                            let _e576 = uv_b_dx;
                                            let _e577 = hex_rot_v(_e574.cs1_, _e576);
                                            let _e578 = hex_b;
                                            let _e580 = uv_b_dy;
                                            let _e581 = hex_rot_v(_e578.cs1_, _e580);
                                            let _e582 = textureSampleGrad(layer_b_tex, layer_b_smp, _e572.uv1_, _e577, _e581);
                                            _c1_1 = _e582;
                                            let _e584 = hex_b;
                                            let _e586 = hex_b;
                                            let _e588 = uv_b_dx;
                                            let _e589 = hex_rot_v(_e586.cs2_, _e588);
                                            let _e590 = hex_b;
                                            let _e592 = uv_b_dy;
                                            let _e593 = hex_rot_v(_e590.cs2_, _e592);
                                            let _e594 = textureSampleGrad(layer_b_tex, layer_b_smp, _e584.uv2_, _e589, _e593);
                                            _c2_1 = _e594;
                                            let _e596 = hex_b;
                                            let _e598 = hex_b;
                                            let _e600 = uv_b_dx;
                                            let _e601 = hex_rot_v(_e598.cs3_, _e600);
                                            let _e602 = hex_b;
                                            let _e604 = uv_b_dy;
                                            let _e605 = hex_rot_v(_e602.cs3_, _e604);
                                            let _e606 = textureSampleGrad(layer_b_tex, layer_b_smp, _e596.uv3_, _e601, _e605);
                                            _c3_1 = _e606;
                                            let _e608 = _c1_1;
                                            let _e609 = _c2_1;
                                            let _e610 = _c3_1;
                                            let _e611 = _bw_1;
                                            let _e612 = hex_tile_weights(_e608, _e609, _e610, _e611);
                                            hex_w_b = _e612;
                                            let _e613 = _c1_1;
                                            let _e614 = hex_w_b;
                                            let _e617 = _c2_1;
                                            let _e618 = hex_w_b;
                                            let _e622 = _c3_1;
                                            let _e623 = hex_w_b;
                                            b = (((_e613 * _e614.x) + (_e617 * _e618.y)) + (_e622 * _e623.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e629 = hex_blend;
                                    if (_e629 < 0.999f) {
                                        {
                                            let _e632 = uv_b;
                                            let _e633 = uv_b_dx;
                                            let _e634 = uv_b_dy;
                                            let _e635 = textureSampleGrad(layer_b_tex, layer_b_smp, _e632, _e633, _e634);
                                            let _e636 = b;
                                            let _e637 = hex_blend;
                                            b = mix(_e635, _e636, vec4(_e637));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e640 = uv_b;
                                    let _e641 = uv_b_dx;
                                    let _e642 = uv_b_dy;
                                    let _e643 = textureSampleGrad(layer_b_tex, layer_b_smp, _e640, _e641, _e642);
                                    b = _e643;
                                }
                            }
                        }
                    } else {
                        {
                            let _e644 = uv_b;
                            let _e645 = textureSample(layer_b_tex, layer_b_smp, _e644);
                            b = _e645;
                        }
                    }
                    let _e646 = flags;
                    if ((_e646 & kFlagSplat) != 0u) {
                        {
                            let _e650 = v_uv1_1;
                            let _e651 = textureSample(splat_map_tex, splat_map_smp, _e650);
                            sp = _e651;
                            let _e653 = sp;
                            layer_b_w = clamp(_e653.x, 0f, 1f);
                            let _e658 = t;
                            let _e659 = b;
                            let _e660 = layer_b_w;
                            t = mix(_e658, _e659, vec4(_e660));
                            let _e663 = flags;
                            if ((_e663 & kFlagLayerC) != 0u) {
                                {
                                    let _e667 = draw;
                                    tc = unpack2x16float(bitcast<u32>(_e667.params.w));
                                    let _e673 = tc;
                                    if (abs(_e673.x) < 0.0001f) {
                                        let _e679 = draw;
                                        tc.x = _e679.tint.z;
                                    }
                                    let _e682 = tc;
                                    if (abs(_e682.y) < 0.0001f) {
                                        let _e688 = draw;
                                        tc.y = _e688.tint.w;
                                    }
                                    let _e691 = v_uv0_1;
                                    let _e692 = tc;
                                    uv_c = (_e691 * _e692);
                                    let _e696 = hex_global;
                                    if _e696 {
                                        {
                                            let _e697 = uv0_dx_quad;
                                            let _e698 = tc;
                                            uv_c_dx = (_e697 * _e698);
                                            let _e701 = uv0_dy_quad;
                                            let _e702 = tc;
                                            uv_c_dy = (_e701 * _e702);
                                            let _e705 = use_hex;
                                            if _e705 {
                                                {
                                                    loop {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e709 = uv_c;
                                                                    let _e712 = hex_tile_setup(_e709, (&_bw_2));
                                                                    _hs = _e712;
                                                                    let _e713 = _hs;
                                                                    let _e715 = _hs;
                                                                    let _e717 = uv_c_dx;
                                                                    let _e718 = hex_rot_v(_e715.cs1_, _e717);
                                                                    let _e719 = _hs;
                                                                    let _e721 = uv_c_dy;
                                                                    let _e722 = hex_rot_v(_e719.cs1_, _e721);
                                                                    let _e723 = textureSampleGrad(layer_c_tex, layer_c_smp, _e713.uv1_, _e718, _e722);
                                                                    _c1_2 = _e723;
                                                                    let _e725 = _hs;
                                                                    let _e727 = _hs;
                                                                    let _e729 = uv_c_dx;
                                                                    let _e730 = hex_rot_v(_e727.cs2_, _e729);
                                                                    let _e731 = _hs;
                                                                    let _e733 = uv_c_dy;
                                                                    let _e734 = hex_rot_v(_e731.cs2_, _e733);
                                                                    let _e735 = textureSampleGrad(layer_c_tex, layer_c_smp, _e725.uv2_, _e730, _e734);
                                                                    _c2_2 = _e735;
                                                                    let _e737 = _hs;
                                                                    let _e739 = _hs;
                                                                    let _e741 = uv_c_dx;
                                                                    let _e742 = hex_rot_v(_e739.cs3_, _e741);
                                                                    let _e743 = _hs;
                                                                    let _e745 = uv_c_dy;
                                                                    let _e746 = hex_rot_v(_e743.cs3_, _e745);
                                                                    let _e747 = textureSampleGrad(layer_c_tex, layer_c_smp, _e737.uv3_, _e742, _e746);
                                                                    _c3_2 = _e747;
                                                                    let _e749 = _c1_2;
                                                                    let _e750 = _c2_2;
                                                                    let _e751 = _c3_2;
                                                                    let _e752 = _bw_2;
                                                                    let _e753 = hex_tile_weights(_e749, _e750, _e751, _e752);
                                                                    _hw = _e753;
                                                                    let _e754 = _c1_2;
                                                                    let _e755 = _hw;
                                                                    let _e758 = _c2_2;
                                                                    let _e759 = _hw;
                                                                    let _e763 = _c3_2;
                                                                    let _e764 = _hw;
                                                                    c_9 = (((_e754 * _e755.x) + (_e758 * _e759.y)) + (_e763 * _e764.z));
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
                                                    let _e772 = hex_blend;
                                                    if (_e772 < 0.999f) {
                                                        {
                                                            let _e775 = uv_c;
                                                            let _e776 = uv_c_dx;
                                                            let _e777 = uv_c_dy;
                                                            let _e778 = textureSampleGrad(layer_c_tex, layer_c_smp, _e775, _e776, _e777);
                                                            let _e779 = c_9;
                                                            let _e780 = hex_blend;
                                                            c_9 = mix(_e778, _e779, vec4(_e780));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e783 = uv_c;
                                                    let _e784 = uv_c_dx;
                                                    let _e785 = uv_c_dy;
                                                    let _e786 = textureSampleGrad(layer_c_tex, layer_c_smp, _e783, _e784, _e785);
                                                    c_9 = _e786;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e787 = uv_c;
                                            let _e788 = textureSample(layer_c_tex, layer_c_smp, _e787);
                                            c_9 = _e788;
                                        }
                                    }
                                    let _e789 = sp;
                                    let _e791 = c_9;
                                    wc = clamp((_e789.y * _e791.w), 0f, 1f);
                                    let _e798 = wc;
                                    layer_c_w = _e798;
                                    let _e799 = t;
                                    let _e800 = c_9;
                                    let _e801 = wc;
                                    t = mix(_e799, _e800, vec4(_e801));
                                }
                            }
                        }
                    } else {
                        {
                            let _e808 = eye_dist;
                            let _e813 = flags;
                            let _e818 = flags;
                            if (((!(kEnvProbe) && (!(kMobileFast) || (_e808 < 50f))) && ((_e813 & kFlagRoad) != 0u)) && ((_e818 & kFlagRoadNoise) != 0u)) {
                                {
                                    let _e823 = v_uv0_1;
                                    let _e826 = textureSample(splat_map_tex, splat_map_smp, (_e823 * 0.5f));
                                    road_noise_luma = dot(_e826.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                    let _e833 = road_noise_luma;
                                    noise_edge = ((_e833 - 0.5f) * 0.3f);
                                }
                            }
                            let _e838 = v_colour_1;
                            raw_b = clamp(_e838.x, 0f, 1f);
                            let _e846 = raw_b;
                            let _e851 = raw_b;
                            edge_mask_b = (smoothstep(0f, 0.12f, _e846) * (1f - smoothstep(0.88f, 1f, _e851)));
                            let _e856 = raw_b;
                            let _e857 = noise_edge;
                            let _e858 = edge_mask_b;
                            layer_b_w = clamp((_e856 + (_e857 * _e858)), 0f, 1f);
                            let _e864 = t;
                            let _e865 = b;
                            let _e866 = layer_b_w;
                            t = mix(_e864, _e865, vec4(_e866));
                            let _e869 = flags;
                            let _e873 = flags;
                            if (((_e869 & kFlagRoad) != 0u) && ((_e873 & kFlagLayerC) != 0u)) {
                                {
                                    let _e878 = draw;
                                    tc_1 = unpack2x16float(bitcast<u32>(_e878.params.w));
                                    let _e884 = tc_1;
                                    if (abs(_e884.x) < 0.0001f) {
                                        let _e890 = draw;
                                        tc_1.x = _e890.tint.z;
                                    }
                                    let _e893 = tc_1;
                                    if (abs(_e893.y) < 0.0001f) {
                                        let _e899 = draw;
                                        tc_1.y = _e899.tint.w;
                                    }
                                    let _e902 = v_uv0_1;
                                    let _e903 = tc_1;
                                    let _e905 = textureSample(layer_c_tex, layer_c_smp, (_e902 * _e903));
                                    c_10 = _e905;
                                    let _e907 = v_colour_1;
                                    raw_c = clamp(_e907.y, 0f, 1f);
                                    let _e915 = raw_c;
                                    let _e920 = raw_c;
                                    edge_mask_c = (smoothstep(0f, 0.12f, _e915) * (1f - smoothstep(0.88f, 1f, _e920)));
                                    let _e925 = raw_c;
                                    let _e926 = noise_edge;
                                    let _e927 = edge_mask_c;
                                    layer_c_w = clamp((_e925 + (_e926 * _e927)), 0f, 1f);
                                    let _e933 = t;
                                    let _e934 = c_10;
                                    let _e935 = layer_c_w;
                                    t = mix(_e933, _e934, vec4(_e935));
                                }
                            }
                        }
                    }
                }
            }
            let _e942 = flags;
            if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e942 & kFlagRoad) != 0u)) {
                {
                    let _e947 = flags;
                    let _e952 = eye_dist;
                    if (((_e947 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e952 < 50f))) {
                        {
                            let _e957 = road_noise_luma;
                            if (_e957 >= 0f) {
                                let _e960 = road_noise_luma;
                                local_19 = _e960;
                            } else {
                                let _e961 = v_uv0_1;
                                let _e964 = textureSample(splat_map_tex, splat_map_smp, (_e961 * 0.5f));
                                local_19 = dot(_e964.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                            }
                            let _e972 = local_19;
                            rn_spec = _e972;
                            let _e974 = road_spec_mod;
                            let _e977 = rn_spec;
                            road_spec_mod = (_e974 * mix(0.88f, 1.12f, _e977));
                        }
                    }
                    let _e980 = flags;
                    let _e985 = eye_dist;
                    if (((_e980 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e985 < 85f))) {
                        {
                            let _e990 = v_uv1_1;
                            let _e991 = textureSample(spec_map_tex, spec_map_smp, _e990);
                            r_mod = _e991.xyz;
                            let _e994 = t;
                            let _e996 = t;
                            let _e1002 = r_mod;
                            let _e1009 = (_e996.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e1002), vec3(0.75f), vec3(1.22f)));
                            t.x = _e1009.x;
                            t.y = _e1009.y;
                            t.z = _e1009.z;
                            let _e1016 = road_spec_mod;
                            let _e1019 = r_mod;
                            road_spec_mod = (_e1016 * mix(0.86f, 1.14f, dot(_e1019, vec3(0.3333f))));
                        }
                    }
                }
            }
        }
    } else {
        let _e1025 = flags;
        if ((_e1025 & kFlagVertexLit) != 0u) {
            {
                let _e1029 = v_colour_1;
                let _e1034 = draw;
                let _e1037 = (pow(_e1029.xyz, vec3(2.2f)) * _e1034.tint.xyz);
                let _e1038 = v_colour_1;
                t = vec4<f32>(_e1037.x, _e1037.y, _e1037.z, _e1038.w);
            }
        } else {
            {
                let _e1044 = draw;
                let _e1046 = _e1044.tint.xyz;
                t = vec4<f32>(_e1046.x, _e1046.y, _e1046.z, 1f);
            }
        }
    }
    let _e1052 = n_geom;
    n_12 = _e1052;
    let _e1059 = flags;
    let _e1064 = flags;
    let _e1069 = flags;
    let _e1077 = flags;
    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e1059 & kFlagNormalMap) != 0u)) && ((_e1064 & kFlagBillboard) == 0u)) && ((_e1069 & 12u) != 0u)) && ((_e1077 & kFlagRoadModulate) == 0u)) {
        {
            let _e1082 = flags;
            let _e1089 = flags;
            explicit_norm_b = (((_e1082 & 1081344u) == 0u) && ((_e1089 & kFlagWaterNormalB) != 0u));
            let _e1095 = explicit_norm_b;
            if _e1095 {
                {
                    spec_slot_is_norm_b = true;
                }
            } else {
                let _e1097 = flags;
                if ((_e1097 & kFlagSpecMap) != 0u) {
                    {
                        let _e1104 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                        sp_avg = _e1104;
                        let _e1106 = sp_avg;
                        let _e1110 = sp_avg;
                        let _e1115 = sp_avg;
                        let _e1123 = sp_avg;
                        if ((((_e1106.z < 0.001f) && (_e1110.w > 0.995f)) && (abs((_e1115.x - 0.5f)) < 0.2f)) && (abs((_e1123.y - 0.5f)) < 0.2f)) {
                            {
                                spec_slot_is_norm_b = true;
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1133 = flags;
    let _e1138 = flags;
    let _e1143 = draw;
    if (((!(kEnvProbe) && ((_e1133 & kFlagNormalMap) != 0u)) && ((_e1138 & kFlagBillboard) == 0u)) && (_e1143.params.z < 0.5f)) {
        {
            if kMobileFast {
                let _e1149 = flags;
                if ((_e1149 & kFlagRoad) != 0u) {
                    local_20 = 55f;
                } else {
                    local_20 = 45f;
                }
                let _e1156 = local_20;
                local_22 = _e1156;
            } else {
                let _e1157 = flags;
                if ((_e1157 & kFlagRoad) != 0u) {
                    local_21 = 95f;
                } else {
                    local_21 = 75f;
                }
                let _e1164 = local_21;
                local_22 = _e1164;
            }
            let _e1166 = local_22;
            nm_near = _e1166;
            if kMobileFast {
                let _e1168 = flags;
                if ((_e1168 & kFlagRoad) != 0u) {
                    local_23 = 95f;
                } else {
                    local_23 = 80f;
                }
                let _e1175 = local_23;
                local_25 = _e1175;
            } else {
                let _e1176 = flags;
                if ((_e1176 & kFlagRoad) != 0u) {
                    local_24 = 165f;
                } else {
                    local_24 = 130f;
                }
                let _e1183 = local_24;
                local_25 = _e1183;
            }
            let _e1185 = local_25;
            nm_far = _e1185;
            let _e1188 = nm_near;
            let _e1189 = nm_far;
            let _e1190 = eye_dist;
            fade_nm = (1f - smoothstep(_e1188, _e1189, _e1190));
            let _e1194 = fade_nm;
            if (_e1194 > 0.001f) {
                {
                    let _e1202 = frame;
                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e1202.shadow_bias.z > 0.5f));
                    let _e1209 = v_uv0_1;
                    let _e1210 = draw;
                    nm_uv = (_e1209 * _e1210.tint.xy);
                    let _e1215 = uv0_dx_quad;
                    let _e1216 = draw;
                    nm_dx = (_e1215 * _e1216.tint.xy);
                    let _e1221 = uv0_dy_quad;
                    let _e1222 = draw;
                    nm_dy = (_e1221 * _e1222.tint.xy);
                    let _e1228 = hex_global_nm;
                    if _e1228 {
                        {
                            let _e1229 = use_hex;
                            if _e1229 {
                                {
                                    loop {
                                        {
                                            let _e1230 = hex_a;
                                            let _e1232 = hex_a;
                                            let _e1234 = hex_a;
                                            let _e1236 = nm_dx;
                                            let _e1237 = hex_rot_v(_e1234.cs1_, _e1236);
                                            let _e1238 = hex_a;
                                            let _e1240 = nm_dy;
                                            let _e1241 = hex_rot_v(_e1238.cs1_, _e1240);
                                            let _e1242 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1232.uv1_, _e1237, _e1241);
                                            let _e1249 = hex_rot_t(_e1230.cs1_, ((_e1242.xy * 2f) - vec2(1f)));
                                            _n1_ = _e1249;
                                            let _e1251 = hex_a;
                                            let _e1253 = hex_a;
                                            let _e1255 = hex_a;
                                            let _e1257 = nm_dx;
                                            let _e1258 = hex_rot_v(_e1255.cs2_, _e1257);
                                            let _e1259 = hex_a;
                                            let _e1261 = nm_dy;
                                            let _e1262 = hex_rot_v(_e1259.cs2_, _e1261);
                                            let _e1263 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1253.uv2_, _e1258, _e1262);
                                            let _e1270 = hex_rot_t(_e1251.cs2_, ((_e1263.xy * 2f) - vec2(1f)));
                                            _n2_ = _e1270;
                                            let _e1272 = hex_a;
                                            let _e1274 = hex_a;
                                            let _e1276 = hex_a;
                                            let _e1278 = nm_dx;
                                            let _e1279 = hex_rot_v(_e1276.cs3_, _e1278);
                                            let _e1280 = hex_a;
                                            let _e1282 = nm_dy;
                                            let _e1283 = hex_rot_v(_e1280.cs3_, _e1282);
                                            let _e1284 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1274.uv3_, _e1279, _e1283);
                                            let _e1291 = hex_rot_t(_e1272.cs3_, ((_e1284.xy * 2f) - vec2(1f)));
                                            _n3_ = _e1291;
                                            let _e1293 = _n1_;
                                            let _e1294 = hex_w_a;
                                            let _e1297 = _n2_;
                                            let _e1298 = hex_w_a;
                                            let _e1302 = _n3_;
                                            let _e1303 = hex_w_a;
                                            nm_dxy = (((_e1293 * _e1294.x) + (_e1297 * _e1298.y)) + (_e1302 * _e1303.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1309 = hex_blend;
                                    if (_e1309 < 0.999f) {
                                        {
                                            let _e1312 = nm_uv;
                                            let _e1313 = nm_dx;
                                            let _e1314 = nm_dy;
                                            let _e1315 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1312, _e1313, _e1314);
                                            let _e1322 = nm_dxy;
                                            let _e1323 = hex_blend;
                                            nm_dxy = mix(((_e1315.xy * 2f) - vec2(1f)), _e1322, vec2(_e1323));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1326 = nm_uv;
                                    let _e1327 = nm_dx;
                                    let _e1328 = nm_dy;
                                    let _e1329 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1326, _e1327, _e1328);
                                    nm_dxy = ((_e1329.xy * 2f) - vec2(1f));
                                }
                            }
                        }
                    } else {
                        {
                            let _e1336 = nm_uv;
                            let _e1337 = nm_dx;
                            let _e1338 = nm_dy;
                            let _e1339 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1336, _e1337, _e1338);
                            nm_dxy = ((_e1339.xy * 2f) - vec2(1f));
                        }
                    }
                    let _e1346 = n_geom;
                    let _e1347 = dp1_quad;
                    let _e1348 = dp2_quad;
                    let _e1349 = nm_dx;
                    let _e1350 = nm_dy;
                    let _e1351 = nm_dxy;
                    let _e1352 = perturb_normal_dxy_dp_duv(_e1346, _e1347, _e1348, _e1349, _e1350, _e1351);
                    np = _e1352;
                    let _e1356 = spec_slot_is_norm_b;
                    let _e1357 = layer_b_w;
                    if (_e1356 && (_e1357 > 0.01f)) {
                        {
                            let _e1361 = uv0_dx_quad;
                            let _e1362 = draw;
                            sb_dx = (_e1361 * _e1362.tint.zw);
                            let _e1367 = uv0_dy_quad;
                            let _e1368 = draw;
                            sb_dy = (_e1367 * _e1368.tint.zw);
                            let _e1374 = hex_global_nm;
                            let _e1375 = use_hex;
                            if (_e1374 && _e1375) {
                                {
                                    loop {
                                        {
                                            let _e1377 = hex_b;
                                            let _e1379 = hex_b;
                                            let _e1381 = hex_b;
                                            let _e1383 = sb_dx;
                                            let _e1384 = hex_rot_v(_e1381.cs1_, _e1383);
                                            let _e1385 = hex_b;
                                            let _e1387 = sb_dy;
                                            let _e1388 = hex_rot_v(_e1385.cs1_, _e1387);
                                            let _e1389 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1379.uv1_, _e1384, _e1388);
                                            let _e1396 = hex_rot_t(_e1377.cs1_, ((_e1389.xy * 2f) - vec2(1f)));
                                            _n1_1 = _e1396;
                                            let _e1398 = hex_b;
                                            let _e1400 = hex_b;
                                            let _e1402 = hex_b;
                                            let _e1404 = sb_dx;
                                            let _e1405 = hex_rot_v(_e1402.cs2_, _e1404);
                                            let _e1406 = hex_b;
                                            let _e1408 = sb_dy;
                                            let _e1409 = hex_rot_v(_e1406.cs2_, _e1408);
                                            let _e1410 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1400.uv2_, _e1405, _e1409);
                                            let _e1417 = hex_rot_t(_e1398.cs2_, ((_e1410.xy * 2f) - vec2(1f)));
                                            _n2_1 = _e1417;
                                            let _e1419 = hex_b;
                                            let _e1421 = hex_b;
                                            let _e1423 = hex_b;
                                            let _e1425 = sb_dx;
                                            let _e1426 = hex_rot_v(_e1423.cs3_, _e1425);
                                            let _e1427 = hex_b;
                                            let _e1429 = sb_dy;
                                            let _e1430 = hex_rot_v(_e1427.cs3_, _e1429);
                                            let _e1431 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1421.uv3_, _e1426, _e1430);
                                            let _e1438 = hex_rot_t(_e1419.cs3_, ((_e1431.xy * 2f) - vec2(1f)));
                                            _n3_1 = _e1438;
                                            let _e1440 = _n1_1;
                                            let _e1441 = hex_w_b;
                                            let _e1444 = _n2_1;
                                            let _e1445 = hex_w_b;
                                            let _e1449 = _n3_1;
                                            let _e1450 = hex_w_b;
                                            nm_b_dxy = (((_e1440 * _e1441.x) + (_e1444 * _e1445.y)) + (_e1449 * _e1450.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1456 = hex_blend;
                                    if (_e1456 < 0.999f) {
                                        {
                                            let _e1459 = uv_b_saved;
                                            let _e1460 = sb_dx;
                                            let _e1461 = sb_dy;
                                            let _e1462 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1459, _e1460, _e1461);
                                            let _e1469 = nm_b_dxy;
                                            let _e1470 = hex_blend;
                                            nm_b_dxy = mix(((_e1462.xy * 2f) - vec2(1f)), _e1469, vec2(_e1470));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1473 = uv_b_saved;
                                    let _e1474 = sb_dx;
                                    let _e1475 = sb_dy;
                                    let _e1476 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1473, _e1474, _e1475);
                                    nm_b_dxy = ((_e1476.xy * 2f) - vec2(1f));
                                }
                            }
                            let _e1483 = n_geom;
                            let _e1484 = dp1_quad;
                            let _e1485 = dp2_quad;
                            let _e1486 = sb_dx;
                            let _e1487 = sb_dy;
                            let _e1488 = nm_b_dxy;
                            let _e1489 = perturb_normal_dxy_dp_duv(_e1483, _e1484, _e1485, _e1486, _e1487, _e1488);
                            np_b = _e1489;
                            let _e1491 = np;
                            let _e1492 = np_b;
                            let _e1493 = layer_b_w;
                            np = normalize(mix(_e1491, _e1492, vec3(_e1493)));
                        }
                    }
                    let _e1497 = spec_slot_is_norm_b;
                    let _e1499 = flags;
                    let _e1504 = layer_b_w;
                    let _e1507 = layer_c_w;
                    if ((!(_e1497) && ((_e1499 & kFlagRoad) != 0u)) && ((_e1504 > 0.01f) || (_e1507 > 0.01f))) {
                        {
                            let _e1512 = nm_strength;
                            let _e1515 = layer_b_w;
                            let _e1519 = layer_c_w;
                            nm_strength = (_e1512 * (mix(1f, 0.58f, _e1515) * mix(1f, 0.45f, _e1519)));
                        }
                    }
                    let _e1523 = n_geom;
                    let _e1524 = np;
                    let _e1525 = fade_nm;
                    let _e1526 = nm_strength;
                    n_12 = normalize(mix(_e1523, _e1524, vec3((_e1525 * _e1526))));
                }
            }
        }
    }
    let _e1534 = flags;
    let _e1539 = spec_slot_is_norm_b;
    let _e1542 = flags;
    let _e1547 = flags;
    let _e1555 = flags;
    has_real_spec = ((((!(kEnvProbe) && ((_e1534 & kFlagSpecMap) != 0u)) && !(_e1539)) && ((_e1542 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e1547 & 12u) != 0u)) && ((_e1555 & kFlagNormalMap) != 0u))));
    let _e1563 = has_real_spec;
    if _e1563 {
        {
            let _e1564 = v_uv0_1;
            let _e1565 = draw;
            sp_uv = (_e1564 * _e1565.tint.xy);
            let _e1570 = uv0_dx_quad;
            let _e1571 = draw;
            sp_dx = (_e1570 * _e1571.tint.xy);
            let _e1576 = uv0_dy_quad;
            let _e1577 = draw;
            sp_dy = (_e1576 * _e1577.tint.xy);
            let _e1585 = frame;
            let _e1591 = use_hex;
            if (((kEnableHexTiling && !(kMobileFast)) && (_e1585.shadow_bias.z > 0.5f)) && _e1591) {
                {
                    loop {
                        {
                            let _e1593 = hex_a;
                            let _e1595 = hex_a;
                            let _e1597 = sp_dx;
                            let _e1598 = hex_rot_v(_e1595.cs1_, _e1597);
                            let _e1599 = hex_a;
                            let _e1601 = sp_dy;
                            let _e1602 = hex_rot_v(_e1599.cs1_, _e1601);
                            let _e1603 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1593.uv1_, _e1598, _e1602);
                            _s1_ = _e1603;
                            let _e1605 = hex_a;
                            let _e1607 = hex_a;
                            let _e1609 = sp_dx;
                            let _e1610 = hex_rot_v(_e1607.cs2_, _e1609);
                            let _e1611 = hex_a;
                            let _e1613 = sp_dy;
                            let _e1614 = hex_rot_v(_e1611.cs2_, _e1613);
                            let _e1615 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1605.uv2_, _e1610, _e1614);
                            _s2_ = _e1615;
                            let _e1617 = hex_a;
                            let _e1619 = hex_a;
                            let _e1621 = sp_dx;
                            let _e1622 = hex_rot_v(_e1619.cs3_, _e1621);
                            let _e1623 = hex_a;
                            let _e1625 = sp_dy;
                            let _e1626 = hex_rot_v(_e1623.cs3_, _e1625);
                            let _e1627 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1617.uv3_, _e1622, _e1626);
                            _s3_ = _e1627;
                            let _e1629 = _s1_;
                            let _e1630 = hex_w_a;
                            let _e1633 = _s2_;
                            let _e1634 = hex_w_a;
                            let _e1638 = _s3_;
                            let _e1639 = hex_w_a;
                            sp_sample = (((_e1629 * _e1630.x) + (_e1633 * _e1634.y)) + (_e1638 * _e1639.z));
                        }
                        if true {
                            break;
                        }
                    }
                    let _e1645 = hex_blend;
                    if (_e1645 < 0.999f) {
                        {
                            let _e1648 = sp_uv;
                            let _e1649 = sp_dx;
                            let _e1650 = sp_dy;
                            let _e1651 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1648, _e1649, _e1650);
                            let _e1652 = sp_sample;
                            let _e1653 = hex_blend;
                            sp_sample = mix(_e1651, _e1652, vec4(_e1653));
                        }
                    }
                }
            } else {
                {
                    let _e1656 = sp_uv;
                    let _e1657 = sp_dx;
                    let _e1658 = sp_dy;
                    let _e1659 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1656, _e1657, _e1658);
                    sp_sample = _e1659;
                }
            }
            let _e1660 = sp_sample;
            spec_mask = dot(_e1660.xyz, vec3(0.3333f));
        }
    }
    let _e1671 = flags;
    if ((_e1671 & 1097776u) == 0u) {
        {
            let _e1684 = draw;
            lmp = unpack2x16float(bitcast<u32>(_e1684.params.w));
            let _e1690 = lmp;
            let _e1695 = lmp;
            if ((_e1690.y < -0.01f) && (_e1695.y >= -4.5f)) {
                {
                    let _e1701 = lmp;
                    refl_strength = -(_e1701.y);
                    let _e1704 = flags;
                    let _e1708 = lmp;
                    let _e1713 = lmp;
                    if ((((_e1704 & kFlagLightMap) != 0u) && (_e1708.x > 0.01f)) && (_e1713.x <= 6f)) {
                        let _e1718 = lmp;
                        lm_scale = _e1718.x;
                    }
                }
            } else {
                let _e1720 = flags;
                let _e1724 = lmp;
                let _e1729 = lmp;
                if ((((_e1720 & kFlagLightMap) != 0u) && (_e1724.x > 0.01f)) && (_e1729.x <= 6f)) {
                    {
                        let _e1734 = lmp;
                        lm_scale = _e1734.x;
                        let _e1736 = lmp;
                        let _e1740 = lmp;
                        if ((_e1736.y >= 0f) && (_e1740.y <= 0.5f)) {
                            let _e1745 = lmp;
                            ao_floor = _e1745.y;
                        }
                    }
                }
            }
        }
    }
    let _e1749 = flags;
    let _e1753 = flags;
    if (((_e1749 & kFlagAoMap) != 0u) && ((_e1753 & kFlagBillboard) == 0u)) {
        {
            let _e1758 = ao_floor;
            let _e1760 = ao_floor;
            let _e1762 = v_uv2_1;
            let _e1763 = textureSample(ao_map_tex, ao_map_smp, _e1762);
            ao = (_e1758 + ((1f - _e1760) * _e1763.y));
        }
    }
    let _e1767 = n_12;
    let _e1768 = sun_8;
    ndl = max(dot(_e1767, _e1768), 0f);
    let _e1775 = flags;
    is_bb_shadow = ((_e1775 & kFlagBillboard) != 0u);
    let _e1780 = shadow_scale;
    let _e1783 = is_bb_shadow;
    let _e1784 = ndl;
    if ((_e1780 > 0.001f) && (_e1783 || (_e1784 > 0f))) {
        {
            let _e1789 = v_position_1;
            let _e1790 = is_bb_shadow;
            if _e1790 {
                let _e1791 = up_10;
                local_26 = _e1791;
            } else {
                let _e1792 = n_geom;
                local_26 = _e1792;
            }
            let _e1794 = local_26;
            let _e1795 = is_bb_shadow;
            let _e1797 = blend_1;
            let _e1802 = blend_1;
            let _e1805 = is_bb_shadow;
            let _e1807 = eye_dist;
            let _e1812 = sun_shadow(_e1789, _e1794, (!(_e1795) && (_e1797 != kCoverage)), ((((kWorldPassMode == 2i) || (_e1802 == kCoverage)) || _e1805) || (kMobileFast && (_e1807 > 45f))));
            s_val = _e1812;
            let _e1814 = is_bb_shadow;
            if _e1814 {
                let _e1817 = s_val;
                local_27 = mix(0.32f, 1f, _e1817);
            } else {
                let _e1819 = s_val;
                local_27 = _e1819;
            }
            let _e1821 = local_27;
            raw_shade = _e1821;
        }
    }
    let _e1823 = raw_shade;
    let _e1824 = shadow_scale;
    shade = mix(1f, _e1823, _e1824);
    let _e1827 = frame;
    if (_e1827.sun_color.w >= 0f) {
        let _e1832 = frame;
        local_28 = max(_e1832.car_light_top.w, 0.01f);
    } else {
        local_28 = 1f;
    }
    let _e1839 = local_28;
    ibl_amb = _e1839;
    let _e1841 = flags;
    let _e1850 = flags;
    is_prop_pix = (((_e1841 & 896u) != 0u) && ((_e1850 & kFlagBillboard) == 0u));
    let _e1856 = is_prop_pix;
    if _e1856 {
        let _e1858 = sky_col;
        let _e1861 = gnd_col;
        local_29 = ((0.7f * _e1858) + (0.3f * _e1861));
    } else {
        let _e1864 = gnd_col;
        let _e1865 = sky_col;
        let _e1868 = n_12;
        let _e1869 = up_10;
        local_29 = mix(_e1864, _e1865, vec3((0.5f + (0.5f * dot(_e1868, _e1869)))));
    }
    let _e1876 = local_29;
    hemi_amb = _e1876;
    let _e1878 = draw;
    let _e1881 = draw;
    emissive_force = clamp(((_e1878.params.z - floor((_e1881.params.z + 0.01f))) / 0.45f), 0f, 1f);
    let _e1894 = flags;
    has_lm = ((_e1894 & kFlagLightMap) != 0u);
    let _e1899 = flags;
    has_em = ((_e1899 & kFlagEmissiveMap) != 0u);
    let _e1907 = has_lm;
    if _e1907 {
        {
            let _e1908 = frame;
            let _e1911 = emissive_force;
            lm_gain = max(_e1908.sky_color.w, _e1911);
            let _e1914 = lm_gain;
            if (_e1914 > 0.002f) {
                {
                    let _e1917 = v_uv2_1;
                    let _e1918 = sample_light_map_clamp(_e1917);
                    let _e1920 = lm_gain;
                    let _e1921 = lm_scale;
                    lm_irrad = (_e1918.xyz * (_e1920 * _e1921));
                }
            }
        }
    }
    let _e1924 = blend_1;
    let _e1926 = flags;
    let _e1936 = flags;
    is_terrain_or_road = (((_e1924 == kOpaque) && ((_e1926 & 1048588u) != 0u)) && ((_e1936 & 229424u) == 0u));
    let _e1951 = is_terrain_or_road;
    let _e1952 = v_colour_1;
    if (_e1951 && (_e1952.w < 0.995f)) {
        let _e1957 = v_colour_1;
        let _e1959 = v_colour_1;
        local_30 = (_e1957.w * _e1959.w);
    } else {
        local_30 = 1f;
    }
    let _e1964 = local_30;
    vcol_a_dark = _e1964;
    let _e1966 = t;
    let _e1968 = vcol_a_dark;
    albedo_shaded = (_e1966.xyz * _e1968);
    let _e1971 = sun_col;
    let _e1972 = ndl;
    let _e1974 = shade;
    let _e1976 = hemi_amb;
    let _e1978 = ao;
    let _e1980 = lm_irrad;
    light = (((((_e1971 * _e1972) * _e1974) + _e1976) * _e1978) + _e1980);
    let _e1983 = albedo_shaded;
    let _e1984 = light;
    let _e1986 = draw;
    colour_4 = ((_e1983 * _e1984) * _e1986.up.w);
    let _e1999 = flags;
    let _e2004 = flags;
    is_road_pix = (((kWorldPassMode != 2i) && ((_e1999 & kFlagRoad) != 0u)) && ((_e2004 & kFlagBillboard) == 0u));
    let _e2010 = is_road_pix;
    if _e2010 {
        {
            let _e2011 = t;
            let _e2013 = t;
            rb_ratio = (_e2011.x / max(_e2013.z, 0.02f));
            let _e2019 = t;
            let _e2021 = t;
            gb_ratio = (_e2019.y / max(_e2021.z, 0.02f));
            let _e2027 = t;
            let _e2029 = t;
            rg_ratio = (_e2027.x / max(_e2029.y, 0.02f));
            let _e2037 = rb_ratio;
            let _e2041 = gb_ratio;
            let _e2047 = rg_ratio;
            ochre_mask = ((smoothstep(1.35f, 1.9f, _e2037) * smoothstep(1.12f, 1.45f, _e2041)) * (1f - smoothstep(1.75f, 2.35f, _e2047)));
            let _e2052 = has_real_spec;
            if _e2052 {
                let _e2053 = ochre_mask;
                local_31 = (_e2053 * 0.35f);
            } else {
                let _e2056 = ochre_mask;
                local_31 = _e2056;
            }
            let _e2058 = local_31;
            dirt_road = _e2058;
            let _e2062 = dirt_road;
            road_asphalt_w = (1f - (0.85f * _e2062));
            let _e2068 = layer_b_w;
            let _e2072 = layer_c_w;
            let _e2075 = road_asphalt_w;
            road_layer_spec = ((mix(1f, 0.4f, _e2068) * mix(1f, 0.26f, _e2072)) * _e2075);
            let _e2079 = layer_b_w;
            let _e2083 = layer_c_w;
            let _e2088 = dirt_road;
            road_layer_gloss = ((mix(1f, 0.34f, _e2079) * mix(1f, 0.22f, _e2083)) * mix(1f, 0.35f, _e2088));
            if kEnableSsr {
                let _e2093 = spec_mask;
                let _e2096 = road_spec_mod;
                let _e2098 = road_layer_spec;
                surf_gloss = clamp((((0.18f + (0.24f * _e2093)) * _e2096) * _e2098), 0.02f, 0.44f);
            }
            let _e2106 = up_10;
            let _e2107 = sun_8;
            let _e2111 = frame;
            road_day = (smoothstep(-0.04f, 0.16f, dot(_e2106, _e2107)) * (1f - clamp(_e2111.sky_color.w, 0f, 1f)));
            let _e2120 = road_day;
            if (_e2120 > 0.001f) {
                {
                    let _e2123 = n_12;
                    let _e2124 = view;
                    nv_road = clamp(dot(_e2123, _e2124), 0f, 1f);
                    let _e2130 = view;
                    let _e2132 = n_12;
                    road_refl_dir = reflect(-(_e2130), _e2132);
                    let _e2135 = road_refl_dir;
                    let _e2136 = sun_8;
                    rs_dot = max(dot(_e2135, _e2136), 0f);
                    let _e2141 = rs_dot;
                    let _e2142 = rs_dot;
                    rs2_ = (_e2141 * _e2142);
                    if kMobileFast {
                        let _e2145 = rs2_;
                        let _e2146 = rs2_;
                        local_32 = (_e2145 * _e2146);
                    } else {
                        let _e2148 = rs_dot;
                        local_32 = pow(_e2148, 4.5f);
                    }
                    let _e2152 = local_32;
                    road_sun_align = _e2152;
                    let _e2154 = sky_col;
                    let _e2155 = ibl_amb;
                    let _e2159 = frame;
                    let _e2165 = frame;
                    let _e2170 = sun_col;
                    let _e2174 = road_sun_align;
                    road_env_col = mix((((_e2154 * _e2155) * 1.15f) + (_e2159.fog_color.xyz * 0.35f)), max((_e2165.fog_scatter.xyz * 1.45f), (_e2170 * 0.85f)), vec3(_e2174));
                    let _e2179 = nv_road;
                    omv_rd = (1f - _e2179);
                    let _e2182 = omv_rd;
                    let _e2183 = omv_rd;
                    omv_rd2_ = (_e2182 * _e2183);
                    let _e2188 = omv_rd2_;
                    let _e2189 = omv_rd2_;
                    let _e2193 = road_layer_spec;
                    let _e2195 = road_spec_mod;
                    let _e2199 = shade;
                    let _e2202 = ao;
                    let _e2204 = road_day;
                    road_env_fres = ((((((0.04f + (0.28f * (_e2188 * _e2189))) * _e2193) * _e2195) * mix(0.45f, 1f, _e2199)) * _e2202) * _e2204);
                    let _e2207 = colour_4;
                    let _e2208 = road_env_col;
                    let _e2209 = road_env_fres;
                    let _e2211 = draw;
                    colour_4 = (_e2207 + ((_e2208 * _e2209) * _e2211.up.w));
                }
            }
        }
    }
    let _e2220 = refl_strength;
    let _e2224 = flags;
    if (((kWorldPassMode != 2i) && (_e2220 > 0.01f)) && ((_e2224 & kFlagBillboard) == 0u)) {
        {
            let _e2231 = spec_mask;
            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e2231, 0f, 1f)));
            let _e2237 = is_road_pix;
            if (kEnableSsr && !(_e2237)) {
                let _e2242 = refl_mask;
                surf_gloss = clamp((0.32f + (0.36f * _e2242)), 0.3f, 0.68f);
            }
            let _e2248 = n_12;
            let _e2249 = view;
            nv_r = clamp(dot(_e2248, _e2249), 0f, 1f);
            let _e2255 = view;
            let _e2257 = n_12;
            r_dir = reflect(-(_e2255), _e2257);
            let _e2260 = r_dir;
            let _e2261 = up_10;
            r_up = dot(_e2260, _e2261);
            let _e2264 = r_up;
            if (_e2264 < 0.04f) {
                let _e2267 = r_dir;
                let _e2268 = up_10;
                let _e2270 = r_up;
                r_dir = normalize((_e2267 + (_e2268 * (0.04f - _e2270))));
            }
            let _e2277 = refl_strength;
            refl_mip = mix(2.5f, 1.2f, clamp((_e2277 * 0.45f), 0f, 1f));
            let _e2285 = frame;
            if (_e2285.shadow_far_bias.z > 0.5f) {
                let _e2290 = r_dir;
                let _e2291 = render_to_game_dir(_e2290);
                let _e2292 = refl_mip;
                let _e2293 = textureSampleLevel(environment_tex, environment_smp, _e2291, _e2292);
                local_33 = _e2293.xyz;
            } else {
                let _e2295 = gnd_col;
                let _e2296 = sky_col;
                let _e2300 = r_dir;
                let _e2301 = up_10;
                let _e2306 = ibl_amb;
                local_33 = (mix(_e2295, _e2296, vec3(smoothstep(-0.08f, 0.35f, dot(_e2300, _e2301)))) * _e2306);
            }
            let _e2309 = local_33;
            env_refl = _e2309;
            let _e2311 = n_12;
            let _e2312 = up_10;
            up_fac = clamp(((dot(_e2311, _e2312) * 0.5f) + 0.5f), 0f, 1f);
            let _e2322 = gnd_col;
            let _e2323 = sky_col;
            let _e2326 = up_fac;
            let _e2331 = ibl_amb;
            bounce_floor = ((mix(_e2322, _e2323, vec3((0.25f + (0.55f * _e2326)))) * _e2331) * 0.72f);
            let _e2336 = env_refl;
            let _e2337 = bounce_floor;
            env_refl = max(_e2336, _e2337);
            let _e2340 = nv_r;
            omv_r = (1f - _e2340);
            let _e2345 = omv_r;
            let _e2346 = omv_r;
            let _e2348 = omv_r;
            let _e2352 = refl_mask;
            let _e2354 = refl_strength;
            fres_refl = (((0.15f + (0.65f * ((_e2345 * _e2346) * _e2348))) * _e2352) * clamp((_e2354 * 0.42f), 0.18f, 0.88f));
            let _e2362 = hemi_amb;
            let _e2365 = up_fac;
            let _e2369 = refl_mask;
            satin_sheen = ((_e2362 * (0.07f + (0.08f * _e2365))) * _e2369);
            let _e2372 = colour_4;
            let _e2373 = env_refl;
            let _e2374 = fres_refl;
            let _e2378 = shade;
            let _e2381 = satin_sheen;
            let _e2383 = ao;
            let _e2385 = draw;
            colour_4 = (_e2372 + (((((_e2373 * _e2374) * mix(0.62f, 1f, _e2378)) + _e2381) * _e2383) * _e2385.up.w));
        }
    }
    let _e2390 = ndl;
    let _e2393 = flags;
    if ((_e2390 > 0f) && ((_e2393 & kFlagBillboard) == 0u)) {
        {
            let _e2398 = view;
            let _e2399 = sun_8;
            h_v = normalize((_e2398 + _e2399));
            let _e2403 = n_12;
            let _e2404 = view;
            nv_s = clamp(dot(_e2403, _e2404), 0f, 1f);
            let _e2411 = nv_s;
            omv_s = (1f - _e2411);
            let _e2414 = omv_s;
            let _e2415 = omv_s;
            omv_s2_ = (_e2414 * _e2415);
            let _e2418 = is_road_pix;
            if _e2418 {
                {
                    let _e2423 = flags;
                    if ((_e2423 & 16400u) == 0u) {
                        {
                            let _e2430 = draw;
                            rp = unpack2x16float(bitcast<u32>(_e2430.params.w));
                            let _e2436 = rp;
                            let _e2440 = rp;
                            let _e2445 = rp;
                            let _e2450 = rp;
                            if ((((_e2436.x > 0.01f) && (_e2440.x <= 4f)) && (_e2445.y >= 4f)) && (_e2450.y <= 256f)) {
                                {
                                    let _e2455 = rp;
                                    road_spec_scale = _e2455.x;
                                    let _e2457 = rp;
                                    road_gloss = _e2457.y;
                                }
                            }
                        }
                    }
                    let _e2459 = road_gloss;
                    let _e2460 = road_layer_gloss;
                    eff_gloss = max((_e2459 * _e2460), 6f);
                    if kMobileFast {
                        let _e2467 = omv_s2_;
                        let _e2468 = omv_s2_;
                        local_34 = (_e2467 * _e2468);
                    } else {
                        let _e2470 = omv_s;
                        local_34 = pow(_e2470, 3.5f);
                    }
                    let _e2474 = local_34;
                    fres_r = (0.05f + (0.42f * _e2474));
                    let _e2478 = n_12;
                    let _e2479 = h_v;
                    nh_r = max(dot(_e2478, _e2479), 0f);
                    let _e2486 = ndl;
                    let _e2490 = ndl;
                    road_sun_vis = (smoothstep(0f, 0.14f, _e2486) * mix(0.55f, 1f, _e2490));
                    let _e2494 = nh_r;
                    let _e2495 = eff_gloss;
                    let _e2499 = nh_r;
                    let _e2500 = eff_gloss;
                    let _e2509 = road_spec_scale;
                    let _e2513 = road_layer_spec;
                    let _e2515 = fres_r;
                    let _e2517 = spec_mask;
                    let _e2519 = road_spec_mod;
                    let _e2521 = road_sun_vis;
                    let _e2523 = shade;
                    spec_r = (((((((((pow(_e2494, _e2495) * 0.68f) + (pow(_e2499, max((_e2500 * 0.18f), 3.5f)) * 0.26f)) * (_e2509 / 0.72f)) * _e2513) * _e2515) * _e2517) * _e2519) * _e2521) * _e2523);
                    let _e2526 = colour_4;
                    let _e2527 = sun_col;
                    let _e2528 = spec_r;
                    let _e2530 = draw;
                    colour_4 = (_e2526 + ((_e2527 * _e2528) * _e2530.up.w));
                }
            } else {
                let _e2537 = refl_strength;
                if ((kWorldPassMode != 2i) && (_e2537 > 0.01f)) {
                    {
                        let _e2541 = n_12;
                        let _e2542 = h_v;
                        nh_g = max(dot(_e2541, _e2542), 0f);
                        let _e2549 = omv_s2_;
                        let _e2550 = omv_s;
                        fres_g = (0.14f + (0.48f * (_e2549 * _e2550)));
                        let _e2555 = nh_g;
                        let _e2560 = nh_g;
                        let _e2566 = fres_g;
                        let _e2568 = refl_mask;
                        let _e2570 = ndl;
                        let _e2572 = shade;
                        spec_g = ((((((pow(_e2555, 6.5f) * 0.42f) + (pow(_e2560, 36f) * 0.48f)) * _e2566) * _e2568) * _e2570) * _e2572);
                        let _e2575 = colour_4;
                        let _e2576 = sun_col;
                        let _e2577 = spec_g;
                        let _e2579 = draw;
                        colour_4 = (_e2575 + ((_e2576 * _e2577) * _e2579.up.w));
                    }
                } else {
                    let _e2584 = has_real_spec;
                    if _e2584 {
                        {
                            let _e2587 = layer_b_w;
                            let _e2591 = layer_c_w;
                            terrain_layer_spec = (mix(1f, 0.5f, _e2587) * mix(1f, 0.36f, _e2591));
                            let _e2597 = layer_b_w;
                            let _e2600 = layer_c_w;
                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e2597 * 0.72f) + (_e2600 * 0.88f)), 0f, 1f));
                            if kEnableSsr {
                                let _e2611 = spec_mask;
                                let _e2614 = terrain_layer_spec;
                                surf_gloss = clamp(((0.05f + (0.08f * _e2611)) * _e2614), 0f, 0.13f);
                            }
                            let _e2621 = omv_s2_;
                            let _e2622 = omv_s2_;
                            fres = (0.03f + (0.12f * (_e2621 * _e2622)));
                            let _e2627 = n_12;
                            let _e2628 = h_v;
                            let _e2632 = terrain_layer_gloss;
                            let _e2634 = fres;
                            let _e2636 = spec_mask;
                            let _e2638 = terrain_layer_spec;
                            let _e2640 = ndl;
                            let _e2642 = shade;
                            spec = ((((((pow(max(dot(_e2627, _e2628), 0f), _e2632) * _e2634) * _e2636) * _e2638) * _e2640) * _e2642) * 0.22f);
                            let _e2647 = colour_4;
                            let _e2648 = sun_col;
                            let _e2649 = spec;
                            let _e2651 = draw;
                            colour_4 = (_e2647 + ((_e2648 * _e2649) * _e2651.up.w));
                        }
                    }
                }
            }
        }
    }
    if kMobileFast {
        local_35 = 6i;
    } else {
        local_35 = 24i;
    }
    let _e2659 = local_35;
    hl_cap = _e2659;
    let _e2661 = headlights;
    let _e2667 = hl_cap;
    hl_count = min(i32((_e2661.count_night.x + 0.5f)), _e2667);
    let _e2670 = headlights;
    hl_night = _e2670.count_night.y;
    let _e2675 = hl_count;
    let _e2679 = hl_night;
    if ((!(kEnvProbe) && (_e2675 > 0i)) && (_e2679 > 0.004f)) {
        {
            loop {
                let _e2688 = i_4;
                let _e2689 = hl_count;
                if !((_e2688 < _e2689)) {
                    break;
                }
                {
                    let _e2695 = i_4;
                    let _e2698 = headlights.beams[_e2695];
                    origin = _e2698.origin_range.xyz;
                    let _e2702 = i_4;
                    let _e2705 = headlights.beams[_e2702];
                    range = _e2705.origin_range.w;
                    let _e2709 = v_position_1;
                    let _e2710 = origin;
                    to_p = (_e2709 - _e2710);
                    let _e2713 = to_p;
                    let _e2714 = to_p;
                    d2_ = dot(_e2713, _e2714);
                    let _e2717 = d2_;
                    let _e2718 = range;
                    let _e2719 = range;
                    let _e2722 = d2_;
                    if ((_e2717 >= (_e2718 * _e2719)) || (_e2722 < 0.04f)) {
                        continue;
                    }
                    let _e2726 = i_4;
                    let _e2729 = headlights.beams[_e2726];
                    bdir = _e2729.dir_power.xyz;
                    let _e2733 = to_p;
                    let _e2734 = bdir;
                    fwd_dot = dot(_e2733, _e2734);
                    let _e2737 = fwd_dot;
                    if (_e2737 <= 0.15f) {
                        continue;
                    }
                    let _e2740 = i_4;
                    let _e2743 = headlights.beams[_e2740];
                    let _e2745 = v_position_1;
                    c_11 = (_e2743.proj * vec4<f32>(_e2745.x, _e2745.y, _e2745.z, 1f));
                    let _e2753 = c_11;
                    if (_e2753.w <= 0.05f) {
                        continue;
                    }
                    let _e2757 = c_11;
                    let _e2759 = c_11;
                    buv = (((_e2757.xy / vec2(_e2759.w)) * 0.5f) + vec2(0.5f));
                    let _e2769 = buv;
                    let _e2773 = buv;
                    let _e2778 = buv;
                    let _e2783 = buv;
                    if ((((_e2769.x <= 0f) || (_e2773.x >= 1f)) || (_e2778.y <= 0f)) || (_e2783.y >= 1f)) {
                        continue;
                    }
                    let _e2788 = buv;
                    let _e2789 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2788);
                    ck = _e2789;
                    let _e2791 = ck;
                    let _e2793 = ck;
                    let _e2796 = ck;
                    let _e2799 = ck;
                    pattern = (max(max(_e2791.x, _e2793.y), _e2796.z) * max(_e2799.w, 0.25f));
                    let _e2805 = d2_;
                    dist = sqrt(_e2805);
                    let _e2809 = dist;
                    let _e2810 = range;
                    att = pow(clamp((1f - (_e2809 / _e2810)), 0f, 1f), 1.35f);
                    let _e2821 = buv;
                    let _e2827 = buv;
                    let _e2834 = buv;
                    let _e2841 = buv;
                    edge = (((smoothstep(0f, 0.08f, _e2821.x) * (1f - smoothstep(0.92f, 1f, _e2827.x))) * smoothstep(0f, 0.08f, _e2834.y)) * (1f - smoothstep(0.92f, 1f, _e2841.y)));
                    let _e2847 = n_12;
                    let _e2848 = to_p;
                    let _e2850 = dist;
                    nl_hl = dot(_e2847, vec3<f32>((-(_e2848) / vec3(_e2850))));
                    let _e2859 = nl_hl;
                    let _e2863 = nl_hl;
                    facing = (smoothstep(-0.05f, 0.02f, _e2859) * mix(0.35f, 1f, clamp(_e2863, 0f, 1f)));
                    let _e2870 = hl_sum;
                    let _e2871 = i_4;
                    let _e2874 = headlights.beams[_e2871];
                    let _e2877 = pattern;
                    let _e2879 = att;
                    let _e2881 = edge;
                    let _e2883 = facing;
                    let _e2885 = i_4;
                    let _e2888 = headlights.beams[_e2885];
                    hl_sum = (_e2870 + (((((_e2874.color.xyz * _e2877) * _e2879) * _e2881) * _e2883) * _e2888.dir_power.w));
                }
                continuing {
                    let _e2692 = i_4;
                    i_4 = (_e2692 + 1i);
                }
            }
            let _e2893 = colour_4;
            let _e2894 = albedo_shaded;
            let _e2895 = hl_sum;
            let _e2897 = hl_night;
            let _e2899 = draw;
            colour_4 = (_e2893 + (((_e2894 * _e2895) * _e2897) * _e2899.up.w));
        }
    }
    if kMobileFast {
        local_36 = 2i;
    } else {
        local_36 = 6i;
    }
    let _e2907 = local_36;
    dyn_cap = _e2907;
    let _e2909 = frame;
    let _e2916 = dyn_cap;
    dyn_count = clamp(i32((_e2909.dyn_light_meta.x + 0.5f)), 0i, _e2916);
    let _e2920 = dyn_count;
    let _e2924 = flags;
    if ((!(kEnvProbe) && (_e2920 > 0i)) && ((_e2924 & kFlagBillboard) == 0u)) {
        {
            let _e2935 = is_road_pix;
            if _e2935 {
                local_37 = 24f;
            } else {
                local_37 = 14f;
            }
            let _e2939 = local_37;
            w_spec_pow = _e2939;
            let _e2941 = is_road_pix;
            if _e2941 {
                let _e2943 = road_layer_spec;
                let _e2945 = road_spec_mod;
                let _e2947 = spec_mask;
                local_40 = (((0.28f * _e2943) * _e2945) * _e2947);
            } else {
                let _e2949 = refl_strength;
                if (_e2949 > 0.01f) {
                    let _e2953 = refl_mask;
                    local_39 = (0.35f * _e2953);
                } else {
                    let _e2955 = has_real_spec;
                    if _e2955 {
                        let _e2957 = spec_mask;
                        local_38 = (0.12f * _e2957);
                    } else {
                        local_38 = 0f;
                    }
                    let _e2961 = local_38;
                    local_39 = _e2961;
                }
                let _e2963 = local_39;
                local_40 = _e2963;
            }
            let _e2965 = local_40;
            w_spec_gain = _e2965;
            loop {
                let _e2969 = i_5;
                let _e2970 = dyn_count;
                if !((_e2969 < _e2970)) {
                    break;
                }
                {
                    let _e2976 = i_5;
                    let _e2979 = frame.dyn_light_pos[_e2976];
                    lpos = _e2979.xyz;
                    let _e2982 = i_5;
                    let _e2985 = frame.dyn_light_pos[_e2982];
                    radius = max(_e2985.w, 0.5f);
                    let _e2990 = lpos;
                    let _e2991 = v_position_1;
                    to_l = (_e2990 - _e2991);
                    let _e2994 = to_l;
                    let _e2995 = to_l;
                    d2_1 = dot(_e2994, _e2995);
                    let _e2998 = radius;
                    let _e2999 = radius;
                    r2_ = (_e2998 * _e2999);
                    let _e3002 = d2_1;
                    let _e3003 = r2_;
                    let _e3005 = d2_1;
                    if ((_e3002 >= _e3003) || (_e3005 < 0.0001f)) {
                        continue;
                    }
                    let _e3009 = d2_1;
                    dist_1 = sqrt(_e3009);
                    let _e3012 = to_l;
                    let _e3013 = dist_1;
                    L = vec3<f32>((_e3012 / vec3(_e3013)));
                    let _e3018 = n_12;
                    let _e3019 = L;
                    ndl_l = max(dot(_e3018, _e3019), 0f);
                    let _e3024 = ndl_l;
                    if (_e3024 <= 0.001f) {
                        continue;
                    }
                    let _e3027 = d2_1;
                    let _e3028 = r2_;
                    ratio = f32((_e3027 / _e3028));
                    let _e3033 = ratio;
                    let _e3034 = ratio;
                    win = clamp((1f - (_e3033 * _e3034)), 0f, 1f);
                    let _e3041 = win;
                    let _e3042 = win;
                    let _e3046 = d2_1;
                    att_1 = ((_e3041 * _e3042) / f32((1f + (0.28f * _e3046))));
                    let _e3052 = i_5;
                    let _e3055 = frame.dyn_light_col[_e3052];
                    let _e3057 = att_1;
                    lcol = (_e3055.xyz * _e3057);
                    let _e3060 = dyn_diff;
                    let _e3061 = lcol;
                    let _e3062 = ndl_l;
                    dyn_diff = (_e3060 + (_e3061 * _e3062));
                    let _e3066 = w_spec_gain;
                    if (!(kMobileFast) && (_e3066 > 0.005f)) {
                        {
                            let _e3070 = L;
                            let _e3071 = view;
                            H_l = normalize((_e3070 + _e3071));
                            let _e3075 = n_12;
                            let _e3076 = H_l;
                            nh_l = max(dot(_e3075, _e3076), 0f);
                            let _e3081 = i_5;
                            let _e3084 = frame.dyn_light_col[_e3081];
                            spec_s = max(_e3084.w, 0f);
                            let _e3089 = dyn_spec;
                            let _e3090 = lcol;
                            let _e3091 = nh_l;
                            let _e3092 = w_spec_pow;
                            let _e3095 = w_spec_gain;
                            let _e3096 = ndl_l;
                            let _e3098 = spec_s;
                            dyn_spec = (_e3089 + ((_e3090 * pow(_e3091, _e3092)) * ((_e3095 * _e3096) * _e3098)));
                        }
                    }
                }
                continuing {
                    let _e2973 = i_5;
                    i_5 = (_e2973 + 1i);
                }
            }
            let _e3102 = colour_4;
            let _e3103 = albedo_shaded;
            let _e3104 = dyn_diff;
            let _e3106 = dyn_spec;
            let _e3108 = ao;
            let _e3110 = draw;
            colour_4 = (_e3102 + ((((_e3103 * _e3104) + _e3106) * _e3108) * _e3110.up.w));
        }
    }
    let _e3115 = has_em;
    if _e3115 {
        {
            let _e3116 = v_emissive_thresh_1;
            let _e3117 = frame;
            lit_flag = step(_e3116, _e3117.sky_color.w);
            let _e3122 = lit_flag;
            let _e3123 = emissive_force;
            em_gain = max(_e3122, _e3123);
            let _e3126 = em_gain;
            if (_e3126 > 0.002f) {
                {
                    let _e3129 = v_uv0_1;
                    let _e3130 = draw;
                    em_uv = (_e3129 * _e3130.tint.xy);
                    let _e3135 = has_lm;
                    if _e3135 {
                        let _e3136 = em_uv;
                        let _e3137 = textureSample(layer_c_tex, layer_c_smp, _e3136);
                        local_41 = _e3137.xyz;
                    } else {
                        let _e3139 = em_uv;
                        let _e3140 = textureSample(light_map_tex, light_map_smp, _e3139);
                        local_41 = _e3140.xyz;
                    }
                    let _e3143 = local_41;
                    em = _e3143;
                    let _e3145 = colour_4;
                    let _e3146 = em;
                    let _e3147 = em_gain;
                    let _e3151 = draw;
                    colour_4 = (_e3145 + (((_e3146 * _e3147) * 1.6f) * _e3151.up.w));
                }
            }
        }
    }
    let _e3158 = frame;
    let _e3165 = has_lm;
    let _e3166 = has_em;
    if (((kWorldPassMode != 2i) && (_e3158.ground_color.w < -0.5f)) && (_e3165 || _e3166)) {
        {
            let _e3169 = draw;
            ip = unpack2x16float(bitcast<u32>(_e3169.params.w));
            let _e3175 = frame;
            amb = _e3175.ambient_color.xyz;
            let _e3179 = has_lm;
            if _e3179 {
                {
                    let _e3180 = flags;
                    if ((_e3180 & kFlagAoMap) != 0u) {
                        let _e3184 = v_uv2_1;
                        let _e3185 = textureSample(ao_map_tex, ao_map_smp, _e3184);
                        local_42 = _e3185.y;
                    } else {
                        local_42 = 1f;
                    }
                    let _e3189 = local_42;
                    ao_i = _e3189;
                    let _e3191 = t;
                    let _e3193 = ip;
                    let _e3196 = v_uv2_1;
                    let _e3197 = sample_light_map_clamp(_e3196);
                    let _e3199 = ao_i;
                    let _e3202 = amb;
                    colour_4 = ((_e3191.xyz * _e3193.x) * (_e3197.xyz + ((_e3199 + 0.05f) * _e3202)));
                    let _e3206 = has_em;
                    if _e3206 {
                        let _e3207 = colour_4;
                        let _e3208 = v_uv0_1;
                        let _e3209 = draw;
                        let _e3213 = textureSample(layer_c_tex, layer_c_smp, (_e3208 * _e3209.tint.xy));
                        let _e3215 = ip;
                        colour_4 = (_e3207 + (_e3213.xyz * _e3215.x));
                    }
                }
            } else {
                {
                    let _e3219 = t;
                    let _e3221 = ip;
                    let _e3224 = amb;
                    let _e3226 = v_uv0_1;
                    let _e3227 = draw;
                    let _e3231 = textureSample(light_map_tex, light_map_smp, (_e3226 * _e3227.tint.xy));
                    let _e3233 = ip;
                    colour_4 = (((_e3219.xyz * _e3221.x) * _e3224) + (_e3231.xyz * _e3233.x));
                }
            }
            let _e3237 = colour_4;
            let _e3238 = draw;
            colour_4 = (_e3237 * _e3238.up.w);
        }
    }
    let _e3242 = colour_4;
    let _e3243 = eye_dist;
    let _e3244 = view;
    let _e3246 = up_10;
    let _e3247 = sun_8;
    let _e3248 = apply_haze_dir(_e3242, _e3243, -(_e3244), _e3246, _e3247);
    colour_4 = _e3248;
    let _e3251 = colour_4;
    let _e3252 = out_rgb(_e3251);
    encoded = _e3252;
    let _e3254 = blend_1;
    if (_e3254 == kAlpha) {
        {
            let _e3256 = encoded;
            let _e3257 = alpha;
            let _e3258 = (_e3256 * _e3257);
            let _e3259 = alpha;
            out_color = vec4<f32>(_e3258.x, _e3258.y, _e3258.z, _e3259);
            return;
        }
    } else {
        let _e3264 = blend_1;
        if ((_e3264 == kOpaque) && kLinearOut) {
            {
                let _e3267 = encoded;
                let _e3268 = surf_gloss;
                out_color = vec4<f32>(_e3267.x, _e3267.y, _e3267.z, _e3268);
                return;
            }
        } else {
            {
                let _e3273 = encoded;
                let _e3274 = alpha;
                out_color = vec4<f32>(_e3273.x, _e3273.y, _e3273.z, _e3274);
                return;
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
