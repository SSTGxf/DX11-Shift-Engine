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

fn perturb_normal_dxy_dp(n_6: vec3<f32>, dp1_2: vec3<f32>, dp2_2: vec3<f32>, uv_8: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_7: vec3<f32>;
    var dp1_3: vec3<f32>;
    var dp2_3: vec3<f32>;
    var uv_9: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_7 = n_6;
    dp1_3 = dp1_2;
    dp2_3 = dp2_2;
    uv_9 = uv_8;
    dxy_3 = dxy_2;
    let _e207 = n_7;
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

fn perturb_normal_dxy(n_8: vec3<f32>, pos: vec3<f32>, uv_10: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_11: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_9 = n_8;
    pos_1 = pos;
    uv_11 = uv_10;
    dxy_5 = dxy_4;
    let _e205 = n_9;
    let _e206 = pos_1;
    let _e207 = dpdx(_e206);
    let _e208 = pos_1;
    let _e209 = dpdy(_e208);
    let _e210 = uv_11;
    let _e211 = dxy_5;
    let _e212 = perturb_normal_dxy_dp(_e205, _e207, _e209, _e210, _e211);
    return _e212;
}

fn perturb_normal(n_10: vec3<f32>, pos_2: vec3<f32>, uv_12: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_13: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_11 = n_10;
    pos_3 = pos_2;
    uv_13 = uv_12;
    nm_xy_1 = nm_xy;
    let _e205 = n_11;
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
    var local_13: vec3<f32>;
    var local_14: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_15: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_16: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_17: f32;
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
    var local_18: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var n_12: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_19: f32;
    var local_20: f32;
    var local_21: f32;
    var nm_near: f32;
    var local_22: f32;
    var local_23: f32;
    var local_24: f32;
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
    var local_25: vec3<f32>;
    var s_val: f32;
    var local_26: f32;
    var shade: f32;
    var local_27: f32;
    var ibl_amb: f32;
    var hemi_amb: vec3<f32>;
    var tod_amb: vec3<f32>;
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
    var local_28: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_29: f32;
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
    var local_30: vec3<f32>;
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
    var local_31: f32;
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
    var local_32: i32;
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
    var local_33: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_34: f32;
    var w_spec_pow: f32;
    var local_35: f32;
    var local_36: f32;
    var local_37: f32;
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
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_gain: f32;
    var lm_tex: vec4<f32>;
    var lm: vec3<f32>;
    var is_spectator_irrad: bool;
    var local_38: vec3<f32>;
    var lm_term: vec3<f32>;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv: vec2<f32>;
    var local_39: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_40: f32;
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
                local_13 = vec3<f32>(normalize(_e266));
            } else {
                let _e269 = up_10;
                local_13 = _e269;
            }
            let _e271 = local_13;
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
        local_14 = _e297.sun_color.xyz;
    } else {
        local_14 = kSunColour;
    }
    let _e301 = local_14;
    sun_col = _e301;
    let _e303 = frame;
    if (_e303.sun_color.w >= 0f) {
        let _e308 = frame;
        local_15 = _e308.sky_color.xyz;
    } else {
        local_15 = kSkyColour;
    }
    let _e312 = local_15;
    sky_col = _e312;
    let _e314 = frame;
    if (_e314.sun_color.w >= 0f) {
        let _e319 = frame;
        local_16 = _e319.ground_color.xyz;
    } else {
        local_16 = kGroundColour;
    }
    let _e323 = local_16;
    gnd_col = _e323;
    let _e325 = frame;
    if (_e325.sun_color.w >= 0f) {
        let _e330 = frame;
        local_17 = clamp(_e330.sun_color.w, 0f, 1f);
    } else {
        let _e336 = frame;
        local_17 = clamp(_e336.shadow.z, 0f, 1f);
    }
    let _e343 = local_17;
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
                            let _e651 = sample_splat_clamp(_e650);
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
                                    let _e793 = c_9;
                                    wc = clamp((_e789.y * mix(0.45f, 1f, _e793.w)), 0f, 1f);
                                    let _e801 = wc;
                                    layer_c_w = _e801;
                                    let _e802 = t;
                                    let _e803 = c_9;
                                    let _e804 = wc;
                                    t = mix(_e802, _e803, vec4(_e804));
                                }
                            }
                        }
                    } else {
                        {
                            let _e811 = eye_dist;
                            let _e816 = flags;
                            let _e821 = flags;
                            if (((!(kEnvProbe) && (!(kMobileFast) || (_e811 < 50f))) && ((_e816 & kFlagRoad) != 0u)) && ((_e821 & kFlagRoadNoise) != 0u)) {
                                {
                                    let _e826 = v_uv0_1;
                                    let _e829 = textureSample(splat_map_tex, splat_map_smp, (_e826 * 0.5f));
                                    road_noise_luma = dot(_e829.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                    let _e836 = road_noise_luma;
                                    noise_edge = ((_e836 - 0.5f) * 0.3f);
                                }
                            }
                            let _e841 = v_colour_1;
                            raw_b = clamp(_e841.x, 0f, 1f);
                            let _e849 = raw_b;
                            let _e854 = raw_b;
                            edge_mask_b = (smoothstep(0f, 0.12f, _e849) * (1f - smoothstep(0.88f, 1f, _e854)));
                            let _e859 = raw_b;
                            let _e860 = noise_edge;
                            let _e861 = edge_mask_b;
                            layer_b_w = clamp((_e859 + (_e860 * _e861)), 0f, 1f);
                            let _e867 = t;
                            let _e868 = b;
                            let _e869 = layer_b_w;
                            t = mix(_e867, _e868, vec4(_e869));
                            let _e872 = flags;
                            let _e876 = flags;
                            if (((_e872 & kFlagRoad) != 0u) && ((_e876 & kFlagLayerC) != 0u)) {
                                {
                                    let _e881 = draw;
                                    tc_1 = unpack2x16float(bitcast<u32>(_e881.params.w));
                                    let _e887 = tc_1;
                                    if (abs(_e887.x) < 0.0001f) {
                                        let _e893 = draw;
                                        tc_1.x = _e893.tint.z;
                                    }
                                    let _e896 = tc_1;
                                    if (abs(_e896.y) < 0.0001f) {
                                        let _e902 = draw;
                                        tc_1.y = _e902.tint.w;
                                    }
                                    let _e905 = v_uv0_1;
                                    let _e906 = tc_1;
                                    let _e908 = textureSample(layer_c_tex, layer_c_smp, (_e905 * _e906));
                                    c_10 = _e908;
                                    let _e910 = v_colour_1;
                                    raw_c = clamp(_e910.y, 0f, 1f);
                                    let _e918 = raw_c;
                                    let _e923 = raw_c;
                                    edge_mask_c = (smoothstep(0f, 0.12f, _e918) * (1f - smoothstep(0.88f, 1f, _e923)));
                                    let _e928 = raw_c;
                                    let _e929 = noise_edge;
                                    let _e930 = edge_mask_c;
                                    layer_c_w = clamp((_e928 + (_e929 * _e930)), 0f, 1f);
                                    let _e936 = t;
                                    let _e937 = c_10;
                                    let _e938 = layer_c_w;
                                    t = mix(_e936, _e937, vec4(_e938));
                                }
                            }
                        }
                    }
                }
            }
            let _e945 = flags;
            if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e945 & kFlagRoad) != 0u)) {
                {
                    let _e950 = flags;
                    let _e955 = eye_dist;
                    if (((_e950 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e955 < 50f))) {
                        {
                            let _e960 = road_noise_luma;
                            if (_e960 >= 0f) {
                                let _e963 = road_noise_luma;
                                local_18 = _e963;
                            } else {
                                let _e964 = v_uv0_1;
                                let _e967 = textureSample(splat_map_tex, splat_map_smp, (_e964 * 0.5f));
                                local_18 = dot(_e967.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                            }
                            let _e975 = local_18;
                            rn_spec = _e975;
                            let _e977 = road_spec_mod;
                            let _e980 = rn_spec;
                            road_spec_mod = (_e977 * mix(0.88f, 1.12f, _e980));
                        }
                    }
                    let _e983 = flags;
                    let _e988 = eye_dist;
                    if (((_e983 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e988 < 85f))) {
                        {
                            let _e993 = v_uv1_1;
                            let _e994 = textureSample(spec_map_tex, spec_map_smp, _e993);
                            r_mod = _e994.xyz;
                            let _e997 = t;
                            let _e999 = t;
                            let _e1005 = r_mod;
                            let _e1012 = (_e999.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e1005), vec3(0.75f), vec3(1.22f)));
                            t.x = _e1012.x;
                            t.y = _e1012.y;
                            t.z = _e1012.z;
                            let _e1019 = road_spec_mod;
                            let _e1022 = r_mod;
                            road_spec_mod = (_e1019 * mix(0.86f, 1.14f, dot(_e1022, vec3(0.3333f))));
                        }
                    }
                }
            }
        }
    } else {
        let _e1028 = flags;
        if ((_e1028 & kFlagVertexLit) != 0u) {
            {
                let _e1032 = v_colour_1;
                let _e1037 = draw;
                let _e1040 = (pow(_e1032.xyz, vec3(2.2f)) * _e1037.tint.xyz);
                let _e1041 = v_colour_1;
                t = vec4<f32>(_e1040.x, _e1040.y, _e1040.z, _e1041.w);
            }
        } else {
            {
                let _e1047 = draw;
                let _e1049 = _e1047.tint.xyz;
                t = vec4<f32>(_e1049.x, _e1049.y, _e1049.z, 1f);
            }
        }
    }
    let _e1055 = n_geom;
    n_12 = _e1055;
    let _e1062 = flags;
    let _e1067 = flags;
    let _e1072 = flags;
    let _e1080 = flags;
    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e1062 & kFlagNormalMap) != 0u)) && ((_e1067 & kFlagBillboard) == 0u)) && ((_e1072 & 12u) != 0u)) && ((_e1080 & kFlagRoadModulate) == 0u)) {
        {
            let _e1085 = flags;
            let _e1092 = flags;
            explicit_norm_b = (((_e1085 & 1081344u) == 0u) && ((_e1092 & kFlagWaterNormalB) != 0u));
            let _e1098 = explicit_norm_b;
            if _e1098 {
                {
                    spec_slot_is_norm_b = true;
                }
            } else {
                let _e1100 = flags;
                if ((_e1100 & kFlagSpecMap) != 0u) {
                    {
                        let _e1107 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                        sp_avg = _e1107;
                        let _e1109 = sp_avg;
                        let _e1113 = sp_avg;
                        let _e1118 = sp_avg;
                        let _e1126 = sp_avg;
                        if ((((_e1109.z < 0.001f) && (_e1113.w > 0.995f)) && (abs((_e1118.x - 0.5f)) < 0.2f)) && (abs((_e1126.y - 0.5f)) < 0.2f)) {
                            {
                                spec_slot_is_norm_b = true;
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1136 = flags;
    let _e1141 = flags;
    let _e1146 = draw;
    if (((!(kEnvProbe) && ((_e1136 & kFlagNormalMap) != 0u)) && ((_e1141 & kFlagBillboard) == 0u)) && (_e1146.params.z < 0.5f)) {
        {
            if kMobileFast {
                let _e1152 = flags;
                if ((_e1152 & kFlagRoad) != 0u) {
                    local_19 = 55f;
                } else {
                    local_19 = 45f;
                }
                let _e1159 = local_19;
                local_21 = _e1159;
            } else {
                let _e1160 = flags;
                if ((_e1160 & kFlagRoad) != 0u) {
                    local_20 = 95f;
                } else {
                    local_20 = 75f;
                }
                let _e1167 = local_20;
                local_21 = _e1167;
            }
            let _e1169 = local_21;
            nm_near = _e1169;
            if kMobileFast {
                let _e1171 = flags;
                if ((_e1171 & kFlagRoad) != 0u) {
                    local_22 = 95f;
                } else {
                    local_22 = 80f;
                }
                let _e1178 = local_22;
                local_24 = _e1178;
            } else {
                let _e1179 = flags;
                if ((_e1179 & kFlagRoad) != 0u) {
                    local_23 = 165f;
                } else {
                    local_23 = 130f;
                }
                let _e1186 = local_23;
                local_24 = _e1186;
            }
            let _e1188 = local_24;
            nm_far = _e1188;
            let _e1191 = nm_near;
            let _e1192 = nm_far;
            let _e1193 = eye_dist;
            fade_nm = (1f - smoothstep(_e1191, _e1192, _e1193));
            let _e1197 = fade_nm;
            if (_e1197 > 0.001f) {
                {
                    let _e1205 = frame;
                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e1205.shadow_bias.z > 0.5f));
                    let _e1212 = v_uv0_1;
                    let _e1213 = draw;
                    nm_uv = (_e1212 * _e1213.tint.xy);
                    let _e1218 = uv0_dx_quad;
                    let _e1219 = draw;
                    nm_dx = (_e1218 * _e1219.tint.xy);
                    let _e1224 = uv0_dy_quad;
                    let _e1225 = draw;
                    nm_dy = (_e1224 * _e1225.tint.xy);
                    let _e1231 = hex_global_nm;
                    if _e1231 {
                        {
                            let _e1232 = use_hex;
                            if _e1232 {
                                {
                                    loop {
                                        {
                                            let _e1233 = hex_a;
                                            let _e1235 = hex_a;
                                            let _e1237 = hex_a;
                                            let _e1239 = nm_dx;
                                            let _e1240 = hex_rot_v(_e1237.cs1_, _e1239);
                                            let _e1241 = hex_a;
                                            let _e1243 = nm_dy;
                                            let _e1244 = hex_rot_v(_e1241.cs1_, _e1243);
                                            let _e1245 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1235.uv1_, _e1240, _e1244);
                                            let _e1252 = hex_rot_t(_e1233.cs1_, ((_e1245.xy * 2f) - vec2(1f)));
                                            _n1_ = _e1252;
                                            let _e1254 = hex_a;
                                            let _e1256 = hex_a;
                                            let _e1258 = hex_a;
                                            let _e1260 = nm_dx;
                                            let _e1261 = hex_rot_v(_e1258.cs2_, _e1260);
                                            let _e1262 = hex_a;
                                            let _e1264 = nm_dy;
                                            let _e1265 = hex_rot_v(_e1262.cs2_, _e1264);
                                            let _e1266 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1256.uv2_, _e1261, _e1265);
                                            let _e1273 = hex_rot_t(_e1254.cs2_, ((_e1266.xy * 2f) - vec2(1f)));
                                            _n2_ = _e1273;
                                            let _e1275 = hex_a;
                                            let _e1277 = hex_a;
                                            let _e1279 = hex_a;
                                            let _e1281 = nm_dx;
                                            let _e1282 = hex_rot_v(_e1279.cs3_, _e1281);
                                            let _e1283 = hex_a;
                                            let _e1285 = nm_dy;
                                            let _e1286 = hex_rot_v(_e1283.cs3_, _e1285);
                                            let _e1287 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1277.uv3_, _e1282, _e1286);
                                            let _e1294 = hex_rot_t(_e1275.cs3_, ((_e1287.xy * 2f) - vec2(1f)));
                                            _n3_ = _e1294;
                                            let _e1296 = _n1_;
                                            let _e1297 = hex_w_a;
                                            let _e1300 = _n2_;
                                            let _e1301 = hex_w_a;
                                            let _e1305 = _n3_;
                                            let _e1306 = hex_w_a;
                                            nm_dxy = (((_e1296 * _e1297.x) + (_e1300 * _e1301.y)) + (_e1305 * _e1306.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1312 = hex_blend;
                                    if (_e1312 < 0.999f) {
                                        {
                                            let _e1315 = nm_uv;
                                            let _e1316 = nm_dx;
                                            let _e1317 = nm_dy;
                                            let _e1318 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1315, _e1316, _e1317);
                                            let _e1325 = nm_dxy;
                                            let _e1326 = hex_blend;
                                            nm_dxy = mix(((_e1318.xy * 2f) - vec2(1f)), _e1325, vec2(_e1326));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1329 = nm_uv;
                                    let _e1330 = nm_dx;
                                    let _e1331 = nm_dy;
                                    let _e1332 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1329, _e1330, _e1331);
                                    nm_dxy = ((_e1332.xy * 2f) - vec2(1f));
                                }
                            }
                        }
                    } else {
                        {
                            let _e1339 = nm_uv;
                            let _e1340 = nm_dx;
                            let _e1341 = nm_dy;
                            let _e1342 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1339, _e1340, _e1341);
                            nm_dxy = ((_e1342.xy * 2f) - vec2(1f));
                        }
                    }
                    let _e1349 = n_geom;
                    let _e1350 = dp1_quad;
                    let _e1351 = dp2_quad;
                    let _e1352 = nm_dx;
                    let _e1353 = nm_dy;
                    let _e1354 = nm_dxy;
                    let _e1355 = perturb_normal_dxy_dp_duv(_e1349, _e1350, _e1351, _e1352, _e1353, _e1354);
                    np = _e1355;
                    let _e1359 = spec_slot_is_norm_b;
                    let _e1360 = layer_b_w;
                    if (_e1359 && (_e1360 > 0.01f)) {
                        {
                            let _e1364 = uv0_dx_quad;
                            let _e1365 = draw;
                            sb_dx = (_e1364 * _e1365.tint.zw);
                            let _e1370 = uv0_dy_quad;
                            let _e1371 = draw;
                            sb_dy = (_e1370 * _e1371.tint.zw);
                            let _e1377 = hex_global_nm;
                            let _e1378 = use_hex;
                            if (_e1377 && _e1378) {
                                {
                                    loop {
                                        {
                                            let _e1380 = hex_b;
                                            let _e1382 = hex_b;
                                            let _e1384 = hex_b;
                                            let _e1386 = sb_dx;
                                            let _e1387 = hex_rot_v(_e1384.cs1_, _e1386);
                                            let _e1388 = hex_b;
                                            let _e1390 = sb_dy;
                                            let _e1391 = hex_rot_v(_e1388.cs1_, _e1390);
                                            let _e1392 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1382.uv1_, _e1387, _e1391);
                                            let _e1399 = hex_rot_t(_e1380.cs1_, ((_e1392.xy * 2f) - vec2(1f)));
                                            _n1_1 = _e1399;
                                            let _e1401 = hex_b;
                                            let _e1403 = hex_b;
                                            let _e1405 = hex_b;
                                            let _e1407 = sb_dx;
                                            let _e1408 = hex_rot_v(_e1405.cs2_, _e1407);
                                            let _e1409 = hex_b;
                                            let _e1411 = sb_dy;
                                            let _e1412 = hex_rot_v(_e1409.cs2_, _e1411);
                                            let _e1413 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1403.uv2_, _e1408, _e1412);
                                            let _e1420 = hex_rot_t(_e1401.cs2_, ((_e1413.xy * 2f) - vec2(1f)));
                                            _n2_1 = _e1420;
                                            let _e1422 = hex_b;
                                            let _e1424 = hex_b;
                                            let _e1426 = hex_b;
                                            let _e1428 = sb_dx;
                                            let _e1429 = hex_rot_v(_e1426.cs3_, _e1428);
                                            let _e1430 = hex_b;
                                            let _e1432 = sb_dy;
                                            let _e1433 = hex_rot_v(_e1430.cs3_, _e1432);
                                            let _e1434 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1424.uv3_, _e1429, _e1433);
                                            let _e1441 = hex_rot_t(_e1422.cs3_, ((_e1434.xy * 2f) - vec2(1f)));
                                            _n3_1 = _e1441;
                                            let _e1443 = _n1_1;
                                            let _e1444 = hex_w_b;
                                            let _e1447 = _n2_1;
                                            let _e1448 = hex_w_b;
                                            let _e1452 = _n3_1;
                                            let _e1453 = hex_w_b;
                                            nm_b_dxy = (((_e1443 * _e1444.x) + (_e1447 * _e1448.y)) + (_e1452 * _e1453.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1459 = hex_blend;
                                    if (_e1459 < 0.999f) {
                                        {
                                            let _e1462 = uv_b_saved;
                                            let _e1463 = sb_dx;
                                            let _e1464 = sb_dy;
                                            let _e1465 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1462, _e1463, _e1464);
                                            let _e1472 = nm_b_dxy;
                                            let _e1473 = hex_blend;
                                            nm_b_dxy = mix(((_e1465.xy * 2f) - vec2(1f)), _e1472, vec2(_e1473));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1476 = uv_b_saved;
                                    let _e1477 = sb_dx;
                                    let _e1478 = sb_dy;
                                    let _e1479 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1476, _e1477, _e1478);
                                    nm_b_dxy = ((_e1479.xy * 2f) - vec2(1f));
                                }
                            }
                            let _e1486 = n_geom;
                            let _e1487 = dp1_quad;
                            let _e1488 = dp2_quad;
                            let _e1489 = sb_dx;
                            let _e1490 = sb_dy;
                            let _e1491 = nm_b_dxy;
                            let _e1492 = perturb_normal_dxy_dp_duv(_e1486, _e1487, _e1488, _e1489, _e1490, _e1491);
                            np_b = _e1492;
                            let _e1494 = np;
                            let _e1495 = np_b;
                            let _e1496 = layer_b_w;
                            np = normalize(mix(_e1494, _e1495, vec3(_e1496)));
                        }
                    }
                    let _e1500 = spec_slot_is_norm_b;
                    let _e1502 = flags;
                    let _e1507 = layer_b_w;
                    let _e1510 = layer_c_w;
                    if ((!(_e1500) && ((_e1502 & kFlagRoad) != 0u)) && ((_e1507 > 0.01f) || (_e1510 > 0.01f))) {
                        {
                            let _e1515 = nm_strength;
                            let _e1518 = layer_b_w;
                            let _e1522 = layer_c_w;
                            nm_strength = (_e1515 * (mix(1f, 0.58f, _e1518) * mix(1f, 0.45f, _e1522)));
                        }
                    }
                    let _e1526 = n_geom;
                    let _e1527 = np;
                    let _e1528 = fade_nm;
                    let _e1529 = nm_strength;
                    n_12 = normalize(mix(_e1526, _e1527, vec3((_e1528 * _e1529))));
                }
            }
        }
    }
    let _e1537 = flags;
    let _e1542 = spec_slot_is_norm_b;
    let _e1545 = flags;
    let _e1550 = flags;
    let _e1558 = flags;
    has_real_spec = ((((!(kEnvProbe) && ((_e1537 & kFlagSpecMap) != 0u)) && !(_e1542)) && ((_e1545 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e1550 & 12u) != 0u)) && ((_e1558 & kFlagNormalMap) != 0u))));
    let _e1566 = has_real_spec;
    if _e1566 {
        {
            let _e1567 = v_uv0_1;
            let _e1568 = draw;
            sp_uv = (_e1567 * _e1568.tint.xy);
            let _e1573 = uv0_dx_quad;
            let _e1574 = draw;
            sp_dx = (_e1573 * _e1574.tint.xy);
            let _e1579 = uv0_dy_quad;
            let _e1580 = draw;
            sp_dy = (_e1579 * _e1580.tint.xy);
            let _e1588 = frame;
            let _e1594 = use_hex;
            if (((kEnableHexTiling && !(kMobileFast)) && (_e1588.shadow_bias.z > 0.5f)) && _e1594) {
                {
                    loop {
                        {
                            let _e1596 = hex_a;
                            let _e1598 = hex_a;
                            let _e1600 = sp_dx;
                            let _e1601 = hex_rot_v(_e1598.cs1_, _e1600);
                            let _e1602 = hex_a;
                            let _e1604 = sp_dy;
                            let _e1605 = hex_rot_v(_e1602.cs1_, _e1604);
                            let _e1606 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1596.uv1_, _e1601, _e1605);
                            _s1_ = _e1606;
                            let _e1608 = hex_a;
                            let _e1610 = hex_a;
                            let _e1612 = sp_dx;
                            let _e1613 = hex_rot_v(_e1610.cs2_, _e1612);
                            let _e1614 = hex_a;
                            let _e1616 = sp_dy;
                            let _e1617 = hex_rot_v(_e1614.cs2_, _e1616);
                            let _e1618 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1608.uv2_, _e1613, _e1617);
                            _s2_ = _e1618;
                            let _e1620 = hex_a;
                            let _e1622 = hex_a;
                            let _e1624 = sp_dx;
                            let _e1625 = hex_rot_v(_e1622.cs3_, _e1624);
                            let _e1626 = hex_a;
                            let _e1628 = sp_dy;
                            let _e1629 = hex_rot_v(_e1626.cs3_, _e1628);
                            let _e1630 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1620.uv3_, _e1625, _e1629);
                            _s3_ = _e1630;
                            let _e1632 = _s1_;
                            let _e1633 = hex_w_a;
                            let _e1636 = _s2_;
                            let _e1637 = hex_w_a;
                            let _e1641 = _s3_;
                            let _e1642 = hex_w_a;
                            sp_sample = (((_e1632 * _e1633.x) + (_e1636 * _e1637.y)) + (_e1641 * _e1642.z));
                        }
                        if true {
                            break;
                        }
                    }
                    let _e1648 = hex_blend;
                    if (_e1648 < 0.999f) {
                        {
                            let _e1651 = sp_uv;
                            let _e1652 = sp_dx;
                            let _e1653 = sp_dy;
                            let _e1654 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1651, _e1652, _e1653);
                            let _e1655 = sp_sample;
                            let _e1656 = hex_blend;
                            sp_sample = mix(_e1654, _e1655, vec4(_e1656));
                        }
                    }
                }
            } else {
                {
                    let _e1659 = sp_uv;
                    let _e1660 = sp_dx;
                    let _e1661 = sp_dy;
                    let _e1662 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1659, _e1660, _e1661);
                    sp_sample = _e1662;
                }
            }
            let _e1663 = sp_sample;
            spec_mask = dot(_e1663.xyz, vec3(0.3333f));
        }
    }
    let _e1674 = flags;
    if ((_e1674 & 1097776u) == 0u) {
        {
            let _e1687 = draw;
            lmp = unpack2x16float(bitcast<u32>(_e1687.params.w));
            let _e1693 = lmp;
            let _e1698 = lmp;
            if ((_e1693.y < -0.01f) && (_e1698.y >= -4.5f)) {
                {
                    let _e1704 = lmp;
                    refl_strength = -(_e1704.y);
                    let _e1707 = flags;
                    let _e1711 = lmp;
                    let _e1716 = lmp;
                    if ((((_e1707 & kFlagLightMap) != 0u) && (_e1711.x > 0.01f)) && (_e1716.x <= 6f)) {
                        let _e1721 = lmp;
                        lm_scale = _e1721.x;
                    }
                }
            } else {
                let _e1723 = flags;
                let _e1727 = lmp;
                let _e1732 = lmp;
                if ((((_e1723 & kFlagLightMap) != 0u) && (_e1727.x > 0.01f)) && (_e1732.x <= 6f)) {
                    {
                        let _e1737 = lmp;
                        lm_scale = _e1737.x;
                        let _e1739 = lmp;
                        let _e1743 = lmp;
                        if ((_e1739.y >= 0f) && (_e1743.y <= 0.5f)) {
                            let _e1748 = lmp;
                            ao_floor = _e1748.y;
                        }
                    }
                }
            }
        }
    }
    let _e1752 = flags;
    let _e1756 = flags;
    if (((_e1752 & kFlagAoMap) != 0u) && ((_e1756 & kFlagBillboard) == 0u)) {
        {
            let _e1761 = v_uv2_1;
            let _e1762 = textureSample(ao_map_tex, ao_map_smp, _e1761);
            ao_s = _e1762.xyz;
            let _e1765 = ao_floor;
            let _e1767 = ao_floor;
            let _e1769 = ao_s;
            ao = (_e1765 + ((1f - _e1767) * dot(_e1769, vec3(0.3333f))));
        }
    }
    let _e1775 = n_12;
    let _e1776 = sun_8;
    ndl = max(dot(_e1775, _e1776), 0f);
    let _e1783 = flags;
    is_bb_shadow = ((_e1783 & kFlagBillboard) != 0u);
    let _e1788 = shadow_scale;
    let _e1791 = is_bb_shadow;
    let _e1792 = ndl;
    if ((_e1788 > 0.001f) && (_e1791 || (_e1792 > 0f))) {
        {
            let _e1797 = v_position_1;
            let _e1798 = is_bb_shadow;
            if _e1798 {
                let _e1799 = up_10;
                local_25 = _e1799;
            } else {
                let _e1800 = n_geom;
                local_25 = _e1800;
            }
            let _e1802 = local_25;
            let _e1803 = is_bb_shadow;
            let _e1805 = blend_1;
            let _e1810 = blend_1;
            let _e1813 = is_bb_shadow;
            let _e1815 = eye_dist;
            let _e1820 = sun_shadow(_e1797, _e1802, (!(_e1803) && (_e1805 != kCoverage)), ((((kWorldPassMode == 2i) || (_e1810 == kCoverage)) || _e1813) || (kMobileFast && (_e1815 > 45f))));
            s_val = _e1820;
            let _e1822 = is_bb_shadow;
            if _e1822 {
                let _e1825 = s_val;
                local_26 = mix(0.32f, 1f, _e1825);
            } else {
                let _e1827 = s_val;
                local_26 = _e1827;
            }
            let _e1829 = local_26;
            raw_shade = _e1829;
        }
    }
    let _e1831 = raw_shade;
    let _e1832 = shadow_scale;
    shade = mix(1f, _e1831, _e1832);
    let _e1835 = frame;
    if (_e1835.sun_color.w >= 0f) {
        let _e1840 = frame;
        local_27 = max(_e1840.car_light_top.w, 0.01f);
    } else {
        local_27 = 1f;
    }
    let _e1847 = local_27;
    ibl_amb = _e1847;
    let _e1849 = gnd_col;
    let _e1850 = sky_col;
    let _e1853 = n_12;
    let _e1854 = up_10;
    let _e1860 = ibl_amb;
    hemi_amb = (mix(_e1849, _e1850, vec3((0.5f + (0.5f * dot(_e1853, _e1854))))) * _e1860);
    let _e1863 = frame;
    if (_e1863.sun_color.w >= 0f) {
        {
            let _e1868 = frame;
            let _e1871 = ibl_amb;
            tod_amb = (_e1868.ambient_color.xyz * _e1871);
            let _e1874 = flags;
            let _e1883 = flags;
            if (((_e1874 & 896u) != 0u) && ((_e1883 & kFlagBillboard) == 0u)) {
                {
                    let _e1888 = hemi_amb;
                    let _e1889 = tod_amb;
                    hemi_amb = mix(_e1888, _e1889, vec3(0.35f));
                }
            } else {
                let _e1893 = flags;
                if ((_e1893 & 1048578u) == 0u) {
                    {
                        let _e1900 = hemi_amb;
                        let _e1901 = tod_amb;
                        hemi_amb = mix(_e1900, _e1901, vec3(0.18f));
                    }
                }
            }
        }
    }
    let _e1905 = hemi_amb;
    let _e1907 = shade;
    let _e1909 = shadow_scale;
    let _e1911 = shadow_ambient_tint(((1f - _e1907) * _e1909));
    hemi_amb = (_e1905 * _e1911);
    let _e1913 = sun_col;
    let _e1914 = ndl;
    let _e1916 = shade;
    let _e1918 = hemi_amb;
    let _e1920 = ao;
    light = ((((_e1913 * _e1914) * _e1916) + _e1918) * _e1920);
    let _e1923 = t;
    let _e1925 = light;
    let _e1927 = draw;
    colour_4 = ((_e1923.xyz * _e1925) * _e1927.up.w);
    let _e1940 = flags;
    let _e1945 = flags;
    is_road_pix = (((kWorldPassMode != 2i) && ((_e1940 & kFlagRoad) != 0u)) && ((_e1945 & kFlagBillboard) == 0u));
    let _e1951 = is_road_pix;
    if _e1951 {
        {
            let _e1952 = t;
            let _e1954 = t;
            rb_ratio = (_e1952.x / max(_e1954.z, 0.02f));
            let _e1960 = t;
            let _e1962 = t;
            gb_ratio = (_e1960.y / max(_e1962.z, 0.02f));
            let _e1968 = t;
            let _e1970 = t;
            rg_ratio = (_e1968.x / max(_e1970.y, 0.02f));
            let _e1978 = rb_ratio;
            let _e1982 = gb_ratio;
            let _e1988 = rg_ratio;
            ochre_mask = ((smoothstep(1.35f, 1.9f, _e1978) * smoothstep(1.12f, 1.45f, _e1982)) * (1f - smoothstep(1.75f, 2.35f, _e1988)));
            let _e1993 = has_real_spec;
            if _e1993 {
                let _e1994 = ochre_mask;
                local_28 = (_e1994 * 0.35f);
            } else {
                let _e1997 = ochre_mask;
                local_28 = _e1997;
            }
            let _e1999 = local_28;
            dirt_road = _e1999;
            let _e2003 = dirt_road;
            road_asphalt_w = (1f - (0.85f * _e2003));
            let _e2009 = layer_b_w;
            let _e2013 = layer_c_w;
            let _e2016 = road_asphalt_w;
            road_layer_spec = ((mix(1f, 0.4f, _e2009) * mix(1f, 0.26f, _e2013)) * _e2016);
            let _e2020 = layer_b_w;
            let _e2024 = layer_c_w;
            let _e2029 = dirt_road;
            road_layer_gloss = ((mix(1f, 0.34f, _e2020) * mix(1f, 0.22f, _e2024)) * mix(1f, 0.35f, _e2029));
            if kEnableSsr {
                let _e2034 = spec_mask;
                let _e2037 = road_spec_mod;
                let _e2039 = road_layer_spec;
                surf_gloss = clamp((((0.18f + (0.24f * _e2034)) * _e2037) * _e2039), 0.02f, 0.44f);
            }
            let _e2047 = up_10;
            let _e2048 = sun_8;
            let _e2052 = frame;
            road_day = (smoothstep(-0.04f, 0.16f, dot(_e2047, _e2048)) * (1f - clamp(_e2052.sky_color.w, 0f, 1f)));
            let _e2061 = road_day;
            if (_e2061 > 0.001f) {
                {
                    let _e2064 = n_12;
                    let _e2065 = view;
                    nv_road = clamp(dot(_e2064, _e2065), 0f, 1f);
                    let _e2071 = view;
                    let _e2073 = n_12;
                    road_refl_dir = reflect(-(_e2071), _e2073);
                    let _e2076 = road_refl_dir;
                    let _e2077 = sun_8;
                    rs_dot = max(dot(_e2076, _e2077), 0f);
                    let _e2082 = rs_dot;
                    let _e2083 = rs_dot;
                    rs2_ = (_e2082 * _e2083);
                    if kMobileFast {
                        let _e2086 = rs2_;
                        let _e2087 = rs2_;
                        local_29 = (_e2086 * _e2087);
                    } else {
                        let _e2089 = rs_dot;
                        local_29 = pow(_e2089, 4.5f);
                    }
                    let _e2093 = local_29;
                    road_sun_align = _e2093;
                    let _e2095 = sky_col;
                    let _e2096 = ibl_amb;
                    let _e2100 = frame;
                    let _e2106 = frame;
                    let _e2111 = sun_col;
                    let _e2115 = road_sun_align;
                    road_env_col = mix((((_e2095 * _e2096) * 1.15f) + (_e2100.fog_color.xyz * 0.35f)), max((_e2106.fog_scatter.xyz * 1.45f), (_e2111 * 0.85f)), vec3(_e2115));
                    let _e2120 = nv_road;
                    omv_rd = (1f - _e2120);
                    let _e2123 = omv_rd;
                    let _e2124 = omv_rd;
                    omv_rd2_ = (_e2123 * _e2124);
                    let _e2129 = omv_rd2_;
                    let _e2130 = omv_rd2_;
                    let _e2134 = road_layer_spec;
                    let _e2136 = road_spec_mod;
                    let _e2140 = shade;
                    let _e2143 = ao;
                    let _e2145 = road_day;
                    road_env_fres = ((((((0.04f + (0.28f * (_e2129 * _e2130))) * _e2134) * _e2136) * mix(0.45f, 1f, _e2140)) * _e2143) * _e2145);
                    let _e2148 = colour_4;
                    let _e2149 = road_env_col;
                    let _e2150 = road_env_fres;
                    let _e2152 = draw;
                    colour_4 = (_e2148 + ((_e2149 * _e2150) * _e2152.up.w));
                }
            }
        }
    }
    let _e2161 = refl_strength;
    let _e2165 = flags;
    if (((kWorldPassMode != 2i) && (_e2161 > 0.01f)) && ((_e2165 & kFlagBillboard) == 0u)) {
        {
            let _e2172 = spec_mask;
            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e2172, 0f, 1f)));
            let _e2178 = is_road_pix;
            if (kEnableSsr && !(_e2178)) {
                let _e2183 = refl_mask;
                surf_gloss = clamp((0.32f + (0.36f * _e2183)), 0.3f, 0.68f);
            }
            let _e2189 = n_12;
            let _e2190 = view;
            nv_r = clamp(dot(_e2189, _e2190), 0f, 1f);
            let _e2196 = view;
            let _e2198 = n_12;
            r_dir = reflect(-(_e2196), _e2198);
            let _e2201 = r_dir;
            let _e2202 = up_10;
            r_up = dot(_e2201, _e2202);
            let _e2205 = r_up;
            if (_e2205 < 0.04f) {
                let _e2208 = r_dir;
                let _e2209 = up_10;
                let _e2211 = r_up;
                r_dir = normalize((_e2208 + (_e2209 * (0.04f - _e2211))));
            }
            let _e2218 = refl_strength;
            refl_mip = mix(2.5f, 1.2f, clamp((_e2218 * 0.45f), 0f, 1f));
            let _e2226 = frame;
            if (_e2226.shadow_far_bias.z > 0.5f) {
                let _e2231 = r_dir;
                let _e2232 = render_to_game_dir(_e2231);
                let _e2233 = refl_mip;
                let _e2234 = textureSampleLevel(environment_tex, environment_smp, _e2232, _e2233);
                local_30 = _e2234.xyz;
            } else {
                let _e2236 = gnd_col;
                let _e2237 = sky_col;
                let _e2241 = r_dir;
                let _e2242 = up_10;
                let _e2247 = ibl_amb;
                local_30 = (mix(_e2236, _e2237, vec3(smoothstep(-0.08f, 0.35f, dot(_e2241, _e2242)))) * _e2247);
            }
            let _e2250 = local_30;
            env_refl = _e2250;
            let _e2252 = n_12;
            let _e2253 = up_10;
            up_fac = clamp(((dot(_e2252, _e2253) * 0.5f) + 0.5f), 0f, 1f);
            let _e2263 = gnd_col;
            let _e2264 = sky_col;
            let _e2267 = up_fac;
            let _e2272 = ibl_amb;
            bounce_floor = ((mix(_e2263, _e2264, vec3((0.25f + (0.55f * _e2267)))) * _e2272) * 0.72f);
            let _e2277 = env_refl;
            let _e2278 = bounce_floor;
            env_refl = max(_e2277, _e2278);
            let _e2281 = nv_r;
            omv_r = (1f - _e2281);
            let _e2286 = omv_r;
            let _e2287 = omv_r;
            let _e2289 = omv_r;
            let _e2293 = refl_mask;
            let _e2295 = refl_strength;
            fres_refl = (((0.15f + (0.65f * ((_e2286 * _e2287) * _e2289))) * _e2293) * clamp((_e2295 * 0.42f), 0.18f, 0.88f));
            let _e2303 = hemi_amb;
            let _e2306 = up_fac;
            let _e2310 = refl_mask;
            satin_sheen = ((_e2303 * (0.07f + (0.08f * _e2306))) * _e2310);
            let _e2313 = colour_4;
            let _e2314 = env_refl;
            let _e2315 = fres_refl;
            let _e2319 = shade;
            let _e2322 = satin_sheen;
            let _e2324 = ao;
            let _e2326 = draw;
            colour_4 = (_e2313 + (((((_e2314 * _e2315) * mix(0.62f, 1f, _e2319)) + _e2322) * _e2324) * _e2326.up.w));
        }
    }
    let _e2331 = ndl;
    let _e2334 = flags;
    if ((_e2331 > 0f) && ((_e2334 & kFlagBillboard) == 0u)) {
        {
            let _e2339 = view;
            let _e2340 = sun_8;
            h_v = normalize((_e2339 + _e2340));
            let _e2344 = n_12;
            let _e2345 = view;
            nv_s = clamp(dot(_e2344, _e2345), 0f, 1f);
            let _e2352 = nv_s;
            omv_s = (1f - _e2352);
            let _e2355 = omv_s;
            let _e2356 = omv_s;
            omv_s2_ = (_e2355 * _e2356);
            let _e2359 = is_road_pix;
            if _e2359 {
                {
                    let _e2364 = flags;
                    if ((_e2364 & 16400u) == 0u) {
                        {
                            let _e2371 = draw;
                            rp = unpack2x16float(bitcast<u32>(_e2371.params.w));
                            let _e2377 = rp;
                            let _e2381 = rp;
                            let _e2386 = rp;
                            let _e2391 = rp;
                            if ((((_e2377.x > 0.01f) && (_e2381.x <= 4f)) && (_e2386.y >= 4f)) && (_e2391.y <= 256f)) {
                                {
                                    let _e2396 = rp;
                                    road_spec_scale = _e2396.x;
                                    let _e2398 = rp;
                                    road_gloss = _e2398.y;
                                }
                            }
                        }
                    }
                    let _e2400 = road_gloss;
                    let _e2401 = road_layer_gloss;
                    eff_gloss = max((_e2400 * _e2401), 6f);
                    if kMobileFast {
                        let _e2408 = omv_s2_;
                        let _e2409 = omv_s2_;
                        local_31 = (_e2408 * _e2409);
                    } else {
                        let _e2411 = omv_s;
                        local_31 = pow(_e2411, 3.5f);
                    }
                    let _e2415 = local_31;
                    fres_r = (0.05f + (0.42f * _e2415));
                    let _e2419 = n_12;
                    let _e2420 = h_v;
                    nh_r = max(dot(_e2419, _e2420), 0f);
                    let _e2427 = ndl;
                    let _e2431 = ndl;
                    road_sun_vis = (smoothstep(0f, 0.14f, _e2427) * mix(0.55f, 1f, _e2431));
                    let _e2435 = nh_r;
                    let _e2436 = eff_gloss;
                    let _e2440 = nh_r;
                    let _e2441 = eff_gloss;
                    let _e2450 = road_spec_scale;
                    let _e2454 = road_layer_spec;
                    let _e2456 = fres_r;
                    let _e2458 = spec_mask;
                    let _e2460 = road_spec_mod;
                    let _e2462 = road_sun_vis;
                    let _e2464 = shade;
                    let _e2466 = ao;
                    spec_r = ((((((((((pow(_e2435, _e2436) * 0.68f) + (pow(_e2440, max((_e2441 * 0.18f), 3.5f)) * 0.26f)) * (_e2450 / 0.72f)) * _e2454) * _e2456) * _e2458) * _e2460) * _e2462) * _e2464) * _e2466);
                    let _e2469 = colour_4;
                    let _e2470 = sun_col;
                    let _e2471 = spec_r;
                    let _e2473 = draw;
                    colour_4 = (_e2469 + ((_e2470 * _e2471) * _e2473.up.w));
                }
            } else {
                let _e2480 = refl_strength;
                if ((kWorldPassMode != 2i) && (_e2480 > 0.01f)) {
                    {
                        let _e2484 = n_12;
                        let _e2485 = h_v;
                        nh_g = max(dot(_e2484, _e2485), 0f);
                        let _e2492 = omv_s2_;
                        let _e2493 = omv_s;
                        fres_g = (0.14f + (0.48f * (_e2492 * _e2493)));
                        let _e2498 = nh_g;
                        let _e2503 = nh_g;
                        let _e2509 = fres_g;
                        let _e2511 = refl_mask;
                        let _e2513 = ndl;
                        let _e2515 = shade;
                        let _e2517 = ao;
                        spec_g = (((((((pow(_e2498, 6.5f) * 0.42f) + (pow(_e2503, 36f) * 0.48f)) * _e2509) * _e2511) * _e2513) * _e2515) * _e2517);
                        let _e2520 = colour_4;
                        let _e2521 = sun_col;
                        let _e2522 = spec_g;
                        let _e2524 = draw;
                        colour_4 = (_e2520 + ((_e2521 * _e2522) * _e2524.up.w));
                    }
                } else {
                    let _e2529 = has_real_spec;
                    if _e2529 {
                        {
                            let _e2532 = layer_b_w;
                            let _e2536 = layer_c_w;
                            terrain_layer_spec = (mix(1f, 0.5f, _e2532) * mix(1f, 0.36f, _e2536));
                            let _e2542 = layer_b_w;
                            let _e2545 = layer_c_w;
                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e2542 * 0.72f) + (_e2545 * 0.88f)), 0f, 1f));
                            if kEnableSsr {
                                let _e2556 = spec_mask;
                                let _e2559 = terrain_layer_spec;
                                surf_gloss = clamp(((0.05f + (0.08f * _e2556)) * _e2559), 0f, 0.13f);
                            }
                            let _e2566 = omv_s2_;
                            let _e2567 = omv_s2_;
                            fres = (0.03f + (0.12f * (_e2566 * _e2567)));
                            let _e2572 = n_12;
                            let _e2573 = h_v;
                            let _e2577 = terrain_layer_gloss;
                            let _e2579 = fres;
                            let _e2581 = spec_mask;
                            let _e2583 = terrain_layer_spec;
                            let _e2585 = ndl;
                            let _e2587 = shade;
                            let _e2589 = ao;
                            spec = (((((((pow(max(dot(_e2572, _e2573), 0f), _e2577) * _e2579) * _e2581) * _e2583) * _e2585) * _e2587) * _e2589) * 0.22f);
                            let _e2594 = colour_4;
                            let _e2595 = sun_col;
                            let _e2596 = spec;
                            let _e2598 = draw;
                            colour_4 = (_e2594 + ((_e2595 * _e2596) * _e2598.up.w));
                        }
                    }
                }
            }
        }
    }
    if kMobileFast {
        local_32 = 6i;
    } else {
        local_32 = 24i;
    }
    let _e2606 = local_32;
    hl_cap = _e2606;
    let _e2608 = headlights;
    let _e2614 = hl_cap;
    hl_count = min(i32((_e2608.count_night.x + 0.5f)), _e2614);
    let _e2617 = headlights;
    hl_night = _e2617.count_night.y;
    let _e2622 = hl_count;
    let _e2626 = hl_night;
    if ((!(kEnvProbe) && (_e2622 > 0i)) && (_e2626 > 0.004f)) {
        {
            loop {
                let _e2635 = i_4;
                let _e2636 = hl_count;
                if !((_e2635 < _e2636)) {
                    break;
                }
                {
                    let _e2642 = i_4;
                    let _e2645 = headlights.beams[_e2642];
                    origin = _e2645.origin_range.xyz;
                    let _e2649 = i_4;
                    let _e2652 = headlights.beams[_e2649];
                    range = _e2652.origin_range.w;
                    let _e2656 = v_position_1;
                    let _e2657 = origin;
                    to_p = (_e2656 - _e2657);
                    let _e2660 = to_p;
                    let _e2661 = to_p;
                    d2_ = dot(_e2660, _e2661);
                    let _e2664 = d2_;
                    let _e2665 = range;
                    let _e2666 = range;
                    let _e2669 = d2_;
                    if ((_e2664 >= (_e2665 * _e2666)) || (_e2669 < 0.04f)) {
                        continue;
                    }
                    let _e2673 = i_4;
                    let _e2676 = headlights.beams[_e2673];
                    bdir = _e2676.dir_power.xyz;
                    let _e2680 = to_p;
                    let _e2681 = bdir;
                    fwd_dot = dot(_e2680, _e2681);
                    let _e2684 = fwd_dot;
                    if (_e2684 <= 0.15f) {
                        continue;
                    }
                    let _e2687 = i_4;
                    let _e2690 = headlights.beams[_e2687];
                    let _e2692 = v_position_1;
                    c_11 = (_e2690.proj * vec4<f32>(_e2692.x, _e2692.y, _e2692.z, 1f));
                    let _e2700 = c_11;
                    if (_e2700.w <= 0.05f) {
                        continue;
                    }
                    let _e2704 = c_11;
                    let _e2706 = c_11;
                    buv = (((_e2704.xy / vec2(_e2706.w)) * 0.5f) + vec2(0.5f));
                    let _e2716 = buv;
                    let _e2720 = buv;
                    let _e2725 = buv;
                    let _e2730 = buv;
                    if ((((_e2716.x <= 0f) || (_e2720.x >= 1f)) || (_e2725.y <= 0f)) || (_e2730.y >= 1f)) {
                        continue;
                    }
                    let _e2735 = buv;
                    let _e2736 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2735);
                    ck = _e2736;
                    let _e2738 = ck;
                    let _e2740 = ck;
                    let _e2743 = ck;
                    let _e2746 = ck;
                    pattern = (max(max(_e2738.x, _e2740.y), _e2743.z) * max(_e2746.w, 0.25f));
                    let _e2752 = d2_;
                    dist = sqrt(_e2752);
                    let _e2756 = dist;
                    let _e2757 = range;
                    att = pow(clamp((1f - (_e2756 / _e2757)), 0f, 1f), 1.35f);
                    let _e2768 = buv;
                    let _e2774 = buv;
                    let _e2781 = buv;
                    let _e2788 = buv;
                    edge = (((smoothstep(0f, 0.08f, _e2768.x) * (1f - smoothstep(0.92f, 1f, _e2774.x))) * smoothstep(0f, 0.08f, _e2781.y)) * (1f - smoothstep(0.92f, 1f, _e2788.y)));
                    let _e2794 = n_12;
                    let _e2795 = to_p;
                    let _e2797 = dist;
                    nl_hl = dot(_e2794, vec3<f32>((-(_e2795) / vec3(_e2797))));
                    let _e2806 = nl_hl;
                    let _e2810 = nl_hl;
                    facing = (smoothstep(-0.05f, 0.02f, _e2806) * mix(0.35f, 1f, clamp(_e2810, 0f, 1f)));
                    let _e2817 = hl_sum;
                    let _e2818 = i_4;
                    let _e2821 = headlights.beams[_e2818];
                    let _e2824 = pattern;
                    let _e2826 = att;
                    let _e2828 = edge;
                    let _e2830 = facing;
                    let _e2832 = i_4;
                    let _e2835 = headlights.beams[_e2832];
                    hl_sum = (_e2817 + (((((_e2821.color.xyz * _e2824) * _e2826) * _e2828) * _e2830) * _e2835.dir_power.w));
                }
                continuing {
                    let _e2639 = i_4;
                    i_4 = (_e2639 + 1i);
                }
            }
            let _e2840 = colour_4;
            let _e2841 = t;
            let _e2843 = hl_sum;
            let _e2845 = hl_night;
            let _e2847 = draw;
            colour_4 = (_e2840 + (((_e2841.xyz * _e2843) * _e2845) * _e2847.up.w));
        }
    }
    if kMobileFast {
        local_33 = 2i;
    } else {
        local_33 = 6i;
    }
    let _e2855 = local_33;
    dyn_cap = _e2855;
    let _e2857 = frame;
    let _e2864 = dyn_cap;
    dyn_count = clamp(i32((_e2857.dyn_light_meta.x + 0.5f)), 0i, _e2864);
    let _e2868 = dyn_count;
    let _e2872 = flags;
    if ((!(kEnvProbe) && (_e2868 > 0i)) && ((_e2872 & kFlagBillboard) == 0u)) {
        {
            let _e2883 = is_road_pix;
            if _e2883 {
                local_34 = 24f;
            } else {
                local_34 = 14f;
            }
            let _e2887 = local_34;
            w_spec_pow = _e2887;
            let _e2889 = is_road_pix;
            if _e2889 {
                let _e2891 = road_layer_spec;
                let _e2893 = road_spec_mod;
                let _e2895 = spec_mask;
                local_37 = (((0.28f * _e2891) * _e2893) * _e2895);
            } else {
                let _e2897 = refl_strength;
                if (_e2897 > 0.01f) {
                    let _e2901 = refl_mask;
                    local_36 = (0.35f * _e2901);
                } else {
                    let _e2903 = has_real_spec;
                    if _e2903 {
                        let _e2905 = spec_mask;
                        local_35 = (0.12f * _e2905);
                    } else {
                        local_35 = 0f;
                    }
                    let _e2909 = local_35;
                    local_36 = _e2909;
                }
                let _e2911 = local_36;
                local_37 = _e2911;
            }
            let _e2913 = local_37;
            w_spec_gain = _e2913;
            loop {
                let _e2917 = i_5;
                let _e2918 = dyn_count;
                if !((_e2917 < _e2918)) {
                    break;
                }
                {
                    let _e2924 = i_5;
                    let _e2927 = frame.dyn_light_pos[_e2924];
                    lpos = _e2927.xyz;
                    let _e2930 = i_5;
                    let _e2933 = frame.dyn_light_pos[_e2930];
                    radius = max(_e2933.w, 0.5f);
                    let _e2938 = lpos;
                    let _e2939 = v_position_1;
                    to_l = (_e2938 - _e2939);
                    let _e2942 = to_l;
                    let _e2943 = to_l;
                    d2_1 = dot(_e2942, _e2943);
                    let _e2946 = radius;
                    let _e2947 = radius;
                    r2_ = (_e2946 * _e2947);
                    let _e2950 = d2_1;
                    let _e2951 = r2_;
                    let _e2953 = d2_1;
                    if ((_e2950 >= _e2951) || (_e2953 < 0.0001f)) {
                        continue;
                    }
                    let _e2957 = d2_1;
                    dist_1 = sqrt(_e2957);
                    let _e2960 = to_l;
                    let _e2961 = dist_1;
                    L = vec3<f32>((_e2960 / vec3(_e2961)));
                    let _e2966 = n_12;
                    let _e2967 = L;
                    ndl_l = max(dot(_e2966, _e2967), 0f);
                    let _e2972 = ndl_l;
                    if (_e2972 <= 0.001f) {
                        continue;
                    }
                    let _e2975 = d2_1;
                    let _e2976 = r2_;
                    ratio = f32((_e2975 / _e2976));
                    let _e2981 = ratio;
                    let _e2982 = ratio;
                    win = clamp((1f - (_e2981 * _e2982)), 0f, 1f);
                    let _e2989 = win;
                    let _e2990 = win;
                    let _e2994 = d2_1;
                    att_1 = ((_e2989 * _e2990) / f32((1f + (0.28f * _e2994))));
                    let _e3000 = i_5;
                    let _e3003 = frame.dyn_light_col[_e3000];
                    let _e3005 = att_1;
                    lcol = (_e3003.xyz * _e3005);
                    let _e3008 = dyn_diff;
                    let _e3009 = lcol;
                    let _e3010 = ndl_l;
                    dyn_diff = (_e3008 + (_e3009 * _e3010));
                    let _e3014 = w_spec_gain;
                    if (!(kMobileFast) && (_e3014 > 0.005f)) {
                        {
                            let _e3018 = L;
                            let _e3019 = view;
                            H_l = normalize((_e3018 + _e3019));
                            let _e3023 = n_12;
                            let _e3024 = H_l;
                            nh_l = max(dot(_e3023, _e3024), 0f);
                            let _e3029 = i_5;
                            let _e3032 = frame.dyn_light_col[_e3029];
                            spec_s = max(_e3032.w, 0f);
                            let _e3037 = dyn_spec;
                            let _e3038 = lcol;
                            let _e3039 = nh_l;
                            let _e3040 = w_spec_pow;
                            let _e3043 = w_spec_gain;
                            let _e3044 = ndl_l;
                            let _e3046 = spec_s;
                            dyn_spec = (_e3037 + ((_e3038 * pow(_e3039, _e3040)) * ((_e3043 * _e3044) * _e3046)));
                        }
                    }
                }
                continuing {
                    let _e2921 = i_5;
                    i_5 = (_e2921 + 1i);
                }
            }
            let _e3050 = colour_4;
            let _e3051 = t;
            let _e3053 = dyn_diff;
            let _e3055 = dyn_spec;
            let _e3057 = ao;
            let _e3059 = draw;
            colour_4 = (_e3050 + ((((_e3051.xyz * _e3053) + _e3055) * _e3057) * _e3059.up.w));
        }
    }
    let _e3064 = draw;
    let _e3067 = draw;
    emissive_force = clamp(((_e3064.params.z - floor((_e3067.params.z + 0.01f))) / 0.45f), 0f, 1f);
    let _e3080 = flags;
    has_lm = ((_e3080 & kFlagLightMap) != 0u);
    let _e3085 = flags;
    has_em = ((_e3085 & kFlagEmissiveMap) != 0u);
    let _e3090 = has_lm;
    if _e3090 {
        {
            let _e3091 = frame;
            let _e3094 = emissive_force;
            lm_gain = max(_e3091.sky_color.w, _e3094);
            let _e3097 = lm_gain;
            if (_e3097 > 0.002f) {
                {
                    let _e3100 = v_uv2_1;
                    let _e3101 = sample_light_map_clamp(_e3100);
                    lm_tex = _e3101;
                    let _e3103 = lm_tex;
                    lm = _e3103.xyz;
                    let _e3106 = lm_tex;
                    let _e3110 = flags;
                    let _e3115 = draw;
                    is_spectator_irrad = ((_e3106.w < 0.5f) || ((_e3110 == 2049u) && (bitcast<u32>(_e3115.params.w) == 1065353216u)));
                    let _e3124 = is_spectator_irrad;
                    if _e3124 {
                        let _e3125 = t;
                        let _e3127 = lm;
                        local_38 = (_e3125.xyz * _e3127);
                    } else {
                        let _e3129 = lm;
                        local_38 = _e3129;
                    }
                    let _e3131 = local_38;
                    lm_term = _e3131;
                    let _e3133 = colour_4;
                    let _e3134 = lm_term;
                    let _e3135 = lm_gain;
                    let _e3137 = lm_scale;
                    let _e3139 = draw;
                    colour_4 = (_e3133 + (((_e3134 * _e3135) * _e3137) * _e3139.up.w));
                }
            }
        }
    }
    let _e3144 = has_em;
    if _e3144 {
        {
            let _e3145 = v_emissive_thresh_1;
            let _e3146 = frame;
            lit_flag = step(_e3145, _e3146.sky_color.w);
            let _e3151 = lit_flag;
            let _e3152 = emissive_force;
            em_gain = max(_e3151, _e3152);
            let _e3155 = em_gain;
            if (_e3155 > 0.002f) {
                {
                    let _e3158 = v_uv0_1;
                    let _e3159 = draw;
                    em_uv = (_e3158 * _e3159.tint.xy);
                    let _e3164 = has_lm;
                    if _e3164 {
                        let _e3165 = em_uv;
                        let _e3166 = textureSample(layer_c_tex, layer_c_smp, _e3165);
                        local_39 = _e3166.xyz;
                    } else {
                        let _e3168 = em_uv;
                        let _e3169 = textureSample(light_map_tex, light_map_smp, _e3168);
                        local_39 = _e3169.xyz;
                    }
                    let _e3172 = local_39;
                    em = _e3172;
                    let _e3174 = colour_4;
                    let _e3175 = em;
                    let _e3176 = em_gain;
                    let _e3180 = draw;
                    colour_4 = (_e3174 + (((_e3175 * _e3176) * 1.6f) * _e3180.up.w));
                }
            }
        }
    }
    let _e3187 = frame;
    let _e3194 = has_lm;
    let _e3195 = has_em;
    if (((kWorldPassMode != 2i) && (_e3187.ground_color.w < -0.5f)) && (_e3194 || _e3195)) {
        {
            let _e3198 = draw;
            ip = unpack2x16float(bitcast<u32>(_e3198.params.w));
            let _e3204 = frame;
            amb = _e3204.ambient_color.xyz;
            let _e3208 = has_lm;
            if _e3208 {
                {
                    let _e3209 = flags;
                    if ((_e3209 & kFlagAoMap) != 0u) {
                        let _e3213 = v_uv2_1;
                        let _e3214 = textureSample(ao_map_tex, ao_map_smp, _e3213);
                        local_40 = _e3214.y;
                    } else {
                        local_40 = 1f;
                    }
                    let _e3218 = local_40;
                    ao_i = _e3218;
                    let _e3220 = t;
                    let _e3222 = ip;
                    let _e3225 = v_uv2_1;
                    let _e3226 = sample_light_map_clamp(_e3225);
                    let _e3228 = ao_i;
                    let _e3231 = amb;
                    colour_4 = ((_e3220.xyz * _e3222.x) * (_e3226.xyz + ((_e3228 + 0.05f) * _e3231)));
                    let _e3235 = has_em;
                    if _e3235 {
                        let _e3236 = colour_4;
                        let _e3237 = v_uv0_1;
                        let _e3238 = draw;
                        let _e3242 = textureSample(layer_c_tex, layer_c_smp, (_e3237 * _e3238.tint.xy));
                        let _e3244 = ip;
                        colour_4 = (_e3236 + (_e3242.xyz * _e3244.x));
                    }
                }
            } else {
                {
                    let _e3248 = t;
                    let _e3250 = ip;
                    let _e3253 = amb;
                    let _e3255 = v_uv0_1;
                    let _e3256 = draw;
                    let _e3260 = textureSample(light_map_tex, light_map_smp, (_e3255 * _e3256.tint.xy));
                    let _e3262 = ip;
                    colour_4 = (((_e3248.xyz * _e3250.x) * _e3253) + (_e3260.xyz * _e3262.x));
                }
            }
            let _e3266 = colour_4;
            let _e3267 = draw;
            colour_4 = (_e3266 * _e3267.up.w);
        }
    }
    let _e3271 = colour_4;
    let _e3272 = eye_dist;
    let _e3273 = view;
    let _e3275 = up_10;
    let _e3276 = sun_8;
    let _e3277 = apply_haze_dir(_e3271, _e3272, -(_e3273), _e3275, _e3276);
    colour_4 = _e3277;
    let _e3280 = colour_4;
    let _e3281 = out_rgb(_e3280);
    encoded = _e3281;
    let _e3283 = blend_1;
    if (_e3283 == kAlpha) {
        {
            let _e3285 = encoded;
            let _e3286 = alpha;
            let _e3287 = (_e3285 * _e3286);
            let _e3288 = alpha;
            out_color = vec4<f32>(_e3287.x, _e3287.y, _e3287.z, _e3288);
            return;
        }
    } else {
        let _e3293 = blend_1;
        if ((_e3293 == kOpaque) && kLinearOut) {
            {
                let _e3296 = encoded;
                let _e3297 = surf_gloss;
                out_color = vec4<f32>(_e3296.x, _e3296.y, _e3296.z, _e3297);
                return;
            }
        } else {
            {
                let _e3302 = encoded;
                let _e3303 = alpha;
                out_color = vec4<f32>(_e3302.x, _e3302.y, _e3302.z, _e3303);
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
