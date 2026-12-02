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

fn sample_splat_clamp(uv: vec2<f32>) -> vec4<f32> {
    var uv_1: vec2<f32>;

    uv_1 = uv;
    let _e132 = uv_1;
    let _e133 = textureSample(splat_map_tex, splat_map_smp, _e132);
    return _e133;
}

fn sample_light_map_clamp(uv_2: vec2<f32>) -> vec4<f32> {
    var uv_3: vec2<f32>;

    uv_3 = uv_2;
    let _e132 = uv_3;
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
    var uv_4: vec2<f32>;
    var c: f32;
    var cover: f32;
    var cloud_lit: vec3<f32>;
    var cloud: vec3<f32>;
    var local_1: f32;
    var sky_1: vec3<f32>;
    var local_2: vec3<f32>;
    var side_1: vec3<f32>;
    var fwd_1: vec3<f32>;
    var uv_5: vec2<f32>;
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
                    uv_4 = (vec2<f32>(dot(_e334, _e335), dot(_e337, _e338)) / vec2((_e341 + 0.08f)));
                    let _e347 = uv_4;
                    uv_4 = clamp(_e347, vec2(-40f), vec2(40f));
                    let _e354 = uv_4;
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
            uv_5 = (vec2<f32>(dot(_e508, _e509), dot(_e511, _e512)) / vec2((_e515 + 0.08f)));
            let _e521 = uv_5;
            uv_5 = clamp(_e521, vec2(-40f), vec2(40f));
            let _e528 = uv_5;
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
    var uv_6: vec2<f32>;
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
    uv_6 = vec2<f32>(((((_e205.x * 0.5f) + 0.5f) * _e211) + _e213), ((_e215.y * 0.5f) + 0.5f));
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
            let _e263 = uv_6;
            let _e265 = tx;
            let _e267 = u_lo;
            let _e268 = u_hi;
            let _e270 = uv_6;
            let _e273 = ty;
            uv0_ = vec2<f32>(clamp((_e263.x - _e265), _e267, _e268), clamp((_e270.y - (0.5f * _e273)), 0.0005f, 0.9995f));
            let _e281 = uv_6;
            let _e284 = tx;
            let _e287 = u_lo;
            let _e288 = u_hi;
            let _e290 = uv_6;
            let _e292 = ty;
            uv1_ = vec2<f32>(clamp((_e281.x + (0.5f * _e284)), _e287, _e288), clamp((_e290.y - _e292), 0.0005f, 0.9995f));
            let _e299 = uv_6;
            let _e301 = tx;
            let _e303 = u_lo;
            let _e304 = u_hi;
            let _e306 = uv_6;
            let _e309 = ty;
            uv2_ = vec2<f32>(clamp((_e299.x + _e301), _e303, _e304), clamp((_e306.y + (0.5f * _e309)), 0.0005f, 0.9995f));
            let _e317 = uv_6;
            let _e320 = tx;
            let _e323 = u_lo;
            let _e324 = u_hi;
            let _e326 = uv_6;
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
    let _e381 = uv_6;
    let _e383 = u_lo;
    let _e384 = u_hi;
    let _e386 = uv_6;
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
    var uv_7: vec2<f32>;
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
    var blocker_dist_m: f32;
    var local_8: f32;
    var max_r: f32;
    var penumbra: f32;
    var filter_uv: vec2<f32>;
    var local_9: i32;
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
    uv_7 = vec2<f32>(((((_e220.x * 0.5f) + 0.5f) * _e226) + _e228), ((_e230.y * 0.5f) + 0.5f));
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
    let _e297 = uv_7;
    let _e299 = u_lo_1;
    let _e300 = u_hi_1;
    let _e302 = uv_7;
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
            let _e357 = uv_7;
            let _e359 = o;
            let _e362 = u_lo_1;
            let _e363 = u_hi_1;
            let _e365 = uv_7;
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
            let _e394 = uv_7;
            let _e396 = u_lo_1;
            let _e397 = u_hi_1;
            let _e399 = uv_7;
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
    let _e418 = s_3;
    let _e420 = avg_blocker;
    blocker_dist_m = (max((_e418.z - _e420), 0f) * 720f);
    let _e427 = pcss_mode_1;
    if (_e427 > 1.5f) {
        local_8 = 8.5f;
    } else {
        local_8 = 6f;
    }
    let _e433 = local_8;
    max_r = _e433;
    let _e435 = blocker_dist_m;
    let _e438 = cascade_scale_1;
    let _e441 = max_r;
    penumbra = clamp(((_e435 * 0.62f) * _e438), 0.85f, _e441);
    let _e444 = texel_x;
    let _e445 = texel_y;
    let _e447 = penumbra;
    filter_uv = (vec2<f32>(_e444, _e445) * _e447);
    let _e450 = pcss_mode_1;
    if (_e450 > 1.5f) {
        local_9 = 16i;
    } else {
        local_9 = 12i;
    }
    let _e456 = local_9;
    taps = _e456;
    let _e459 = taps;
    inv_taps = (1f / f32(_e459));
    loop {
        let _e467 = i_3;
        let _e468 = taps;
        if !((_e467 < _e468)) {
            break;
        }
        {
            let _e474 = i_3;
            let _e478 = inv_taps;
            r_1 = sqrt(((f32(_e474) + 0.5f) * _e478));
            let _e482 = i_3;
            let _e486 = ang;
            th_1 = ((f32(_e482) * 2.3999631f) + _e486);
            let _e489 = th_1;
            let _e491 = th_1;
            let _e494 = r_1;
            let _e495 = filter_uv;
            o_1 = (vec2<f32>(cos(_e489), sin(_e491)) * (_e494 * _e495));
            let _e499 = uv_7;
            let _e501 = o_1;
            let _e504 = u_lo_1;
            let _e505 = u_hi_1;
            let _e507 = uv_7;
            let _e509 = o_1;
            suv_1 = vec2<f32>(clamp((_e499.x + _e501.x), _e504, _e505), clamp((_e507.y + _e509.y), 0.0005f, 0.9995f));
            let _e517 = lit;
            let _e518 = suv_1;
            let _e519 = s_3;
            let _e523 = vec3<f32>(_e518.x, _e518.y, _e519.z);
            let _e526 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e523.xy, _e523.z);
            lit = (_e517 + _e526);
        }
        continuing {
            let _e471 = i_3;
            i_3 = (_e471 + 1i);
        }
    }
    let _e528 = lit;
    let _e529 = inv_taps;
    return (_e528 * _e529);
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
    var local_10: vec3<f32>;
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
        local_10 = clamp((_e216 / vec3(_e217)), vec3(0.65f), vec3(1.35f));
    } else {
        local_10 = vec3(1f);
    }
    let _e228 = local_10;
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
    var local_11: f32;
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
        local_11 = 0.33333334f;
    } else {
        local_11 = 0.5f;
    }
    let _e240 = local_11;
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
                    (*out_fade) = smoothstep(0.84f, 1f, _e468);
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
                    (*out_fade) = smoothstep(0.82f, 1f, _e569);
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
    var local_12: f32;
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
        local_12 = _e240.shadow_mid_bias.z;
    } else {
        local_12 = 0f;
    }
    let _e245 = local_12;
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

fn perturb_normal_dxy_dp(n_8: vec3<f32>, dp1_2: vec3<f32>, dp2_2: vec3<f32>, uv_8: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var dp1_3: vec3<f32>;
    var dp2_3: vec3<f32>;
    var uv_9: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_9 = n_8;
    dp1_3 = dp1_2;
    dp2_3 = dp2_2;
    uv_9 = uv_8;
    dxy_3 = dxy_2;
    let _e207 = n_9;
    let _e208 = dp1_3;
    let _e209 = dp2_3;
    let _e210 = uv_9;
    let _e211 = dpdx(_e210);
    let _e212 = uv_9;
    let _e213 = dpdy(_e212);
    let _e214 = dxy_3;
    let _e215 = perturb_normal_dxy_dp_duv(_e207, _e208, _e209, _e211, _e213, _e214);
    return _e215;
}

fn perturb_normal_dxy(n_10: vec3<f32>, pos: vec3<f32>, uv_10: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_11: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_11 = n_10;
    pos_1 = pos;
    uv_11 = uv_10;
    dxy_5 = dxy_4;
    let _e205 = n_11;
    let _e206 = pos_1;
    let _e207 = dpdx(_e206);
    let _e208 = pos_1;
    let _e209 = dpdy(_e208);
    let _e210 = uv_11;
    let _e211 = dxy_5;
    let _e212 = perturb_normal_dxy_dp(_e205, _e207, _e209, _e210, _e211);
    return _e212;
}

fn perturb_normal(n_12: vec3<f32>, pos_2: vec3<f32>, uv_12: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_13: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_13: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_13 = n_12;
    pos_3 = pos_2;
    uv_13 = uv_12;
    nm_xy_1 = nm_xy;
    let _e205 = n_13;
    let _e206 = pos_3;
    let _e207 = uv_13;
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

fn hex_tile_setup(uv_14: vec2<f32>, base_w: ptr<function, vec3<f32>>) -> HexTileSample {
    var uv_15: vec2<f32>;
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

    uv_15 = uv_14;
    let _e202 = uv_15;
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
    let _e332 = uv_15;
    let _e333 = hex_rot_v(_e330.cs1_, _e332);
    let _e334 = h1_;
    s_4.uv1_ = (_e333 + _e334);
    let _e337 = s_4;
    let _e339 = uv_15;
    let _e340 = hex_rot_v(_e337.cs2_, _e339);
    let _e341 = h2_;
    s_4.uv2_ = (_e340 + _e341);
    let _e344 = s_4;
    let _e346 = uv_15;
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

fn main_1() {
    var blend_2: u32;
    var flags: u32;
    var dp1_quad: vec3<f32>;
    var dp2_quad: vec3<f32>;
    var uv0_dx_quad: vec2<f32>;
    var uv0_dy_quad: vec2<f32>;
    var door: f32;
    var swap: f32;
    var local_13: bool;
    var s_5: f32;
    var e: f32;
    var local_14: bool;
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
    var local_15: f32;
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
    var local_16: vec3<f32>;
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
    var local_17: vec3<f32>;
    var local_18: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_19: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_20: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_21: f32;
    var shadow_scale: f32;
    var t_sec: f32;
    var wind: f32;
    var wp: vec2<f32>;
    var t_x: vec3<f32>;
    var t_z: vec3<f32>;
    var dist_atten: f32;
    var micro_atten: f32;
    var meander: f32;
    var f_ang: f32;
    var flow_a: vec2<f32>;
    var flow_b: vec2<f32>;
    var grad: vec2<f32> = vec2(0f);
    var crest: f32 = 0f;
    var has_authored_flow_uv: bool;
    var wuv_a: vec2<f32>;
    var wuv_b: vec2<f32>;
    var local_22: vec2<f32>;
    var tile_w: vec2<f32>;
    var flow_uv: vec2<f32>;
    var flow_rot: vec2<f32>;
    var wp_rot: vec2<f32>;
    var nm_a: vec2<f32>;
    var local_23: vec2<f32>;
    var nm_b: vec2<f32>;
    var k0_: vec2<f32>;
    var k1_: vec2<f32>;
    var s0_: f32;
    var s1_: f32;
    var m1_k: vec2<f32>;
    var m2_k: vec2<f32>;
    var p1_: f32;
    var p2_: f32;
    var nw: vec3<f32>;
    var nw_fres: vec3<f32>;
    var nv: f32;
    var fresnel: f32;
    var nw_refl: vec3<f32>;
    var r_dir: vec3<f32>;
    var r_up: f32;
    var refl_mip: f32;
    var refl: vec3<f32>;
    var env_c: vec3<f32>;
    var sky_r: vec3<f32>;
    var hor_lift: f32;
    var shore_a: f32;
    var depth_m: f32;
    var extinction: vec3<f32> = vec3<f32>(0.42f, 0.14f, 0.095f);
    var transmittance: vec3<f32>;
    var sun_elev_1: f32;
    var sun_above: f32;
    var water_illum: vec3<f32>;
    var shallow_tint: vec3<f32>;
    var deep_tint: vec3<f32>;
    var body_col: vec3<f32>;
    var sss_ang: f32;
    var crest_mask: f32;
    var h_w: vec3<f32>;
    var nh_2: f32;
    var nl_w: f32;
    var a1_1: f32 = 0.000576f;
    var d_g1_: f32;
    var ggx_glint: f32;
    var a2_1: f32 = 0.0225f;
    var d_g2_: f32;
    var ggx_sheen: f32;
    var local_24: f32;
    var shade_w: f32;
    var spec_col: vec3<f32>;
    var w_col: vec3<f32>;
    var shore_zone: f32;
    var rapids_slope: f32;
    var foam_drive: f32;
    var foam_band: f32 = 0f;
    var flow_uv_1: vec2<f32>;
    var lap: f32;
    var foam_a: f32;
    var foam_b: f32;
    var foam_tex: f32;
    var foam_col: vec3<f32>;
    var local_25: i32;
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
    var depth_opac: f32;
    var local_26: f32;
    var edge_feather: f32;
    var wa: f32;
    var local_27: vec4<f32>;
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
    var local_28: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var add_col: vec4<f32>;
    var t_sec_1: f32;
    var base_uv: vec2<f32>;
    var f1_: vec4<f32>;
    var f2_: vec4<f32>;
    var op: vec4<f32>;
    var local_29: f32;
    var sun_above_a: f32;
    var foam_lit: vec3<f32>;
    var add_lin: vec3<f32>;
    var a_fw: f32;
    var local_30: f32;
    var n_14: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_31: f32;
    var local_32: f32;
    var local_33: f32;
    var nm_near: f32;
    var local_34: f32;
    var local_35: f32;
    var local_36: f32;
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
    var ao_s: vec3<f32>;
    var ndl: f32;
    var raw_shade: f32 = 1f;
    var is_bb_shadow: bool;
    var local_37: vec3<f32>;
    var s_val: f32;
    var local_38: f32;
    var shade: f32;
    var local_39: f32;
    var ibl_amb: f32;
    var hemi_amb: vec3<f32>;
    var tod_amb: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var is_foliage_sss: bool;
    var sun_elev_fol: f32;
    var sss_vis: f32;
    var bs_d: f32;
    var back_scatter: f32;
    var rim_wrap: f32;
    var local_40: f32;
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
    var local_41: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_42: f32;
    var road_sun_align: f32;
    var road_env_col: vec3<f32>;
    var omv_rd: f32;
    var omv_rd2_: f32;
    var road_env_fres: f32;
    var refl_mask: f32 = 1f;
    var nv_r: f32;
    var r_dir_1: vec3<f32>;
    var r_up_1: f32;
    var refl_mip_1: f32;
    var local_43: vec3<f32>;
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
    var local_44: f32;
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
    var local_45: i32;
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
    var local_46: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_47: f32;
    var w_spec_pow: f32;
    var local_48: f32;
    var local_49: f32;
    var local_50: f32;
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
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_gain: f32;
    var lm_tex: vec4<f32>;
    var lm: vec3<f32>;
    var is_spectator_irrad: bool;
    var local_51: vec3<f32>;
    var lm_term: vec3<f32>;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv: vec2<f32>;
    var local_52: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_53: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_54: f32;
    var mask_val: f32;
    var local_55: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var raw_a: f32;
    var local_56: f32;
    var rn: f32;
    var mid_mask: f32;
    var local_57: f32;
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
                local_13 = (_e256 >= _e257);
            } else {
                let _e259 = swap;
                let _e262 = door;
                let _e263 = swap;
                local_13 = ((_e259 > 2.5f) && (_e262 < (_e263 - 3f)));
            }
            let _e269 = local_13;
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
                            local_14 = (_e314 < _e315);
                        } else {
                            let _e317 = door;
                            let _e318 = e;
                            let _e320 = flags;
                            let _e324 = door;
                            let _e325 = s_5;
                            local_14 = ((_e317 < _e318) || (((_e320 & kFlagLodFar) != 0u) && (_e324 >= _e325)));
                        }
                        let _e330 = local_14;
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
                                local_15 = 0f;
                            } else {
                                local_15 = 1f;
                            }
                            let _e581 = local_15;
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
                                    local_16 = _e923;
                                } else {
                                    local_16 = vec3(0f);
                                }
                                let _e927 = local_16;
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
                                local_17 = vec3<f32>(normalize(_e1005));
                            } else {
                                let _e1008 = up_10;
                                local_17 = _e1008;
                            }
                            let _e1010 = local_17;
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
                        local_18 = _e1036.sun_color.xyz;
                    } else {
                        local_18 = kSunColour;
                    }
                    let _e1040 = local_18;
                    sun_col = _e1040;
                    let _e1042 = frame;
                    if (_e1042.sun_color.w >= 0f) {
                        let _e1047 = frame;
                        local_19 = _e1047.sky_color.xyz;
                    } else {
                        local_19 = kSkyColour;
                    }
                    let _e1051 = local_19;
                    sky_col = _e1051;
                    let _e1053 = frame;
                    if (_e1053.sun_color.w >= 0f) {
                        let _e1058 = frame;
                        local_20 = _e1058.ground_color.xyz;
                    } else {
                        local_20 = kGroundColour;
                    }
                    let _e1062 = local_20;
                    gnd_col = _e1062;
                    let _e1064 = frame;
                    if (_e1064.sun_color.w >= 0f) {
                        let _e1069 = frame;
                        local_21 = clamp(_e1069.sun_color.w, 0f, 1f);
                    } else {
                        let _e1075 = frame;
                        local_21 = clamp(_e1075.shadow.z, 0f, 1f);
                    }
                    let _e1082 = local_21;
                    shadow_scale = _e1082;
                    let _e1086 = flags;
                    if ((kWorldPassMode == 3i) && ((_e1086 & kFlagWater) != 0u)) {
                        {
                            let _e1091 = frame;
                            t_sec = _e1091.env_basis_x.w;
                            let _e1095 = frame;
                            let _e1098 = frame;
                            wind = clamp(max(length(vec2<f32>(_e1095.env_basis_y.w, _e1098.env_basis_z.w)), 0.85f), 0.65f, 2.2f);
                            let _e1109 = v_uv2_1;
                            wp = _e1109;
                            let _e1111 = frame;
                            t_x = normalize(_e1111.env_basis_x.xyz);
                            let _e1116 = frame;
                            t_z = normalize(_e1116.env_basis_z.xyz);
                            let _e1123 = eye_dist;
                            dist_atten = (1f / (1f + (_e1123 * 0.01f)));
                            let _e1131 = eye_dist;
                            micro_atten = (1f / (1f + (_e1131 * 0.048f)));
                            let _e1138 = wp;
                            let _e1142 = wp;
                            meander = (0.24f * sin(((_e1138.x * 0.014f) + (_e1142.y * 0.011f))));
                            let _e1151 = meander;
                            f_ang = (0.6f + _e1151);
                            let _e1154 = f_ang;
                            let _e1156 = f_ang;
                            flow_a = vec2<f32>(cos(_e1154), sin(_e1156));
                            let _e1160 = flow_a;
                            let _e1163 = flow_a;
                            flow_b = vec2<f32>(-(_e1160.y), _e1163.x);
                            let _e1172 = uv0_dx_quad;
                            let _e1174 = uv0_dy_quad;
                            has_authored_flow_uv = ((length(_e1172) + length(_e1174)) > 0.00001f);
                            let _e1180 = flags;
                            if ((_e1180 & kFlagNormalMap) != 0u) {
                                {
                                    let _e1186 = has_authored_flow_uv;
                                    if _e1186 {
                                        {
                                            let _e1187 = draw;
                                            let _e1190 = draw;
                                            if (dot(_e1187.tint.xy, _e1190.tint.xy) > 0.0001f) {
                                                let _e1196 = draw;
                                                local_22 = _e1196.tint.xy;
                                            } else {
                                                local_22 = vec2(1f);
                                            }
                                            let _e1202 = local_22;
                                            tile_w = _e1202;
                                            let _e1204 = v_uv0_1;
                                            let _e1205 = tile_w;
                                            flow_uv = (_e1204 * _e1205);
                                            let _e1208 = flow_uv;
                                            let _e1210 = t_sec;
                                            let _e1213 = wind;
                                            wuv_a = (_e1208 + vec2<f32>(0f, ((_e1210 * 0.055f) * _e1213)));
                                            let _e1225 = flow_uv;
                                            flow_rot = (mat2x2<f32>(vec2<f32>(0.8f, -0.6f), vec2<f32>(0.6f, 0.8f)) * _e1225);
                                            let _e1228 = flow_rot;
                                            let _e1234 = t_sec;
                                            let _e1237 = wind;
                                            wuv_b = ((_e1228 * 1.45f) + (vec2<f32>(0.32f, 0.85f) * ((_e1234 * 0.042f) * _e1237)));
                                        }
                                    } else {
                                        {
                                            let _e1241 = wp;
                                            let _e1244 = flow_a;
                                            let _e1245 = t_sec;
                                            let _e1248 = wind;
                                            wuv_a = ((_e1241 * 0.145f) + (_e1244 * ((_e1245 * 0.044f) * _e1248)));
                                            let _e1260 = wp;
                                            wp_rot = (mat2x2<f32>(vec2<f32>(0.8f, -0.6f), vec2<f32>(0.6f, 0.8f)) * _e1260);
                                            let _e1263 = wp_rot;
                                            let _e1266 = flow_a;
                                            let _e1269 = flow_b;
                                            let _e1273 = t_sec;
                                            let _e1276 = wind;
                                            wuv_b = ((_e1263 * 0.225f) + (((_e1266 * 0.42f) + (_e1269 * 0.78f)) * ((_e1273 * 0.036f) * _e1276)));
                                        }
                                    }
                                    let _e1280 = wuv_a;
                                    let _e1281 = textureSample(normal_map_tex, normal_map_smp, _e1280);
                                    nm_a = ((_e1281.xy * 2f) - vec2(1f));
                                    let _e1289 = flags;
                                    if ((_e1289 & kFlagWaterNormalB) != 0u) {
                                        let _e1293 = wuv_b;
                                        let _e1294 = textureSample(layer_b_tex, layer_b_smp, _e1293);
                                        local_23 = ((_e1294.xy * 2f) - vec2(1f));
                                    } else {
                                        let _e1301 = wuv_b;
                                        let _e1302 = textureSample(normal_map_tex, normal_map_smp, _e1301);
                                        local_23 = ((_e1302.xy * 2f) - vec2(1f));
                                    }
                                    let _e1310 = local_23;
                                    nm_b = _e1310;
                                    let _e1312 = grad;
                                    let _e1313 = nm_a;
                                    let _e1316 = nm_b;
                                    let _e1320 = dist_atten;
                                    grad = (_e1312 + (((_e1313 * 0.36f) + (_e1316 * 0.28f)) * _e1320));
                                    let _e1323 = crest;
                                    let _e1324 = nm_a;
                                    let _e1329 = nm_b;
                                    crest = (_e1323 + (clamp((dot(_e1324, vec2<f32>(0.62f, 0.78f)) + dot(_e1329, vec2<f32>(-0.52f, 0.74f))), -1f, 1f) * 0.72f));
                                }
                            } else {
                                {
                                    let _e1343 = flow_a;
                                    let _e1346 = flow_b;
                                    k0_ = ((_e1343 * 0.82f) + (_e1346 * 0.28f));
                                    let _e1351 = flow_b;
                                    let _e1354 = flow_a;
                                    k1_ = ((_e1351 * 1.18f) - (_e1354 * 0.44f));
                                    let _e1359 = wp;
                                    let _e1360 = k0_;
                                    let _e1362 = t_sec;
                                    let _e1365 = wind;
                                    s0_ = (dot(_e1359, _e1360) - ((_e1362 * 1.35f) * _e1365));
                                    let _e1369 = wp;
                                    let _e1370 = k1_;
                                    let _e1372 = t_sec;
                                    let _e1375 = wind;
                                    s1_ = (dot(_e1369, _e1370) - ((_e1372 * 1.78f) * _e1375));
                                    let _e1379 = grad;
                                    let _e1380 = k0_;
                                    let _e1381 = s0_;
                                    let _e1386 = k1_;
                                    let _e1387 = s1_;
                                    let _e1394 = dist_atten;
                                    grad = (_e1379 + (vec2<f32>((((_e1380 * cos(_e1381)) * 0.11f) + ((_e1386 * cos(_e1387)) * 0.088f))) * _e1394));
                                    let _e1397 = crest;
                                    let _e1398 = s0_;
                                    let _e1402 = s1_;
                                    crest = (_e1397 + f32(((sin(_e1398) * 0.45f) + (sin(_e1402) * 0.32f))));
                                }
                            }
                            let _e1409 = flow_a;
                            let _e1412 = flow_b;
                            m1_k = ((_e1409 * 4.8f) + (_e1412 * 2.1f));
                            let _e1417 = flow_b;
                            let _e1420 = flow_a;
                            m2_k = ((_e1417 * 11.5f) - (_e1420 * 6.4f));
                            let _e1425 = wp;
                            let _e1426 = m1_k;
                            let _e1428 = t_sec;
                            let _e1430 = wind;
                            p1_ = (dot(_e1425, _e1426) - (_e1428 * (2.65f * _e1430)));
                            let _e1435 = wp;
                            let _e1436 = m2_k;
                            let _e1438 = t_sec;
                            let _e1440 = wind;
                            p2_ = (dot(_e1435, _e1436) + (_e1438 * (3.85f * _e1440)));
                            let _e1445 = grad;
                            let _e1446 = m1_k;
                            let _e1447 = p1_;
                            let _e1452 = m2_k;
                            let _e1453 = p2_;
                            let _e1460 = micro_atten;
                            grad = (_e1445 + (vec2<f32>(((_e1446 * (cos(_e1447) * 0.013f)) + (_e1452 * (cos(_e1453) * 0.0068f)))) * _e1460));
                            let _e1463 = crest;
                            let _e1464 = p1_;
                            let _e1468 = p2_;
                            crest = (_e1463 + f32(((sin(_e1464) * 0.28f) + (sin(_e1468) * 0.18f))));
                            let _e1475 = n_geom;
                            let _e1476 = t_x;
                            let _e1477 = grad;
                            let _e1480 = t_z;
                            let _e1481 = grad;
                            nw = normalize((_e1475 + ((_e1476 * _e1477.x) + (_e1480 * _e1481.y))));
                            let _e1488 = n_geom;
                            let _e1489 = nw;
                            nw_fres = normalize(mix(_e1488, _e1489, vec3(0.72f)));
                            let _e1495 = nw_fres;
                            let _e1496 = view;
                            nv = clamp(dot(_e1495, _e1496), 0.001f, 1f);
                            let _e1505 = nv;
                            fresnel = (0.02f + (0.98f * pow((1f - _e1505), 5f)));
                            let _e1512 = n_geom;
                            let _e1513 = nw;
                            nw_refl = normalize(mix(_e1512, _e1513, vec3(0.88f)));
                            let _e1519 = view;
                            let _e1521 = nw_refl;
                            r_dir = reflect(-(_e1519), _e1521);
                            let _e1524 = r_dir;
                            let _e1525 = up_10;
                            r_up = dot(_e1524, _e1525);
                            let _e1528 = r_up;
                            if (_e1528 < 0.06f) {
                                {
                                    let _e1531 = r_dir;
                                    let _e1532 = up_10;
                                    let _e1534 = r_up;
                                    r_dir = normalize((_e1531 + (_e1532 * (0.06f - _e1534))));
                                }
                            }
                            let _e1543 = eye_dist;
                            refl_mip = mix(0.15f, 1.1f, smoothstep(14f, 220f, _e1543));
                            let _e1548 = frame;
                            if (_e1548.shadow_far_bias.z > 0.5f) {
                                {
                                    let _e1553 = r_dir;
                                    let _e1554 = render_to_game_dir(_e1553);
                                    let _e1555 = refl_mip;
                                    let _e1556 = textureSampleLevel(environment_tex, environment_smp, _e1554, _e1555);
                                    env_c = _e1556.xyz;
                                    let _e1559 = r_dir;
                                    let _e1560 = up_10;
                                    let _e1561 = sun_8;
                                    let _e1562 = sky_colour(_e1559, _e1560, _e1561);
                                    sky_r = _e1562;
                                    let _e1566 = r_dir;
                                    let _e1567 = up_10;
                                    hor_lift = smoothstep(0.05f, 0.22f, dot(_e1566, _e1567));
                                    let _e1571 = sky_r;
                                    let _e1574 = env_c;
                                    let _e1578 = env_c;
                                    let _e1579 = hor_lift;
                                    refl = mix(mix((_e1571 * 0.72f), _e1574, vec3(0.68f)), _e1578, vec3(_e1579));
                                }
                            } else {
                                {
                                    let _e1582 = r_dir;
                                    let _e1583 = up_10;
                                    let _e1584 = sun_8;
                                    let _e1585 = sky_colour(_e1582, _e1583, _e1584);
                                    refl = _e1585;
                                }
                            }
                            let _e1586 = v_colour_1;
                            shore_a = clamp(_e1586.w, 0f, 1f);
                            let _e1596 = shore_a;
                            let _e1599 = nv;
                            depth_m = (mix(0.22f, 6.2f, smoothstep(0.02f, 0.85f, _e1596)) / max(_e1599, 0.24f));
                            let _e1609 = depth_m;
                            let _e1611 = extinction;
                            transmittance = exp((-(_e1609) * _e1611));
                            let _e1615 = up_10;
                            let _e1616 = sun_8;
                            sun_elev_1 = dot(_e1615, _e1616);
                            let _e1622 = sun_elev_1;
                            sun_above = smoothstep(-0.04f, 0.14f, _e1622);
                            let _e1625 = sun_col;
                            let _e1626 = sun_elev_1;
                            let _e1629 = sun_above;
                            let _e1634 = sky_col;
                            water_illum = max(((_e1625 * ((max(_e1626, 0f) * _e1629) * 0.85f)) + (_e1634 * 1.45f)), vec3(0.0015f));
                            let _e1646 = water_illum;
                            let _e1648 = gnd_col;
                            shallow_tint = ((vec3<f32>(0.065f, 0.215f, 0.195f) * _e1646) + (_e1648 * 0.1f));
                            let _e1657 = water_illum;
                            let _e1659 = sky_col;
                            deep_tint = ((vec3<f32>(0.015f, 0.088f, 0.135f) * _e1657) + (_e1659 * 0.12f));
                            let _e1664 = deep_tint;
                            let _e1665 = shallow_tint;
                            let _e1666 = transmittance;
                            body_col = mix(_e1664, _e1665, _e1666);
                            let _e1669 = view;
                            let _e1670 = sun_8;
                            let _e1672 = nw;
                            sss_ang = pow(clamp(dot(_e1669, (-(_e1670) + (_e1672 * 0.35f))), 0f, 1f), 3.2f);
                            let _e1683 = crest;
                            crest_mask = clamp(((_e1683 * 0.5f) + 0.5f), 0f, 1f);
                            let _e1692 = body_col;
                            let _e1697 = sun_col;
                            let _e1699 = sss_ang;
                            let _e1700 = crest_mask;
                            let _e1704 = sun_above;
                            body_col = (_e1692 + ((vec3<f32>(0.024f, 0.115f, 0.112f) * _e1697) * (((_e1699 * _e1700) * 0.42f) * _e1704)));
                            let _e1708 = view;
                            let _e1709 = sun_8;
                            h_w = normalize((_e1708 + _e1709));
                            let _e1713 = nw;
                            let _e1714 = h_w;
                            nh_2 = max(dot(_e1713, _e1714), 0f);
                            let _e1719 = nw;
                            let _e1720 = sun_8;
                            nl_w = max(dot(_e1719, _e1720), 0f);
                            let _e1729 = nh_2;
                            let _e1730 = nh_2;
                            let _e1732 = a1_1;
                            d_g1_ = (((_e1729 * _e1730) * (_e1732 - 1f)) + 1f);
                            let _e1739 = a1_1;
                            let _e1741 = d_g1_;
                            let _e1743 = d_g1_;
                            ggx_glint = f32(((_e1739 / max(((3.1415927f * _e1741) * _e1743), 0.00001f)) * 0.135f));
                            let _e1756 = nh_2;
                            let _e1757 = nh_2;
                            let _e1759 = a2_1;
                            d_g2_ = (((_e1756 * _e1757) * (_e1759 - 1f)) + 1f);
                            let _e1766 = a2_1;
                            let _e1768 = d_g2_;
                            let _e1770 = d_g2_;
                            ggx_sheen = f32(((_e1766 / max(((3.1415927f * _e1768) * _e1770), 0.00001f)) * 0.055f));
                            let _e1779 = shadow_scale;
                            if (_e1779 > 0.001f) {
                                let _e1783 = v_position_1;
                                let _e1784 = n_geom;
                                let _e1785 = sun_shadow_pcf(_e1783, _e1784);
                                let _e1786 = shadow_scale;
                                local_24 = mix(1f, _e1785, _e1786);
                            } else {
                                local_24 = 1f;
                            }
                            let _e1790 = local_24;
                            shade_w = _e1790;
                            let _e1792 = sun_col;
                            let _e1793 = ggx_glint;
                            let _e1794 = ggx_sheen;
                            let _e1797 = nl_w;
                            let _e1799 = shade_w;
                            let _e1801 = sun_above;
                            spec_col = ((((_e1792 * (_e1793 + _e1794)) * _e1797) * _e1799) * _e1801);
                            let _e1804 = body_col;
                            let _e1805 = refl;
                            let _e1806 = fresnel;
                            let _e1816 = spec_col;
                            w_col = (mix(_e1804, _e1805, vec3(clamp(((_e1806 * 0.78f) + 0.06f), 0.06f, 0.84f))) + _e1816);
                            let _e1822 = shore_a;
                            let _e1827 = shore_a;
                            shore_zone = ((1f - smoothstep(0.05f, 0.58f, _e1822)) * smoothstep(0f, 0.04f, _e1827));
                            let _e1834 = n_geom;
                            let _e1835 = up_10;
                            rapids_slope = (1f - smoothstep(0.945f, 0.992f, abs(dot(_e1834, _e1835))));
                            let _e1841 = shore_zone;
                            let _e1842 = rapids_slope;
                            foam_drive = max(_e1841, (_e1842 * 0.95f));
                            let _e1849 = foam_drive;
                            if (_e1849 > 0.005f) {
                                {
                                    let _e1852 = wp;
                                    let _e1855 = flow_a;
                                    let _e1856 = t_sec;
                                    flow_uv_1 = ((_e1852 * 0.45f) + (_e1855 * (_e1856 * 1.15f)));
                                    let _e1864 = t_sec;
                                    let _e1867 = shore_a;
                                    let _e1871 = wp;
                                    let _e1872 = flow_a;
                                    lap = f32((0.5f + (0.5f * sin((((_e1864 * 2.4f) - (_e1867 * 14f)) + (dot(_e1871, _e1872) * 0.85f))))));
                                    let _e1882 = flow_uv_1;
                                    let _e1885 = sky_noise((_e1882 * 4.5f));
                                    foam_a = _e1885;
                                    let _e1887 = wp;
                                    let _e1890 = flow_a;
                                    let _e1891 = t_sec;
                                    let _e1900 = sky_noise((((_e1887 * 1.65f) + (_e1890 * (_e1891 * 1.85f))) + vec2<f32>(3.1f, 7.4f)));
                                    foam_b = _e1900;
                                    let _e1902 = foam_a;
                                    let _e1905 = foam_b;
                                    foam_tex = ((_e1902 * 0.58f) + (_e1905 * 0.42f));
                                    let _e1912 = foam_tex;
                                    let _e1915 = lap;
                                    let _e1919 = foam_drive;
                                    let _e1923 = crest;
                                    let _e1928 = foam_drive;
                                    foam_band = (smoothstep(0.4f, 0.74f, ((((_e1912 * 0.66f) + (_e1915 * 0.22f)) + (_e1919 * 0.36f)) + (_e1923 * 0.12f))) * _e1928);
                                    let _e1930 = sky_col;
                                    let _e1933 = sun_col;
                                    let _e1935 = shade_w;
                                    let _e1937 = sun_above;
                                    foam_col = (((_e1930 * 0.9f) + (_e1933 * ((0.48f * _e1935) * _e1937))) * 1.15f);
                                    let _e1944 = w_col;
                                    let _e1945 = foam_col;
                                    let _e1946 = foam_band;
                                    w_col = mix(_e1944, _e1945, vec3(clamp((_e1946 * 0.72f), 0f, 0.82f)));
                                }
                            }
                            if kMobileFast {
                                local_25 = 6i;
                            } else {
                                local_25 = 24i;
                            }
                            let _e1957 = local_25;
                            hl_cap_w = _e1957;
                            let _e1959 = headlights;
                            let _e1965 = hl_cap_w;
                            hl_count_w = min(i32((_e1959.count_night.x + 0.5f)), _e1965);
                            let _e1968 = headlights;
                            hl_night_w = _e1968.count_night.y;
                            let _e1973 = hl_count_w;
                            let _e1977 = hl_night_w;
                            if ((!(kEnvProbe) && (_e1973 > 0i)) && (_e1977 > 0.004f)) {
                                {
                                    loop {
                                        let _e1986 = i_4;
                                        let _e1987 = hl_count_w;
                                        if !((_e1986 < _e1987)) {
                                            break;
                                        }
                                        {
                                            let _e1993 = i_4;
                                            let _e1996 = headlights.beams[_e1993];
                                            origin = _e1996.origin_range.xyz;
                                            let _e2000 = i_4;
                                            let _e2003 = headlights.beams[_e2000];
                                            range = _e2003.origin_range.w;
                                            let _e2007 = v_position_1;
                                            let _e2008 = origin;
                                            to_p = (_e2007 - _e2008);
                                            let _e2011 = to_p;
                                            let _e2012 = to_p;
                                            d2_ = dot(_e2011, _e2012);
                                            let _e2015 = d2_;
                                            let _e2016 = range;
                                            let _e2017 = range;
                                            let _e2020 = d2_;
                                            if ((_e2015 >= (_e2016 * _e2017)) || (_e2020 < 0.04f)) {
                                                continue;
                                            }
                                            let _e2024 = i_4;
                                            let _e2027 = headlights.beams[_e2024];
                                            bdir = _e2027.dir_power.xyz;
                                            let _e2031 = to_p;
                                            let _e2032 = bdir;
                                            if (dot(_e2031, _e2032) <= 0.15f) {
                                                continue;
                                            }
                                            let _e2036 = i_4;
                                            let _e2039 = headlights.beams[_e2036];
                                            let _e2041 = v_position_1;
                                            c_10 = (_e2039.proj * vec4<f32>(_e2041.x, _e2041.y, _e2041.z, 1f));
                                            let _e2049 = c_10;
                                            if (_e2049.w <= 0.05f) {
                                                continue;
                                            }
                                            let _e2053 = c_10;
                                            let _e2055 = c_10;
                                            buv = (((_e2053.xy / vec2(_e2055.w)) * 0.5f) + vec2(0.5f));
                                            let _e2065 = buv;
                                            let _e2069 = buv;
                                            let _e2074 = buv;
                                            let _e2079 = buv;
                                            if ((((_e2065.x <= 0f) || (_e2069.x >= 1f)) || (_e2074.y <= 0f)) || (_e2079.y >= 1f)) {
                                                continue;
                                            }
                                            let _e2084 = buv;
                                            let _e2085 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2084);
                                            ck = _e2085;
                                            let _e2087 = ck;
                                            let _e2089 = ck;
                                            let _e2092 = ck;
                                            let _e2095 = ck;
                                            pattern = (max(max(_e2087.x, _e2089.y), _e2092.z) * max(_e2095.w, 0.25f));
                                            let _e2101 = d2_;
                                            dist = sqrt(_e2101);
                                            let _e2105 = dist;
                                            let _e2106 = range;
                                            att = pow(clamp((1f - (_e2105 / _e2106)), 0f, 1f), 1.35f);
                                            let _e2117 = buv;
                                            let _e2123 = buv;
                                            let _e2130 = buv;
                                            let _e2137 = buv;
                                            edge = (((smoothstep(0f, 0.08f, _e2117.x) * (1f - smoothstep(0.92f, 1f, _e2123.x))) * smoothstep(0f, 0.08f, _e2130.y)) * (1f - smoothstep(0.92f, 1f, _e2137.y)));
                                            let _e2143 = to_p;
                                            let _e2145 = dist;
                                            l_w = vec3<f32>((-(_e2143) / vec3(_e2145)));
                                            let _e2150 = nw;
                                            let _e2151 = l_w;
                                            nl_hl = max(dot(_e2150, _e2151), 0f);
                                            let _e2159 = n_geom;
                                            let _e2160 = l_w;
                                            let _e2165 = nl_hl;
                                            facing = (smoothstep(-0.05f, 0.02f, dot(_e2159, _e2160)) * mix(0.28f, 1f, _e2165));
                                            let _e2169 = view;
                                            let _e2170 = l_w;
                                            h_hl = normalize((_e2169 + _e2170));
                                            let _e2174 = nw;
                                            let _e2175 = h_hl;
                                            spec_hl = (pow(max(dot(_e2174, _e2175), 0f), 48f) * 0.65f);
                                            let _e2184 = i_4;
                                            let _e2187 = headlights.beams[_e2184];
                                            let _e2190 = pattern;
                                            let _e2191 = att;
                                            let _e2193 = edge;
                                            let _e2195 = i_4;
                                            let _e2198 = headlights.beams[_e2195];
                                            beam_c = (_e2187.color.xyz * (((_e2190 * _e2191) * _e2193) * _e2198.dir_power.w));
                                            let _e2204 = hl_w_sum;
                                            let _e2205 = beam_c;
                                            let _e2210 = facing;
                                            let _e2212 = spec_hl;
                                            let _e2216 = fresnel;
                                            let _e2221 = foam_band;
                                            let _e2224 = facing;
                                            hl_w_sum = (_e2204 + (_e2205 * (((vec3<f32>(0.08f, 0.14f, 0.15f) * _e2210) + (vec3(_e2212) * (0.35f + (0.65f * _e2216)))) + vec3(((_e2221 * 0.55f) * _e2224)))));
                                        }
                                        continuing {
                                            let _e1990 = i_4;
                                            i_4 = (_e1990 + 1i);
                                        }
                                    }
                                    let _e2230 = w_col;
                                    let _e2231 = hl_w_sum;
                                    let _e2232 = hl_night_w;
                                    w_col = (_e2230 + (_e2231 * _e2232));
                                }
                            }
                            let _e2235 = w_col;
                            let _e2236 = draw;
                            w_col = (_e2235 * _e2236.up.w);
                            let _e2240 = w_col;
                            let _e2241 = v_position_1;
                            let _e2242 = up_10;
                            let _e2243 = sun_8;
                            let _e2244 = apply_haze(_e2240, _e2241, _e2242, _e2243);
                            w_col = _e2244;
                            let _e2245 = w_col;
                            let _e2246 = out_rgb(_e2245);
                            w_enc = _e2246;
                            let _e2249 = transmittance;
                            depth_opac = (1f - _e2249.x);
                            let _e2253 = shore_a;
                            if (_e2253 < 0.985f) {
                                let _e2258 = shore_a;
                                local_26 = smoothstep(0f, 0.18f, _e2258);
                            } else {
                                local_26 = 1f;
                            }
                            let _e2262 = local_26;
                            edge_feather = _e2262;
                            let _e2264 = shore_a;
                            let _e2268 = fresnel;
                            let _e2271 = depth_opac;
                            let _e2275 = foam_band;
                            let _e2283 = edge_feather;
                            wa = clamp((mix((_e2264 * 0.72f), 0.94f, clamp((((_e2268 * 0.55f) + (_e2271 * 0.65f)) + (_e2275 * 0.45f)), 0f, 1f)) * _e2283), 0f, 0.96f);
                            let _e2289 = blend_2;
                            let _e2291 = wa;
                            if ((_e2289 == kAlpha) && (_e2291 < 0.02f)) {
                                discard;
                            }
                            let _e2295 = blend_2;
                            if (_e2295 == kAlpha) {
                                let _e2297 = w_enc;
                                let _e2298 = wa;
                                let _e2299 = (_e2297 * _e2298);
                                let _e2300 = wa;
                                local_27 = vec4<f32>(_e2299.x, _e2299.y, _e2299.z, _e2300);
                            } else {
                                let _e2305 = w_enc;
                                local_27 = vec4<f32>(_e2305.x, _e2305.y, _e2305.z, 1f);
                            }
                            let _e2312 = local_27;
                            out_color = _e2312;
                            return;
                        }
                    } else {
                        {
                            let _e2330 = v_uv0_1;
                            let _e2331 = draw;
                            uv_b_saved = (_e2330 * _e2331.tint.zw);
                            let _e2347 = flags;
                            if ((_e2347 & kFlagTextured) != 0u) {
                                {
                                    let _e2358 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e2358.shadow_bias.z > 0.5f));
                                    let _e2365 = hex_global;
                                    let _e2366 = flags;
                                    let _e2374 = flags;
                                    if ((_e2365 && ((_e2366 & 12u) != 0u)) && ((_e2374 & 1048608u) == 0u)) {
                                        {
                                            let _e2384 = n_geom;
                                            let _e2385 = up_10;
                                            ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e2384, _e2385)));
                                            let _e2393 = eye_dist;
                                            dist_w = (1f - smoothstep(180f, 220f, f32(_e2393)));
                                            let _e2398 = ny_w;
                                            let _e2399 = dist_w;
                                            hex_blend = (_e2398 * _e2399);
                                        }
                                    }
                                    let _e2401 = hex_blend;
                                    use_hex = (_e2401 > 0.001f);
                                    let _e2404 = v_uv0_1;
                                    let _e2405 = draw;
                                    uv_a = (_e2404 * _e2405.tint.xy);
                                    let _e2410 = hex_global;
                                    if _e2410 {
                                        {
                                            let _e2411 = uv0_dx_quad;
                                            let _e2412 = draw;
                                            uv_a_dx = (_e2411 * _e2412.tint.xy);
                                            let _e2417 = uv0_dy_quad;
                                            let _e2418 = draw;
                                            uv_a_dy = (_e2417 * _e2418.tint.xy);
                                            let _e2423 = use_hex;
                                            if _e2423 {
                                                {
                                                    loop {
                                                        {
                                                            let _e2425 = uv_a;
                                                            let _e2428 = hex_tile_setup(_e2425, (&_bw));
                                                            hex_a = _e2428;
                                                            let _e2429 = hex_a;
                                                            let _e2431 = hex_a;
                                                            let _e2433 = uv_a_dx;
                                                            let _e2434 = hex_rot_v(_e2431.cs1_, _e2433);
                                                            let _e2435 = hex_a;
                                                            let _e2437 = uv_a_dy;
                                                            let _e2438 = hex_rot_v(_e2435.cs1_, _e2437);
                                                            let _e2439 = textureSampleGrad(albedo_tex, albedo_smp, _e2429.uv1_, _e2434, _e2438);
                                                            _c1_ = _e2439;
                                                            let _e2441 = hex_a;
                                                            let _e2443 = hex_a;
                                                            let _e2445 = uv_a_dx;
                                                            let _e2446 = hex_rot_v(_e2443.cs2_, _e2445);
                                                            let _e2447 = hex_a;
                                                            let _e2449 = uv_a_dy;
                                                            let _e2450 = hex_rot_v(_e2447.cs2_, _e2449);
                                                            let _e2451 = textureSampleGrad(albedo_tex, albedo_smp, _e2441.uv2_, _e2446, _e2450);
                                                            _c2_ = _e2451;
                                                            let _e2453 = hex_a;
                                                            let _e2455 = hex_a;
                                                            let _e2457 = uv_a_dx;
                                                            let _e2458 = hex_rot_v(_e2455.cs3_, _e2457);
                                                            let _e2459 = hex_a;
                                                            let _e2461 = uv_a_dy;
                                                            let _e2462 = hex_rot_v(_e2459.cs3_, _e2461);
                                                            let _e2463 = textureSampleGrad(albedo_tex, albedo_smp, _e2453.uv3_, _e2458, _e2462);
                                                            _c3_ = _e2463;
                                                            let _e2465 = _c1_;
                                                            let _e2466 = _c2_;
                                                            let _e2467 = _c3_;
                                                            let _e2468 = _bw;
                                                            let _e2469 = hex_tile_weights(_e2465, _e2466, _e2467, _e2468);
                                                            hex_w_a = _e2469;
                                                            let _e2470 = _c1_;
                                                            let _e2471 = hex_w_a;
                                                            let _e2474 = _c2_;
                                                            let _e2475 = hex_w_a;
                                                            let _e2479 = _c3_;
                                                            let _e2480 = hex_w_a;
                                                            t = (((_e2470 * _e2471.x) + (_e2474 * _e2475.y)) + (_e2479 * _e2480.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e2486 = hex_blend;
                                                    if (_e2486 < 0.999f) {
                                                        {
                                                            let _e2489 = uv_a;
                                                            let _e2490 = uv_a_dx;
                                                            let _e2491 = uv_a_dy;
                                                            let _e2492 = textureSampleGrad(albedo_tex, albedo_smp, _e2489, _e2490, _e2491);
                                                            let _e2493 = t;
                                                            let _e2494 = hex_blend;
                                                            t = mix(_e2492, _e2493, vec4(_e2494));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2497 = uv_a;
                                                    let _e2498 = uv_a_dx;
                                                    let _e2499 = uv_a_dy;
                                                    let _e2500 = textureSampleGrad(albedo_tex, albedo_smp, _e2497, _e2498, _e2499);
                                                    t = _e2500;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e2501 = uv_a;
                                            let _e2502 = textureSample(albedo_tex, albedo_smp, _e2501);
                                            t = _e2502;
                                        }
                                    }
                                    let _e2505 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e2505 & 12u) != 0u)) {
                                        {
                                            let _e2513 = v_uv0_1;
                                            let _e2514 = draw;
                                            uv_b = (_e2513 * _e2514.tint.zw);
                                            let _e2519 = uv_b;
                                            uv_b_saved = _e2519;
                                            let _e2521 = hex_global;
                                            if _e2521 {
                                                {
                                                    let _e2522 = uv0_dx_quad;
                                                    let _e2523 = draw;
                                                    uv_b_dx = (_e2522 * _e2523.tint.zw);
                                                    let _e2528 = uv0_dy_quad;
                                                    let _e2529 = draw;
                                                    uv_b_dy = (_e2528 * _e2529.tint.zw);
                                                    let _e2534 = use_hex;
                                                    if _e2534 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2536 = uv_b;
                                                                    let _e2539 = hex_tile_setup(_e2536, (&_bw_1));
                                                                    hex_b = _e2539;
                                                                    let _e2540 = hex_b;
                                                                    let _e2542 = hex_b;
                                                                    let _e2544 = uv_b_dx;
                                                                    let _e2545 = hex_rot_v(_e2542.cs1_, _e2544);
                                                                    let _e2546 = hex_b;
                                                                    let _e2548 = uv_b_dy;
                                                                    let _e2549 = hex_rot_v(_e2546.cs1_, _e2548);
                                                                    let _e2550 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2540.uv1_, _e2545, _e2549);
                                                                    _c1_1 = _e2550;
                                                                    let _e2552 = hex_b;
                                                                    let _e2554 = hex_b;
                                                                    let _e2556 = uv_b_dx;
                                                                    let _e2557 = hex_rot_v(_e2554.cs2_, _e2556);
                                                                    let _e2558 = hex_b;
                                                                    let _e2560 = uv_b_dy;
                                                                    let _e2561 = hex_rot_v(_e2558.cs2_, _e2560);
                                                                    let _e2562 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2552.uv2_, _e2557, _e2561);
                                                                    _c2_1 = _e2562;
                                                                    let _e2564 = hex_b;
                                                                    let _e2566 = hex_b;
                                                                    let _e2568 = uv_b_dx;
                                                                    let _e2569 = hex_rot_v(_e2566.cs3_, _e2568);
                                                                    let _e2570 = hex_b;
                                                                    let _e2572 = uv_b_dy;
                                                                    let _e2573 = hex_rot_v(_e2570.cs3_, _e2572);
                                                                    let _e2574 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2564.uv3_, _e2569, _e2573);
                                                                    _c3_1 = _e2574;
                                                                    let _e2576 = _c1_1;
                                                                    let _e2577 = _c2_1;
                                                                    let _e2578 = _c3_1;
                                                                    let _e2579 = _bw_1;
                                                                    let _e2580 = hex_tile_weights(_e2576, _e2577, _e2578, _e2579);
                                                                    hex_w_b = _e2580;
                                                                    let _e2581 = _c1_1;
                                                                    let _e2582 = hex_w_b;
                                                                    let _e2585 = _c2_1;
                                                                    let _e2586 = hex_w_b;
                                                                    let _e2590 = _c3_1;
                                                                    let _e2591 = hex_w_b;
                                                                    b = (((_e2581 * _e2582.x) + (_e2585 * _e2586.y)) + (_e2590 * _e2591.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                            let _e2597 = hex_blend;
                                                            if (_e2597 < 0.999f) {
                                                                {
                                                                    let _e2600 = uv_b;
                                                                    let _e2601 = uv_b_dx;
                                                                    let _e2602 = uv_b_dy;
                                                                    let _e2603 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2600, _e2601, _e2602);
                                                                    let _e2604 = b;
                                                                    let _e2605 = hex_blend;
                                                                    b = mix(_e2603, _e2604, vec4(_e2605));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2608 = uv_b;
                                                            let _e2609 = uv_b_dx;
                                                            let _e2610 = uv_b_dy;
                                                            let _e2611 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2608, _e2609, _e2610);
                                                            b = _e2611;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2612 = uv_b;
                                                    let _e2613 = textureSample(layer_b_tex, layer_b_smp, _e2612);
                                                    b = _e2613;
                                                }
                                            }
                                            let _e2614 = flags;
                                            if ((_e2614 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2618 = v_uv1_1;
                                                    let _e2619 = sample_splat_clamp(_e2618);
                                                    sp = _e2619;
                                                    let _e2621 = sp;
                                                    layer_b_w = clamp(_e2621.x, 0f, 1f);
                                                    let _e2626 = t;
                                                    let _e2627 = b;
                                                    let _e2628 = layer_b_w;
                                                    t = mix(_e2626, _e2627, vec4(_e2628));
                                                    let _e2631 = flags;
                                                    if ((_e2631 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2635 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2635.params.w));
                                                            let _e2641 = tc;
                                                            if (abs(_e2641.x) < 0.0001f) {
                                                                let _e2647 = draw;
                                                                tc.x = _e2647.tint.z;
                                                            }
                                                            let _e2650 = tc;
                                                            if (abs(_e2650.y) < 0.0001f) {
                                                                let _e2656 = draw;
                                                                tc.y = _e2656.tint.w;
                                                            }
                                                            let _e2659 = v_uv0_1;
                                                            let _e2660 = tc;
                                                            uv_c = (_e2659 * _e2660);
                                                            let _e2664 = hex_global;
                                                            if _e2664 {
                                                                {
                                                                    let _e2665 = uv0_dx_quad;
                                                                    let _e2666 = tc;
                                                                    uv_c_dx = (_e2665 * _e2666);
                                                                    let _e2669 = uv0_dy_quad;
                                                                    let _e2670 = tc;
                                                                    uv_c_dy = (_e2669 * _e2670);
                                                                    let _e2673 = use_hex;
                                                                    if _e2673 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2677 = uv_c;
                                                                                            let _e2680 = hex_tile_setup(_e2677, (&_bw_2));
                                                                                            _hs = _e2680;
                                                                                            let _e2681 = _hs;
                                                                                            let _e2683 = _hs;
                                                                                            let _e2685 = uv_c_dx;
                                                                                            let _e2686 = hex_rot_v(_e2683.cs1_, _e2685);
                                                                                            let _e2687 = _hs;
                                                                                            let _e2689 = uv_c_dy;
                                                                                            let _e2690 = hex_rot_v(_e2687.cs1_, _e2689);
                                                                                            let _e2691 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2681.uv1_, _e2686, _e2690);
                                                                                            _c1_2 = _e2691;
                                                                                            let _e2693 = _hs;
                                                                                            let _e2695 = _hs;
                                                                                            let _e2697 = uv_c_dx;
                                                                                            let _e2698 = hex_rot_v(_e2695.cs2_, _e2697);
                                                                                            let _e2699 = _hs;
                                                                                            let _e2701 = uv_c_dy;
                                                                                            let _e2702 = hex_rot_v(_e2699.cs2_, _e2701);
                                                                                            let _e2703 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2693.uv2_, _e2698, _e2702);
                                                                                            _c2_2 = _e2703;
                                                                                            let _e2705 = _hs;
                                                                                            let _e2707 = _hs;
                                                                                            let _e2709 = uv_c_dx;
                                                                                            let _e2710 = hex_rot_v(_e2707.cs3_, _e2709);
                                                                                            let _e2711 = _hs;
                                                                                            let _e2713 = uv_c_dy;
                                                                                            let _e2714 = hex_rot_v(_e2711.cs3_, _e2713);
                                                                                            let _e2715 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2705.uv3_, _e2710, _e2714);
                                                                                            _c3_2 = _e2715;
                                                                                            let _e2717 = _c1_2;
                                                                                            let _e2718 = _c2_2;
                                                                                            let _e2719 = _c3_2;
                                                                                            let _e2720 = _bw_2;
                                                                                            let _e2721 = hex_tile_weights(_e2717, _e2718, _e2719, _e2720);
                                                                                            _hw = _e2721;
                                                                                            let _e2722 = _c1_2;
                                                                                            let _e2723 = _hw;
                                                                                            let _e2726 = _c2_2;
                                                                                            let _e2727 = _hw;
                                                                                            let _e2731 = _c3_2;
                                                                                            let _e2732 = _hw;
                                                                                            c_11 = (((_e2722 * _e2723.x) + (_e2726 * _e2727.y)) + (_e2731 * _e2732.z));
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
                                                                            let _e2740 = hex_blend;
                                                                            if (_e2740 < 0.999f) {
                                                                                {
                                                                                    let _e2743 = uv_c;
                                                                                    let _e2744 = uv_c_dx;
                                                                                    let _e2745 = uv_c_dy;
                                                                                    let _e2746 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2743, _e2744, _e2745);
                                                                                    let _e2747 = c_11;
                                                                                    let _e2748 = hex_blend;
                                                                                    c_11 = mix(_e2746, _e2747, vec4(_e2748));
                                                                                }
                                                                            }
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2751 = uv_c;
                                                                            let _e2752 = uv_c_dx;
                                                                            let _e2753 = uv_c_dy;
                                                                            let _e2754 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2751, _e2752, _e2753);
                                                                            c_11 = _e2754;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2755 = uv_c;
                                                                    let _e2756 = textureSample(layer_c_tex, layer_c_smp, _e2755);
                                                                    c_11 = _e2756;
                                                                }
                                                            }
                                                            let _e2757 = sp;
                                                            let _e2761 = c_11;
                                                            wc = clamp((_e2757.y * mix(0.45f, 1f, _e2761.w)), 0f, 1f);
                                                            let _e2769 = wc;
                                                            layer_c_w = _e2769;
                                                            let _e2770 = t;
                                                            let _e2771 = c_11;
                                                            let _e2772 = wc;
                                                            t = mix(_e2770, _e2771, vec4(_e2772));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2779 = eye_dist;
                                                    let _e2784 = flags;
                                                    let _e2789 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2779 < 50f))) && ((_e2784 & kFlagRoad) != 0u)) && ((_e2789 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2794 = v_uv0_1;
                                                            let _e2797 = textureSample(splat_map_tex, splat_map_smp, (_e2794 * 0.5f));
                                                            road_noise_luma = dot(_e2797.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2804 = road_noise_luma;
                                                            noise_edge = ((_e2804 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2809 = v_colour_1;
                                                    raw_b = clamp(_e2809.x, 0f, 1f);
                                                    let _e2817 = raw_b;
                                                    let _e2822 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2817) * (1f - smoothstep(0.88f, 1f, _e2822)));
                                                    let _e2827 = raw_b;
                                                    let _e2828 = noise_edge;
                                                    let _e2829 = edge_mask_b;
                                                    layer_b_w = clamp((_e2827 + (_e2828 * _e2829)), 0f, 1f);
                                                    let _e2835 = t;
                                                    let _e2836 = b;
                                                    let _e2837 = layer_b_w;
                                                    t = mix(_e2835, _e2836, vec4(_e2837));
                                                    let _e2840 = flags;
                                                    let _e2844 = flags;
                                                    if (((_e2840 & kFlagRoad) != 0u) && ((_e2844 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2849 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2849.params.w));
                                                            let _e2855 = tc_1;
                                                            if (abs(_e2855.x) < 0.0001f) {
                                                                let _e2861 = draw;
                                                                tc_1.x = _e2861.tint.z;
                                                            }
                                                            let _e2864 = tc_1;
                                                            if (abs(_e2864.y) < 0.0001f) {
                                                                let _e2870 = draw;
                                                                tc_1.y = _e2870.tint.w;
                                                            }
                                                            let _e2873 = v_uv0_1;
                                                            let _e2874 = tc_1;
                                                            let _e2876 = textureSample(layer_c_tex, layer_c_smp, (_e2873 * _e2874));
                                                            c_12 = _e2876;
                                                            let _e2878 = v_colour_1;
                                                            raw_c = clamp(_e2878.y, 0f, 1f);
                                                            let _e2886 = raw_c;
                                                            let _e2891 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2886) * (1f - smoothstep(0.88f, 1f, _e2891)));
                                                            let _e2896 = raw_c;
                                                            let _e2897 = noise_edge;
                                                            let _e2898 = edge_mask_c;
                                                            layer_c_w = clamp((_e2896 + (_e2897 * _e2898)), 0f, 1f);
                                                            let _e2904 = t;
                                                            let _e2905 = c_12;
                                                            let _e2906 = layer_c_w;
                                                            t = mix(_e2904, _e2905, vec4(_e2906));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2913 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2913 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2918 = flags;
                                            let _e2923 = eye_dist;
                                            if (((_e2918 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2923 < 50f))) {
                                                {
                                                    let _e2928 = road_noise_luma;
                                                    if (_e2928 >= 0f) {
                                                        let _e2931 = road_noise_luma;
                                                        local_28 = _e2931;
                                                    } else {
                                                        let _e2932 = v_uv0_1;
                                                        let _e2935 = textureSample(splat_map_tex, splat_map_smp, (_e2932 * 0.5f));
                                                        local_28 = dot(_e2935.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2943 = local_28;
                                                    rn_spec = _e2943;
                                                    let _e2945 = road_spec_mod;
                                                    let _e2948 = rn_spec;
                                                    road_spec_mod = (_e2945 * mix(0.88f, 1.12f, _e2948));
                                                }
                                            }
                                            let _e2951 = flags;
                                            let _e2956 = eye_dist;
                                            if (((_e2951 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2956 < 85f))) {
                                                {
                                                    let _e2961 = v_uv1_1;
                                                    let _e2962 = textureSample(spec_map_tex, spec_map_smp, _e2961);
                                                    r_mod = _e2962.xyz;
                                                    let _e2965 = t;
                                                    let _e2967 = t;
                                                    let _e2973 = r_mod;
                                                    let _e2980 = (_e2967.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2973), vec3(0.75f), vec3(1.22f)));
                                                    t.x = _e2980.x;
                                                    t.y = _e2980.y;
                                                    t.z = _e2980.z;
                                                    let _e2987 = road_spec_mod;
                                                    let _e2990 = r_mod;
                                                    road_spec_mod = (_e2987 * mix(0.86f, 1.14f, dot(_e2990, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                let _e2996 = flags;
                                if ((_e2996 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e3000 = v_colour_1;
                                        let _e3005 = draw;
                                        let _e3008 = (pow(_e3000.xyz, vec3(2.2f)) * _e3005.tint.xyz);
                                        let _e3009 = v_colour_1;
                                        t = vec4<f32>(_e3008.x, _e3008.y, _e3008.z, _e3009.w);
                                    }
                                } else {
                                    {
                                        let _e3015 = draw;
                                        let _e3017 = _e3015.tint.xyz;
                                        t = vec4<f32>(_e3017.x, _e3017.y, _e3017.z, 1f);
                                    }
                                }
                            }
                            let _e3025 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e3025 == kAdditive)) {
                                {
                                    let _e3028 = t;
                                    add_col = _e3028;
                                    let _e3030 = flags;
                                    let _e3034 = flags;
                                    let _e3039 = flags;
                                    if ((((_e3030 & kFlagTextured) != 0u) && ((_e3034 & kFlagVertexBlend) != 0u)) && ((_e3039 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3044 = frame;
                                            t_sec_1 = _e3044.env_basis_x.w;
                                            let _e3048 = v_uv0_1;
                                            let _e3049 = draw;
                                            base_uv = (_e3048 * _e3049.tint.xy);
                                            let _e3054 = base_uv;
                                            let _e3056 = t_sec_1;
                                            let _e3062 = textureSample(albedo_tex, albedo_smp, (_e3054 + vec2<f32>(0f, (-(_e3056) * 0.78f))));
                                            f1_ = _e3062;
                                            let _e3064 = base_uv;
                                            let _e3070 = t_sec_1;
                                            let _e3076 = textureSample(albedo_tex, albedo_smp, ((_e3064 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e3070) * 1.24f))));
                                            f2_ = _e3076;
                                            let _e3078 = f1_;
                                            let _e3080 = f2_;
                                            let _e3084 = mix(_e3078.xyz, _e3080.xyz, vec3(0.42f));
                                            let _e3085 = f1_;
                                            let _e3087 = f2_;
                                            add_col = vec4<f32>(_e3084.x, _e3084.y, _e3084.z, clamp(max(_e3085.w, (_e3087.w * 0.85f)), 0f, 1f));
                                            let _e3099 = v_uv0_1;
                                            let _e3100 = draw;
                                            let _e3105 = t_sec_1;
                                            let _e3111 = textureSample(layer_b_tex, layer_b_smp, ((_e3099 * _e3100.tint.zw) + vec2<f32>(0f, (-(_e3105) * 0.45f))));
                                            op = _e3111;
                                            let _e3114 = add_col;
                                            let _e3116 = op;
                                            if (_e3116.w < 0.99f) {
                                                let _e3120 = op;
                                                local_29 = _e3120.w;
                                            } else {
                                                let _e3122 = op;
                                                local_29 = dot(_e3122.xyz, vec3(0.3333f));
                                            }
                                            let _e3128 = local_29;
                                            add_col.w = (_e3114.w * clamp(_e3128, 0f, 1f));
                                            let _e3136 = up_10;
                                            let _e3137 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e3136, _e3137));
                                            let _e3141 = sky_col;
                                            let _e3144 = sun_col;
                                            let _e3146 = sun_above_a;
                                            foam_lit = ((_e3141 * 0.78f) + (_e3144 * (0.48f * _e3146)));
                                            let _e3151 = add_col;
                                            let _e3153 = add_col;
                                            let _e3155 = foam_lit;
                                            let _e3161 = (_e3153.xyz * clamp(_e3155, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e3161.x;
                                            add_col.y = _e3161.y;
                                            add_col.z = _e3161.z;
                                        }
                                    }
                                    let _e3168 = add_col;
                                    let _e3170 = add_col;
                                    let _e3173 = v_colour_1;
                                    let _e3176 = draw;
                                    let _e3180 = v_position_1;
                                    let _e3181 = up_10;
                                    let _e3182 = haze_transmittance(_e3180, _e3181);
                                    add_lin = ((((_e3168.xyz * _e3170.w) * _e3173.w) * _e3176.up.w) * _e3182);
                                    let _e3185 = add_lin;
                                    let _e3186 = out_rgb(_e3185);
                                    out_color = vec4<f32>(_e3186.x, _e3186.y, _e3186.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e3197 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e3197 == kCoverage)) {
                                        {
                                            let _e3200 = t;
                                            let _e3202 = fwidth(_e3200.w);
                                            a_fw = clamp(max(_e3202, 0.0001f), 0.015f, 0.16f);
                                            let _e3209 = t;
                                            if (_e3209.w >= 0.85f) {
                                                local_30 = 1f;
                                            } else {
                                                let _e3214 = t;
                                                let _e3218 = a_fw;
                                                local_30 = clamp((((_e3214.w - 0.42f) / _e3218) + 0.5f), 0f, 1f);
                                            }
                                            let _e3226 = local_30;
                                            a2c_alpha = _e3226;
                                            let _e3227 = flags;
                                            let _e3231 = t;
                                            let _e3236 = a2c_alpha;
                                            if ((((_e3227 & kFlagAlphaTest) != 0u) && (_e3231.w < 0.42f)) || (_e3236 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e3240 = flags;
                                    if ((_e3240 & kFlagBillboard) != 0u) {
                                        let _e3244 = t;
                                        let _e3246 = t;
                                        let _e3249 = v_colour_1;
                                        let _e3258 = (_e3246.xyz * (1.85f * pow(max(_e3249.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e3258.x;
                                        t.y = _e3258.y;
                                        t.z = _e3258.z;
                                    }
                                    let _e3265 = n_geom;
                                    n_14 = _e3265;
                                    let _e3272 = flags;
                                    let _e3277 = flags;
                                    let _e3282 = flags;
                                    let _e3290 = flags;
                                    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e3272 & kFlagNormalMap) != 0u)) && ((_e3277 & kFlagBillboard) == 0u)) && ((_e3282 & 12u) != 0u)) && ((_e3290 & kFlagRoadModulate) == 0u)) {
                                        {
                                            let _e3295 = flags;
                                            let _e3302 = flags;
                                            explicit_norm_b = (((_e3295 & 1081344u) == 0u) && ((_e3302 & kFlagWaterNormalB) != 0u));
                                            let _e3308 = explicit_norm_b;
                                            if _e3308 {
                                                {
                                                    spec_slot_is_norm_b = true;
                                                }
                                            } else {
                                                let _e3310 = flags;
                                                if ((_e3310 & kFlagSpecMap) != 0u) {
                                                    {
                                                        let _e3317 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                        sp_avg = _e3317;
                                                        let _e3319 = sp_avg;
                                                        let _e3323 = sp_avg;
                                                        let _e3328 = sp_avg;
                                                        let _e3336 = sp_avg;
                                                        if ((((_e3319.z < 0.001f) && (_e3323.w > 0.995f)) && (abs((_e3328.x - 0.5f)) < 0.2f)) && (abs((_e3336.y - 0.5f)) < 0.2f)) {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3346 = flags;
                                    let _e3351 = flags;
                                    let _e3356 = draw;
                                    if (((!(kEnvProbe) && ((_e3346 & kFlagNormalMap) != 0u)) && ((_e3351 & kFlagBillboard) == 0u)) && (_e3356.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e3362 = flags;
                                                if ((_e3362 & kFlagRoad) != 0u) {
                                                    local_31 = 55f;
                                                } else {
                                                    local_31 = 45f;
                                                }
                                                let _e3369 = local_31;
                                                local_33 = _e3369;
                                            } else {
                                                let _e3370 = flags;
                                                if ((_e3370 & kFlagRoad) != 0u) {
                                                    local_32 = 95f;
                                                } else {
                                                    local_32 = 75f;
                                                }
                                                let _e3377 = local_32;
                                                local_33 = _e3377;
                                            }
                                            let _e3379 = local_33;
                                            nm_near = _e3379;
                                            if kMobileFast {
                                                let _e3381 = flags;
                                                if ((_e3381 & kFlagRoad) != 0u) {
                                                    local_34 = 95f;
                                                } else {
                                                    local_34 = 80f;
                                                }
                                                let _e3388 = local_34;
                                                local_36 = _e3388;
                                            } else {
                                                let _e3389 = flags;
                                                if ((_e3389 & kFlagRoad) != 0u) {
                                                    local_35 = 165f;
                                                } else {
                                                    local_35 = 130f;
                                                }
                                                let _e3396 = local_35;
                                                local_36 = _e3396;
                                            }
                                            let _e3398 = local_36;
                                            nm_far = _e3398;
                                            let _e3401 = nm_near;
                                            let _e3402 = nm_far;
                                            let _e3403 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e3401, _e3402, _e3403));
                                            let _e3407 = fade_nm;
                                            if (_e3407 > 0.001f) {
                                                {
                                                    let _e3415 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e3415.shadow_bias.z > 0.5f));
                                                    let _e3422 = v_uv0_1;
                                                    let _e3423 = draw;
                                                    nm_uv = (_e3422 * _e3423.tint.xy);
                                                    let _e3428 = uv0_dx_quad;
                                                    let _e3429 = draw;
                                                    nm_dx = (_e3428 * _e3429.tint.xy);
                                                    let _e3434 = uv0_dy_quad;
                                                    let _e3435 = draw;
                                                    nm_dy = (_e3434 * _e3435.tint.xy);
                                                    let _e3441 = hex_global_nm;
                                                    if _e3441 {
                                                        {
                                                            let _e3442 = use_hex;
                                                            if _e3442 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3443 = hex_a;
                                                                            let _e3445 = hex_a;
                                                                            let _e3447 = hex_a;
                                                                            let _e3449 = nm_dx;
                                                                            let _e3450 = hex_rot_v(_e3447.cs1_, _e3449);
                                                                            let _e3451 = hex_a;
                                                                            let _e3453 = nm_dy;
                                                                            let _e3454 = hex_rot_v(_e3451.cs1_, _e3453);
                                                                            let _e3455 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3445.uv1_, _e3450, _e3454);
                                                                            let _e3462 = hex_rot_t(_e3443.cs1_, ((_e3455.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e3462;
                                                                            let _e3464 = hex_a;
                                                                            let _e3466 = hex_a;
                                                                            let _e3468 = hex_a;
                                                                            let _e3470 = nm_dx;
                                                                            let _e3471 = hex_rot_v(_e3468.cs2_, _e3470);
                                                                            let _e3472 = hex_a;
                                                                            let _e3474 = nm_dy;
                                                                            let _e3475 = hex_rot_v(_e3472.cs2_, _e3474);
                                                                            let _e3476 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3466.uv2_, _e3471, _e3475);
                                                                            let _e3483 = hex_rot_t(_e3464.cs2_, ((_e3476.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e3483;
                                                                            let _e3485 = hex_a;
                                                                            let _e3487 = hex_a;
                                                                            let _e3489 = hex_a;
                                                                            let _e3491 = nm_dx;
                                                                            let _e3492 = hex_rot_v(_e3489.cs3_, _e3491);
                                                                            let _e3493 = hex_a;
                                                                            let _e3495 = nm_dy;
                                                                            let _e3496 = hex_rot_v(_e3493.cs3_, _e3495);
                                                                            let _e3497 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3487.uv3_, _e3492, _e3496);
                                                                            let _e3504 = hex_rot_t(_e3485.cs3_, ((_e3497.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e3504;
                                                                            let _e3506 = _n1_;
                                                                            let _e3507 = hex_w_a;
                                                                            let _e3510 = _n2_;
                                                                            let _e3511 = hex_w_a;
                                                                            let _e3515 = _n3_;
                                                                            let _e3516 = hex_w_a;
                                                                            nm_dxy = (((_e3506 * _e3507.x) + (_e3510 * _e3511.y)) + (_e3515 * _e3516.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3522 = hex_blend;
                                                                    if (_e3522 < 0.999f) {
                                                                        {
                                                                            let _e3525 = nm_uv;
                                                                            let _e3526 = nm_dx;
                                                                            let _e3527 = nm_dy;
                                                                            let _e3528 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3525, _e3526, _e3527);
                                                                            let _e3535 = nm_dxy;
                                                                            let _e3536 = hex_blend;
                                                                            nm_dxy = mix(((_e3528.xy * 2f) - vec2(1f)), _e3535, vec2(_e3536));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3539 = nm_uv;
                                                                    let _e3540 = nm_dx;
                                                                    let _e3541 = nm_dy;
                                                                    let _e3542 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3539, _e3540, _e3541);
                                                                    nm_dxy = ((_e3542.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3549 = nm_uv;
                                                            let _e3550 = nm_dx;
                                                            let _e3551 = nm_dy;
                                                            let _e3552 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3549, _e3550, _e3551);
                                                            nm_dxy = ((_e3552.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3559 = n_geom;
                                                    let _e3560 = dp1_quad;
                                                    let _e3561 = dp2_quad;
                                                    let _e3562 = nm_dx;
                                                    let _e3563 = nm_dy;
                                                    let _e3564 = nm_dxy;
                                                    let _e3565 = perturb_normal_dxy_dp_duv(_e3559, _e3560, _e3561, _e3562, _e3563, _e3564);
                                                    np = _e3565;
                                                    let _e3569 = spec_slot_is_norm_b;
                                                    let _e3570 = layer_b_w;
                                                    if (_e3569 && (_e3570 > 0.01f)) {
                                                        {
                                                            let _e3574 = uv0_dx_quad;
                                                            let _e3575 = draw;
                                                            sb_dx = (_e3574 * _e3575.tint.zw);
                                                            let _e3580 = uv0_dy_quad;
                                                            let _e3581 = draw;
                                                            sb_dy = (_e3580 * _e3581.tint.zw);
                                                            let _e3587 = hex_global_nm;
                                                            let _e3588 = use_hex;
                                                            if (_e3587 && _e3588) {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3590 = hex_b;
                                                                            let _e3592 = hex_b;
                                                                            let _e3594 = hex_b;
                                                                            let _e3596 = sb_dx;
                                                                            let _e3597 = hex_rot_v(_e3594.cs1_, _e3596);
                                                                            let _e3598 = hex_b;
                                                                            let _e3600 = sb_dy;
                                                                            let _e3601 = hex_rot_v(_e3598.cs1_, _e3600);
                                                                            let _e3602 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3592.uv1_, _e3597, _e3601);
                                                                            let _e3609 = hex_rot_t(_e3590.cs1_, ((_e3602.xy * 2f) - vec2(1f)));
                                                                            _n1_1 = _e3609;
                                                                            let _e3611 = hex_b;
                                                                            let _e3613 = hex_b;
                                                                            let _e3615 = hex_b;
                                                                            let _e3617 = sb_dx;
                                                                            let _e3618 = hex_rot_v(_e3615.cs2_, _e3617);
                                                                            let _e3619 = hex_b;
                                                                            let _e3621 = sb_dy;
                                                                            let _e3622 = hex_rot_v(_e3619.cs2_, _e3621);
                                                                            let _e3623 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3613.uv2_, _e3618, _e3622);
                                                                            let _e3630 = hex_rot_t(_e3611.cs2_, ((_e3623.xy * 2f) - vec2(1f)));
                                                                            _n2_1 = _e3630;
                                                                            let _e3632 = hex_b;
                                                                            let _e3634 = hex_b;
                                                                            let _e3636 = hex_b;
                                                                            let _e3638 = sb_dx;
                                                                            let _e3639 = hex_rot_v(_e3636.cs3_, _e3638);
                                                                            let _e3640 = hex_b;
                                                                            let _e3642 = sb_dy;
                                                                            let _e3643 = hex_rot_v(_e3640.cs3_, _e3642);
                                                                            let _e3644 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3634.uv3_, _e3639, _e3643);
                                                                            let _e3651 = hex_rot_t(_e3632.cs3_, ((_e3644.xy * 2f) - vec2(1f)));
                                                                            _n3_1 = _e3651;
                                                                            let _e3653 = _n1_1;
                                                                            let _e3654 = hex_w_b;
                                                                            let _e3657 = _n2_1;
                                                                            let _e3658 = hex_w_b;
                                                                            let _e3662 = _n3_1;
                                                                            let _e3663 = hex_w_b;
                                                                            nm_b_dxy = (((_e3653 * _e3654.x) + (_e3657 * _e3658.y)) + (_e3662 * _e3663.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3669 = hex_blend;
                                                                    if (_e3669 < 0.999f) {
                                                                        {
                                                                            let _e3672 = uv_b_saved;
                                                                            let _e3673 = sb_dx;
                                                                            let _e3674 = sb_dy;
                                                                            let _e3675 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3672, _e3673, _e3674);
                                                                            let _e3682 = nm_b_dxy;
                                                                            let _e3683 = hex_blend;
                                                                            nm_b_dxy = mix(((_e3675.xy * 2f) - vec2(1f)), _e3682, vec2(_e3683));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3686 = uv_b_saved;
                                                                    let _e3687 = sb_dx;
                                                                    let _e3688 = sb_dy;
                                                                    let _e3689 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3686, _e3687, _e3688);
                                                                    nm_b_dxy = ((_e3689.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                            let _e3696 = n_geom;
                                                            let _e3697 = dp1_quad;
                                                            let _e3698 = dp2_quad;
                                                            let _e3699 = sb_dx;
                                                            let _e3700 = sb_dy;
                                                            let _e3701 = nm_b_dxy;
                                                            let _e3702 = perturb_normal_dxy_dp_duv(_e3696, _e3697, _e3698, _e3699, _e3700, _e3701);
                                                            np_b = _e3702;
                                                            let _e3704 = np;
                                                            let _e3705 = np_b;
                                                            let _e3706 = layer_b_w;
                                                            np = normalize(mix(_e3704, _e3705, vec3(_e3706)));
                                                        }
                                                    }
                                                    let _e3710 = spec_slot_is_norm_b;
                                                    let _e3712 = flags;
                                                    let _e3717 = layer_b_w;
                                                    let _e3720 = layer_c_w;
                                                    if ((!(_e3710) && ((_e3712 & kFlagRoad) != 0u)) && ((_e3717 > 0.01f) || (_e3720 > 0.01f))) {
                                                        {
                                                            let _e3725 = nm_strength;
                                                            let _e3728 = layer_b_w;
                                                            let _e3732 = layer_c_w;
                                                            nm_strength = (_e3725 * (mix(1f, 0.58f, _e3728) * mix(1f, 0.45f, _e3732)));
                                                        }
                                                    }
                                                    let _e3736 = n_geom;
                                                    let _e3737 = np;
                                                    let _e3738 = fade_nm;
                                                    let _e3739 = nm_strength;
                                                    n_14 = normalize(mix(_e3736, _e3737, vec3((_e3738 * _e3739))));
                                                }
                                            }
                                        }
                                    }
                                    let _e3747 = flags;
                                    let _e3752 = spec_slot_is_norm_b;
                                    let _e3755 = flags;
                                    let _e3760 = flags;
                                    let _e3768 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3747 & kFlagSpecMap) != 0u)) && !(_e3752)) && ((_e3755 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3760 & 12u) != 0u)) && ((_e3768 & kFlagNormalMap) != 0u))));
                                    let _e3776 = has_real_spec;
                                    if _e3776 {
                                        {
                                            let _e3777 = v_uv0_1;
                                            let _e3778 = draw;
                                            sp_uv = (_e3777 * _e3778.tint.xy);
                                            let _e3783 = uv0_dx_quad;
                                            let _e3784 = draw;
                                            sp_dx = (_e3783 * _e3784.tint.xy);
                                            let _e3789 = uv0_dy_quad;
                                            let _e3790 = draw;
                                            sp_dy = (_e3789 * _e3790.tint.xy);
                                            let _e3798 = frame;
                                            let _e3804 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3798.shadow_bias.z > 0.5f)) && _e3804) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3806 = hex_a;
                                                            let _e3808 = hex_a;
                                                            let _e3810 = sp_dx;
                                                            let _e3811 = hex_rot_v(_e3808.cs1_, _e3810);
                                                            let _e3812 = hex_a;
                                                            let _e3814 = sp_dy;
                                                            let _e3815 = hex_rot_v(_e3812.cs1_, _e3814);
                                                            let _e3816 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3806.uv1_, _e3811, _e3815);
                                                            _s1_ = _e3816;
                                                            let _e3818 = hex_a;
                                                            let _e3820 = hex_a;
                                                            let _e3822 = sp_dx;
                                                            let _e3823 = hex_rot_v(_e3820.cs2_, _e3822);
                                                            let _e3824 = hex_a;
                                                            let _e3826 = sp_dy;
                                                            let _e3827 = hex_rot_v(_e3824.cs2_, _e3826);
                                                            let _e3828 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3818.uv2_, _e3823, _e3827);
                                                            _s2_ = _e3828;
                                                            let _e3830 = hex_a;
                                                            let _e3832 = hex_a;
                                                            let _e3834 = sp_dx;
                                                            let _e3835 = hex_rot_v(_e3832.cs3_, _e3834);
                                                            let _e3836 = hex_a;
                                                            let _e3838 = sp_dy;
                                                            let _e3839 = hex_rot_v(_e3836.cs3_, _e3838);
                                                            let _e3840 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3830.uv3_, _e3835, _e3839);
                                                            _s3_ = _e3840;
                                                            let _e3842 = _s1_;
                                                            let _e3843 = hex_w_a;
                                                            let _e3846 = _s2_;
                                                            let _e3847 = hex_w_a;
                                                            let _e3851 = _s3_;
                                                            let _e3852 = hex_w_a;
                                                            sp_sample = (((_e3842 * _e3843.x) + (_e3846 * _e3847.y)) + (_e3851 * _e3852.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e3858 = hex_blend;
                                                    if (_e3858 < 0.999f) {
                                                        {
                                                            let _e3861 = sp_uv;
                                                            let _e3862 = sp_dx;
                                                            let _e3863 = sp_dy;
                                                            let _e3864 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3861, _e3862, _e3863);
                                                            let _e3865 = sp_sample;
                                                            let _e3866 = hex_blend;
                                                            sp_sample = mix(_e3864, _e3865, vec4(_e3866));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3869 = sp_uv;
                                                    let _e3870 = sp_dx;
                                                    let _e3871 = sp_dy;
                                                    let _e3872 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3869, _e3870, _e3871);
                                                    sp_sample = _e3872;
                                                }
                                            }
                                            let _e3873 = sp_sample;
                                            spec_mask = dot(_e3873.xyz, vec3(0.3333f));
                                        }
                                    }
                                    let _e3884 = flags;
                                    if ((_e3884 & 1097776u) == 0u) {
                                        {
                                            let _e3897 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3897.params.w));
                                            let _e3903 = lmp;
                                            let _e3908 = lmp;
                                            if ((_e3903.y < -0.01f) && (_e3908.y >= -4.5f)) {
                                                {
                                                    let _e3914 = lmp;
                                                    refl_strength = -(_e3914.y);
                                                    let _e3917 = flags;
                                                    let _e3921 = lmp;
                                                    let _e3926 = lmp;
                                                    if ((((_e3917 & kFlagLightMap) != 0u) && (_e3921.x > 0.01f)) && (_e3926.x <= 6f)) {
                                                        let _e3931 = lmp;
                                                        lm_scale = _e3931.x;
                                                    }
                                                }
                                            } else {
                                                let _e3933 = flags;
                                                let _e3937 = lmp;
                                                let _e3942 = lmp;
                                                if ((((_e3933 & kFlagLightMap) != 0u) && (_e3937.x > 0.01f)) && (_e3942.x <= 6f)) {
                                                    {
                                                        let _e3947 = lmp;
                                                        lm_scale = _e3947.x;
                                                        let _e3949 = lmp;
                                                        let _e3953 = lmp;
                                                        if ((_e3949.y >= 0f) && (_e3953.y <= 0.5f)) {
                                                            let _e3958 = lmp;
                                                            ao_floor = _e3958.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3962 = flags;
                                    let _e3966 = flags;
                                    if (((_e3962 & kFlagAoMap) != 0u) && ((_e3966 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3971 = v_uv2_1;
                                            let _e3972 = textureSample(ao_map_tex, ao_map_smp, _e3971);
                                            ao_s = _e3972.xyz;
                                            let _e3975 = ao_floor;
                                            let _e3977 = ao_floor;
                                            let _e3979 = ao_s;
                                            ao = (_e3975 + ((1f - _e3977) * dot(_e3979, vec3(0.3333f))));
                                        }
                                    }
                                    let _e3985 = n_14;
                                    let _e3986 = sun_8;
                                    ndl = max(dot(_e3985, _e3986), 0f);
                                    let _e3993 = flags;
                                    is_bb_shadow = ((_e3993 & kFlagBillboard) != 0u);
                                    let _e3998 = shadow_scale;
                                    let _e4001 = is_bb_shadow;
                                    let _e4002 = ndl;
                                    if ((_e3998 > 0.001f) && (_e4001 || (_e4002 > 0f))) {
                                        {
                                            let _e4007 = v_position_1;
                                            let _e4008 = is_bb_shadow;
                                            if _e4008 {
                                                let _e4009 = up_10;
                                                local_37 = _e4009;
                                            } else {
                                                let _e4010 = n_geom;
                                                local_37 = _e4010;
                                            }
                                            let _e4012 = local_37;
                                            let _e4013 = is_bb_shadow;
                                            let _e4015 = blend_2;
                                            let _e4020 = blend_2;
                                            let _e4023 = is_bb_shadow;
                                            let _e4025 = eye_dist;
                                            let _e4030 = sun_shadow(_e4007, _e4012, (!(_e4013) && (_e4015 != kCoverage)), ((((kWorldPassMode == 2i) || (_e4020 == kCoverage)) || _e4023) || (kMobileFast && (_e4025 > 45f))));
                                            s_val = _e4030;
                                            let _e4032 = is_bb_shadow;
                                            if _e4032 {
                                                let _e4035 = s_val;
                                                local_38 = mix(0.32f, 1f, _e4035);
                                            } else {
                                                let _e4037 = s_val;
                                                local_38 = _e4037;
                                            }
                                            let _e4039 = local_38;
                                            raw_shade = _e4039;
                                        }
                                    }
                                    let _e4041 = raw_shade;
                                    let _e4042 = shadow_scale;
                                    shade = mix(1f, _e4041, _e4042);
                                    let _e4045 = frame;
                                    if (_e4045.sun_color.w >= 0f) {
                                        let _e4050 = frame;
                                        local_39 = max(_e4050.car_light_top.w, 0.01f);
                                    } else {
                                        local_39 = 1f;
                                    }
                                    let _e4057 = local_39;
                                    ibl_amb = _e4057;
                                    let _e4059 = gnd_col;
                                    let _e4060 = sky_col;
                                    let _e4063 = n_14;
                                    let _e4064 = up_10;
                                    let _e4070 = ibl_amb;
                                    hemi_amb = (mix(_e4059, _e4060, vec3((0.5f + (0.5f * dot(_e4063, _e4064))))) * _e4070);
                                    let _e4073 = frame;
                                    if (_e4073.sun_color.w >= 0f) {
                                        {
                                            let _e4078 = frame;
                                            let _e4081 = ibl_amb;
                                            tod_amb = (_e4078.ambient_color.xyz * _e4081);
                                            let _e4084 = flags;
                                            let _e4093 = flags;
                                            if (((_e4084 & 896u) != 0u) && ((_e4093 & kFlagBillboard) == 0u)) {
                                                {
                                                    let _e4098 = hemi_amb;
                                                    let _e4099 = tod_amb;
                                                    hemi_amb = mix(_e4098, _e4099, vec3(0.35f));
                                                }
                                            } else {
                                                let _e4103 = flags;
                                                if ((_e4103 & 1048578u) == 0u) {
                                                    {
                                                        let _e4110 = hemi_amb;
                                                        let _e4111 = tod_amb;
                                                        hemi_amb = mix(_e4110, _e4111, vec3(0.18f));
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e4115 = hemi_amb;
                                    let _e4117 = shade;
                                    let _e4119 = shadow_scale;
                                    let _e4121 = shadow_ambient_tint(((1f - _e4117) * _e4119));
                                    hemi_amb = (_e4115 * _e4121);
                                    let _e4123 = sun_col;
                                    let _e4124 = ndl;
                                    let _e4126 = shade;
                                    let _e4128 = hemi_amb;
                                    let _e4130 = ao;
                                    light = ((((_e4123 * _e4124) * _e4126) + _e4128) * _e4130);
                                    let _e4133 = t;
                                    let _e4135 = light;
                                    let _e4137 = draw;
                                    colour_4 = ((_e4133.xyz * _e4135) * _e4137.up.w);
                                    let _e4142 = flags;
                                    let _e4146 = blend_2;
                                    let _e4148 = flags;
                                    let _e4158 = flags;
                                    is_foliage_sss = (((_e4142 & kFlagBillboard) != 0u) || (((_e4146 == kCoverage) && ((_e4148 & 896u) != 0u)) && ((_e4158 & kFlagAnimFlag) == 0u)));
                                    let _e4165 = is_foliage_sss;
                                    if _e4165 {
                                        {
                                            let _e4166 = up_10;
                                            let _e4167 = sun_8;
                                            sun_elev_fol = clamp(dot(_e4166, _e4167), 0f, 1f);
                                            let _e4175 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e4175);
                                            let _e4178 = sss_vis;
                                            if (_e4178 > 0.001f) {
                                                {
                                                    let _e4181 = view;
                                                    let _e4182 = sun_8;
                                                    bs_d = clamp(dot(_e4181, -(_e4182)), 0f, 1f);
                                                    let _e4189 = bs_d;
                                                    let _e4190 = bs_d;
                                                    let _e4192 = bs_d;
                                                    back_scatter = ((_e4189 * _e4190) * _e4192);
                                                    let _e4195 = n_14;
                                                    let _e4197 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e4195), _e4197) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e4207 = flags;
                                                    if ((_e4207 & kFlagBillboard) != 0u) {
                                                        local_40 = 0.42f;
                                                    } else {
                                                        local_40 = 0.3f;
                                                    }
                                                    let _e4214 = local_40;
                                                    let _e4215 = sss_vis;
                                                    sss_gain = (_e4214 * _e4215);
                                                    let _e4218 = t;
                                                    let _e4225 = sun_col;
                                                    let _e4227 = back_scatter;
                                                    let _e4230 = rim_wrap;
                                                    let _e4237 = shade;
                                                    let _e4240 = sss_gain;
                                                    let _e4242 = ao;
                                                    fol_sss = ((((((_e4218.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e4225) * ((_e4227 * 0.72f) + (_e4230 * 0.28f))) * mix(0.25f, 1f, _e4237)) * _e4240) * _e4242);
                                                    let _e4245 = colour_4;
                                                    let _e4246 = fol_sss;
                                                    let _e4247 = draw;
                                                    colour_4 = (_e4245 + (_e4246 * _e4247.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4260 = flags;
                                    let _e4265 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e4260 & kFlagRoad) != 0u)) && ((_e4265 & kFlagBillboard) == 0u));
                                    let _e4271 = is_road_pix;
                                    if _e4271 {
                                        {
                                            let _e4272 = t;
                                            let _e4274 = t;
                                            rb_ratio = (_e4272.x / max(_e4274.z, 0.02f));
                                            let _e4280 = t;
                                            let _e4282 = t;
                                            gb_ratio = (_e4280.y / max(_e4282.z, 0.02f));
                                            let _e4288 = t;
                                            let _e4290 = t;
                                            rg_ratio = (_e4288.x / max(_e4290.y, 0.02f));
                                            let _e4298 = rb_ratio;
                                            let _e4302 = gb_ratio;
                                            let _e4308 = rg_ratio;
                                            ochre_mask = ((smoothstep(1.35f, 1.9f, _e4298) * smoothstep(1.12f, 1.45f, _e4302)) * (1f - smoothstep(1.75f, 2.35f, _e4308)));
                                            let _e4313 = has_real_spec;
                                            if _e4313 {
                                                let _e4314 = ochre_mask;
                                                local_41 = (_e4314 * 0.35f);
                                            } else {
                                                let _e4317 = ochre_mask;
                                                local_41 = _e4317;
                                            }
                                            let _e4319 = local_41;
                                            dirt_road = _e4319;
                                            let _e4323 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e4323));
                                            let _e4329 = layer_b_w;
                                            let _e4333 = layer_c_w;
                                            let _e4336 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e4329) * mix(1f, 0.26f, _e4333)) * _e4336);
                                            let _e4340 = layer_b_w;
                                            let _e4344 = layer_c_w;
                                            let _e4349 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e4340) * mix(1f, 0.22f, _e4344)) * mix(1f, 0.35f, _e4349));
                                            if kEnableSsr {
                                                let _e4354 = spec_mask;
                                                let _e4357 = road_spec_mod;
                                                let _e4359 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e4354)) * _e4357) * _e4359), 0.02f, 0.44f);
                                            }
                                            let _e4367 = up_10;
                                            let _e4368 = sun_8;
                                            let _e4372 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e4367, _e4368)) * (1f - clamp(_e4372.sky_color.w, 0f, 1f)));
                                            let _e4381 = road_day;
                                            if (_e4381 > 0.001f) {
                                                {
                                                    let _e4384 = n_14;
                                                    let _e4385 = view;
                                                    nv_road = clamp(dot(_e4384, _e4385), 0f, 1f);
                                                    let _e4391 = view;
                                                    let _e4393 = n_14;
                                                    road_refl_dir = reflect(-(_e4391), _e4393);
                                                    let _e4396 = road_refl_dir;
                                                    let _e4397 = sun_8;
                                                    rs_dot = max(dot(_e4396, _e4397), 0f);
                                                    let _e4402 = rs_dot;
                                                    let _e4403 = rs_dot;
                                                    rs2_ = (_e4402 * _e4403);
                                                    if kMobileFast {
                                                        let _e4406 = rs2_;
                                                        let _e4407 = rs2_;
                                                        local_42 = (_e4406 * _e4407);
                                                    } else {
                                                        let _e4409 = rs_dot;
                                                        local_42 = pow(_e4409, 4.5f);
                                                    }
                                                    let _e4413 = local_42;
                                                    road_sun_align = _e4413;
                                                    let _e4415 = sky_col;
                                                    let _e4416 = ibl_amb;
                                                    let _e4420 = frame;
                                                    let _e4426 = frame;
                                                    let _e4431 = sun_col;
                                                    let _e4435 = road_sun_align;
                                                    road_env_col = mix((((_e4415 * _e4416) * 1.15f) + (_e4420.fog_color.xyz * 0.35f)), max((_e4426.fog_scatter.xyz * 1.45f), (_e4431 * 0.85f)), vec3(_e4435));
                                                    let _e4440 = nv_road;
                                                    omv_rd = (1f - _e4440);
                                                    let _e4443 = omv_rd;
                                                    let _e4444 = omv_rd;
                                                    omv_rd2_ = (_e4443 * _e4444);
                                                    let _e4449 = omv_rd2_;
                                                    let _e4450 = omv_rd2_;
                                                    let _e4454 = road_layer_spec;
                                                    let _e4456 = road_spec_mod;
                                                    let _e4460 = shade;
                                                    let _e4463 = ao;
                                                    let _e4465 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e4449 * _e4450))) * _e4454) * _e4456) * mix(0.45f, 1f, _e4460)) * _e4463) * _e4465);
                                                    let _e4468 = colour_4;
                                                    let _e4469 = road_env_col;
                                                    let _e4470 = road_env_fres;
                                                    let _e4472 = draw;
                                                    colour_4 = (_e4468 + ((_e4469 * _e4470) * _e4472.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4481 = refl_strength;
                                    let _e4485 = flags;
                                    if (((kWorldPassMode != 2i) && (_e4481 > 0.01f)) && ((_e4485 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4492 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e4492, 0f, 1f)));
                                            let _e4498 = is_road_pix;
                                            if (kEnableSsr && !(_e4498)) {
                                                let _e4503 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e4503)), 0.3f, 0.68f);
                                            }
                                            let _e4509 = n_14;
                                            let _e4510 = view;
                                            nv_r = clamp(dot(_e4509, _e4510), 0f, 1f);
                                            let _e4516 = view;
                                            let _e4518 = n_14;
                                            r_dir_1 = reflect(-(_e4516), _e4518);
                                            let _e4521 = r_dir_1;
                                            let _e4522 = up_10;
                                            r_up_1 = dot(_e4521, _e4522);
                                            let _e4525 = r_up_1;
                                            if (_e4525 < 0.04f) {
                                                let _e4528 = r_dir_1;
                                                let _e4529 = up_10;
                                                let _e4531 = r_up_1;
                                                r_dir_1 = normalize((_e4528 + (_e4529 * (0.04f - _e4531))));
                                            }
                                            let _e4538 = refl_strength;
                                            refl_mip_1 = mix(2.5f, 1.2f, clamp((_e4538 * 0.45f), 0f, 1f));
                                            let _e4546 = frame;
                                            if (_e4546.shadow_far_bias.z > 0.5f) {
                                                let _e4551 = r_dir_1;
                                                let _e4552 = render_to_game_dir(_e4551);
                                                let _e4553 = refl_mip_1;
                                                let _e4554 = textureSampleLevel(environment_tex, environment_smp, _e4552, _e4553);
                                                local_43 = _e4554.xyz;
                                            } else {
                                                let _e4556 = gnd_col;
                                                let _e4557 = sky_col;
                                                let _e4561 = r_dir_1;
                                                let _e4562 = up_10;
                                                let _e4567 = ibl_amb;
                                                local_43 = (mix(_e4556, _e4557, vec3(smoothstep(-0.08f, 0.35f, dot(_e4561, _e4562)))) * _e4567);
                                            }
                                            let _e4570 = local_43;
                                            env_refl = _e4570;
                                            let _e4572 = n_14;
                                            let _e4573 = up_10;
                                            up_fac = clamp(((dot(_e4572, _e4573) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4583 = gnd_col;
                                            let _e4584 = sky_col;
                                            let _e4587 = up_fac;
                                            let _e4592 = ibl_amb;
                                            bounce_floor = ((mix(_e4583, _e4584, vec3((0.25f + (0.55f * _e4587)))) * _e4592) * 0.72f);
                                            let _e4597 = env_refl;
                                            let _e4598 = bounce_floor;
                                            env_refl = max(_e4597, _e4598);
                                            let _e4601 = nv_r;
                                            omv_r = (1f - _e4601);
                                            let _e4606 = omv_r;
                                            let _e4607 = omv_r;
                                            let _e4609 = omv_r;
                                            let _e4613 = refl_mask;
                                            let _e4615 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4606 * _e4607) * _e4609))) * _e4613) * clamp((_e4615 * 0.42f), 0.18f, 0.88f));
                                            let _e4623 = hemi_amb;
                                            let _e4626 = up_fac;
                                            let _e4630 = refl_mask;
                                            satin_sheen = ((_e4623 * (0.07f + (0.08f * _e4626))) * _e4630);
                                            let _e4633 = colour_4;
                                            let _e4634 = env_refl;
                                            let _e4635 = fres_refl;
                                            let _e4639 = shade;
                                            let _e4642 = satin_sheen;
                                            let _e4644 = ao;
                                            let _e4646 = draw;
                                            colour_4 = (_e4633 + (((((_e4634 * _e4635) * mix(0.62f, 1f, _e4639)) + _e4642) * _e4644) * _e4646.up.w));
                                        }
                                    }
                                    let _e4651 = ndl;
                                    let _e4654 = flags;
                                    if ((_e4651 > 0f) && ((_e4654 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4659 = view;
                                            let _e4660 = sun_8;
                                            h_v = normalize((_e4659 + _e4660));
                                            let _e4664 = n_14;
                                            let _e4665 = view;
                                            nv_s = clamp(dot(_e4664, _e4665), 0f, 1f);
                                            let _e4672 = nv_s;
                                            omv_s = (1f - _e4672);
                                            let _e4675 = omv_s;
                                            let _e4676 = omv_s;
                                            omv_s2_ = (_e4675 * _e4676);
                                            let _e4679 = is_road_pix;
                                            if _e4679 {
                                                {
                                                    let _e4684 = flags;
                                                    if ((_e4684 & 16400u) == 0u) {
                                                        {
                                                            let _e4691 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4691.params.w));
                                                            let _e4697 = rp;
                                                            let _e4701 = rp;
                                                            let _e4706 = rp;
                                                            let _e4711 = rp;
                                                            if ((((_e4697.x > 0.01f) && (_e4701.x <= 4f)) && (_e4706.y >= 4f)) && (_e4711.y <= 256f)) {
                                                                {
                                                                    let _e4716 = rp;
                                                                    road_spec_scale = _e4716.x;
                                                                    let _e4718 = rp;
                                                                    road_gloss = _e4718.y;
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e4720 = road_gloss;
                                                    let _e4721 = road_layer_gloss;
                                                    eff_gloss = max((_e4720 * _e4721), 6f);
                                                    if kMobileFast {
                                                        let _e4728 = omv_s2_;
                                                        let _e4729 = omv_s2_;
                                                        local_44 = (_e4728 * _e4729);
                                                    } else {
                                                        let _e4731 = omv_s;
                                                        local_44 = pow(_e4731, 3.5f);
                                                    }
                                                    let _e4735 = local_44;
                                                    fres_r = (0.05f + (0.42f * _e4735));
                                                    let _e4739 = n_14;
                                                    let _e4740 = h_v;
                                                    nh_r = max(dot(_e4739, _e4740), 0f);
                                                    let _e4747 = ndl;
                                                    let _e4751 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4747) * mix(0.55f, 1f, _e4751));
                                                    let _e4755 = nh_r;
                                                    let _e4756 = eff_gloss;
                                                    let _e4760 = nh_r;
                                                    let _e4761 = eff_gloss;
                                                    let _e4770 = road_spec_scale;
                                                    let _e4774 = road_layer_spec;
                                                    let _e4776 = fres_r;
                                                    let _e4778 = spec_mask;
                                                    let _e4780 = road_spec_mod;
                                                    let _e4782 = road_sun_vis;
                                                    let _e4784 = shade;
                                                    let _e4786 = ao;
                                                    spec_r = ((((((((((pow(_e4755, _e4756) * 0.68f) + (pow(_e4760, max((_e4761 * 0.18f), 3.5f)) * 0.26f)) * (_e4770 / 0.72f)) * _e4774) * _e4776) * _e4778) * _e4780) * _e4782) * _e4784) * _e4786);
                                                    let _e4789 = colour_4;
                                                    let _e4790 = sun_col;
                                                    let _e4791 = spec_r;
                                                    let _e4793 = draw;
                                                    colour_4 = (_e4789 + ((_e4790 * _e4791) * _e4793.up.w));
                                                }
                                            } else {
                                                let _e4800 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4800 > 0.01f)) {
                                                    {
                                                        let _e4804 = n_14;
                                                        let _e4805 = h_v;
                                                        nh_g = max(dot(_e4804, _e4805), 0f);
                                                        let _e4812 = omv_s2_;
                                                        let _e4813 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4812 * _e4813)));
                                                        let _e4818 = nh_g;
                                                        let _e4823 = nh_g;
                                                        let _e4829 = fres_g;
                                                        let _e4831 = refl_mask;
                                                        let _e4833 = ndl;
                                                        let _e4835 = shade;
                                                        let _e4837 = ao;
                                                        spec_g = (((((((pow(_e4818, 6.5f) * 0.42f) + (pow(_e4823, 36f) * 0.48f)) * _e4829) * _e4831) * _e4833) * _e4835) * _e4837);
                                                        let _e4840 = colour_4;
                                                        let _e4841 = sun_col;
                                                        let _e4842 = spec_g;
                                                        let _e4844 = draw;
                                                        colour_4 = (_e4840 + ((_e4841 * _e4842) * _e4844.up.w));
                                                    }
                                                } else {
                                                    let _e4849 = has_real_spec;
                                                    if _e4849 {
                                                        {
                                                            let _e4852 = layer_b_w;
                                                            let _e4856 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4852) * mix(1f, 0.36f, _e4856));
                                                            let _e4862 = layer_b_w;
                                                            let _e4865 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4862 * 0.72f) + (_e4865 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4876 = spec_mask;
                                                                let _e4879 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4876)) * _e4879), 0f, 0.13f);
                                                            }
                                                            let _e4886 = omv_s2_;
                                                            let _e4887 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4886 * _e4887)));
                                                            let _e4892 = n_14;
                                                            let _e4893 = h_v;
                                                            let _e4897 = terrain_layer_gloss;
                                                            let _e4899 = fres;
                                                            let _e4901 = spec_mask;
                                                            let _e4903 = terrain_layer_spec;
                                                            let _e4905 = ndl;
                                                            let _e4907 = shade;
                                                            let _e4909 = ao;
                                                            spec = (((((((pow(max(dot(_e4892, _e4893), 0f), _e4897) * _e4899) * _e4901) * _e4903) * _e4905) * _e4907) * _e4909) * 0.22f);
                                                            let _e4914 = colour_4;
                                                            let _e4915 = sun_col;
                                                            let _e4916 = spec;
                                                            let _e4918 = draw;
                                                            colour_4 = (_e4914 + ((_e4915 * _e4916) * _e4918.up.w));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if kMobileFast {
                                        local_45 = 6i;
                                    } else {
                                        local_45 = 24i;
                                    }
                                    let _e4926 = local_45;
                                    hl_cap = _e4926;
                                    let _e4928 = headlights;
                                    let _e4934 = hl_cap;
                                    hl_count = min(i32((_e4928.count_night.x + 0.5f)), _e4934);
                                    let _e4937 = headlights;
                                    hl_night = _e4937.count_night.y;
                                    let _e4942 = hl_count;
                                    let _e4946 = hl_night;
                                    if ((!(kEnvProbe) && (_e4942 > 0i)) && (_e4946 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4955 = i_5;
                                                let _e4956 = hl_count;
                                                if !((_e4955 < _e4956)) {
                                                    break;
                                                }
                                                {
                                                    let _e4962 = i_5;
                                                    let _e4965 = headlights.beams[_e4962];
                                                    origin_1 = _e4965.origin_range.xyz;
                                                    let _e4969 = i_5;
                                                    let _e4972 = headlights.beams[_e4969];
                                                    range_1 = _e4972.origin_range.w;
                                                    let _e4976 = v_position_1;
                                                    let _e4977 = origin_1;
                                                    to_p_1 = (_e4976 - _e4977);
                                                    let _e4980 = to_p_1;
                                                    let _e4981 = to_p_1;
                                                    d2_1 = dot(_e4980, _e4981);
                                                    let _e4984 = d2_1;
                                                    let _e4985 = range_1;
                                                    let _e4986 = range_1;
                                                    let _e4989 = d2_1;
                                                    if ((_e4984 >= (_e4985 * _e4986)) || (_e4989 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4993 = i_5;
                                                    let _e4996 = headlights.beams[_e4993];
                                                    bdir_1 = _e4996.dir_power.xyz;
                                                    let _e5000 = to_p_1;
                                                    let _e5001 = bdir_1;
                                                    fwd_dot = dot(_e5000, _e5001);
                                                    let _e5004 = fwd_dot;
                                                    if (_e5004 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e5007 = i_5;
                                                    let _e5010 = headlights.beams[_e5007];
                                                    let _e5012 = v_position_1;
                                                    c_13 = (_e5010.proj * vec4<f32>(_e5012.x, _e5012.y, _e5012.z, 1f));
                                                    let _e5020 = c_13;
                                                    if (_e5020.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e5024 = c_13;
                                                    let _e5026 = c_13;
                                                    buv_1 = (((_e5024.xy / vec2(_e5026.w)) * 0.5f) + vec2(0.5f));
                                                    let _e5036 = buv_1;
                                                    let _e5040 = buv_1;
                                                    let _e5045 = buv_1;
                                                    let _e5050 = buv_1;
                                                    if ((((_e5036.x <= 0f) || (_e5040.x >= 1f)) || (_e5045.y <= 0f)) || (_e5050.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e5055 = buv_1;
                                                    let _e5056 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e5055);
                                                    ck_1 = _e5056;
                                                    let _e5058 = ck_1;
                                                    let _e5060 = ck_1;
                                                    let _e5063 = ck_1;
                                                    let _e5066 = ck_1;
                                                    pattern_1 = (max(max(_e5058.x, _e5060.y), _e5063.z) * max(_e5066.w, 0.25f));
                                                    let _e5072 = d2_1;
                                                    dist_1 = sqrt(_e5072);
                                                    let _e5076 = dist_1;
                                                    let _e5077 = range_1;
                                                    att_1 = pow(clamp((1f - (_e5076 / _e5077)), 0f, 1f), 1.35f);
                                                    let _e5088 = buv_1;
                                                    let _e5094 = buv_1;
                                                    let _e5101 = buv_1;
                                                    let _e5108 = buv_1;
                                                    edge_1 = (((smoothstep(0f, 0.08f, _e5088.x) * (1f - smoothstep(0.92f, 1f, _e5094.x))) * smoothstep(0f, 0.08f, _e5101.y)) * (1f - smoothstep(0.92f, 1f, _e5108.y)));
                                                    let _e5114 = n_14;
                                                    let _e5115 = to_p_1;
                                                    let _e5117 = dist_1;
                                                    nl_hl_1 = dot(_e5114, vec3<f32>((-(_e5115) / vec3(_e5117))));
                                                    let _e5126 = nl_hl_1;
                                                    let _e5130 = nl_hl_1;
                                                    facing_1 = (smoothstep(-0.05f, 0.02f, _e5126) * mix(0.35f, 1f, clamp(_e5130, 0f, 1f)));
                                                    let _e5137 = hl_sum;
                                                    let _e5138 = i_5;
                                                    let _e5141 = headlights.beams[_e5138];
                                                    let _e5144 = pattern_1;
                                                    let _e5146 = att_1;
                                                    let _e5148 = edge_1;
                                                    let _e5150 = facing_1;
                                                    let _e5152 = i_5;
                                                    let _e5155 = headlights.beams[_e5152];
                                                    hl_sum = (_e5137 + (((((_e5141.color.xyz * _e5144) * _e5146) * _e5148) * _e5150) * _e5155.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4959 = i_5;
                                                    i_5 = (_e4959 + 1i);
                                                }
                                            }
                                            let _e5160 = colour_4;
                                            let _e5161 = t;
                                            let _e5163 = hl_sum;
                                            let _e5165 = hl_night;
                                            let _e5167 = draw;
                                            colour_4 = (_e5160 + (((_e5161.xyz * _e5163) * _e5165) * _e5167.up.w));
                                        }
                                    }
                                    if kMobileFast {
                                        local_46 = 2i;
                                    } else {
                                        local_46 = 6i;
                                    }
                                    let _e5175 = local_46;
                                    dyn_cap = _e5175;
                                    let _e5177 = frame;
                                    let _e5184 = dyn_cap;
                                    dyn_count = clamp(i32((_e5177.dyn_light_meta.x + 0.5f)), 0i, _e5184);
                                    let _e5188 = dyn_count;
                                    let _e5192 = flags;
                                    if ((!(kEnvProbe) && (_e5188 > 0i)) && ((_e5192 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e5203 = is_road_pix;
                                            if _e5203 {
                                                local_47 = 24f;
                                            } else {
                                                local_47 = 14f;
                                            }
                                            let _e5207 = local_47;
                                            w_spec_pow = _e5207;
                                            let _e5209 = is_road_pix;
                                            if _e5209 {
                                                let _e5211 = road_layer_spec;
                                                let _e5213 = road_spec_mod;
                                                let _e5215 = spec_mask;
                                                local_50 = (((0.28f * _e5211) * _e5213) * _e5215);
                                            } else {
                                                let _e5217 = refl_strength;
                                                if (_e5217 > 0.01f) {
                                                    let _e5221 = refl_mask;
                                                    local_49 = (0.35f * _e5221);
                                                } else {
                                                    let _e5223 = has_real_spec;
                                                    if _e5223 {
                                                        let _e5225 = spec_mask;
                                                        local_48 = (0.12f * _e5225);
                                                    } else {
                                                        local_48 = 0f;
                                                    }
                                                    let _e5229 = local_48;
                                                    local_49 = _e5229;
                                                }
                                                let _e5231 = local_49;
                                                local_50 = _e5231;
                                            }
                                            let _e5233 = local_50;
                                            w_spec_gain = _e5233;
                                            loop {
                                                let _e5237 = i_6;
                                                let _e5238 = dyn_count;
                                                if !((_e5237 < _e5238)) {
                                                    break;
                                                }
                                                {
                                                    let _e5244 = i_6;
                                                    let _e5247 = frame.dyn_light_pos[_e5244];
                                                    lpos = _e5247.xyz;
                                                    let _e5250 = i_6;
                                                    let _e5253 = frame.dyn_light_pos[_e5250];
                                                    radius = max(_e5253.w, 0.5f);
                                                    let _e5258 = lpos;
                                                    let _e5259 = v_position_1;
                                                    to_l = (_e5258 - _e5259);
                                                    let _e5262 = to_l;
                                                    let _e5263 = to_l;
                                                    d2_2 = dot(_e5262, _e5263);
                                                    let _e5266 = radius;
                                                    let _e5267 = radius;
                                                    r2_ = (_e5266 * _e5267);
                                                    let _e5270 = d2_2;
                                                    let _e5271 = r2_;
                                                    let _e5273 = d2_2;
                                                    if ((_e5270 >= _e5271) || (_e5273 < 0.0001f)) {
                                                        continue;
                                                    }
                                                    let _e5277 = d2_2;
                                                    dist_2 = sqrt(_e5277);
                                                    let _e5280 = to_l;
                                                    let _e5281 = dist_2;
                                                    L = vec3<f32>((_e5280 / vec3(_e5281)));
                                                    let _e5286 = n_14;
                                                    let _e5287 = L;
                                                    ndl_l = max(dot(_e5286, _e5287), 0f);
                                                    let _e5292 = ndl_l;
                                                    if (_e5292 <= 0.001f) {
                                                        continue;
                                                    }
                                                    let _e5295 = d2_2;
                                                    let _e5296 = r2_;
                                                    ratio = f32((_e5295 / _e5296));
                                                    let _e5301 = ratio;
                                                    let _e5302 = ratio;
                                                    win = clamp((1f - (_e5301 * _e5302)), 0f, 1f);
                                                    let _e5309 = win;
                                                    let _e5310 = win;
                                                    let _e5314 = d2_2;
                                                    att_2 = ((_e5309 * _e5310) / f32((1f + (0.28f * _e5314))));
                                                    let _e5320 = i_6;
                                                    let _e5323 = frame.dyn_light_col[_e5320];
                                                    let _e5325 = att_2;
                                                    lcol = (_e5323.xyz * _e5325);
                                                    let _e5328 = dyn_diff;
                                                    let _e5329 = lcol;
                                                    let _e5330 = ndl_l;
                                                    dyn_diff = (_e5328 + (_e5329 * _e5330));
                                                    let _e5334 = w_spec_gain;
                                                    if (!(kMobileFast) && (_e5334 > 0.005f)) {
                                                        {
                                                            let _e5338 = L;
                                                            let _e5339 = view;
                                                            H_l = normalize((_e5338 + _e5339));
                                                            let _e5343 = n_14;
                                                            let _e5344 = H_l;
                                                            nh_l = max(dot(_e5343, _e5344), 0f);
                                                            let _e5349 = i_6;
                                                            let _e5352 = frame.dyn_light_col[_e5349];
                                                            spec_s = max(_e5352.w, 0f);
                                                            let _e5357 = dyn_spec;
                                                            let _e5358 = lcol;
                                                            let _e5359 = nh_l;
                                                            let _e5360 = w_spec_pow;
                                                            let _e5363 = w_spec_gain;
                                                            let _e5364 = ndl_l;
                                                            let _e5366 = spec_s;
                                                            dyn_spec = (_e5357 + ((_e5358 * pow(_e5359, _e5360)) * ((_e5363 * _e5364) * _e5366)));
                                                        }
                                                    }
                                                }
                                                continuing {
                                                    let _e5241 = i_6;
                                                    i_6 = (_e5241 + 1i);
                                                }
                                            }
                                            let _e5370 = colour_4;
                                            let _e5371 = t;
                                            let _e5373 = dyn_diff;
                                            let _e5375 = dyn_spec;
                                            let _e5377 = ao;
                                            let _e5379 = draw;
                                            colour_4 = (_e5370 + ((((_e5371.xyz * _e5373) + _e5375) * _e5377) * _e5379.up.w));
                                        }
                                    }
                                    let _e5384 = draw;
                                    let _e5387 = draw;
                                    emissive_force = clamp(((_e5384.params.z - floor((_e5387.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e5400 = flags;
                                    has_lm = ((_e5400 & kFlagLightMap) != 0u);
                                    let _e5405 = flags;
                                    has_em = ((_e5405 & kFlagEmissiveMap) != 0u);
                                    let _e5410 = has_lm;
                                    if _e5410 {
                                        {
                                            let _e5411 = frame;
                                            let _e5414 = emissive_force;
                                            lm_gain = max(_e5411.sky_color.w, _e5414);
                                            let _e5417 = lm_gain;
                                            if (_e5417 > 0.002f) {
                                                {
                                                    let _e5420 = v_uv2_1;
                                                    let _e5421 = sample_light_map_clamp(_e5420);
                                                    lm_tex = _e5421;
                                                    let _e5423 = lm_tex;
                                                    lm = _e5423.xyz;
                                                    let _e5426 = lm_tex;
                                                    let _e5430 = flags;
                                                    let _e5435 = draw;
                                                    is_spectator_irrad = ((_e5426.w < 0.5f) || ((_e5430 == 2049u) && (bitcast<u32>(_e5435.params.w) == 1065353216u)));
                                                    let _e5444 = is_spectator_irrad;
                                                    if _e5444 {
                                                        let _e5445 = t;
                                                        let _e5447 = lm;
                                                        local_51 = (_e5445.xyz * _e5447);
                                                    } else {
                                                        let _e5449 = lm;
                                                        local_51 = _e5449;
                                                    }
                                                    let _e5451 = local_51;
                                                    lm_term = _e5451;
                                                    let _e5453 = colour_4;
                                                    let _e5454 = lm_term;
                                                    let _e5455 = lm_gain;
                                                    let _e5457 = lm_scale;
                                                    let _e5459 = draw;
                                                    colour_4 = (_e5453 + (((_e5454 * _e5455) * _e5457) * _e5459.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e5464 = has_em;
                                    if _e5464 {
                                        {
                                            let _e5465 = v_emissive_thresh_1;
                                            let _e5466 = frame;
                                            lit_flag = step(_e5465, _e5466.sky_color.w);
                                            let _e5471 = lit_flag;
                                            let _e5472 = emissive_force;
                                            em_gain = max(_e5471, _e5472);
                                            let _e5475 = em_gain;
                                            if (_e5475 > 0.002f) {
                                                {
                                                    let _e5478 = v_uv0_1;
                                                    let _e5479 = draw;
                                                    em_uv = (_e5478 * _e5479.tint.xy);
                                                    let _e5484 = has_lm;
                                                    if _e5484 {
                                                        let _e5485 = em_uv;
                                                        let _e5486 = textureSample(layer_c_tex, layer_c_smp, _e5485);
                                                        local_52 = _e5486.xyz;
                                                    } else {
                                                        let _e5488 = em_uv;
                                                        let _e5489 = textureSample(light_map_tex, light_map_smp, _e5488);
                                                        local_52 = _e5489.xyz;
                                                    }
                                                    let _e5492 = local_52;
                                                    em = _e5492;
                                                    let _e5494 = colour_4;
                                                    let _e5495 = em;
                                                    let _e5496 = em_gain;
                                                    let _e5500 = draw;
                                                    colour_4 = (_e5494 + (((_e5495 * _e5496) * 1.6f) * _e5500.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e5507 = frame;
                                    let _e5514 = has_lm;
                                    let _e5515 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e5507.ground_color.w < -0.5f)) && (_e5514 || _e5515)) {
                                        {
                                            let _e5518 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e5518.params.w));
                                            let _e5524 = frame;
                                            amb = _e5524.ambient_color.xyz;
                                            let _e5528 = has_lm;
                                            if _e5528 {
                                                {
                                                    let _e5529 = flags;
                                                    if ((_e5529 & kFlagAoMap) != 0u) {
                                                        let _e5533 = v_uv2_1;
                                                        let _e5534 = textureSample(ao_map_tex, ao_map_smp, _e5533);
                                                        local_53 = _e5534.y;
                                                    } else {
                                                        local_53 = 1f;
                                                    }
                                                    let _e5538 = local_53;
                                                    ao_i = _e5538;
                                                    let _e5540 = t;
                                                    let _e5542 = ip;
                                                    let _e5545 = v_uv2_1;
                                                    let _e5546 = sample_light_map_clamp(_e5545);
                                                    let _e5548 = ao_i;
                                                    let _e5551 = amb;
                                                    colour_4 = ((_e5540.xyz * _e5542.x) * (_e5546.xyz + ((_e5548 + 0.05f) * _e5551)));
                                                    let _e5555 = has_em;
                                                    if _e5555 {
                                                        let _e5556 = colour_4;
                                                        let _e5557 = v_uv0_1;
                                                        let _e5558 = draw;
                                                        let _e5562 = textureSample(layer_c_tex, layer_c_smp, (_e5557 * _e5558.tint.xy));
                                                        let _e5564 = ip;
                                                        colour_4 = (_e5556 + (_e5562.xyz * _e5564.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e5568 = t;
                                                    let _e5570 = ip;
                                                    let _e5573 = amb;
                                                    let _e5575 = v_uv0_1;
                                                    let _e5576 = draw;
                                                    let _e5580 = textureSample(light_map_tex, light_map_smp, (_e5575 * _e5576.tint.xy));
                                                    let _e5582 = ip;
                                                    colour_4 = (((_e5568.xyz * _e5570.x) * _e5573) + (_e5580.xyz * _e5582.x));
                                                }
                                            }
                                            let _e5586 = colour_4;
                                            let _e5587 = draw;
                                            colour_4 = (_e5586 * _e5587.up.w);
                                        }
                                    }
                                    let _e5591 = colour_4;
                                    let _e5592 = eye_dist;
                                    let _e5593 = view;
                                    let _e5595 = up_10;
                                    let _e5596 = sun_8;
                                    let _e5597 = apply_haze_dir(_e5591, _e5592, -(_e5593), _e5595, _e5596);
                                    colour_4 = _e5597;
                                    let _e5604 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e5604 == kCoverage))) {
                                        {
                                            let _e5608 = a2c_alpha;
                                            alpha = _e5608;
                                        }
                                    } else {
                                        let _e5611 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e5611 == kAlpha)) {
                                            {
                                                let _e5614 = flags;
                                                let _e5618 = flags;
                                                if (((_e5614 & kFlagVertexFade) != 0u) && ((_e5618 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e5623 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e5623.params.w));
                                                        let _e5629 = v_uv0_1;
                                                        let _e5630 = draw;
                                                        let _e5634 = textureSample(splat_map_tex, splat_map_smp, (_e5629 * _e5630.tint.zw));
                                                        mask_s = _e5634;
                                                        let _e5636 = c4_;
                                                        if (_e5636.y < 0f) {
                                                            {
                                                                let _e5640 = mask_s;
                                                                if (_e5640.w < 0.99f) {
                                                                    let _e5644 = mask_s;
                                                                    local_54 = _e5644.w;
                                                                } else {
                                                                    let _e5646 = mask_s;
                                                                    local_54 = dot(_e5646.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5652 = local_54;
                                                                mask_val = _e5652;
                                                                let _e5654 = t;
                                                                let _e5656 = mask_val;
                                                                let _e5660 = v_colour_1;
                                                                alpha = ((_e5654.w * _e5656) * smoothstep(0.02f, 0.98f, clamp(_e5660.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e5667 = mask_s;
                                                                if (_e5667.w < 0.99f) {
                                                                    let _e5671 = mask_s;
                                                                    local_55 = _e5671.w;
                                                                } else {
                                                                    let _e5673 = mask_s;
                                                                    local_55 = dot(_e5673.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5679 = local_55;
                                                                noise_v = _e5679;
                                                                let _e5681 = c4_;
                                                                gain = min(abs(_e5681.x), 3.5f);
                                                                let _e5687 = c4_;
                                                                namp = min(abs(_e5687.y), 2.5f);
                                                                let _e5694 = gain;
                                                                let _e5695 = v_colour_1;
                                                                let _e5701 = namp;
                                                                let _e5702 = noise_v;
                                                                fade = clamp(((0.5f + (_e5694 * (_e5695.w - 0.5f))) - (_e5701 * (_e5702 - 0.5f))), 0f, 1f);
                                                                let _e5711 = t;
                                                                let _e5713 = fade;
                                                                alpha = (_e5711.w * _e5713);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e5715 = flags;
                                                    if ((_e5715 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e5719 = v_colour_1;
                                                            raw_a = clamp(_e5719.z, 0f, 1f);
                                                            let _e5725 = flags;
                                                            if ((_e5725 & kFlagRoadNoise) != 0u) {
                                                                {
                                                                    let _e5729 = road_noise_luma;
                                                                    if (_e5729 >= 0f) {
                                                                        let _e5732 = road_noise_luma;
                                                                        local_56 = _e5732;
                                                                    } else {
                                                                        let _e5733 = v_uv0_1;
                                                                        let _e5736 = textureSample(splat_map_tex, splat_map_smp, (_e5733 * 0.5f));
                                                                        local_56 = dot(_e5736.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                    }
                                                                    let _e5744 = local_56;
                                                                    rn = _e5744;
                                                                    let _e5748 = raw_a;
                                                                    let _e5753 = raw_a;
                                                                    mid_mask = (smoothstep(0f, 0.18f, _e5748) * (1f - smoothstep(0.82f, 1f, _e5753)));
                                                                    let _e5758 = raw_a;
                                                                    let _e5759 = rn;
                                                                    let _e5764 = mid_mask;
                                                                    raw_a = clamp((_e5758 + (((_e5759 - 0.5f) * 0.38f) * _e5764)), 0f, 1f);
                                                                }
                                                            }
                                                            let _e5772 = raw_a;
                                                            alpha = smoothstep(0.02f, 0.98f, _e5772);
                                                        }
                                                    } else {
                                                        let _e5774 = flags;
                                                        if ((_e5774 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e5778 = t;
                                                                alpha = clamp(_e5778.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e5783 = t;
                                                                let _e5785 = flags;
                                                                if ((_e5785 & kFlagVertexFade) != 0u) {
                                                                    let _e5789 = v_colour_1;
                                                                    local_57 = _e5789.x;
                                                                } else {
                                                                    let _e5791 = v_colour_1;
                                                                    local_57 = _e5791.w;
                                                                }
                                                                let _e5794 = local_57;
                                                                alpha = (_e5783.w * _e5794);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5796 = colour_4;
                                    let _e5797 = out_rgb(_e5796);
                                    encoded_2 = _e5797;
                                    let _e5799 = blend_2;
                                    if (_e5799 == kAlpha) {
                                        {
                                            let _e5801 = encoded_2;
                                            let _e5802 = alpha;
                                            let _e5803 = (_e5801 * _e5802);
                                            let _e5804 = alpha;
                                            out_color = vec4<f32>(_e5803.x, _e5803.y, _e5803.z, _e5804);
                                            return;
                                        }
                                    } else {
                                        let _e5809 = blend_2;
                                        if ((_e5809 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5812 = encoded_2;
                                                let _e5813 = surf_gloss;
                                                out_color = vec4<f32>(_e5812.x, _e5812.y, _e5812.z, _e5813);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5818 = encoded_2;
                                                let _e5819 = alpha;
                                                out_color = vec4<f32>(_e5818.x, _e5818.y, _e5818.z, _e5819);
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
