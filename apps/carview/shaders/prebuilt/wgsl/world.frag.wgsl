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
const kFlagGrass: u32 = 262144u;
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
@id(12) override kWorldDayOnly: bool = false;
@id(8) override kThreeCascades: bool = true;
@id(9) override kEnableSsr: bool = true;

@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(0) @binding(1) 
var environment_tex: texture_cube<f32>;
@group(0) @binding(17) 
var environment_smp: sampler;
@group(0) @binding(2) 
var shadow_map_tex: texture_depth_2d_array;
@group(0) @binding(18) 
var shadow_map_smp: sampler_comparison;
@group(0) @binding(3) 
var headlight_cookie_tex: texture_2d<f32>;
@group(0) @binding(19) 
var headlight_cookie_smp: sampler;
@group(0) @binding(11) 
var shadow_depth_raw_tex: texture_2d_array<f32>;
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

    let _e186 = gl_FragCoord_1;
    let _e188 = k;
    return fract((52.982918f * fract(dot(_e186.xy, _e188))));
}

fn sky_hash(p: vec2<f32>) -> f32 {
    var p_1: vec2<f32>;
    var q: vec3<f32>;

    p_1 = p;
    let _e191 = p_1;
    q = fract((vec3<f32>(_e191.xyx) * 0.1031f));
    let _e198 = q;
    let _e199 = q;
    let _e200 = q;
    q = (_e198 + vec3(dot(_e199, (_e200.yzx + vec3(33.33f)))));
    let _e208 = q;
    let _e210 = q;
    let _e213 = q;
    return fract(((_e208.x + _e210.y) * _e213.z));
}

fn sky_noise(p_2: vec2<f32>) -> f32 {
    var p_3: vec2<f32>;
    var i: vec2<f32>;
    var f: vec2<f32>;

    p_3 = p_2;
    let _e191 = p_3;
    i = floor(_e191);
    let _e194 = p_3;
    f = fract(_e194);
    let _e197 = f;
    let _e198 = f;
    let _e202 = f;
    f = ((_e197 * _e198) * (vec2(3f) - (2f * _e202)));
    let _e207 = i;
    let _e208 = sky_hash(_e207);
    let _e209 = i;
    let _e216 = sky_hash((_e209 + vec2<f32>(1f, 0f)));
    let _e217 = f;
    let _e220 = i;
    let _e227 = sky_hash((_e220 + vec2<f32>(0f, 1f)));
    let _e228 = i;
    let _e235 = sky_hash((_e228 + vec2<f32>(1f, 1f)));
    let _e236 = f;
    let _e239 = f;
    return mix(mix(_e208, _e216, _e217.x), mix(_e227, _e235, _e236.x), _e239.y);
}

fn sky_fbm(p_4: vec2<f32>) -> f32 {
    var p_5: vec2<f32>;
    var v: f32 = 0f;
    var a: f32 = 0.5f;
    var i_1: i32 = 0i;

    p_5 = p_4;
    loop {
        let _e197 = i_1;
        if !((_e197 < 5i)) {
            break;
        }
        {
            let _e204 = v;
            let _e205 = a;
            let _e206 = p_5;
            let _e207 = sky_noise(_e206);
            v = (_e204 + (_e205 * _e207));
            let _e210 = p_5;
            p_5 = ((_e210 * 2.03f) + vec2<f32>(17.1f, 9.2f));
            let _e217 = a;
            a = (_e217 * 0.5f);
        }
        continuing {
            let _e201 = i_1;
            i_1 = (_e201 + 1i);
        }
    }
    let _e220 = v;
    return _e220;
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
    let _e195 = dir_1;
    let _e196 = up_1;
    h = dot(_e195, _e196);
    let _e199 = h;
    hc = clamp(_e199, 0f, 1f);
    let _e204 = dir_1;
    let _e205 = sun_1;
    toward = max(dot(_e204, _e205), 0f);
    let _e210 = frame;
    if (_e210.sun_color.w >= 0f) {
        {
            let _e215 = sun_1;
            let _e216 = up_1;
            sun_elev = dot(_e215, _e216);
            let _e222 = sun_elev;
            day_vis = smoothstep(-0.08f, 0.16f, _e222);
            let _e225 = frame;
            night_amt = clamp(_e225.sky_color.w, 0f, 1f);
            let _e232 = frame;
            let _e237 = frame;
            let _e242 = night_amt;
            tod_horizon = mix((_e232.fog_color.xyz * 1.45f), (_e237.sky_color.xyz * 0.72f), vec3((_e242 * 0.55f)));
            let _e248 = frame;
            let _e253 = night_amt;
            tod_zenith = (_e248.sky_color.xyz * mix(1.25f, 0.45f, _e253));
            let _e257 = tod_horizon;
            let _e258 = tod_zenith;
            let _e259 = hc;
            sky = mix(_e257, _e258, vec3(pow(_e259, 0.55f)));
            let _e265 = sky;
            let _e266 = frame;
            let _e269 = toward;
            let _e273 = hc;
            let _e278 = day_vis;
            sky = mix(_e265, _e266.fog_scatter.xyz, vec3((((pow(_e269, 6f) * (1f - _e273)) * 0.55f) * _e278)));
            let _e282 = sky;
            let _e283 = frame;
            let _e286 = toward;
            let _e291 = toward;
            let _e298 = day_vis;
            sky = (_e282 + ((_e283.sun_color.xyz * ((pow(_e286, 64f) * 0.55f) + (pow(_e291, 900f) * 5f))) * _e298));
            let _e301 = h;
            if (_e301 > 0.02f) {
                {
                    let _e304 = up_1;
                    if (abs(_e304.y) < 0.9f) {
                        let _e309 = up_1;
                        local = cross(_e309, vec3<f32>(0f, 1f, 0f));
                    } else {
                        let _e318 = up_1;
                        local = cross(_e318, vec3<f32>(1f, 0f, 0f));
                    }
                    let _e328 = local;
                    side = normalize(_e328);
                    let _e331 = side;
                    let _e332 = up_1;
                    fwd = cross(_e331, _e332);
                    let _e335 = dir_1;
                    let _e336 = side;
                    let _e338 = dir_1;
                    let _e339 = fwd;
                    let _e342 = h;
                    uv_2 = (vec2<f32>(dot(_e335, _e336), dot(_e338, _e339)) / vec2((_e342 + 0.08f)));
                    let _e348 = uv_2;
                    uv_2 = clamp(_e348, vec2(-40f), vec2(40f));
                    let _e355 = uv_2;
                    let _e358 = sky_fbm((_e355 * 1.6f));
                    c = _e358;
                    let _e362 = c;
                    let _e366 = h;
                    cover = (smoothstep(0.48f, 0.78f, _e362) * smoothstep(0.02f, 0.22f, _e366));
                    let _e370 = frame;
                    let _e375 = night_amt;
                    let _e378 = frame;
                    let _e382 = sun_elev;
                    let _e386 = day_vis;
                    cloud_lit = ((_e370.sky_color.xyz * mix(1.4f, 0.55f, _e375)) + (_e378.sun_color.xyz * ((0.65f * max(_e382, 0f)) * _e386)));
                    let _e391 = cloud_lit;
                    let _e394 = cloud_lit;
                    let _e399 = c;
                    cloud = mix((_e391 * 0.65f), (_e394 * 1.15f), vec3(smoothstep(0.5f, 0.9f, _e399)));
                    let _e404 = cloud;
                    let _e405 = frame;
                    let _e408 = toward;
                    let _e414 = day_vis;
                    cloud = (_e404 + (((_e405.sun_color.xyz * pow(_e408, 8f)) * 0.3f) * _e414));
                    let _e417 = sky;
                    let _e418 = cloud;
                    let _e419 = cover;
                    let _e422 = night_amt;
                    sky = mix(_e417, _e418, vec3((_e419 * mix(0.82f, 0.3f, _e422))));
                }
            }
            let _e427 = sky;
            let _e431 = h;
            if (_e431 < 0f) {
                local_1 = 0.65f;
            } else {
                local_1 = 1f;
            }
            let _e437 = local_1;
            return (max(_e427, vec3(0f)) * _e437);
        }
    }
    let _e439 = hc;
    sky_1 = mix(kSkyHorizon, kSkyZenith, vec3(pow(_e439, 0.55f)));
    let _e445 = sky_1;
    let _e450 = toward;
    let _e454 = hc;
    sky_1 = mix(_e445, vec3<f32>(0.8f, 0.7f, 0.55f), vec3(((pow(_e450, 6f) * (1f - _e454)) * 0.55f)));
    let _e461 = sky_1;
    let _e462 = toward;
    let _e467 = toward;
    sky_1 = (_e461 + (kSunColour * ((pow(_e462, 64f) * 0.6f) + (pow(_e467, 900f) * 6f))));
    let _e475 = h;
    if (_e475 > 0.02f) {
        {
            let _e478 = up_1;
            if (abs(_e478.y) < 0.9f) {
                let _e483 = up_1;
                local_2 = cross(_e483, vec3<f32>(0f, 1f, 0f));
            } else {
                let _e492 = up_1;
                local_2 = cross(_e492, vec3<f32>(1f, 0f, 0f));
            }
            let _e502 = local_2;
            side_1 = normalize(_e502);
            let _e505 = side_1;
            let _e506 = up_1;
            fwd_1 = cross(_e505, _e506);
            let _e509 = dir_1;
            let _e510 = side_1;
            let _e512 = dir_1;
            let _e513 = fwd_1;
            let _e516 = h;
            uv_3 = (vec2<f32>(dot(_e509, _e510), dot(_e512, _e513)) / vec2((_e516 + 0.08f)));
            let _e522 = uv_3;
            uv_3 = clamp(_e522, vec2(-40f), vec2(40f));
            let _e529 = uv_3;
            let _e532 = sky_fbm((_e529 * 1.6f));
            c_1 = _e532;
            let _e536 = c_1;
            let _e540 = h;
            cover_1 = (smoothstep(0.48f, 0.78f, _e536) * smoothstep(0.02f, 0.22f, _e540));
            let _e554 = c_1;
            cloud_1 = mix(vec3<f32>(0.62f, 0.65f, 0.7f), vec3<f32>(1.05f, 1f, 0.94f), vec3(smoothstep(0.5f, 0.9f, _e554)));
            let _e559 = cloud_1;
            let _e560 = toward;
            cloud_1 = (_e559 + ((kSunColour * pow(_e560, 8f)) * 0.35f));
            let _e567 = sky_1;
            let _e568 = cloud_1;
            let _e569 = cover_1;
            sky_1 = mix(_e567, _e568, vec3((_e569 * 0.85f)));
        }
    }
    let _e574 = sky_1;
    let _e575 = h;
    if (_e575 < 0f) {
        local_3 = 0.85f;
    } else {
        local_3 = 1f;
    }
    let _e581 = local_3;
    return (_e574 * _e581);
}

fn sky_grade(c_2: vec3<f32>) -> vec3<f32> {
    var c_3: vec3<f32>;
    var local_4: vec3<f32>;

    c_3 = c_2;
    if kLinearOut {
        let _e201 = c_3;
        local_4 = (_e201 / kPostGrade);
    } else {
        let _e203 = c_3;
        local_4 = _e203;
    }
    let _e205 = local_4;
    return _e205;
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
    let _e205 = dir_3;
    let _e206 = up_3;
    hc_1 = clamp(dot(_e205, _e206), 0f, 1f);
    let _e212 = hc_1;
    c_4 = mix(kSkyHorizon, kSkyZenith, vec3(pow(_e212, 0.55f)));
    let _e218 = dir_3;
    let _e219 = sun_3;
    toward_1 = max(dot(_e218, _e219), 0f);
    let _e224 = c_4;
    let _e229 = toward_1;
    let _e233 = hc_1;
    let _e240 = sky_grade(mix(_e224, vec3<f32>(0.8f, 0.7f, 0.55f), vec3(((pow(_e229, 6f) * (1f - _e233)) * 0.55f))));
    return _e240;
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
    let _e203 = position_1;
    let _e204 = frame;
    to = (_e203 - _e204.eye.xyz);
    let _e209 = to;
    d = length(_e209);
    let _e212 = frame;
    if (_e212.sun_color.w >= 0f) {
        {
            let _e217 = frame;
            fog_start = _e217.fog_color.w;
            let _e221 = frame;
            fog_dens = max(_e221.fog_params.x, 0f);
            let _e227 = d;
            let _e228 = fog_start;
            let _e233 = fog_dens;
            t_dist = exp2((-(max((_e227 - _e228), 0f)) * _e233));
            let _e238 = t_dist;
            fog_dist = (1f - _e238);
            let _e241 = to;
            let _e242 = up_5;
            let _e245 = frame;
            world_y = (dot(_e241, vec3<f32>(_e242)) + _e245.car_light_bot.w);
            let _e250 = frame;
            let _e253 = frame;
            h_span = max((_e250.fog_params.z - _e253.fog_params.y), 1f);
            let _e260 = world_y;
            let _e261 = frame;
            let _e265 = h_span;
            h_u = clamp(((_e260 - _e261.fog_params.y) / _e265), 0f, 1f);
            let _e271 = h_u;
            let _e272 = h_u;
            let _e276 = h_u;
            h_smooth = ((_e271 * _e272) * (3f - (2f * _e276)));
            let _e281 = fog_dist;
            let _e283 = h_smooth;
            let _e284 = frame;
            fog_amt = clamp((_e281 * (1f - (_e283 * _e284.fog_params.w))), 0f, 1f);
            let _e295 = fog_amt;
            return (1f - _e295);
        }
    }
    let _e298 = d;
    f_1 = (kFogMax * (1f - exp((-(max((_e298 - kFogNear), 0f)) / 1786f))));
    let _e314 = f_1;
    return (1f - _e314);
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
    var fog_col: vec3<f32>;
    var sc_ang: f32;
    var f_2: f32;

    colour_1 = colour;
    d_2 = d_1;
    view_dir_1 = view_dir;
    up_7 = up_6;
    sun_5 = sun_4;
    let _e209 = frame;
    if (_e209.sun_color.w >= 0f) {
        {
            let _e214 = frame;
            fog_start_1 = _e214.fog_color.w;
            let _e218 = frame;
            fog_dens_1 = max(_e218.fog_params.x, 0f);
            let _e224 = d_2;
            let _e225 = fog_start_1;
            let _e230 = fog_dens_1;
            t_dist_1 = exp2((-(max((_e224 - _e225), 0f)) * _e230));
            let _e235 = t_dist_1;
            fog_dist_1 = (1f - _e235);
            let _e238 = d_2;
            let _e239 = view_dir_1;
            let _e240 = up_7;
            let _e243 = frame;
            world_y_1 = ((_e238 * dot(_e239, _e240)) + _e243.car_light_bot.w);
            let _e248 = frame;
            let _e251 = frame;
            h_span_1 = max((_e248.fog_params.z - _e251.fog_params.y), 1f);
            let _e258 = world_y_1;
            let _e259 = frame;
            let _e263 = h_span_1;
            h_u_1 = clamp(((_e258 - _e259.fog_params.y) / _e263), 0f, 1f);
            let _e269 = h_u_1;
            let _e270 = h_u_1;
            let _e274 = h_u_1;
            h_smooth_1 = ((_e269 * _e270) * (3f - (2f * _e274)));
            let _e279 = fog_dist_1;
            let _e281 = h_smooth_1;
            let _e282 = frame;
            fog_amt_1 = clamp((_e279 * (1f - (_e281 * _e282.fog_params.w))), 0f, 1f);
            let _e292 = d_2;
            sc_dist = clamp((_e292 / 10000f), 0f, 1f);
            let _e299 = frame;
            fog_col = _e299.fog_color.xyz;
            let _e304 = fog_amt_1;
            let _e307 = sc_dist;
            if (!(kMobileFast) || ((_e304 > 0.02f) && (_e307 > 0.02f))) {
                {
                    let _e312 = view_dir_1;
                    let _e313 = sun_5;
                    let _e318 = frame;
                    sc_ang = pow(clamp(dot(_e312, _e313), 0f, 1f), max(_e318.fog_scatter.w, 1f));
                    let _e325 = fog_col;
                    let _e326 = frame;
                    let _e329 = sc_dist;
                    let _e330 = sc_ang;
                    fog_col = mix(_e325, _e326.fog_scatter.xyz, vec3((_e329 * _e330)));
                }
            }
            let _e334 = colour_1;
            let _e336 = fog_amt_1;
            let _e339 = fog_amt_1;
            let _e340 = fog_col;
            return ((_e334 * (1f - _e336)) + (_e339 * _e340));
        }
    }
    let _e344 = d_2;
    f_2 = (kFogMax * (1f - exp((-(max((_e344 - kFogNear), 0f)) / 1786f))));
    let _e359 = colour_1;
    let _e360 = view_dir_1;
    let _e361 = up_7;
    let _e362 = sun_5;
    let _e363 = haze_colour(_e360, _e361, _e362);
    let _e364 = f_2;
    return mix(_e359, _e363, vec3(_e364));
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
    let _e207 = position_3;
    let _e208 = frame;
    to_1 = (_e207 - _e208.eye.xyz);
    let _e213 = to_1;
    d_3 = length(_e213);
    let _e216 = to_1;
    let _e217 = d_3;
    view_dir_2 = vec3<f32>((_e216 / vec3(max(_e217, 0.001f))));
    let _e224 = colour_3;
    let _e225 = d_3;
    let _e226 = view_dir_2;
    let _e227 = up_9;
    let _e228 = sun_7;
    let _e229 = apply_haze_dir(_e224, _e225, _e226, _e227, _e228);
    return _e229;
}

fn encode_srgb(c_5: vec3<f32>) -> vec3<f32> {
    var c_6: vec3<f32>;

    c_6 = c_5;
    let _e201 = c_6;
    c_6 = max(_e201, vec3(0f));
    let _e205 = c_6;
    let _e209 = c_6;
    let _e221 = c_6;
    return mix((_e205 * 12.92f), ((1.055f * pow(_e209, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e221));
}

fn sanitize_hdr(c_7: vec3<f32>, hi: f32) -> vec3<f32> {
    var c_8: vec3<f32>;
    var hi_1: f32;

    c_8 = c_7;
    hi_1 = hi;
    let _e205 = c_8;
    let _e206 = c_8;
    c_8 = select(vec3(0f), _e205, (_e206 >= vec3(0f)));
    let _e213 = c_8;
    let _e214 = hi_1;
    let _e217 = c_8;
    return select(vec3(0f), min(_e213, vec3(_e214)), (_e217 < vec3(32768f)));
}

fn safe_half_vec(a_1: vec3<f32>, b: vec3<f32>) -> vec3<f32> {
    var a_2: vec3<f32>;
    var b_1: vec3<f32>;
    var s: vec3<f32>;
    var l2_: f32;
    var local_5: vec3<f32>;

    a_2 = a_1;
    b_1 = b;
    let _e203 = a_2;
    let _e204 = b_1;
    s = (_e203 + _e204);
    let _e207 = s;
    let _e208 = s;
    l2_ = dot(_e207, _e208);
    let _e211 = l2_;
    if (_e211 > 0.00001f) {
        let _e214 = s;
        let _e215 = l2_;
        local_5 = (_e214 * inverseSqrt(_e215));
    } else {
        local_5 = vec3(0f);
    }
    let _e221 = local_5;
    return _e221;
}

fn safe_spec_pow(x: f32, e: f32) -> f32 {
    var x_1: f32;
    var e_1: f32;
    var xc: f32;
    var local_6: f32;

    x_1 = x;
    e_1 = e;
    let _e203 = x_1;
    xc = clamp(_e203, 0f, 1f);
    let _e208 = xc;
    if (_e208 > 0.0001f) {
        let _e211 = xc;
        let _e212 = e_1;
        local_6 = pow(_e211, _e212);
    } else {
        local_6 = 0f;
    }
    let _e216 = local_6;
    return _e216;
}

fn safe_spec_pow_hp(x_2: f32, e_2: f32) -> f32 {
    var x_3: f32;
    var e_3: f32;
    var xc_1: f32;
    var local_7: f32;

    x_3 = x_2;
    e_3 = e_2;
    let _e203 = x_3;
    xc_1 = clamp(_e203, 0f, 1f);
    let _e208 = xc_1;
    if (_e208 > 0.0001f) {
        let _e211 = xc_1;
        let _e212 = e_3;
        local_7 = pow(_e211, _e212);
    } else {
        local_7 = 0f;
    }
    let _e216 = local_7;
    return _e216;
}

fn out_rgb(c_9: vec3<f32>) -> vec3<f32> {
    var c_10: vec3<f32>;
    var local_8: vec3<f32>;

    c_10 = c_9;
    if kLinearOut {
        let _e201 = c_10;
        let _e203 = sanitize_hdr(_e201, 64f);
        local_8 = _e203;
    } else {
        let _e204 = c_10;
        let _e206 = sanitize_hdr(_e204, 64f);
        let _e207 = encode_srgb(_e206);
        local_8 = _e207;
    }
    let _e209 = local_8;
    return _e209;
}

fn sample_cascade_pcf(s_1: vec4<f32>, layer: f32, is_far: bool) -> f32 {
    var s_2: vec4<f32>;
    var layer_1: f32;
    var is_far_1: bool;
    var uv_4: vec2<f32>;
    var local_9: f32;
    var pcf_r: f32;
    var t: f32;
    var uv0_: vec2<f32>;
    var uv1_: vec2<f32>;
    var uv2_: vec2<f32>;
    var uv3_: vec2<f32>;
    var acc: f32;
    var uvc: vec2<f32>;

    s_2 = s_1;
    layer_1 = layer;
    is_far_1 = is_far;
    let _e205 = s_2;
    uv_4 = ((_e205.xy * 0.5f) + vec2(0.5f));
    let _e213 = is_far_1;
    let _e215 = frame;
    if (!(_e213) && (_e215.shadow.w > 1.5f)) {
        {
            if kMobileFast {
                local_9 = 0.95f;
            } else {
                local_9 = 0.72f;
            }
            let _e224 = local_9;
            pcf_r = _e224;
            let _e226 = frame;
            let _e229 = pcf_r;
            t = (_e226.shadow.y * _e229);
            let _e232 = uv_4;
            let _e233 = t;
            let _e237 = t;
            uv0_ = clamp((_e232 + vec2<f32>(-(_e233), (-0.5f * _e237))), vec2(0.0005f), vec2(0.9995f));
            let _e247 = uv_4;
            let _e249 = t;
            let _e251 = t;
            uv1_ = clamp((_e247 + vec2<f32>((0.5f * _e249), -(_e251))), vec2(0.0005f), vec2(0.9995f));
            let _e261 = uv_4;
            let _e262 = t;
            let _e264 = t;
            uv2_ = clamp((_e261 + vec2<f32>(_e262, (0.5f * _e264))), vec2(0.0005f), vec2(0.9995f));
            let _e274 = uv_4;
            let _e277 = t;
            let _e279 = t;
            uv3_ = clamp((_e274 + vec2<f32>((-0.5f * _e277), _e279)), vec2(0.0005f), vec2(0.9995f));
            let _e288 = uv0_;
            let _e289 = layer_1;
            let _e290 = s_2;
            let _e294 = vec4<f32>(_e288.x, _e288.y, _e289, _e290.z);
            let _e299 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e294.xy, i32(_e294.z), _e294.w);
            acc = _e299;
            let _e301 = acc;
            let _e302 = uv1_;
            let _e303 = layer_1;
            let _e304 = s_2;
            let _e308 = vec4<f32>(_e302.x, _e302.y, _e303, _e304.z);
            let _e313 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e308.xy, i32(_e308.z), _e308.w);
            acc = (_e301 + _e313);
            let _e315 = acc;
            let _e316 = uv2_;
            let _e317 = layer_1;
            let _e318 = s_2;
            let _e322 = vec4<f32>(_e316.x, _e316.y, _e317, _e318.z);
            let _e327 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e322.xy, i32(_e322.z), _e322.w);
            acc = (_e315 + _e327);
            let _e329 = acc;
            let _e330 = uv3_;
            let _e331 = layer_1;
            let _e332 = s_2;
            let _e336 = vec4<f32>(_e330.x, _e330.y, _e331, _e332.z);
            let _e341 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e336.xy, i32(_e336.z), _e336.w);
            acc = (_e329 + _e341);
            let _e343 = acc;
            return (_e343 * 0.25f);
        }
    }
    let _e346 = uv_4;
    uvc = clamp(_e346, vec2(0.0005f), vec2(0.9995f));
    let _e353 = uvc;
    let _e354 = layer_1;
    let _e355 = s_2;
    let _e359 = vec4<f32>(_e353.x, _e353.y, _e354, _e355.z);
    let _e364 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e359.xy, i32(_e359.z), _e359.w);
    return _e364;
}

fn sample_cascade_pcss(s_3: vec4<f32>, layer_2: f32, pcss_mode: f32, cascade_scale: f32, is_far_2: bool) -> f32 {
    var s_4: vec4<f32>;
    var layer_3: f32;
    var pcss_mode_1: f32;
    var cascade_scale_1: f32;
    var is_far_3: bool;
    var uv_5: vec2<f32>;
    var texel: f32;
    var local_10: f32;
    var ang: f32;
    var local_11: f32;
    var search_r: f32;
    var search_uv: f32;
    var blocker_sum: f32 = 0f;
    var blockers: i32 = 0i;
    var uvc_1: vec2<f32>;
    var d_center: f32;
    var i_2: i32 = 0i;
    var r: f32;
    var th: f32;
    var o: vec2<f32>;
    var suv: vec2<f32>;
    var d_4: f32;
    var avg_blocker: f32;
    var inv_depth_span: f32;
    var local_12: f32;
    var depth_span_m: f32;
    var blocker_dist_m: f32;
    var local_13: f32;
    var max_r: f32;
    var penumbra: f32;
    var filter_uv: f32;
    var local_14: i32;
    var taps: i32;
    var inv_taps: f32;
    var lit: f32 = 0f;
    var i_3: i32 = 0i;
    var r_1: f32;
    var th_1: f32;
    var o_1: vec2<f32>;
    var suv_1: vec2<f32>;

    s_4 = s_3;
    layer_3 = layer_2;
    pcss_mode_1 = pcss_mode;
    cascade_scale_1 = cascade_scale;
    is_far_3 = is_far_2;
    let _e211 = pcss_mode_1;
    if ((!(kEnablePcss) || kMobileFast) || (_e211 < 0.5f)) {
        let _e215 = s_4;
        let _e216 = layer_3;
        let _e217 = is_far_3;
        let _e218 = sample_cascade_pcf(_e215, _e216, _e217);
        return _e218;
    }
    let _e219 = s_4;
    uv_5 = ((_e219.xy * 0.5f) + vec2(0.5f));
    let _e227 = frame;
    texel = _e227.shadow.y;
    let _e231 = frame;
    if (_e231.phase_b_params.z > 0.0001f) {
        let _e237 = dither_threshold();
        let _e238 = frame;
        local_10 = (6.2831855f * fract((_e237 + (_e238.phase_b_params.z * 0.618034f))));
    } else {
        local_10 = 0.7853982f;
    }
    let _e248 = local_10;
    ang = _e248;
    let _e250 = pcss_mode_1;
    if (_e250 > 1.5f) {
        local_11 = 6.5f;
    } else {
        local_11 = 5f;
    }
    let _e256 = local_11;
    let _e257 = cascade_scale_1;
    search_r = (_e256 * _e257);
    let _e260 = texel;
    let _e261 = search_r;
    search_uv = (_e260 * _e261);
    let _e268 = uv_5;
    uvc_1 = clamp(_e268, vec2(0.0005f), vec2(0.9995f));
    let _e275 = uvc_1;
    let _e276 = layer_3;
    let _e279 = vec3<f32>(_e275.x, _e275.y, _e276);
    let _e283 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, _e279.xy, i32(_e279.z));
    d_center = _e283.x;
    let _e286 = d_center;
    let _e287 = s_4;
    if (_e286 < (_e287.z - 0.0002f)) {
        {
            let _e292 = blocker_sum;
            let _e293 = d_center;
            blocker_sum = (_e292 + _e293);
            let _e295 = blockers;
            blockers = (_e295 + 1i);
        }
    }
    loop {
        let _e300 = i_2;
        if !((_e300 < 8i)) {
            break;
        }
        {
            let _e307 = i_2;
            r = sqrt(((f32(_e307) + 0.5f) * 0.125f));
            let _e315 = i_2;
            let _e319 = ang;
            th = ((f32(_e315) * 2.3999631f) + _e319);
            let _e322 = th;
            let _e324 = th;
            let _e327 = r;
            let _e328 = search_uv;
            o = (vec2<f32>(cos(_e322), sin(_e324)) * (_e327 * _e328));
            let _e332 = uv_5;
            let _e333 = o;
            suv = clamp((_e332 + _e333), vec2(0.0005f), vec2(0.9995f));
            let _e341 = suv;
            let _e342 = layer_3;
            let _e345 = vec3<f32>(_e341.x, _e341.y, _e342);
            let _e349 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, _e345.xy, i32(_e345.z));
            d_4 = _e349.x;
            let _e352 = d_4;
            let _e353 = s_4;
            if (_e352 < (_e353.z - 0.00025f)) {
                {
                    let _e358 = blocker_sum;
                    let _e359 = d_4;
                    blocker_sum = (_e358 + _e359);
                    let _e361 = blockers;
                    blockers = (_e361 + 1i);
                }
            }
        }
        continuing {
            let _e304 = i_2;
            i_2 = (_e304 + 1i);
        }
    }
    let _e364 = blockers;
    if (_e364 == 0i) {
        {
            let _e367 = uvc_1;
            let _e368 = layer_3;
            let _e369 = s_4;
            let _e373 = vec4<f32>(_e367.x, _e367.y, _e368, _e369.z);
            let _e378 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e373.xy, i32(_e373.z), _e373.w);
            return _e378;
        }
    }
    let _e379 = blocker_sum;
    let _e380 = blockers;
    avg_blocker = (_e379 / f32(_e380));
    let _e387 = frame.shadow_matrix[0];
    let _e392 = frame.shadow_matrix[1];
    let _e397 = frame.shadow_matrix[2];
    inv_depth_span = length(vec3<f32>(_e387.z, _e392.z, _e397.z));
    let _e402 = inv_depth_span;
    if (_e402 > 0.000001f) {
        let _e406 = inv_depth_span;
        local_12 = (1f / _e406);
    } else {
        local_12 = 720f;
    }
    let _e410 = local_12;
    depth_span_m = _e410;
    let _e412 = s_4;
    let _e414 = avg_blocker;
    let _e418 = depth_span_m;
    blocker_dist_m = (max((_e412.z - _e414), 0f) * _e418);
    let _e421 = pcss_mode_1;
    if (_e421 > 1.5f) {
        local_13 = 8.5f;
    } else {
        local_13 = 6f;
    }
    let _e427 = local_13;
    max_r = _e427;
    let _e429 = blocker_dist_m;
    let _e432 = cascade_scale_1;
    let _e435 = max_r;
    penumbra = clamp(((_e429 * 0.62f) * _e432), 0.85f, _e435);
    let _e438 = texel;
    let _e439 = penumbra;
    filter_uv = (_e438 * _e439);
    let _e442 = pcss_mode_1;
    if (_e442 > 1.5f) {
        local_14 = 16i;
    } else {
        local_14 = 12i;
    }
    let _e448 = local_14;
    taps = _e448;
    let _e451 = taps;
    inv_taps = (1f / f32(_e451));
    loop {
        let _e459 = i_3;
        let _e460 = taps;
        if !((_e459 < _e460)) {
            break;
        }
        {
            let _e466 = i_3;
            let _e470 = inv_taps;
            r_1 = sqrt(((f32(_e466) + 0.5f) * _e470));
            let _e474 = i_3;
            let _e478 = ang;
            th_1 = ((f32(_e474) * 2.3999631f) + _e478);
            let _e481 = th_1;
            let _e483 = th_1;
            let _e486 = r_1;
            let _e487 = filter_uv;
            o_1 = (vec2<f32>(cos(_e481), sin(_e483)) * (_e486 * _e487));
            let _e491 = uv_5;
            let _e492 = o_1;
            suv_1 = clamp((_e491 + _e492), vec2(0.0005f), vec2(0.9995f));
            let _e500 = lit;
            let _e501 = suv_1;
            let _e502 = layer_3;
            let _e503 = s_4;
            let _e507 = vec4<f32>(_e501.x, _e501.y, _e502, _e503.z);
            let _e512 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e507.xy, i32(_e507.z), _e507.w);
            lit = (_e500 + _e512);
        }
        continuing {
            let _e463 = i_3;
            i_3 = (_e463 + 1i);
        }
    }
    let _e514 = lit;
    let _e515 = inv_taps;
    return (_e514 * _e515);
}

fn decode_shadow_color() -> vec3<f32> {
    var bits: u32;

    let _e199 = frame;
    bits = bitcast<u32>(_e199.shadow_bias.w);
    let _e204 = bits;
    if ((_e204 >> 24u) != 63u) {
        return vec3(1f);
    }
    let _e211 = bits;
    let _e215 = bits;
    let _e221 = bits;
    return (vec3<f32>(f32((_e211 & 255u)), f32(((_e215 >> 8u) & 255u)), f32(((_e221 >> 16u) & 255u))) * 0.003921569f);
}

fn shadow_ambient_tint(occluded: f32) -> vec3<f32> {
    var occluded_1: f32;
    var sc: vec3<f32>;
    var luma: f32;
    var local_15: vec3<f32>;
    var chroma: vec3<f32>;
    var depth: f32;

    occluded_1 = occluded;
    let _e201 = occluded_1;
    if (_e201 <= 0.001f) {
        return vec3(1f);
    }
    let _e206 = decode_shadow_color();
    sc = _e206;
    let _e208 = sc;
    luma = dot(_e208, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e215 = luma;
    if (_e215 > 0.01f) {
        let _e218 = sc;
        let _e219 = luma;
        local_15 = clamp((_e218 / vec3(_e219)), vec3(0.65f), vec3(1.35f));
    } else {
        local_15 = vec3(1f);
    }
    let _e230 = local_15;
    chroma = _e230;
    let _e234 = luma;
    depth = mix(0.76f, 1f, clamp(_e234, 0f, 1f));
    let _e242 = chroma;
    let _e243 = depth;
    let _e245 = occluded_1;
    return mix(vec3(1f), (_e242 * _e243), vec3(clamp(_e245, 0f, 1f)));
}

fn select_sun_cascade(p_6: vec3<f32>, n: vec3<f32>, out_sc: ptr<function, vec4<f32>>, out_layer: ptr<function, f32>, out_c_scale: ptr<function, f32>, out_fade: ptr<function, f32>, out_use_pcss: ptr<function, bool>, out_sc2_: ptr<function, vec4<f32>>, out_layer2_: ptr<function, f32>, out_blend: ptr<function, f32>) -> bool {
    var p_7: vec3<f32>;
    var n_1: vec3<f32>;
    var three_c: bool;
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
    (*out_layer) = 0f;
    (*out_c_scale) = 1f;
    (*out_fade) = 0f;
    (*out_use_pcss) = true;
    (*out_sc2_) = vec4(0f);
    (*out_layer2_) = 0f;
    (*out_blend) = 0f;
    let _e221 = frame;
    if (_e221.shadow.x < 0.5f) {
        return false;
    }
    let _e227 = frame;
    three_c = (kThreeCascades && (_e227.shadow_mid_bias.y > 0.5f));
    let _e234 = n_1;
    nh = vec3<f32>(_e234);
    let _e237 = frame;
    let _e239 = p_7;
    let _e240 = nh;
    let _e241 = frame;
    let _e245 = (_e239 + (_e240 * _e241.shadow_bias.x));
    sn = (_e237.shadow_matrix * vec4<f32>(_e245.x, _e245.y, _e245.z, 1f));
    let _e253 = sn;
    let _e256 = sn;
    edge_n = max(abs(_e253.x), abs(_e256.y));
    let _e261 = edge_n;
    let _e264 = sn;
    let _e269 = sn;
    near_ok = (((_e261 < 1f) && (_e264.z > 0f)) && (_e269.z < 1f));
    let _e275 = three_c;
    if _e275 {
        {
            let _e276 = near_ok;
            if _e276 {
                {
                    let _e277 = sn;
                    (*out_sc) = _e277;
                    let _e278 = edge_n;
                    if (_e278 >= 0.8f) {
                        {
                            let _e281 = frame;
                            let _e283 = p_7;
                            let _e284 = nh;
                            let _e285 = frame;
                            let _e289 = (_e283 + (_e284 * _e285.shadow_mid_bias.x));
                            sm = (_e281.shadow_matrix_mid * vec4<f32>(_e289.x, _e289.y, _e289.z, 1f));
                            let _e297 = sm;
                            let _e300 = sm;
                            edge_m = max(abs(_e297.x), abs(_e300.y));
                            let _e305 = edge_m;
                            let _e308 = sm;
                            let _e313 = sm;
                            if (((_e305 < 1f) && (_e308.z > 0f)) && (_e313.z < 1f)) {
                                {
                                    let _e318 = sm;
                                    (*out_sc2_) = _e318;
                                    (*out_layer2_) = 1f;
                                    let _e322 = edge_n;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e322);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e325 = frame;
            let _e327 = p_7;
            let _e328 = nh;
            let _e329 = frame;
            let _e333 = (_e327 + (_e328 * _e329.shadow_mid_bias.x));
            sm_1 = (_e325.shadow_matrix_mid * vec4<f32>(_e333.x, _e333.y, _e333.z, 1f));
            let _e341 = sm_1;
            let _e344 = sm_1;
            edge_m_1 = max(abs(_e341.x), abs(_e344.y));
            let _e349 = edge_m_1;
            let _e352 = sm_1;
            let _e357 = sm_1;
            mid_ok = (((_e349 < 1f) && (_e352.z > 0f)) && (_e357.z < 1f));
            let _e363 = mid_ok;
            if _e363 {
                {
                    let _e364 = sm_1;
                    (*out_sc) = _e364;
                    (*out_layer) = 1f;
                    (*out_c_scale) = 0.35f;
                    let _e367 = edge_m_1;
                    if (_e367 >= 0.8f) {
                        {
                            let _e370 = frame;
                            let _e372 = p_7;
                            let _e373 = nh;
                            let _e374 = frame;
                            let _e378 = (_e372 + (_e373 * _e374.shadow_far_bias.x));
                            sf = (_e370.shadow_matrix_far * vec4<f32>(_e378.x, _e378.y, _e378.z, 1f));
                            let _e386 = sf;
                            let _e389 = sf;
                            edge_f = max(abs(_e386.x), abs(_e389.y));
                            let _e394 = edge_f;
                            let _e397 = sf;
                            let _e402 = sf;
                            if (((_e394 < 1f) && (_e397.z > 0f)) && (_e402.z < 1f)) {
                                {
                                    let _e407 = sf;
                                    (*out_sc2_) = _e407;
                                    (*out_layer2_) = 2f;
                                    let _e411 = edge_m_1;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e411);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e414 = frame;
            let _e416 = p_7;
            let _e417 = nh;
            let _e418 = frame;
            let _e422 = (_e416 + (_e417 * _e418.shadow_far_bias.x));
            sf_1 = (_e414.shadow_matrix_far * vec4<f32>(_e422.x, _e422.y, _e422.z, 1f));
            let _e430 = sf_1;
            let _e433 = sf_1;
            edge_f_1 = max(abs(_e430.x), abs(_e433.y));
            let _e438 = edge_f_1;
            let _e441 = sf_1;
            let _e446 = sf_1;
            if (((_e438 < 1f) && (_e441.z > 0f)) && (_e446.z < 1f)) {
                {
                    let _e451 = sf_1;
                    (*out_sc) = _e451;
                    (*out_layer) = 2f;
                    let _e455 = edge_f_1;
                    (*out_fade) = smoothstep(0.88f, 1f, _e455);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e460 = frame;
    if (_e460.shadow_far_bias.y > 0.5f) {
        {
            let _e465 = near_ok;
            if _e465 {
                {
                    let _e466 = sn;
                    (*out_sc) = _e466;
                    let _e467 = edge_n;
                    if (_e467 >= 0.78f) {
                        {
                            let _e470 = frame;
                            let _e472 = p_7;
                            let _e473 = nh;
                            let _e474 = frame;
                            let _e478 = (_e472 + (_e473 * _e474.shadow_far_bias.x));
                            sf_2 = (_e470.shadow_matrix_far * vec4<f32>(_e478.x, _e478.y, _e478.z, 1f));
                            let _e486 = sf_2;
                            let _e489 = sf_2;
                            edge_f_2 = max(abs(_e486.x), abs(_e489.y));
                            let _e494 = edge_f_2;
                            let _e497 = sf_2;
                            let _e502 = sf_2;
                            if (((_e494 < 1f) && (_e497.z > 0f)) && (_e502.z < 1f)) {
                                {
                                    let _e507 = sf_2;
                                    (*out_sc2_) = _e507;
                                    (*out_layer2_) = 1f;
                                    let _e511 = edge_n;
                                    (*out_blend) = smoothstep(0.78f, 0.98f, _e511);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e514 = frame;
            let _e516 = p_7;
            let _e517 = nh;
            let _e518 = frame;
            let _e522 = (_e516 + (_e517 * _e518.shadow_far_bias.x));
            sf_3 = (_e514.shadow_matrix_far * vec4<f32>(_e522.x, _e522.y, _e522.z, 1f));
            let _e530 = sf_3;
            let _e533 = sf_3;
            edge_f_3 = max(abs(_e530.x), abs(_e533.y));
            let _e538 = edge_f_3;
            let _e541 = sf_3;
            let _e546 = sf_3;
            if (((_e538 < 1f) && (_e541.z > 0f)) && (_e546.z < 1f)) {
                {
                    let _e551 = sf_3;
                    (*out_sc) = _e551;
                    (*out_layer) = 1f;
                    let _e555 = edge_f_3;
                    (*out_fade) = smoothstep(0.88f, 1f, _e555);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e560 = near_ok;
    if !(_e560) {
        return false;
    }
    let _e563 = sn;
    (*out_sc) = _e563;
    let _e566 = edge_n;
    (*out_fade) = smoothstep(0.8f, 1f, _e566);
    return true;
}

fn sun_shadow_fast_1tap(p_8: vec3<f32>, n_2: vec3<f32>) -> f32 {
    var p_9: vec3<f32>;
    var n_3: vec3<f32>;
    var nh_1: vec3<f32>;
    var sn_1: vec4<f32>;
    var edge_n_1: f32;
    var uvc_2: vec2<f32>;
    var lit_1: f32;
    var sf_4: vec4<f32>;
    var edge_f_4: f32;
    var uvc_3: vec2<f32>;
    var lit_2: f32;

    p_9 = p_8;
    n_3 = n_2;
    let _e203 = frame;
    if (_e203.shadow.x < 0.5f) {
        return 1f;
    }
    let _e209 = n_3;
    nh_1 = vec3<f32>(_e209);
    let _e212 = frame;
    let _e214 = p_9;
    let _e215 = nh_1;
    let _e216 = frame;
    let _e220 = (_e214 + (_e215 * _e216.shadow_bias.x));
    sn_1 = (_e212.shadow_matrix * vec4<f32>(_e220.x, _e220.y, _e220.z, 1f));
    let _e228 = sn_1;
    let _e231 = sn_1;
    edge_n_1 = max(abs(_e228.x), abs(_e231.y));
    let _e236 = edge_n_1;
    let _e239 = sn_1;
    let _e244 = sn_1;
    if (((_e236 < 1f) && (_e239.z > 0f)) && (_e244.z < 1f)) {
        {
            let _e249 = sn_1;
            uvc_2 = clamp(((_e249.xy * 0.5f) + vec2(0.5f)), vec2(0.0005f), vec2(0.9995f));
            let _e262 = uvc_2;
            let _e264 = sn_1;
            let _e268 = vec4<f32>(_e262.x, _e262.y, 0f, _e264.z);
            let _e273 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e268.xy, i32(_e268.z), _e268.w);
            lit_1 = _e273;
            let _e275 = frame;
            if (_e275.shadow_far_bias.y <= 0.5f) {
                {
                    let _e280 = lit_1;
                    let _e284 = edge_n_1;
                    lit_1 = mix(_e280, 1f, smoothstep(0.8f, 1f, _e284));
                }
            }
            let _e287 = lit_1;
            return _e287;
        }
    }
    let _e288 = frame;
    if (_e288.shadow_far_bias.y > 0.5f) {
        {
            let _e293 = frame;
            let _e295 = p_9;
            let _e296 = nh_1;
            let _e297 = frame;
            let _e301 = (_e295 + (_e296 * _e297.shadow_far_bias.x));
            sf_4 = (_e293.shadow_matrix_far * vec4<f32>(_e301.x, _e301.y, _e301.z, 1f));
            let _e309 = sf_4;
            let _e312 = sf_4;
            edge_f_4 = max(abs(_e309.x), abs(_e312.y));
            let _e317 = edge_f_4;
            let _e320 = sf_4;
            let _e325 = sf_4;
            if (((_e317 < 1f) && (_e320.z > 0f)) && (_e325.z < 1f)) {
                {
                    let _e330 = sf_4;
                    uvc_3 = clamp(((_e330.xy * 0.5f) + vec2(0.5f)), vec2(0.0005f), vec2(0.9995f));
                    let _e343 = uvc_3;
                    let _e345 = sf_4;
                    let _e349 = vec4<f32>(_e343.x, _e343.y, 1f, _e345.z);
                    let _e354 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e349.xy, i32(_e349.z), _e349.w);
                    lit_2 = _e354;
                    let _e356 = lit_2;
                    let _e360 = edge_f_4;
                    return mix(_e356, 1f, smoothstep(0.88f, 1f, _e360));
                }
            }
        }
    }
    return 1f;
}

fn sun_shadow(p_10: vec3<f32>, n_4: vec3<f32>, allow_pcss: bool, fast_1tap: bool) -> f32 {
    var p_11: vec3<f32>;
    var n_5: vec3<f32>;
    var allow_pcss_1: bool;
    var fast_1tap_1: bool;
    var sc_1: vec4<f32>;
    var sc2_: vec4<f32>;
    var layer_4: f32;
    var layer2_: f32;
    var c_scale: f32;
    var fade_out: f32;
    var blend: f32;
    var use_pcss: bool;
    var local_16: f32;
    var pcss_mode_2: f32;
    var lit_3: f32;

    p_11 = p_10;
    n_5 = n_4;
    allow_pcss_1 = allow_pcss;
    fast_1tap_1 = fast_1tap;
    let _e207 = fast_1tap_1;
    if ((kMobileFast && _e207) && !(kThreeCascades)) {
        let _e211 = p_11;
        let _e212 = n_5;
        let _e213 = sun_shadow_fast_1tap(_e211, _e212);
        return _e213;
    }
    let _e222 = p_11;
    let _e223 = n_5;
    let _e240 = select_sun_cascade(_e222, _e223, (&sc_1), (&layer_4), (&c_scale), (&fade_out), (&use_pcss), (&sc2_), (&layer2_), (&blend));
    if !(_e240) {
        return 1f;
    }
    let _e243 = allow_pcss_1;
    let _e244 = use_pcss;
    if (_e243 && _e244) {
        let _e246 = frame;
        local_16 = _e246.shadow_mid_bias.z;
    } else {
        local_16 = 0f;
    }
    let _e251 = local_16;
    pcss_mode_2 = _e251;
    let _e253 = sc_1;
    let _e254 = layer_4;
    let _e255 = pcss_mode_2;
    let _e256 = c_scale;
    let _e257 = fast_1tap_1;
    let _e258 = use_pcss;
    let _e261 = sample_cascade_pcss(_e253, _e254, _e255, _e256, (_e257 || !(_e258)));
    lit_3 = _e261;
    let _e263 = fast_1tap_1;
    let _e265 = blend;
    if (!(_e263) && (_e265 > 0.001f)) {
        {
            let _e269 = lit_3;
            let _e270 = sc2_;
            let _e271 = layer2_;
            let _e273 = sample_cascade_pcf(_e270, _e271, true);
            let _e274 = blend;
            lit_3 = mix(_e269, _e273, _e274);
        }
    }
    let _e276 = lit_3;
    let _e278 = fade_out;
    return clamp(mix(_e276, 1f, _e278), 0f, 1f);
}

fn sun_shadow_pcf(p_12: vec3<f32>, n_6: vec3<f32>) -> f32 {
    var p_13: vec3<f32>;
    var n_7: vec3<f32>;
    var sc_2: vec4<f32>;
    var sc2_1: vec4<f32>;
    var layer_5: f32;
    var layer2_1: f32;
    var c_scale_1: f32;
    var fade_out_1: f32;
    var blend_1: f32;
    var use_pcss_1: bool;
    var lit_4: f32;

    p_13 = p_12;
    n_7 = n_6;
    let _e211 = p_13;
    let _e212 = n_7;
    let _e229 = select_sun_cascade(_e211, _e212, (&sc_2), (&layer_5), (&c_scale_1), (&fade_out_1), (&use_pcss_1), (&sc2_1), (&layer2_1), (&blend_1));
    if !(_e229) {
        return 1f;
    }
    let _e232 = sc_2;
    let _e233 = layer_5;
    let _e234 = use_pcss_1;
    let _e236 = sample_cascade_pcf(_e232, _e233, !(_e234));
    lit_4 = _e236;
    let _e238 = blend_1;
    if (_e238 > 0.001f) {
        {
            let _e241 = lit_4;
            let _e242 = sc2_1;
            let _e243 = layer2_1;
            let _e245 = sample_cascade_pcf(_e242, _e243, true);
            let _e246 = blend_1;
            lit_4 = mix(_e241, _e245, _e246);
        }
    }
    let _e248 = lit_4;
    let _e250 = fade_out_1;
    return clamp(mix(_e248, 1f, _e250), 0f, 1f);
}

fn perturb_normal_dxy_dp_duv(n_8: vec3<f32>, dp1_: vec3<f32>, dp2_: vec3<f32>, duv1_: vec2<f32>, duv2_: vec2<f32>, dxy: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var dp1_1: vec3<f32>;
    var dp2_1: vec3<f32>;
    var duv1_1: vec2<f32>;
    var duv2_1: vec2<f32>;
    var dxy_1: vec2<f32>;
    var dxy_h: vec2<f32>;
    var nz: f32;
    var nh_2: vec3<f32>;
    var dp2perp: vec3<f32>;
    var dp1perp: vec3<f32>;
    var T: vec3<f32>;
    var B: vec3<f32>;
    var invmax: f32;
    var sx: f32;
    var sy: f32;
    var r_2: vec3<f32>;
    var rl2_: f32;
    var local_17: vec3<f32>;

    n_9 = n_8;
    dp1_1 = dp1_;
    dp2_1 = dp2_;
    duv1_1 = duv1_;
    duv2_1 = duv2_;
    dxy_1 = dxy;
    let _e211 = dxy_1;
    dxy_h = vec2<f32>(_e211);
    let _e215 = dxy_h;
    let _e216 = dxy_h;
    nz = sqrt(max((1f - dot(_e215, _e216)), 0.01f));
    let _e223 = n_9;
    nh_2 = vec3<f32>(_e223);
    let _e226 = dp2_1;
    let _e227 = nh_2;
    dp2perp = cross(_e226, _e227);
    let _e230 = nh_2;
    let _e231 = dp1_1;
    dp1perp = cross(_e230, _e231);
    let _e234 = dp2perp;
    let _e235 = duv1_1;
    let _e238 = dp1perp;
    let _e239 = duv2_1;
    T = ((_e234 * _e235.x) + (_e238 * _e239.x));
    let _e244 = dp2perp;
    let _e245 = duv1_1;
    let _e248 = dp1perp;
    let _e249 = duv2_1;
    B = ((_e244 * _e245.y) + (_e248 * _e249.y));
    let _e254 = T;
    let _e255 = T;
    let _e257 = B;
    let _e258 = B;
    invmax = inverseSqrt((max(dot(_e254, _e255), dot(_e257, _e258)) + 0.00000001f));
    let _e265 = invmax;
    if (_e265 > 1000f) {
        let _e268 = n_9;
        return _e268;
    }
    let _e269 = dxy_h;
    let _e271 = invmax;
    sx = (_e269.x * _e271);
    let _e274 = dxy_h;
    let _e276 = invmax;
    sy = (_e274.y * _e276);
    let _e279 = T;
    let _e280 = sx;
    let _e282 = B;
    let _e283 = sy;
    let _e286 = nh_2;
    let _e287 = nz;
    r_2 = (((_e279 * _e280) + (_e282 * _e283)) + (_e286 * _e287));
    let _e291 = r_2;
    let _e292 = r_2;
    rl2_ = dot(_e291, _e292);
    let _e295 = rl2_;
    let _e298 = rl2_;
    if ((_e295 > 0.000001f) && (_e298 < 1000000000000f)) {
        let _e302 = r_2;
        let _e303 = rl2_;
        local_17 = vec3<f32>((_e302 * inverseSqrt(_e303)));
    } else {
        let _e307 = n_9;
        local_17 = _e307;
    }
    let _e309 = local_17;
    return _e309;
}

fn perturb_normal_dxy_dp(n_10: vec3<f32>, dp1_2: vec3<f32>, dp2_2: vec3<f32>, uv_6: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var dp1_3: vec3<f32>;
    var dp2_3: vec3<f32>;
    var uv_7: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_11 = n_10;
    dp1_3 = dp1_2;
    dp2_3 = dp2_2;
    uv_7 = uv_6;
    dxy_3 = dxy_2;
    let _e209 = n_11;
    let _e210 = dp1_3;
    let _e211 = dp2_3;
    let _e212 = uv_7;
    let _e213 = dpdx(_e212);
    let _e214 = uv_7;
    let _e215 = dpdy(_e214);
    let _e216 = dxy_3;
    let _e217 = perturb_normal_dxy_dp_duv(_e209, _e210, _e211, _e213, _e215, _e216);
    return _e217;
}

fn perturb_normal_dxy(n_12: vec3<f32>, pos: vec3<f32>, uv_8: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_13: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_9: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_13 = n_12;
    pos_1 = pos;
    uv_9 = uv_8;
    dxy_5 = dxy_4;
    let _e207 = n_13;
    let _e208 = pos_1;
    let _e209 = dpdx(_e208);
    let _e210 = pos_1;
    let _e211 = dpdy(_e210);
    let _e212 = uv_9;
    let _e213 = dxy_5;
    let _e214 = perturb_normal_dxy_dp(_e207, _e209, _e211, _e212, _e213);
    return _e214;
}

fn perturb_normal(n_14: vec3<f32>, pos_2: vec3<f32>, uv_10: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_15: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_11: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_15 = n_14;
    pos_3 = pos_2;
    uv_11 = uv_10;
    nm_xy_1 = nm_xy;
    let _e207 = n_15;
    let _e208 = pos_3;
    let _e209 = uv_11;
    let _e210 = nm_xy_1;
    let _e216 = perturb_normal_dxy(_e207, _e208, _e209, ((_e210 * 2f) - vec2(1f)));
    return _e216;
}

fn render_to_game_dir(d_5: vec3<f32>) -> vec3<f32> {
    var d_6: vec3<f32>;

    d_6 = d_5;
    let _e201 = d_6;
    let _e202 = frame;
    let _e206 = d_6;
    let _e207 = frame;
    let _e211 = d_6;
    let _e212 = frame;
    return normalize(vec3<f32>(dot(_e201, _e202.env_basis_x.xyz), dot(_e206, _e207.env_basis_y.xyz), dot(_e211, _e212.env_basis_z.xyz)));
}

fn hex_hash22_(p_14: vec2<f32>) -> vec2<f32> {
    var p_15: vec2<f32>;
    var p3_: vec3<f32>;

    p_15 = p_14;
    let _e201 = p_15;
    p3_ = fract((vec3<f32>(_e201.xyx) * vec3<f32>(0.1031f, 0.103f, 0.0973f)));
    let _e211 = p3_;
    let _e212 = p3_;
    let _e213 = p3_;
    p3_ = (_e211 + vec3(dot(_e212, (_e213.yzx + vec3(33.33f)))));
    let _e221 = p3_;
    let _e223 = p3_;
    let _e226 = p3_;
    return fract(((_e221.xx + _e223.yz) * _e226.zy));
}

fn hex_rot_v(cs: vec2<f32>, v_1: vec2<f32>) -> vec2<f32> {
    var cs_1: vec2<f32>;
    var v_2: vec2<f32>;

    cs_1 = cs;
    v_2 = v_1;
    let _e203 = cs_1;
    let _e205 = v_2;
    let _e208 = cs_1;
    let _e210 = v_2;
    let _e214 = cs_1;
    let _e217 = v_2;
    let _e220 = cs_1;
    let _e222 = v_2;
    return vec2<f32>(((_e203.x * _e205.x) + (_e208.y * _e210.y)), ((-(_e214.y) * _e217.x) + (_e220.x * _e222.y)));
}

fn hex_rot_t(cs_2: vec2<f32>, v_3: vec2<f32>) -> vec2<f32> {
    var cs_3: vec2<f32>;
    var v_4: vec2<f32>;

    cs_3 = cs_2;
    v_4 = v_3;
    let _e203 = cs_3;
    let _e205 = v_4;
    let _e208 = cs_3;
    let _e210 = v_4;
    let _e214 = cs_3;
    let _e216 = v_4;
    let _e219 = cs_3;
    let _e221 = v_4;
    return vec2<f32>(((_e203.x * _e205.x) - (_e208.y * _e210.y)), ((_e214.y * _e216.x) + (_e219.x * _e221.y)));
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
    var s_5: HexTileSample;

    uv_13 = uv_12;
    let _e204 = uv_13;
    let _e205 = kScale;
    st = (_e204 * _e205);
    let _e217 = to_grid;
    let _e218 = st;
    g = (_e217 * _e218);
    let _e221 = g;
    gi = floor(_e221);
    let _e224 = g;
    gf = fract(_e224);
    let _e233 = gf;
    let _e235 = gf;
    if (_e233.x > _e235.y) {
        {
            let _e238 = gi;
            v1_ = _e238;
            let _e239 = gi;
            v2_ = (_e239 + vec2<f32>(1f, 0f));
            let _e244 = gi;
            v3_ = (_e244 + vec2<f32>(1f, 1f));
            let _e250 = gf;
            w1_ = f32((1f - _e250.x));
            let _e254 = gf;
            let _e256 = gf;
            w2_ = f32((_e254.x - _e256.y));
            let _e260 = gf;
            w3_ = f32(_e260.y);
        }
    } else {
        {
            let _e263 = gi;
            v1_ = _e263;
            let _e264 = gi;
            v2_ = (_e264 + vec2<f32>(0f, 1f));
            let _e269 = gi;
            v3_ = (_e269 + vec2<f32>(1f, 1f));
            let _e275 = gf;
            w1_ = f32((1f - _e275.y));
            let _e279 = gf;
            let _e281 = gf;
            w2_ = f32((_e279.y - _e281.x));
            let _e285 = gf;
            w3_ = f32(_e285.x);
        }
    }
    let _e288 = v1_;
    let _e289 = hex_hash22_(_e288);
    h1_ = _e289;
    let _e291 = v2_;
    let _e292 = hex_hash22_(_e291);
    h2_ = _e292;
    let _e294 = v3_;
    let _e295 = hex_hash22_(_e294);
    h3_ = _e295;
    let _e297 = h1_;
    a1_ = (_e297.x * 6.2831855f);
    let _e302 = h2_;
    a2_ = (_e302.x * 6.2831855f);
    let _e307 = h3_;
    a3_ = (_e307.x * 6.2831855f);
    let _e314 = a1_;
    let _e316 = a1_;
    s_5.cs1_ = vec2<f32>(cos(_e314), sin(_e316));
    let _e320 = a2_;
    let _e322 = a2_;
    s_5.cs2_ = vec2<f32>(cos(_e320), sin(_e322));
    let _e326 = a3_;
    let _e328 = a3_;
    s_5.cs3_ = vec2<f32>(cos(_e326), sin(_e328));
    let _e332 = s_5;
    let _e334 = uv_13;
    let _e335 = hex_rot_v(_e332.cs1_, _e334);
    let _e336 = h1_;
    s_5.uv1_ = (_e335 + _e336);
    let _e339 = s_5;
    let _e341 = uv_13;
    let _e342 = hex_rot_v(_e339.cs2_, _e341);
    let _e343 = h2_;
    s_5.uv2_ = (_e342 + _e343);
    let _e346 = s_5;
    let _e348 = uv_13;
    let _e349 = hex_rot_v(_e346.cs3_, _e348);
    let _e350 = h3_;
    s_5.uv3_ = (_e349 + _e350);
    let _e352 = w1_;
    let _e353 = w2_;
    let _e354 = w3_;
    (*base_w) = pow(max(vec3<f32>(_e352, _e353, _e354), vec3(0f)), vec3(5f));
    let _e362 = s_5;
    return _e362;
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
    let _e207 = c1_1;
    let _e214 = c2_1;
    let _e221 = c3_1;
    lum = vec3<f32>(dot(_e207.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e214.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e221.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)));
    let _e230 = base_w_2;
    let _e231 = lum;
    w = (_e230 * exp2((_e231 * 0.5f)));
    let _e237 = w;
    let _e238 = w;
    let _e240 = w;
    let _e243 = w;
    return (_e237 / vec3(max(((_e238.x + _e240.y) + _e243.z), 0.00001f)));
}

fn water_overlay(base_v: vec2<f32>, blend_v: vec2<f32>) -> vec2<f32> {
    var base_v_1: vec2<f32>;
    var blend_v_1: vec2<f32>;

    base_v_1 = base_v;
    blend_v_1 = blend_v;
    let _e204 = base_v_1;
    let _e206 = blend_v_1;
    let _e213 = base_v_1;
    let _e218 = blend_v_1;
    let _e224 = base_v_1;
    return mix(((2f * _e204) * _e206), (vec2(1f) - ((2f * (vec2(1f) - _e213)) * (vec2(1f) - _e218))), step(vec2(0.5f), _e224));
}

fn main_1() {
    var blend_2: u32;
    var flags: u32;
    var need_quad_uv_deriv: bool;
    var need_quad_pos_deriv: bool;
    var local_18: vec3<f32>;
    var dp1_quad: vec3<f32>;
    var local_19: vec3<f32>;
    var dp2_quad: vec3<f32>;
    var local_20: vec2<f32>;
    var uv0_dx_quad: vec2<f32>;
    var local_21: vec2<f32>;
    var uv0_dy_quad: vec2<f32>;
    var early_cutout_t: vec4<f32> = vec4(1f);
    var early_a2c_alpha: f32 = 1f;
    var have_early_cutout: bool = false;
    var local_22: f32;
    var a_fw_e: f32;
    var local_23: f32;
    var swap: f32;
    var has_swap_dither: bool;
    var has_lod_dither: bool = false;
    var door: f32;
    var local_24: bool;
    var s_6: f32;
    var e_4: f32;
    var local_25: bool;
    var bb_up: vec3<f32>;
    var bb_sun: vec3<f32>;
    var bb_to_eye: vec3<f32>;
    var bb_eye_dist: f32;
    var bb_view: vec3<f32>;
    var local_26: vec3<f32>;
    var bb_n: vec3<f32>;
    var local_27: vec3<f32>;
    var bb_sun_col: vec3<f32>;
    var local_28: vec3<f32>;
    var bb_sky_col: vec3<f32>;
    var local_29: vec3<f32>;
    var bb_gnd_col: vec3<f32>;
    var local_30: f32;
    var bb_sh_scale: f32;
    var bb_albedo: vec3<f32>;
    var bb_ndl: f32;
    var bb_raw_sh: f32 = 1f;
    var bb_sv: f32;
    var bb_shade: f32;
    var bb_hemi: vec3<f32>;
    var bb_col: vec3<f32>;
    var bb_sss_vis: f32;
    var bb_bsd: f32;
    var bb_bs: f32;
    var bb_rw: f32;
    var cov_up: vec3<f32>;
    var cov_sun: vec3<f32>;
    var cov_to_eye: vec3<f32>;
    var cov_eye_dist: f32;
    var cov_view: vec3<f32>;
    var local_31: vec3<f32>;
    var cov_n: vec3<f32>;
    var local_32: vec4<f32>;
    var local_33: vec4<f32>;
    var cov_t: vec4<f32>;
    var cvc: vec3<f32>;
    var local_34: f32;
    var cov_ao: f32;
    var local_35: vec3<f32>;
    var cov_sun_col: vec3<f32>;
    var local_36: vec3<f32>;
    var cov_sky_col: vec3<f32>;
    var local_37: vec3<f32>;
    var cov_gnd_col: vec3<f32>;
    var local_38: f32;
    var cov_sh_scale: f32;
    var cov_ndl: f32;
    var cov_raw_sh: f32 = 1f;
    var cov_shade: f32;
    var cov_is_prop: bool;
    var local_39: vec3<f32>;
    var cov_hemi: vec3<f32>;
    var cov_col: vec3<f32>;
    var cov_sss_vis: f32;
    var cbsd: f32;
    var cbs: f32;
    var crw: f32;
    var chl_count: i32;
    var chl_night: f32;
    var chl_sum: vec3<f32> = vec3(0f);
    var i_4: i32 = 0i;
    var origin: vec3<f32>;
    var range: f32;
    var to_p: vec3<f32>;
    var d2_: f32;
    var c_11: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pat: f32;
    var dist: f32;
    var att: f32;
    var nl_hl: f32;
    var facing: f32;
    var em_f: f32;
    var em_g: f32;
    var em_uv: vec2<f32>;
    var local_40: vec3<f32>;
    var em: vec3<f32>;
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
    var local_41: f32;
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
    var a_3: f32;
    var local_42: vec3<f32>;
    var encoded: vec3<f32>;
    var c_12: vec3<f32>;
    var encoded_1: vec3<f32>;
    var a_4: f32;
    var up_10: vec3<f32>;
    var sun_8: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var fn_: vec3<f32>;
    var local_43: vec3<f32>;
    var local_44: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_45: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_46: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_47: f32;
    var shadow_scale: f32;
    var t_sec: f32;
    var wp: vec2<f32>;
    var t_x: vec3<f32>;
    var t_z: vec3<f32>;
    var t_proj: vec3<f32>;
    var local_48: vec3<f32>;
    var t_hat: vec3<f32>;
    var b_hat: vec3<f32>;
    var has_authored_flow_uv: bool;
    var nw: vec3<f32>;
    var wuv_a: vec2<f32>;
    var wuv_b: vec2<f32>;
    var na: vec2<f32>;
    var local_49: vec2<f32>;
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
    var local_50: vec3<f32>;
    var refl: vec3<f32>;
    var amb_w: vec3<f32>;
    var e_lit: vec3<f32>;
    var c_body: vec3<f32>;
    var c_base: vec3<f32>;
    var sun_above: f32;
    var h_w: vec3<f32>;
    var nh_3: f32;
    var local_51: f32;
    var shade_w: f32;
    var spec_col: vec3<f32>;
    var w_col: vec3<f32>;
    var local_52: i32;
    var hl_cap_w: i32;
    var hl_count_w: i32;
    var hl_night_w: f32;
    var local_53: f32;
    var hl_w_sum: vec3<f32> = vec3(0f);
    var i_5: i32 = 0i;
    var origin_1: vec3<f32>;
    var range_1: f32;
    var to_p_1: vec3<f32>;
    var d2_1: f32;
    var bdir: vec3<f32>;
    var c_13: vec4<f32>;
    var buv_1: vec2<f32>;
    var ck_1: vec4<f32>;
    var pattern: f32;
    var dist_1: f32;
    var att_1: f32;
    var edge: f32;
    var l_w: vec3<f32>;
    var nl_hl_1: f32;
    var facing_1: f32;
    var h_hl: vec3<f32>;
    var spec_hl: f32;
    var beam_c: vec3<f32>;
    var w_enc: vec3<f32>;
    var is_fallback_water: bool;
    var local_54: f32;
    var base_opac: f32;
    var wa: f32;
    var local_55: vec4<f32>;
    var t_1: vec4<f32>;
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
    var local_56: vec4<f32>;
    var uv_b: vec2<f32>;
    var b_2: vec4<f32>;
    var uv_b_dx: vec2<f32>;
    var uv_b_dy: vec2<f32>;
    var _bw_1: vec3<f32>;
    var _c1_1: vec4<f32>;
    var _c2_1: vec4<f32>;
    var _c3_1: vec4<f32>;
    var sp: vec4<f32>;
    var tc: vec2<f32>;
    var uv_c: vec2<f32>;
    var c_14: vec4<f32>;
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
    var c_15: vec4<f32>;
    var raw_c: f32;
    var edge_mask_c: f32;
    var local_57: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var vc: vec3<f32>;
    var local_58: vec3<f32>;
    var vc_1: vec3<f32>;
    var local_59: vec3<f32>;
    var add_col: vec4<f32>;
    var t_sec_1: f32;
    var base_uv: vec2<f32>;
    var f1_: vec4<f32>;
    var f2_: vec4<f32>;
    var op: vec4<f32>;
    var local_60: f32;
    var sun_above_a: f32;
    var foam_lit: vec3<f32>;
    var add_lin: vec3<f32>;
    var a_fw: f32;
    var local_61: f32;
    var n_16: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_62: f32;
    var local_63: f32;
    var local_64: f32;
    var nm_near: f32;
    var local_65: f32;
    var local_66: f32;
    var local_67: f32;
    var nm_far: f32;
    var fade_nm: f32;
    var hex_global_nm: bool;
    var nm_uv: vec2<f32>;
    var nm_dp1_: vec3<f32>;
    var nm_dp2_: vec3<f32>;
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
    var np_h0_: vec3<f32>;
    var np_h1_: vec3<f32>;
    var np_m: vec3<f32>;
    var np_l2_: f32;
    var local_68: vec3<f32>;
    var n_h0_: vec3<f32>;
    var n_h1_: vec3<f32>;
    var n_m: vec3<f32>;
    var n_l2_: f32;
    var local_69: vec3<f32>;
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
    var local_70: vec3<f32>;
    var s_val: f32;
    var local_71: f32;
    var shade: f32;
    var local_72: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_73: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_74: f32;
    var vcol_a_dark: f32;
    var albedo_shaded: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var is_tree_foliage: bool;
    var is_foliage_sss: bool;
    var sun_elev_fol: f32;
    var sss_vis: f32;
    var bs_d: f32;
    var back_scatter: f32;
    var rim_wrap: f32;
    var local_75: f32;
    var sss_gain: f32;
    var fol_sss: vec3<f32>;
    var surf_gloss: f32 = 0f;
    var road_layer_spec: f32 = 0f;
    var road_layer_gloss: f32 = 1f;
    var is_road_pix: bool;
    var inv_b: f32;
    var rb_ratio: f32;
    var gb_ratio: f32;
    var rg_ratio: f32;
    var ochre_mask: f32;
    var local_76: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_77: f32;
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
    var local_78: vec3<f32>;
    var env_refl: vec3<f32>;
    var up_fac: f32;
    var bounce_floor: vec3<f32>;
    var omv_r: f32;
    var fres_refl: f32;
    var satin_sheen: vec3<f32>;
    var n_hp: vec3<f32>;
    var v_hp: vec3<f32>;
    var s_hp: vec3<f32>;
    var h_v: vec3<f32>;
    var nv_s: f32;
    var omv_s: f32;
    var omv_s2_: f32;
    var road_spec_scale: f32 = 0.6f;
    var road_gloss: f32 = 24f;
    var rp: vec2<f32>;
    var local_79: f32;
    var aa_gloss_cap: f32;
    var eff_gloss: f32;
    var local_80: f32;
    var fres_r: f32;
    var nh_r: f32;
    var nh_r2_: f32;
    var road_sun_vis: f32;
    var local_81: f32;
    var broad_spec: f32;
    var spec_r: f32;
    var local_82: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_83: i32;
    var local_84: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_85: f32;
    var hl_max_dist: f32;
    var local_86: f32;
    var hl_sum: vec3<f32> = vec3(0f);
    var i_6: i32 = 0i;
    var origin_2: vec3<f32>;
    var range_2: f32;
    var to_p_2: vec3<f32>;
    var d2_2: f32;
    var bdir_1: vec3<f32>;
    var fwd_dot: f32;
    var c_16: vec4<f32>;
    var buv_2: vec2<f32>;
    var ck_2: vec4<f32>;
    var pattern_1: f32;
    var dist_2: f32;
    var att_2: f32;
    var edge_1: f32;
    var nl_hl_2: f32;
    var facing_2: f32;
    var local_87: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_88: f32;
    var w_spec_pow: f32;
    var local_89: f32;
    var local_90: f32;
    var local_91: f32;
    var w_spec_gain: f32;
    var i_7: i32 = 0i;
    var lpos: vec3<f32>;
    var radius: f32;
    var to_l: vec3<f32>;
    var d2_3: f32;
    var r2_: f32;
    var dist_3: f32;
    var L: vec3<f32>;
    var ndl_l: f32;
    var ratio: f32;
    var win: f32;
    var att_3: f32;
    var lcol: vec3<f32>;
    var H_l: vec3<f32>;
    var nh_l: f32;
    var spec_s: f32;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv_1: vec2<f32>;
    var local_92: vec3<f32>;
    var em_1: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_93: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_94: f32;
    var mask_val: f32;
    var local_95: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var local_96: f32;
    var encoded_2: vec3<f32>;

    let _e199 = draw;
    blend_2 = u32((_e199.params.x + 0.5f));
    let _e206 = draw;
    flags = u32(round(_e206.params.y));
    let _e220 = flags;
    need_quad_uv_deriv = (((kWorldPassMode != 4i) && !((kMobileFast && (kWorldPassMode == 2i)))) && (!(kMobileFast) || ((_e220 & 561152u) != 0u)));
    let _e240 = flags;
    need_quad_pos_deriv = (((kWorldPassMode != 4i) && !((kMobileFast && (kWorldPassMode == 2i)))) && (!(kMobileFast) || ((_e240 & kFlagNormalMap) != 0u)));
    let _e247 = need_quad_pos_deriv;
    if _e247 {
        let _e248 = v_position_1;
        let _e249 = dpdx(_e248);
        local_18 = _e249;
    } else {
        local_18 = vec3(0f);
    }
    let _e253 = local_18;
    dp1_quad = _e253;
    let _e255 = need_quad_pos_deriv;
    if _e255 {
        let _e256 = v_position_1;
        let _e257 = dpdy(_e256);
        local_19 = _e257;
    } else {
        local_19 = vec3(0f);
    }
    let _e261 = local_19;
    dp2_quad = _e261;
    let _e263 = need_quad_uv_deriv;
    if _e263 {
        let _e264 = v_uv0_1;
        let _e265 = dpdx(_e264);
        local_20 = _e265;
    } else {
        local_20 = vec2(0f);
    }
    let _e269 = local_20;
    uv0_dx_quad = _e269;
    let _e271 = need_quad_uv_deriv;
    if _e271 {
        let _e272 = v_uv0_1;
        let _e273 = dpdy(_e272);
        local_21 = _e273;
    } else {
        local_21 = vec2(0f);
    }
    let _e277 = local_21;
    uv0_dy_quad = _e277;
    let _e287 = flags;
    if ((((kWorldPassMode != 2i) && (kWorldPassMode != 4i)) && (kWorldPassMode != 5i)) && ((_e287 & kFlagSky) != 0u)) {
        {
            let _e292 = v_position_1;
            let _e294 = draw;
            let _e298 = draw;
            let _e302 = sky_colour(normalize(_e292), normalize(_e294.up.xyz), normalize(_e298.sun.xyz));
            let _e303 = sky_grade(_e302);
            let _e304 = out_rgb(_e303);
            out_color = vec4<f32>(_e304.x, _e304.y, _e304.z, 1f);
            return;
        }
    } else {
        {
            let _e322 = flags;
            let _e327 = blend_2;
            if ((((kWorldPassMode == 2i) || (kWorldPassMode == 4i)) && ((_e322 & kFlagTextured) != 0u)) && (_e327 == kCoverage)) {
                {
                    let _e330 = v_uv0_1;
                    let _e331 = draw;
                    let _e335 = textureSample(albedo_tex, albedo_smp, (_e330 * _e331.tint.xy));
                    early_cutout_t = _e335;
                    if kMobileFast {
                        {
                            let _e336 = early_cutout_t;
                            if (_e336.w >= 0.85f) {
                                local_22 = 1f;
                            } else {
                                let _e341 = early_cutout_t;
                                local_22 = clamp(((_e341.w - 0.36f) * 8f), 0f, 1f);
                            }
                            let _e351 = local_22;
                            early_a2c_alpha = _e351;
                        }
                    } else {
                        {
                            let _e352 = early_cutout_t;
                            let _e354 = fwidth(_e352.w);
                            a_fw_e = clamp(max(_e354, 0.0001f), 0.015f, 0.16f);
                            let _e361 = early_cutout_t;
                            if (_e361.w >= 0.85f) {
                                local_23 = 1f;
                            } else {
                                let _e366 = early_cutout_t;
                                let _e370 = a_fw_e;
                                local_23 = clamp((((_e366.w - 0.42f) / _e370) + 0.5f), 0f, 1f);
                            }
                            let _e378 = local_23;
                            early_a2c_alpha = _e378;
                        }
                    }
                    let _e379 = flags;
                    let _e383 = early_cutout_t;
                    let _e388 = early_a2c_alpha;
                    if ((((_e379 & kFlagAlphaTest) != 0u) && (_e383.w < 0.42f)) || (_e388 <= 0.004f)) {
                        discard;
                    }
                    have_early_cutout = true;
                }
            }
            let _e393 = draw;
            swap = _e393.sun.w;
            let _e397 = swap;
            let _e400 = swap;
            has_swap_dither = ((_e397 < 1.5f) || (_e400 > 2.5f));
            let _e407 = frame;
            if (_e407.world_fade.y > 0f) {
                {
                    let _e412 = flags;
                    if ((_e412 & kFlagBillboard) != 0u) {
                        {
                            let _e416 = v_fade_1;
                            let _e420 = v_fade_1;
                            has_lod_dither = ((_e416.x < 0.999f) || (_e420.y > 0.001f));
                        }
                    } else {
                        if (kWorldPassMode != 4i) {
                            {
                                let _e427 = flags;
                                if ((_e427 & kFlagLodNear) != 0u) {
                                    {
                                        let _e431 = v_fade_1;
                                        has_lod_dither = (_e431.x > 0.001f);
                                    }
                                } else {
                                    let _e435 = flags;
                                    if ((_e435 & kFlagLodFar) != 0u) {
                                        {
                                            let _e439 = v_fade_1;
                                            let _e443 = v_fade_1;
                                            has_lod_dither = ((_e439.y > 0.001f) || (_e443.x < 0.999f));
                                        }
                                    } else {
                                        let _e448 = flags;
                                        if ((_e448 & kFlagLodOne) != 0u) {
                                            {
                                                let _e452 = v_fade_1;
                                                has_lod_dither = (_e452.y > 0.001f);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e456 = has_swap_dither;
            let _e457 = has_lod_dither;
            if (_e456 || _e457) {
                {
                    let _e459 = dither_threshold();
                    door = _e459;
                    let _e461 = swap;
                    if (_e461 < 1.5f) {
                        let _e464 = door;
                        let _e465 = swap;
                        local_24 = (_e464 >= _e465);
                    } else {
                        let _e467 = swap;
                        let _e470 = door;
                        let _e471 = swap;
                        local_24 = ((_e467 > 2.5f) && (_e470 < (_e471 - 3f)));
                    }
                    let _e477 = local_24;
                    if _e477 {
                        discard;
                    }
                    let _e478 = flags;
                    let _e482 = frame;
                    if (((_e478 & kFlagBillboard) != 0u) && (_e482.world_fade.y > 0f)) {
                        {
                            let _e488 = door;
                            let _e489 = v_fade_1;
                            let _e492 = door;
                            let _e493 = v_fade_1;
                            if ((_e488 >= _e489.x) || (_e492 < _e493.y)) {
                                discard;
                            }
                        }
                    } else {
                        let _e499 = flags;
                        let _e509 = frame;
                        if (((kWorldPassMode != 4i) && ((_e499 & 896u) != 0u)) && (_e509.world_fade.y > 0f)) {
                            {
                                let _e515 = v_fade_1;
                                s_6 = _e515.x;
                                let _e518 = v_fade_1;
                                e_4 = _e518.y;
                                let _e521 = flags;
                                if ((_e521 & kFlagLodNear) != 0u) {
                                    let _e525 = door;
                                    let _e526 = s_6;
                                    local_25 = (_e525 < _e526);
                                } else {
                                    let _e528 = door;
                                    let _e529 = e_4;
                                    let _e531 = flags;
                                    let _e535 = door;
                                    let _e536 = s_6;
                                    local_25 = ((_e528 < _e529) || (((_e531 & kFlagLodFar) != 0u) && (_e535 >= _e536)));
                                }
                                let _e541 = local_25;
                                if _e541 {
                                    discard;
                                }
                            }
                        }
                    }
                }
            }
            if (kWorldPassMode == 4i) {
                {
                    let _e544 = draw;
                    bb_up = _e544.up.xyz;
                    let _e548 = draw;
                    bb_sun = _e548.sun.xyz;
                    let _e552 = frame;
                    let _e555 = v_position_1;
                    bb_to_eye = (_e552.eye.xyz - _e555);
                    let _e558 = bb_to_eye;
                    bb_eye_dist = length(_e558);
                    let _e561 = bb_to_eye;
                    let _e562 = bb_eye_dist;
                    bb_view = vec3<f32>((_e561 / vec3(max(_e562, 0.0001f))));
                    let _e569 = v_normal_1;
                    let _e570 = v_normal_1;
                    if (dot(_e569, _e570) > 0.00000001f) {
                        let _e574 = v_normal_1;
                        local_26 = normalize(_e574);
                    } else {
                        let _e576 = bb_up;
                        local_26 = _e576;
                    }
                    let _e578 = local_26;
                    bb_n = _e578;
                    let _e580 = frame;
                    if (_e580.sun_color.w >= 0f) {
                        let _e585 = frame;
                        local_27 = _e585.sun_color.xyz;
                    } else {
                        local_27 = kSunColour;
                    }
                    let _e589 = local_27;
                    bb_sun_col = _e589;
                    let _e591 = frame;
                    if (_e591.sun_color.w >= 0f) {
                        let _e596 = frame;
                        local_28 = _e596.sky_color.xyz;
                    } else {
                        local_28 = kSkyColour;
                    }
                    let _e600 = local_28;
                    bb_sky_col = _e600;
                    let _e602 = frame;
                    if (_e602.sun_color.w >= 0f) {
                        let _e607 = frame;
                        local_29 = _e607.ground_color.xyz;
                    } else {
                        local_29 = kGroundColour;
                    }
                    let _e611 = local_29;
                    bb_gnd_col = _e611;
                    let _e613 = frame;
                    if (_e613.sun_color.w >= 0f) {
                        let _e618 = frame;
                        local_30 = clamp(_e618.sun_color.w, 0f, 1f);
                    } else {
                        let _e624 = frame;
                        local_30 = clamp(_e624.shadow.z, 0f, 1f);
                    }
                    let _e631 = local_30;
                    bb_sh_scale = _e631;
                    let _e633 = early_cutout_t;
                    let _e636 = v_colour_1;
                    bb_albedo = (_e633.xyz * (1.85f * pow(max(_e636.xyz, vec3(0f)), vec3(1.35f))));
                    let _e647 = bb_n;
                    let _e648 = bb_sun;
                    bb_ndl = max(dot(_e647, _e648), 0f);
                    let _e655 = bb_sh_scale;
                    let _e660 = bb_eye_dist;
                    if ((_e655 > 0.001f) && ((!(kMobileFast) || kThreeCascades) || (_e660 < 420f))) {
                        {
                            let _e665 = v_position_1;
                            let _e666 = bb_up;
                            let _e669 = sun_shadow(_e665, _e666, false, true);
                            bb_sv = _e669;
                            let _e673 = bb_sv;
                            bb_raw_sh = mix(0.32f, 1f, _e673);
                        }
                    }
                    let _e676 = bb_raw_sh;
                    let _e677 = bb_sh_scale;
                    bb_shade = mix(1f, _e676, _e677);
                    let _e680 = bb_gnd_col;
                    let _e681 = bb_sky_col;
                    let _e684 = bb_n;
                    let _e685 = bb_up;
                    bb_hemi = mix(_e680, _e681, vec3((0.5f + (0.5f * dot(_e684, _e685)))));
                    let _e692 = bb_albedo;
                    let _e693 = bb_sun_col;
                    let _e694 = bb_ndl;
                    let _e696 = bb_shade;
                    let _e698 = bb_hemi;
                    let _e701 = draw;
                    bb_col = ((_e692 * (((_e693 * _e694) * _e696) + _e698)) * _e701.up.w);
                    let _e708 = bb_up;
                    let _e709 = bb_sun;
                    bb_sss_vis = smoothstep(0.02f, 0.22f, clamp(dot(_e708, _e709), 0f, 1f));
                    let _e716 = bb_sss_vis;
                    if (_e716 > 0.001f) {
                        {
                            let _e719 = bb_view;
                            let _e720 = bb_sun;
                            bb_bsd = clamp(dot(_e719, -(_e720)), 0f, 1f);
                            let _e727 = bb_bsd;
                            let _e728 = bb_bsd;
                            let _e730 = bb_bsd;
                            bb_bs = ((_e727 * _e728) * _e730);
                            let _e733 = bb_n;
                            let _e735 = bb_sun;
                            bb_rw = clamp(((dot(-(_e733), _e735) * 0.5f) + 0.5f), 0f, 1f);
                            let _e745 = bb_col;
                            let _e746 = bb_albedo;
                            let _e752 = bb_sun_col;
                            let _e754 = bb_bs;
                            let _e757 = bb_rw;
                            let _e764 = bb_shade;
                            let _e768 = bb_sss_vis;
                            let _e771 = draw;
                            bb_col = (_e745 + ((((((_e746 * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e752) * ((_e754 * 0.72f) + (_e757 * 0.28f))) * mix(0.25f, 1f, _e764)) * (0.42f * _e768)) * _e771.up.w));
                        }
                    }
                    let _e776 = bb_col;
                    let _e777 = bb_eye_dist;
                    let _e778 = bb_view;
                    let _e780 = bb_up;
                    let _e781 = bb_sun;
                    let _e782 = apply_haze_dir(_e776, _e777, -(_e778), _e780, _e781);
                    bb_col = _e782;
                    let _e783 = bb_col;
                    let _e784 = out_rgb(_e783);
                    let _e785 = early_a2c_alpha;
                    out_color = vec4<f32>(_e784.x, _e784.y, _e784.z, _e785);
                    return;
                }
            } else {
                if (kMobileFast && (kWorldPassMode == 2i)) {
                    {
                        let _e793 = draw;
                        cov_up = _e793.up.xyz;
                        let _e797 = draw;
                        cov_sun = _e797.sun.xyz;
                        let _e801 = frame;
                        let _e804 = v_position_1;
                        cov_to_eye = (_e801.eye.xyz - _e804);
                        let _e807 = cov_to_eye;
                        cov_eye_dist = length(_e807);
                        let _e810 = cov_to_eye;
                        let _e811 = cov_eye_dist;
                        cov_view = vec3<f32>((_e810 / vec3(max(_e811, 0.0001f))));
                        let _e818 = v_normal_1;
                        let _e819 = v_normal_1;
                        if (dot(_e818, _e819) > 0.00000001f) {
                            let _e823 = v_normal_1;
                            local_31 = normalize(_e823);
                        } else {
                            let _e825 = cov_up;
                            local_31 = _e825;
                        }
                        let _e827 = local_31;
                        cov_n = _e827;
                        let _e829 = cov_n;
                        let _e830 = cov_view;
                        if (dot(_e829, _e830) < 0f) {
                            let _e834 = cov_n;
                            cov_n = -(_e834);
                        }
                        let _e836 = have_early_cutout;
                        if _e836 {
                            let _e837 = early_cutout_t;
                            local_33 = _e837;
                        } else {
                            let _e838 = flags;
                            if ((_e838 & kFlagTextured) != 0u) {
                                let _e842 = v_uv0_1;
                                let _e843 = draw;
                                let _e847 = textureSample(albedo_tex, albedo_smp, (_e842 * _e843.tint.xy));
                                local_32 = _e847;
                            } else {
                                let _e848 = draw;
                                let _e850 = _e848.tint.xyz;
                                local_32 = vec4<f32>(_e850.x, _e850.y, _e850.z, 1f);
                            }
                            let _e857 = local_32;
                            local_33 = _e857;
                        }
                        let _e859 = local_33;
                        cov_t = _e859;
                        let _e861 = flags;
                        if ((_e861 & kFlagVertexLit) != 0u) {
                            {
                                let _e865 = v_colour_1;
                                cvc = max(_e865.xyz, vec3(0f));
                                let _e871 = cov_t;
                                let _e873 = cov_t;
                                let _e875 = cvc;
                                let _e876 = cvc;
                                let _e878 = (_e873.xyz * (_e875 * _e876));
                                cov_t.x = _e878.x;
                                cov_t.y = _e878.y;
                                cov_t.z = _e878.z;
                            }
                        }
                        let _e885 = flags;
                        if ((_e885 & kFlagAoMap) != 0u) {
                            let _e891 = v_uv2_1;
                            let _e892 = textureSample(ao_map_tex, ao_map_smp, _e891);
                            local_34 = (0.05f + (0.95f * _e892.y));
                        } else {
                            local_34 = 1f;
                        }
                        let _e898 = local_34;
                        cov_ao = _e898;
                        let _e900 = frame;
                        if (_e900.sun_color.w >= 0f) {
                            let _e905 = frame;
                            local_35 = _e905.sun_color.xyz;
                        } else {
                            local_35 = kSunColour;
                        }
                        let _e909 = local_35;
                        cov_sun_col = _e909;
                        let _e911 = frame;
                        if (_e911.sun_color.w >= 0f) {
                            let _e916 = frame;
                            local_36 = _e916.sky_color.xyz;
                        } else {
                            local_36 = kSkyColour;
                        }
                        let _e920 = local_36;
                        cov_sky_col = _e920;
                        let _e922 = frame;
                        if (_e922.sun_color.w >= 0f) {
                            let _e927 = frame;
                            local_37 = _e927.ground_color.xyz;
                        } else {
                            local_37 = kGroundColour;
                        }
                        let _e931 = local_37;
                        cov_gnd_col = _e931;
                        let _e933 = frame;
                        if (_e933.sun_color.w >= 0f) {
                            let _e938 = frame;
                            local_38 = clamp(_e938.sun_color.w, 0f, 1f);
                        } else {
                            let _e944 = frame;
                            local_38 = clamp(_e944.shadow.z, 0f, 1f);
                        }
                        let _e951 = local_38;
                        cov_sh_scale = _e951;
                        let _e953 = cov_n;
                        let _e954 = cov_sun;
                        cov_ndl = max(dot(_e953, _e954), 0f);
                        let _e961 = cov_sh_scale;
                        let _e964 = cov_ndl;
                        let _e970 = cov_eye_dist;
                        if (((_e961 > 0.001f) && (_e964 > 0f)) && ((!(kMobileFast) || kThreeCascades) || (_e970 < 420f))) {
                            {
                                let _e975 = v_position_1;
                                let _e976 = cov_n;
                                let _e979 = sun_shadow(_e975, _e976, false, true);
                                cov_raw_sh = _e979;
                            }
                        }
                        let _e981 = cov_raw_sh;
                        let _e982 = cov_sh_scale;
                        cov_shade = mix(1f, _e981, _e982);
                        let _e985 = flags;
                        cov_is_prop = ((_e985 & 896u) != 0u);
                        let _e995 = cov_is_prop;
                        if _e995 {
                            let _e997 = cov_sky_col;
                            let _e1000 = cov_gnd_col;
                            local_39 = ((0.7f * _e997) + (0.3f * _e1000));
                        } else {
                            let _e1003 = cov_gnd_col;
                            let _e1004 = cov_sky_col;
                            let _e1007 = cov_n;
                            let _e1008 = cov_up;
                            local_39 = mix(_e1003, _e1004, vec3((0.5f + (0.5f * dot(_e1007, _e1008)))));
                        }
                        let _e1015 = local_39;
                        cov_hemi = _e1015;
                        let _e1017 = cov_t;
                        let _e1019 = cov_sun_col;
                        let _e1020 = cov_ndl;
                        let _e1022 = cov_shade;
                        let _e1024 = cov_hemi;
                        let _e1026 = cov_ao;
                        let _e1029 = draw;
                        cov_col = ((_e1017.xyz * ((((_e1019 * _e1020) * _e1022) + _e1024) * _e1026)) * _e1029.up.w);
                        let _e1034 = flags;
                        if ((_e1034 & 393216u) == 393216u) {
                            {
                                let _e1045 = cov_up;
                                let _e1046 = cov_sun;
                                cov_sss_vis = smoothstep(0.02f, 0.22f, clamp(dot(_e1045, _e1046), 0f, 1f));
                                let _e1053 = cov_sss_vis;
                                if (_e1053 > 0.001f) {
                                    {
                                        let _e1056 = cov_view;
                                        let _e1057 = cov_sun;
                                        cbsd = clamp(dot(_e1056, -(_e1057)), 0f, 1f);
                                        let _e1064 = cbsd;
                                        let _e1065 = cbsd;
                                        let _e1067 = cbsd;
                                        cbs = ((_e1064 * _e1065) * _e1067);
                                        let _e1070 = cov_n;
                                        let _e1072 = cov_sun;
                                        crw = clamp(((dot(-(_e1070), _e1072) * 0.5f) + 0.5f), 0f, 1f);
                                        let _e1082 = cov_col;
                                        let _e1083 = cov_t;
                                        let _e1090 = cov_sun_col;
                                        let _e1092 = cbs;
                                        let _e1095 = crw;
                                        let _e1102 = cov_shade;
                                        let _e1106 = cov_sss_vis;
                                        let _e1109 = cov_ao;
                                        let _e1111 = draw;
                                        cov_col = (_e1082 + (((((((_e1083.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e1090) * ((_e1092 * 0.72f) + (_e1095 * 0.28f))) * mix(0.25f, 1f, _e1102)) * (0.3f * _e1106)) * _e1109) * _e1111.up.w));
                                    }
                                }
                            }
                        }
                        let _e1119 = cov_eye_dist;
                        if ((!(kEnvProbe) && !(kWorldDayOnly)) && (_e1119 < 42f)) {
                            {
                                let _e1123 = headlights;
                                chl_count = min(i32((_e1123.count_night.x + 0.5f)), 2i);
                                let _e1132 = headlights;
                                chl_night = _e1132.count_night.y;
                                let _e1136 = chl_count;
                                let _e1139 = chl_night;
                                if ((_e1136 > 0i) && (_e1139 > 0.02f)) {
                                    {
                                        loop {
                                            let _e1148 = i_4;
                                            let _e1149 = chl_count;
                                            if !((_e1148 < _e1149)) {
                                                break;
                                            }
                                            {
                                                let _e1155 = i_4;
                                                let _e1158 = headlights.beams[_e1155];
                                                origin = _e1158.origin_range.xyz;
                                                let _e1162 = i_4;
                                                let _e1165 = headlights.beams[_e1162];
                                                range = _e1165.origin_range.w;
                                                let _e1169 = v_position_1;
                                                let _e1170 = origin;
                                                to_p = (_e1169 - _e1170);
                                                let _e1173 = to_p;
                                                let _e1174 = to_p;
                                                d2_ = dot(_e1173, _e1174);
                                                let _e1177 = d2_;
                                                let _e1178 = range;
                                                let _e1179 = range;
                                                let _e1182 = d2_;
                                                if ((_e1177 >= (_e1178 * _e1179)) || (_e1182 < 0.04f)) {
                                                    continue;
                                                }
                                                let _e1186 = to_p;
                                                let _e1187 = i_4;
                                                let _e1190 = headlights.beams[_e1187];
                                                if (dot(_e1186, _e1190.dir_power.xyz) <= 0.15f) {
                                                    continue;
                                                }
                                                let _e1196 = i_4;
                                                let _e1199 = headlights.beams[_e1196];
                                                let _e1201 = v_position_1;
                                                c_11 = (_e1199.proj * vec4<f32>(_e1201.x, _e1201.y, _e1201.z, 1f));
                                                let _e1209 = c_11;
                                                if (_e1209.w <= 0.05f) {
                                                    continue;
                                                }
                                                let _e1213 = c_11;
                                                let _e1215 = c_11;
                                                buv = (((_e1213.xy / vec2(_e1215.w)) * 0.5f) + vec2(0.5f));
                                                let _e1225 = buv;
                                                let _e1229 = buv;
                                                let _e1234 = buv;
                                                let _e1239 = buv;
                                                if ((((_e1225.x <= 0f) || (_e1229.x >= 1f)) || (_e1234.y <= 0f)) || (_e1239.y >= 1f)) {
                                                    continue;
                                                }
                                                let _e1244 = buv;
                                                let _e1245 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e1244);
                                                ck = _e1245;
                                                let _e1247 = ck;
                                                let _e1249 = ck;
                                                let _e1252 = ck;
                                                let _e1255 = ck;
                                                pat = (max(max(_e1247.x, _e1249.y), _e1252.z) * max(_e1255.w, 0.25f));
                                                let _e1261 = d2_;
                                                dist = sqrt(_e1261);
                                                let _e1265 = dist;
                                                let _e1266 = range;
                                                att = pow(clamp((1f - (_e1265 / _e1266)), 0f, 1f), 1.35f);
                                                let _e1275 = cov_n;
                                                let _e1276 = to_p;
                                                let _e1278 = dist;
                                                nl_hl = dot(_e1275, vec3<f32>((-(_e1276) / vec3(_e1278))));
                                                let _e1287 = nl_hl;
                                                let _e1291 = nl_hl;
                                                facing = (smoothstep(-0.05f, 0.02f, _e1287) * mix(0.35f, 1f, clamp(_e1291, 0f, 1f)));
                                                let _e1298 = chl_sum;
                                                let _e1299 = i_4;
                                                let _e1302 = headlights.beams[_e1299];
                                                let _e1305 = pat;
                                                let _e1307 = att;
                                                let _e1309 = facing;
                                                let _e1311 = i_4;
                                                let _e1314 = headlights.beams[_e1311];
                                                chl_sum = (_e1298 + ((((_e1302.color.xyz * _e1305) * _e1307) * _e1309) * _e1314.dir_power.w));
                                            }
                                            continuing {
                                                let _e1152 = i_4;
                                                i_4 = (_e1152 + 1i);
                                            }
                                        }
                                        let _e1319 = cov_col;
                                        let _e1320 = cov_t;
                                        let _e1322 = chl_sum;
                                        let _e1324 = chl_night;
                                        let _e1326 = draw;
                                        cov_col = (_e1319 + (((_e1320.xyz * _e1322) * _e1324) * _e1326.up.w));
                                    }
                                }
                            }
                        }
                        let _e1331 = flags;
                        if ((_e1331 & kFlagEmissiveMap) != 0u) {
                            {
                                let _e1335 = draw;
                                let _e1338 = draw;
                                em_f = clamp(((_e1335.params.z - floor((_e1338.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                let _e1351 = v_emissive_thresh_1;
                                let _e1352 = frame;
                                let _e1356 = em_f;
                                em_g = max(step(_e1351, _e1352.sky_color.w), _e1356);
                                let _e1359 = em_g;
                                if (_e1359 > 0.002f) {
                                    {
                                        let _e1362 = v_uv0_1;
                                        let _e1363 = draw;
                                        em_uv = (_e1362 * _e1363.tint.xy);
                                        let _e1368 = flags;
                                        if ((_e1368 & kFlagLightMap) != 0u) {
                                            let _e1372 = em_uv;
                                            let _e1373 = textureSample(layer_c_tex, layer_c_smp, _e1372);
                                            local_40 = _e1373.xyz;
                                        } else {
                                            let _e1375 = em_uv;
                                            let _e1376 = textureSample(light_map_tex, light_map_smp, _e1375);
                                            local_40 = _e1376.xyz;
                                        }
                                        let _e1379 = local_40;
                                        em = _e1379;
                                        let _e1381 = cov_col;
                                        let _e1382 = em;
                                        let _e1383 = em_g;
                                        let _e1387 = draw;
                                        cov_col = (_e1381 + (((_e1382 * _e1383) * 1.6f) * _e1387.up.w));
                                    }
                                }
                            }
                        }
                        let _e1392 = cov_col;
                        let _e1393 = cov_eye_dist;
                        let _e1394 = cov_view;
                        let _e1396 = cov_up;
                        let _e1397 = cov_sun;
                        let _e1398 = apply_haze_dir(_e1392, _e1393, -(_e1394), _e1396, _e1397);
                        cov_col = _e1398;
                        let _e1399 = cov_col;
                        let _e1400 = out_rgb(_e1399);
                        let _e1401 = early_a2c_alpha;
                        out_color = vec4<f32>(_e1400.x, _e1400.y, _e1400.z, _e1401);
                        return;
                    }
                } else {
                    {
                        let _e1408 = flags;
                        if ((kWorldPassMode != 2i) && ((_e1408 & kFlagUnlitVertexColor) != 0u)) {
                            {
                                let _e1413 = flags;
                                if ((_e1413 & kFlagTextured) != 0u) {
                                    {
                                        let _e1417 = draw;
                                        up_led = normalize(_e1417.up.xyz);
                                        let _e1422 = draw;
                                        sun_led = normalize(_e1422.sun.xyz);
                                        let _e1427 = frame;
                                        t_led = max(_e1427.env_basis_x.w, 0f);
                                        let _e1433 = draw;
                                        mask_rep = clamp(_e1433.tint.z, 4f, 128f);
                                        let _e1440 = v_uv0_1;
                                        anim_uv = _e1440;
                                        let _e1444 = draw;
                                        if (_e1444.tint.w < 1.5f) {
                                            {
                                                let _e1453 = t_led;
                                                if (_e1453 < 1.5f) {
                                                    {
                                                        row_idx = 0i;
                                                        let _e1459 = t_led;
                                                        beat = (1f + (0.3f * exp((-(fract((_e1459 / 1.5f))) * 4f))));
                                                    }
                                                } else {
                                                    let _e1469 = t_led;
                                                    if (_e1469 < 3f) {
                                                        {
                                                            row_idx = 1i;
                                                            let _e1475 = t_led;
                                                            beat = (1f + (0.3f * exp((-(fract(((_e1475 - 1.5f) / 1.5f))) * 4f))));
                                                        }
                                                    } else {
                                                        let _e1487 = t_led;
                                                        if (_e1487 < 4f) {
                                                            {
                                                                row_idx = 2i;
                                                                let _e1493 = t_led;
                                                                beat = (1.05f + (0.38f * exp((-(fract(_e1493)) * 4.5f))));
                                                            }
                                                        } else {
                                                            let _e1501 = t_led;
                                                            if (_e1501 < 5f) {
                                                                {
                                                                    row_idx = 3i;
                                                                    let _e1507 = t_led;
                                                                    beat = (1.1f + (0.42f * exp((-(fract(_e1507)) * 4.5f))));
                                                                }
                                                            } else {
                                                                let _e1515 = t_led;
                                                                if (_e1515 < 6f) {
                                                                    {
                                                                        row_idx = 4i;
                                                                        let _e1521 = t_led;
                                                                        beat = (1.15f + (0.48f * exp((-(fract(_e1521)) * 4.5f))));
                                                                    }
                                                                } else {
                                                                    let _e1529 = t_led;
                                                                    if (_e1529 < 10.5f) {
                                                                        {
                                                                            let _e1533 = t_led;
                                                                            row_idx = (5i + i32(floor((fract((_e1533 * 2.5f)) * 2f))));
                                                                            let _e1544 = t_led;
                                                                            beat = (1.25f + (0.3f * sin((_e1544 * 15.707963f))));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            row_idx = 7i;
                                                                            let _e1553 = t_led;
                                                                            beat = (0.95f + (0.08f * sin((_e1553 * 2.2f))));
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e1559 = v_uv0_1;
                                                let _e1561 = v_uv0_1;
                                                let _e1563 = row_idx;
                                                anim_uv = vec2<f32>(_e1559.x, fract((_e1561.y + (f32(_e1563) * 0.125f))));
                                                let _e1571 = beat;
                                                emissive_boost = (1.55f * _e1571);
                                            }
                                        } else {
                                            {
                                                let _e1573 = t_led;
                                                let _e1576 = floor((_e1573 * 0.75f));
                                                frame_idx = i32((_e1576 - (floor((_e1576 / 16f)) * 16f)));
                                                let _e1584 = frame_idx;
                                                col_i = (_e1584 % 8i);
                                                let _e1588 = frame_idx;
                                                row_i = (_e1588 / 8i);
                                                let _e1592 = v_uv0_1;
                                                let _e1594 = col_i;
                                                let _e1600 = v_uv0_1;
                                                let _e1602 = row_i;
                                                anim_uv = vec2<f32>(fract((_e1592.x + (f32(_e1594) * 0.125f))), fract((_e1600.y + (f32(_e1602) * 0.5f))));
                                                emissive_boost = 1.3f;
                                            }
                                        }
                                        let _e1610 = anim_uv;
                                        let _e1611 = textureSample(albedo_tex, albedo_smp, _e1610);
                                        led_rgb = _e1611.xyz;
                                        let _e1614 = flags;
                                        if ((_e1614 & kFlagVertexBlend) != 0u) {
                                            {
                                                let _e1618 = v_uv0_1;
                                                let _e1619 = mask_rep;
                                                let _e1621 = textureSample(layer_b_tex, layer_b_smp, (_e1618 * _e1619));
                                                mask_rgb = _e1621.xyz;
                                                let _e1624 = mask_rgb;
                                                mask_luma = clamp(dot(_e1624, vec3(0.3333f)), 0f, 1f);
                                                let _e1632 = led_rgb;
                                                let _e1635 = mask_luma;
                                                led_rgb = (_e1632 * mix(0.62f, 1.18f, _e1635));
                                            }
                                        }
                                        let _e1638 = led_rgb;
                                        let _e1639 = emissive_boost;
                                        let _e1641 = draw;
                                        led_col = ((_e1638 * _e1639) * _e1641.up.w);
                                        let _e1646 = led_col;
                                        let _e1647 = v_position_1;
                                        let _e1648 = up_led;
                                        let _e1649 = sun_led;
                                        let _e1650 = apply_haze(_e1646, _e1647, _e1648, _e1649);
                                        led_col = _e1650;
                                        let _e1651 = led_col;
                                        let _e1652 = out_rgb(_e1651);
                                        if kLinearOut {
                                            local_41 = 0f;
                                        } else {
                                            local_41 = 1f;
                                        }
                                        let _e1656 = local_41;
                                        out_color = vec4<f32>(_e1652.x, _e1652.y, _e1652.z, _e1656);
                                        return;
                                    }
                                } else {
                                    let _e1661 = draw;
                                    if (_e1661.params.w > 1.5f) {
                                        {
                                            let _e1666 = v_colour_1;
                                            t_lo = clamp(((_e1666.x - 0.17255f) / 0.58039f), 0f, 1f);
                                            let _e1680 = t_lo;
                                            g_expected = (0.57647f + (0.06667f * _e1680));
                                            let _e1684 = g_expected;
                                            let _e1685 = v_colour_1;
                                            t_hi = clamp(((_e1684 - _e1685.y) / 0.4902f), 0f, 1f);
                                            let _e1697 = t_lo;
                                            let _e1698 = t_hi;
                                            u_heat = (0.5f * (_e1697 + _e1698));
                                            let _e1722 = srgb_green;
                                            let _e1723 = srgb_yellow;
                                            let _e1726 = u_heat;
                                            srgb_col = mix(_e1722, _e1723, vec3(smoothstep(0f, 0.48f, _e1726)));
                                            let _e1731 = srgb_col;
                                            let _e1732 = srgb_orange;
                                            let _e1735 = u_heat;
                                            srgb_col = mix(_e1731, _e1732, vec3(smoothstep(0.46f, 0.76f, _e1735)));
                                            let _e1739 = srgb_col;
                                            let _e1740 = srgb_red;
                                            let _e1743 = u_heat;
                                            srgb_col = mix(_e1739, _e1740, vec3(smoothstep(0.72f, 1f, _e1743)));
                                            let _e1751 = v_uv0_1;
                                            au = abs(_e1751.x);
                                            let _e1755 = v_uv0_1;
                                            let _e1757 = au;
                                            let _e1758 = kChevronSweep;
                                            chev_s = (_e1755.y + (_e1757 * _e1758));
                                            let _e1762 = chev_s;
                                            let _e1763 = kChevronPitch;
                                            cell_u = (_e1762 / _e1763);
                                            let _e1766 = cell_u;
                                            phase = f32(fract(_e1766));
                                            let _e1770 = cell_u;
                                            let _e1771 = fwidth(_e1770);
                                            aa_s = max(_e1771, 0.012f);
                                            let _e1775 = v_uv0_1;
                                            let _e1777 = fwidth(_e1775.x);
                                            aa_u = f32(max(_e1777, 0.014f));
                                            let _e1784 = aa_u;
                                            let _e1787 = aa_u;
                                            let _e1789 = au;
                                            lat_ribbon = (1f - smoothstep((0.6f - _e1784), (0.96f + _e1787), _e1789));
                                            let _e1796 = au;
                                            spine_soft = (1f - smoothstep(0f, 0.72f, _e1796));
                                            let _e1801 = aa_u;
                                            let _e1804 = au;
                                            let _e1809 = aa_u;
                                            let _e1811 = au;
                                            edge_frame = (smoothstep((0.76f - _e1801), 0.88f, _e1804) * (1f - smoothstep(0.9f, (0.98f + _e1809), _e1811)));
                                            let _e1816 = au;
                                            wing_taper = (_e1816 * 0.055f);
                                            let _e1821 = wing_taper;
                                            let _e1823 = aa_s;
                                            let _e1828 = wing_taper;
                                            let _e1830 = aa_s;
                                            let _e1834 = phase;
                                            back_edge = smoothstep(((0.46f + _e1821) - (_e1823 * 0.85f)), ((0.51f + _e1828) + (_e1830 * 0.85f)), _e1834);
                                            let _e1839 = aa_s;
                                            let _e1844 = aa_s;
                                            let _e1848 = phase;
                                            front_edge = (1f - smoothstep((0.84f - (_e1839 * 0.85f)), (0.89f + (_e1844 * 0.85f)), _e1848));
                                            let _e1852 = back_edge;
                                            let _e1853 = front_edge;
                                            chev_raw = (_e1852 * _e1853);
                                            let _e1858 = aa_s;
                                            far_filter = smoothstep(0.18f, 0.48f, _e1858);
                                            let _e1861 = chev_raw;
                                            let _e1863 = far_filter;
                                            chev_mask = mix(_e1861, 0.38f, _e1863);
                                            let _e1868 = aa_u;
                                            let _e1871 = aa_u;
                                            let _e1873 = au;
                                            chev_lat = (1f - smoothstep((0.74f - _e1868), (0.94f + _e1871), _e1873));
                                            let _e1877 = chev_mask;
                                            let _e1878 = chev_lat;
                                            chev = (_e1877 * _e1878);
                                            let _e1883 = phase;
                                            let _e1885 = front_edge;
                                            let _e1888 = far_filter;
                                            let _e1891 = chev_lat;
                                            lead_rim = (((smoothstep(0.68f, 0.85f, _e1883) * _e1885) * (1f - _e1888)) * _e1891);
                                            let _e1894 = lead_rim;
                                            let _e1897 = chev;
                                            let _e1901 = spine_soft;
                                            highlight = clamp((((_e1894 * 0.42f) + (_e1897 * 0.18f)) + (_e1901 * 0.1f)), 0f, 0.55f);
                                            let _e1909 = srgb_col;
                                            let _e1910 = srgb_col;
                                            let _e1919 = highlight;
                                            srgb_lit = mix(_e1909, min((_e1910 + vec3<f32>(0.18f, 0.18f, 0.16f)), vec3(1f)), vec3(_e1919));
                                            let _e1923 = srgb_lit;
                                            let _e1926 = edge_frame;
                                            srgb_lit = (_e1923 * (1f - (0.35f * _e1926)));
                                            let _e1930 = srgb_lit;
                                            lin_col = pow(max(_e1930, vec3(0f)), vec3(2.2f));
                                            let _e1938 = frame;
                                            night_k = clamp(_e1938.sky_color.w, 0f, 1f);
                                            let _e1947 = night_k;
                                            tod_gain = mix(2.15f, 0.92f, _e1947);
                                            let _e1954 = u_heat;
                                            brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e1954));
                                            let _e1958 = lat_ribbon;
                                            let _e1961 = spine_soft;
                                            let _e1965 = edge_frame;
                                            ribbon_a = ((_e1958 * (0.34f + (0.12f * _e1961))) + (_e1965 * 0.22f));
                                            let _e1970 = chev;
                                            chev_a = (_e1970 * 0.56f);
                                            let _e1974 = ribbon_a;
                                            let _e1975 = chev_a;
                                            let _e1977 = brake_presence;
                                            shape_a = clamp(((_e1974 + _e1975) * _e1977), 0f, 0.9f);
                                            let _e1983 = shape_a;
                                            let _e1984 = v_colour_1;
                                            a_3 = (_e1983 * _e1984.w);
                                            let _e1988 = a_3;
                                            if (_e1988 > 0.004f) {
                                                let _e1991 = lin_col;
                                                let _e1992 = draw;
                                                let _e1996 = tod_gain;
                                                let _e1998 = out_rgb(((_e1991 * _e1992.up.w) * _e1996));
                                                local_42 = _e1998;
                                            } else {
                                                local_42 = vec3(0f);
                                            }
                                            let _e2002 = local_42;
                                            encoded = _e2002;
                                            let _e2004 = encoded;
                                            let _e2005 = a_3;
                                            let _e2006 = (_e2004 * _e2005);
                                            let _e2007 = a_3;
                                            out_color = vec4<f32>(_e2006.x, _e2006.y, _e2006.z, _e2007);
                                            return;
                                        }
                                    } else {
                                        {
                                            let _e2012 = v_colour_1;
                                            c_12 = pow(_e2012.xyz, vec3(2.2f));
                                            let _e2018 = c_12;
                                            let _e2019 = draw;
                                            let _e2023 = out_rgb((_e2018 * _e2019.up.w));
                                            encoded_1 = _e2023;
                                            let _e2025 = v_colour_1;
                                            a_4 = _e2025.w;
                                            let _e2028 = encoded_1;
                                            let _e2029 = a_4;
                                            let _e2030 = (_e2028 * _e2029);
                                            let _e2031 = a_4;
                                            out_color = vec4<f32>(_e2030.x, _e2030.y, _e2030.z, _e2031);
                                            return;
                                        }
                                    }
                                }
                            }
                        } else {
                            {
                                let _e2036 = draw;
                                up_10 = normalize(_e2036.up.xyz);
                                let _e2041 = draw;
                                sun_8 = normalize(_e2041.sun.xyz);
                                let _e2046 = frame;
                                let _e2049 = v_position_1;
                                to_eye = (_e2046.eye.xyz - _e2049);
                                let _e2052 = to_eye;
                                eye_dist = length(_e2052);
                                let _e2055 = to_eye;
                                let _e2056 = eye_dist;
                                view = vec3<f32>((_e2055 / vec3(max(_e2056, 0.0001f))));
                                let _e2064 = v_normal_1;
                                let _e2065 = v_normal_1;
                                if (dot(_e2064, _e2065) > 0.00000001f) {
                                    {
                                        let _e2069 = v_normal_1;
                                        n_geom = normalize(_e2069);
                                    }
                                } else {
                                    {
                                        let _e2071 = dp1_quad;
                                        let _e2072 = dp2_quad;
                                        fn_ = cross(_e2071, _e2072);
                                        let _e2075 = fn_;
                                        let _e2076 = fn_;
                                        if (dot(_e2075, _e2076) > 0.0000000001f) {
                                            let _e2080 = fn_;
                                            local_43 = vec3<f32>(normalize(_e2080));
                                        } else {
                                            let _e2083 = up_10;
                                            local_43 = _e2083;
                                        }
                                        let _e2085 = local_43;
                                        n_geom = _e2085;
                                    }
                                }
                                let _e2086 = blend_2;
                                let _e2088 = flags;
                                let _e2093 = flags;
                                let _e2098 = n_geom;
                                let _e2099 = view;
                                if ((((_e2086 == kCoverage) || ((_e2088 & kFlagAnimFlag) != 0u)) && ((_e2093 & kFlagBillboard) == 0u)) && (dot(_e2098, _e2099) < 0f)) {
                                    {
                                        let _e2104 = n_geom;
                                        n_geom = -(_e2104);
                                    }
                                }
                                let _e2106 = frame;
                                if (_e2106.sun_color.w >= 0f) {
                                    let _e2111 = frame;
                                    local_44 = _e2111.sun_color.xyz;
                                } else {
                                    local_44 = kSunColour;
                                }
                                let _e2115 = local_44;
                                sun_col = _e2115;
                                let _e2117 = frame;
                                if (_e2117.sun_color.w >= 0f) {
                                    let _e2122 = frame;
                                    local_45 = _e2122.sky_color.xyz;
                                } else {
                                    local_45 = kSkyColour;
                                }
                                let _e2126 = local_45;
                                sky_col = _e2126;
                                let _e2128 = frame;
                                if (_e2128.sun_color.w >= 0f) {
                                    let _e2133 = frame;
                                    local_46 = _e2133.ground_color.xyz;
                                } else {
                                    local_46 = kGroundColour;
                                }
                                let _e2137 = local_46;
                                gnd_col = _e2137;
                                let _e2139 = frame;
                                if (_e2139.sun_color.w >= 0f) {
                                    let _e2144 = frame;
                                    local_47 = clamp(_e2144.sun_color.w, 0f, 1f);
                                } else {
                                    let _e2150 = frame;
                                    local_47 = clamp(_e2150.shadow.z, 0f, 1f);
                                }
                                let _e2157 = local_47;
                                shadow_scale = _e2157;
                                let _e2161 = flags;
                                if ((kWorldPassMode == 3i) && ((_e2161 & kFlagWater) != 0u)) {
                                    {
                                        let _e2166 = frame;
                                        t_sec = _e2166.env_basis_x.w;
                                        let _e2170 = v_uv2_1;
                                        wp = _e2170;
                                        let _e2172 = frame;
                                        t_x = normalize(_e2172.env_basis_x.xyz);
                                        let _e2177 = frame;
                                        t_z = normalize(_e2177.env_basis_z.xyz);
                                        let _e2182 = t_x;
                                        let _e2183 = n_geom;
                                        let _e2184 = t_x;
                                        let _e2185 = n_geom;
                                        t_proj = (_e2182 - (_e2183 * dot(_e2184, _e2185)));
                                        let _e2190 = t_proj;
                                        let _e2191 = t_proj;
                                        if (dot(_e2190, _e2191) > 0.0001f) {
                                            let _e2195 = t_proj;
                                            local_48 = normalize(_e2195);
                                        } else {
                                            let _e2197 = t_z;
                                            local_48 = _e2197;
                                        }
                                        let _e2199 = local_48;
                                        t_hat = _e2199;
                                        let _e2201 = n_geom;
                                        let _e2202 = t_hat;
                                        b_hat = normalize(cross(_e2201, _e2202));
                                        let _e2206 = uv0_dx_quad;
                                        let _e2208 = uv0_dy_quad;
                                        has_authored_flow_uv = ((length(_e2206) + length(_e2208)) > 0.00001f);
                                        let _e2214 = n_geom;
                                        nw = _e2214;
                                        let _e2216 = flags;
                                        if ((_e2216 & kFlagNormalMap) != 0u) {
                                            {
                                                let _e2222 = has_authored_flow_uv;
                                                if _e2222 {
                                                    {
                                                        let _e2223 = v_uv0_1;
                                                        let _e2226 = t_sec;
                                                        wuv_a = ((_e2223 * 50f) + (_e2226 * vec2<f32>(0.1f, 0.01f)));
                                                        let _e2232 = v_uv0_1;
                                                        let _e2235 = t_sec;
                                                        wuv_b = ((_e2232 * 30f) + (_e2235 * vec2<f32>(0.1f, 0.015f)));
                                                    }
                                                } else {
                                                    {
                                                        let _e2241 = wp;
                                                        let _e2244 = t_sec;
                                                        wuv_a = ((_e2241 * 0.145f) + (_e2244 * vec2<f32>(0.1f, 0.01f)));
                                                        let _e2250 = wp;
                                                        let _e2253 = t_sec;
                                                        wuv_b = ((_e2250 * 0.09f) + (_e2253 * vec2<f32>(0.1f, 0.015f)));
                                                    }
                                                }
                                                let _e2259 = wuv_a;
                                                let _e2260 = textureSample(normal_map_tex, normal_map_smp, _e2259);
                                                na = _e2260.xy;
                                                let _e2263 = flags;
                                                if ((_e2263 & kFlagWaterNormalB) != 0u) {
                                                    let _e2267 = wuv_b;
                                                    let _e2268 = textureSample(layer_b_tex, layer_b_smp, _e2267);
                                                    local_49 = _e2268.xy;
                                                } else {
                                                    let _e2270 = wuv_b;
                                                    let _e2271 = textureSample(normal_map_tex, normal_map_smp, _e2270);
                                                    local_49 = _e2271.xy;
                                                }
                                                let _e2274 = local_49;
                                                nb = _e2274;
                                                let _e2276 = nb;
                                                let _e2277 = na;
                                                let _e2278 = water_overlay(_e2276, _e2277);
                                                nm = _e2278;
                                                let _e2281 = nm;
                                                t_xy = ((2f * _e2281) - vec2(1f));
                                                let _e2288 = t_xy;
                                                let _e2289 = t_xy;
                                                t_zn = sqrt(max((1f - dot(_e2288, _e2289)), 0f));
                                                let _e2296 = t_hat;
                                                let _e2298 = t_xy;
                                                let _e2301 = b_hat;
                                                let _e2302 = t_xy;
                                                let _e2306 = n_geom;
                                                let _e2307 = t_zn;
                                                n_ts = normalize((((-(_e2296) * _e2298.x) + (_e2301 * _e2302.y)) + (_e2306 * _e2307)));
                                                let _e2312 = n_geom;
                                                let _e2313 = n_ts;
                                                nw = normalize(mix(_e2312, _e2313, vec3(0.1f)));
                                            }
                                        } else {
                                            {
                                                let _e2318 = wp;
                                                let _e2323 = t_sec;
                                                s0_ = (dot(_e2318, vec2<f32>(0.82f, 0.28f)) - (_e2323 * 1.25f));
                                                let _e2328 = wp;
                                                let _e2334 = t_sec;
                                                s1_ = (dot(_e2328, vec2<f32>(-0.44f, 1.18f)) - (_e2334 * 1.65f));
                                                let _e2340 = s0_;
                                                let _e2346 = s1_;
                                                let _e2353 = s0_;
                                                let _e2359 = s1_;
                                                grad = vec2<f32>((((0.82f * cos(_e2340)) * 0.08f) - ((0.44f * cos(_e2346)) * 0.06f)), (((0.28f * cos(_e2353)) * 0.08f) + ((1.18f * cos(_e2359)) * 0.06f)));
                                                let _e2367 = n_geom;
                                                let _e2368 = t_hat;
                                                let _e2369 = grad;
                                                let _e2372 = b_hat;
                                                let _e2373 = grad;
                                                nw = normalize((_e2367 + ((_e2368 * _e2369.x) + (_e2372 * _e2373.y))));
                                            }
                                        }
                                        let _e2381 = view;
                                        let _e2382 = nw;
                                        fresnel = clamp((0.6f * (1f - abs(dot(_e2381, _e2382)))), 0f, 1f);
                                        let _e2391 = view;
                                        let _e2393 = nw;
                                        r_dir = reflect(-(_e2391), _e2393);
                                        let _e2396 = r_dir;
                                        let _e2397 = up_10;
                                        r_up = dot(_e2396, _e2397);
                                        let _e2400 = r_up;
                                        if (_e2400 < 0.02f) {
                                            {
                                                let _e2403 = r_dir;
                                                let _e2404 = up_10;
                                                let _e2406 = r_up;
                                                r_dir = normalize((_e2403 + (_e2404 * (0.02f - _e2406))));
                                            }
                                        }
                                        let _e2411 = frame;
                                        if (_e2411.shadow_far_bias.z > 0.5f) {
                                            let _e2416 = r_dir;
                                            let _e2417 = render_to_game_dir(_e2416);
                                            let _e2419 = textureSampleLevel(environment_tex, environment_smp, _e2417, 0.25f);
                                            let _e2422 = sanitize_hdr(_e2419.xyz, 32f);
                                            local_50 = _e2422;
                                        } else {
                                            let _e2423 = r_dir;
                                            let _e2424 = up_10;
                                            let _e2425 = sun_8;
                                            let _e2426 = sky_colour(_e2423, _e2424, _e2425);
                                            let _e2428 = sanitize_hdr(_e2426, 32f);
                                            local_50 = _e2428;
                                        }
                                        let _e2430 = local_50;
                                        refl = _e2430;
                                        let _e2433 = sky_col;
                                        let _e2436 = gnd_col;
                                        amb_w = ((0.7f * _e2433) + (0.3f * _e2436));
                                        let _e2440 = amb_w;
                                        let _e2441 = sun_col;
                                        e_lit = clamp((_e2440 + _e2441), vec3(0f), vec3(1f));
                                        let _e2457 = fresnel;
                                        c_body = mix(vec3<f32>(0.00121f, 0.00121f, 0.00182f), vec3<f32>(0.04971f, 0.05448f, 0.0648f), vec3(_e2457));
                                        let _e2461 = e_lit;
                                        let _e2462 = c_body;
                                        let _e2463 = refl;
                                        let _e2464 = fresnel;
                                        c_base = (_e2461 * (_e2462 + ((_e2463 * _e2464) * 0.9f)));
                                        let _e2474 = up_10;
                                        let _e2475 = sun_8;
                                        sun_above = smoothstep(-0.04f, 0.14f, dot(_e2474, _e2475));
                                        let _e2479 = view;
                                        let _e2480 = sun_8;
                                        let _e2481 = safe_half_vec(_e2479, _e2480);
                                        h_w = _e2481;
                                        let _e2483 = nw;
                                        let _e2484 = h_w;
                                        nh_3 = clamp(dot(_e2483, _e2484), 0f, 1f);
                                        let _e2490 = shadow_scale;
                                        if (_e2490 > 0.001f) {
                                            let _e2494 = v_position_1;
                                            let _e2495 = n_geom;
                                            let _e2496 = sun_shadow_pcf(_e2494, _e2495);
                                            let _e2497 = shadow_scale;
                                            local_51 = mix(1f, _e2496, _e2497);
                                        } else {
                                            local_51 = 1f;
                                        }
                                        let _e2501 = local_51;
                                        shade_w = _e2501;
                                        let _e2503 = sun_col;
                                        let _e2504 = nh_3;
                                        let _e2506 = safe_spec_pow_hp(_e2504, 1300f);
                                        let _e2510 = fresnel;
                                        let _e2515 = shade_w;
                                        let _e2517 = sun_above;
                                        spec_col = ((((_e2503 * f32(_e2506)) * ((0.2f * _e2510) * 8f)) * _e2515) * _e2517);
                                        let _e2520 = c_base;
                                        let _e2521 = spec_col;
                                        w_col = (_e2520 + _e2521);
                                        if kMobileFast {
                                            local_52 = 4i;
                                        } else {
                                            local_52 = 24i;
                                        }
                                        let _e2527 = local_52;
                                        hl_cap_w = _e2527;
                                        let _e2529 = headlights;
                                        let _e2535 = hl_cap_w;
                                        hl_count_w = min(i32((_e2529.count_night.x + 0.5f)), _e2535);
                                        let _e2538 = headlights;
                                        hl_night_w = _e2538.count_night.y;
                                        let _e2543 = hl_count_w;
                                        let _e2547 = hl_night_w;
                                        if kMobileFast {
                                            local_53 = 0.02f;
                                        } else {
                                            local_53 = 0.004f;
                                        }
                                        let _e2551 = local_53;
                                        let _e2555 = eye_dist;
                                        if (((!(kEnvProbe) && (_e2543 > 0i)) && (_e2547 > _e2551)) && (!(kMobileFast) || (_e2555 < 110f))) {
                                            {
                                                loop {
                                                    let _e2565 = i_5;
                                                    let _e2566 = hl_count_w;
                                                    if !((_e2565 < _e2566)) {
                                                        break;
                                                    }
                                                    {
                                                        let _e2572 = i_5;
                                                        let _e2575 = headlights.beams[_e2572];
                                                        origin_1 = _e2575.origin_range.xyz;
                                                        let _e2579 = i_5;
                                                        let _e2582 = headlights.beams[_e2579];
                                                        range_1 = _e2582.origin_range.w;
                                                        let _e2586 = v_position_1;
                                                        let _e2587 = origin_1;
                                                        to_p_1 = (_e2586 - _e2587);
                                                        let _e2590 = to_p_1;
                                                        let _e2591 = to_p_1;
                                                        d2_1 = dot(_e2590, _e2591);
                                                        let _e2594 = d2_1;
                                                        let _e2595 = range_1;
                                                        let _e2596 = range_1;
                                                        let _e2599 = d2_1;
                                                        if ((_e2594 >= (_e2595 * _e2596)) || (_e2599 < 0.04f)) {
                                                            continue;
                                                        }
                                                        let _e2603 = i_5;
                                                        let _e2606 = headlights.beams[_e2603];
                                                        bdir = _e2606.dir_power.xyz;
                                                        let _e2610 = to_p_1;
                                                        let _e2611 = bdir;
                                                        if (dot(_e2610, _e2611) <= 0.15f) {
                                                            continue;
                                                        }
                                                        let _e2615 = i_5;
                                                        let _e2618 = headlights.beams[_e2615];
                                                        let _e2620 = v_position_1;
                                                        c_13 = (_e2618.proj * vec4<f32>(_e2620.x, _e2620.y, _e2620.z, 1f));
                                                        let _e2628 = c_13;
                                                        if (_e2628.w <= 0.05f) {
                                                            continue;
                                                        }
                                                        let _e2632 = c_13;
                                                        let _e2634 = c_13;
                                                        buv_1 = (((_e2632.xy / vec2(_e2634.w)) * 0.5f) + vec2(0.5f));
                                                        let _e2644 = buv_1;
                                                        let _e2648 = buv_1;
                                                        let _e2653 = buv_1;
                                                        let _e2658 = buv_1;
                                                        if ((((_e2644.x <= 0f) || (_e2648.x >= 1f)) || (_e2653.y <= 0f)) || (_e2658.y >= 1f)) {
                                                            continue;
                                                        }
                                                        let _e2663 = buv_1;
                                                        let _e2664 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2663);
                                                        ck_1 = _e2664;
                                                        let _e2666 = ck_1;
                                                        let _e2668 = ck_1;
                                                        let _e2671 = ck_1;
                                                        let _e2674 = ck_1;
                                                        pattern = (max(max(_e2666.x, _e2668.y), _e2671.z) * max(_e2674.w, 0.25f));
                                                        let _e2680 = d2_1;
                                                        dist_1 = sqrt(_e2680);
                                                        let _e2684 = dist_1;
                                                        let _e2685 = range_1;
                                                        att_1 = pow(clamp((1f - (_e2684 / _e2685)), 0f, 1f), 1.35f);
                                                        let _e2696 = buv_1;
                                                        let _e2702 = buv_1;
                                                        let _e2709 = buv_1;
                                                        let _e2716 = buv_1;
                                                        edge = (((smoothstep(0f, 0.08f, _e2696.x) * (1f - smoothstep(0.92f, 1f, _e2702.x))) * smoothstep(0f, 0.08f, _e2709.y)) * (1f - smoothstep(0.92f, 1f, _e2716.y)));
                                                        let _e2722 = to_p_1;
                                                        let _e2724 = dist_1;
                                                        l_w = vec3<f32>((-(_e2722) / vec3(_e2724)));
                                                        let _e2729 = nw;
                                                        let _e2730 = l_w;
                                                        nl_hl_1 = max(dot(_e2729, _e2730), 0f);
                                                        let _e2738 = n_geom;
                                                        let _e2739 = l_w;
                                                        let _e2744 = nl_hl_1;
                                                        facing_1 = (smoothstep(-0.05f, 0.02f, dot(_e2738, _e2739)) * mix(0.28f, 1f, _e2744));
                                                        let _e2748 = view;
                                                        let _e2749 = l_w;
                                                        let _e2750 = safe_half_vec(_e2748, _e2749);
                                                        h_hl = _e2750;
                                                        let _e2752 = nw;
                                                        let _e2753 = h_hl;
                                                        let _e2756 = safe_spec_pow(dot(_e2752, _e2753), 48f);
                                                        spec_hl = (f32(_e2756) * 0.65f);
                                                        let _e2761 = i_5;
                                                        let _e2764 = headlights.beams[_e2761];
                                                        let _e2767 = pattern;
                                                        let _e2768 = att_1;
                                                        let _e2770 = edge;
                                                        let _e2772 = i_5;
                                                        let _e2775 = headlights.beams[_e2772];
                                                        beam_c = (_e2764.color.xyz * (((_e2767 * _e2768) * _e2770) * _e2775.dir_power.w));
                                                        let _e2781 = hl_w_sum;
                                                        let _e2782 = beam_c;
                                                        let _e2787 = facing_1;
                                                        let _e2789 = spec_hl;
                                                        let _e2793 = fresnel;
                                                        hl_w_sum = (_e2781 + (_e2782 * ((vec3<f32>(0.08f, 0.14f, 0.15f) * _e2787) + (vec3(_e2789) * (0.35f + (0.65f * _e2793))))));
                                                    }
                                                    continuing {
                                                        let _e2569 = i_5;
                                                        i_5 = (_e2569 + 1i);
                                                    }
                                                }
                                                let _e2800 = w_col;
                                                let _e2801 = hl_w_sum;
                                                let _e2802 = hl_night_w;
                                                w_col = (_e2800 + (_e2801 * _e2802));
                                            }
                                        }
                                        let _e2805 = w_col;
                                        let _e2806 = draw;
                                        w_col = (_e2805 * _e2806.up.w);
                                        let _e2810 = w_col;
                                        let _e2811 = v_position_1;
                                        let _e2812 = up_10;
                                        let _e2813 = sun_8;
                                        let _e2814 = apply_haze(_e2810, _e2811, _e2812, _e2813);
                                        w_col = _e2814;
                                        let _e2815 = w_col;
                                        let _e2816 = out_rgb(_e2815);
                                        w_enc = _e2816;
                                        let _e2818 = has_authored_flow_uv;
                                        let _e2820 = v_colour_1;
                                        let _e2825 = v_colour_1;
                                        let _e2830 = v_colour_1;
                                        let _e2835 = v_colour_1;
                                        is_fallback_water = ((((!(_e2818) && (_e2820.x > 0.995f)) && (_e2825.y > 0.995f)) && (_e2830.z > 0.995f)) && (_e2835.w > 0.995f));
                                        let _e2841 = is_fallback_water;
                                        if _e2841 {
                                            local_54 = 0.72f;
                                        } else {
                                            let _e2843 = v_colour_1;
                                            local_54 = clamp(_e2843.y, 0f, 1f);
                                        }
                                        let _e2849 = local_54;
                                        base_opac = _e2849;
                                        let _e2851 = base_opac;
                                        let _e2853 = fresnel;
                                        wa = clamp(mix(_e2851, 1f, _e2853), 0f, 1f);
                                        let _e2859 = blend_2;
                                        let _e2861 = wa;
                                        if ((_e2859 == kAlpha) && (_e2861 < 0.004f)) {
                                            discard;
                                        }
                                        let _e2865 = blend_2;
                                        if (_e2865 == kAlpha) {
                                            let _e2867 = w_enc;
                                            let _e2868 = wa;
                                            let _e2869 = (_e2867 * _e2868);
                                            let _e2870 = wa;
                                            local_55 = vec4<f32>(_e2869.x, _e2869.y, _e2869.z, _e2870);
                                        } else {
                                            let _e2875 = w_enc;
                                            local_55 = vec4<f32>(_e2875.x, _e2875.y, _e2875.z, 1f);
                                        }
                                        let _e2882 = local_55;
                                        out_color = _e2882;
                                        return;
                                    }
                                } else {
                                    {
                                        let _e2900 = v_uv0_1;
                                        let _e2901 = draw;
                                        uv_b_saved = (_e2900 * _e2901.tint.zw);
                                        let _e2917 = flags;
                                        if ((_e2917 & kFlagTextured) != 0u) {
                                            {
                                                let _e2928 = frame;
                                                hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e2928.shadow_bias.z > 0.5f));
                                                let _e2935 = hex_global;
                                                let _e2936 = flags;
                                                let _e2944 = flags;
                                                if ((_e2935 && ((_e2936 & 12u) != 0u)) && ((_e2944 & 1048608u) == 0u)) {
                                                    {
                                                        let _e2954 = n_geom;
                                                        let _e2955 = up_10;
                                                        ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e2954, _e2955)));
                                                        let _e2963 = eye_dist;
                                                        dist_w = (1f - smoothstep(180f, 220f, f32(_e2963)));
                                                        let _e2968 = ny_w;
                                                        let _e2969 = dist_w;
                                                        hex_blend = (_e2968 * _e2969);
                                                    }
                                                }
                                                let _e2971 = hex_blend;
                                                use_hex = (_e2971 > 0.001f);
                                                let _e2974 = v_uv0_1;
                                                let _e2975 = draw;
                                                uv_a = (_e2974 * _e2975.tint.xy);
                                                let _e2980 = hex_global;
                                                if _e2980 {
                                                    {
                                                        let _e2981 = uv0_dx_quad;
                                                        let _e2982 = draw;
                                                        uv_a_dx = (_e2981 * _e2982.tint.xy);
                                                        let _e2987 = uv0_dy_quad;
                                                        let _e2988 = draw;
                                                        uv_a_dy = (_e2987 * _e2988.tint.xy);
                                                        let _e2993 = use_hex;
                                                        if _e2993 {
                                                            {
                                                                loop {
                                                                    {
                                                                        let _e2995 = uv_a;
                                                                        let _e2998 = hex_tile_setup(_e2995, (&_bw));
                                                                        hex_a = _e2998;
                                                                        let _e2999 = hex_a;
                                                                        let _e3001 = hex_a;
                                                                        let _e3003 = uv_a_dx;
                                                                        let _e3004 = hex_rot_v(_e3001.cs1_, _e3003);
                                                                        let _e3005 = hex_a;
                                                                        let _e3007 = uv_a_dy;
                                                                        let _e3008 = hex_rot_v(_e3005.cs1_, _e3007);
                                                                        let _e3009 = textureSampleGrad(albedo_tex, albedo_smp, _e2999.uv1_, _e3004, _e3008);
                                                                        _c1_ = _e3009;
                                                                        let _e3011 = hex_a;
                                                                        let _e3013 = hex_a;
                                                                        let _e3015 = uv_a_dx;
                                                                        let _e3016 = hex_rot_v(_e3013.cs2_, _e3015);
                                                                        let _e3017 = hex_a;
                                                                        let _e3019 = uv_a_dy;
                                                                        let _e3020 = hex_rot_v(_e3017.cs2_, _e3019);
                                                                        let _e3021 = textureSampleGrad(albedo_tex, albedo_smp, _e3011.uv2_, _e3016, _e3020);
                                                                        _c2_ = _e3021;
                                                                        let _e3023 = hex_a;
                                                                        let _e3025 = hex_a;
                                                                        let _e3027 = uv_a_dx;
                                                                        let _e3028 = hex_rot_v(_e3025.cs3_, _e3027);
                                                                        let _e3029 = hex_a;
                                                                        let _e3031 = uv_a_dy;
                                                                        let _e3032 = hex_rot_v(_e3029.cs3_, _e3031);
                                                                        let _e3033 = textureSampleGrad(albedo_tex, albedo_smp, _e3023.uv3_, _e3028, _e3032);
                                                                        _c3_ = _e3033;
                                                                        let _e3035 = _c1_;
                                                                        let _e3036 = _c2_;
                                                                        let _e3037 = _c3_;
                                                                        let _e3038 = _bw;
                                                                        let _e3039 = hex_tile_weights(_e3035, _e3036, _e3037, _e3038);
                                                                        hex_w_a = _e3039;
                                                                        let _e3040 = _c1_;
                                                                        let _e3041 = hex_w_a;
                                                                        let _e3044 = _c2_;
                                                                        let _e3045 = hex_w_a;
                                                                        let _e3049 = _c3_;
                                                                        let _e3050 = hex_w_a;
                                                                        t_1 = (((_e3040 * _e3041.x) + (_e3044 * _e3045.y)) + (_e3049 * _e3050.z));
                                                                    }
                                                                    if true {
                                                                        break;
                                                                    }
                                                                }
                                                                let _e3056 = hex_blend;
                                                                if (_e3056 < 0.999f) {
                                                                    {
                                                                        let _e3059 = uv_a;
                                                                        let _e3060 = uv_a_dx;
                                                                        let _e3061 = uv_a_dy;
                                                                        let _e3062 = textureSampleGrad(albedo_tex, albedo_smp, _e3059, _e3060, _e3061);
                                                                        let _e3063 = t_1;
                                                                        let _e3064 = hex_blend;
                                                                        t_1 = mix(_e3062, _e3063, vec4(_e3064));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3067 = uv_a;
                                                                let _e3068 = uv_a_dx;
                                                                let _e3069 = uv_a_dy;
                                                                let _e3070 = textureSampleGrad(albedo_tex, albedo_smp, _e3067, _e3068, _e3069);
                                                                t_1 = _e3070;
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    {
                                                        let _e3073 = have_early_cutout;
                                                        if ((kWorldPassMode == 2i) && _e3073) {
                                                            let _e3075 = early_cutout_t;
                                                            local_56 = _e3075;
                                                        } else {
                                                            let _e3076 = uv_a;
                                                            let _e3077 = textureSample(albedo_tex, albedo_smp, _e3076);
                                                            local_56 = _e3077;
                                                        }
                                                        let _e3079 = local_56;
                                                        t_1 = _e3079;
                                                    }
                                                }
                                                let _e3082 = flags;
                                                if ((kWorldPassMode != 2i) && ((_e3082 & 12u) != 0u)) {
                                                    {
                                                        let _e3090 = v_uv0_1;
                                                        let _e3091 = draw;
                                                        uv_b = (_e3090 * _e3091.tint.zw);
                                                        let _e3096 = uv_b;
                                                        uv_b_saved = _e3096;
                                                        let _e3098 = hex_global;
                                                        if _e3098 {
                                                            {
                                                                let _e3099 = uv0_dx_quad;
                                                                let _e3100 = draw;
                                                                uv_b_dx = (_e3099 * _e3100.tint.zw);
                                                                let _e3105 = uv0_dy_quad;
                                                                let _e3106 = draw;
                                                                uv_b_dy = (_e3105 * _e3106.tint.zw);
                                                                let _e3111 = use_hex;
                                                                if _e3111 {
                                                                    {
                                                                        loop {
                                                                            {
                                                                                let _e3113 = uv_b;
                                                                                let _e3116 = hex_tile_setup(_e3113, (&_bw_1));
                                                                                hex_b = _e3116;
                                                                                let _e3117 = hex_b;
                                                                                let _e3119 = hex_b;
                                                                                let _e3121 = uv_b_dx;
                                                                                let _e3122 = hex_rot_v(_e3119.cs1_, _e3121);
                                                                                let _e3123 = hex_b;
                                                                                let _e3125 = uv_b_dy;
                                                                                let _e3126 = hex_rot_v(_e3123.cs1_, _e3125);
                                                                                let _e3127 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3117.uv1_, _e3122, _e3126);
                                                                                _c1_1 = _e3127;
                                                                                let _e3129 = hex_b;
                                                                                let _e3131 = hex_b;
                                                                                let _e3133 = uv_b_dx;
                                                                                let _e3134 = hex_rot_v(_e3131.cs2_, _e3133);
                                                                                let _e3135 = hex_b;
                                                                                let _e3137 = uv_b_dy;
                                                                                let _e3138 = hex_rot_v(_e3135.cs2_, _e3137);
                                                                                let _e3139 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3129.uv2_, _e3134, _e3138);
                                                                                _c2_1 = _e3139;
                                                                                let _e3141 = hex_b;
                                                                                let _e3143 = hex_b;
                                                                                let _e3145 = uv_b_dx;
                                                                                let _e3146 = hex_rot_v(_e3143.cs3_, _e3145);
                                                                                let _e3147 = hex_b;
                                                                                let _e3149 = uv_b_dy;
                                                                                let _e3150 = hex_rot_v(_e3147.cs3_, _e3149);
                                                                                let _e3151 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3141.uv3_, _e3146, _e3150);
                                                                                _c3_1 = _e3151;
                                                                                let _e3153 = _c1_1;
                                                                                let _e3154 = _c2_1;
                                                                                let _e3155 = _c3_1;
                                                                                let _e3156 = _bw_1;
                                                                                let _e3157 = hex_tile_weights(_e3153, _e3154, _e3155, _e3156);
                                                                                hex_w_b = _e3157;
                                                                                let _e3158 = _c1_1;
                                                                                let _e3159 = hex_w_b;
                                                                                let _e3162 = _c2_1;
                                                                                let _e3163 = hex_w_b;
                                                                                let _e3167 = _c3_1;
                                                                                let _e3168 = hex_w_b;
                                                                                b_2 = (((_e3158 * _e3159.x) + (_e3162 * _e3163.y)) + (_e3167 * _e3168.z));
                                                                            }
                                                                            if true {
                                                                                break;
                                                                            }
                                                                        }
                                                                        let _e3174 = hex_blend;
                                                                        if (_e3174 < 0.999f) {
                                                                            {
                                                                                let _e3177 = uv_b;
                                                                                let _e3178 = uv_b_dx;
                                                                                let _e3179 = uv_b_dy;
                                                                                let _e3180 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3177, _e3178, _e3179);
                                                                                let _e3181 = b_2;
                                                                                let _e3182 = hex_blend;
                                                                                b_2 = mix(_e3180, _e3181, vec4(_e3182));
                                                                            }
                                                                        }
                                                                    }
                                                                } else {
                                                                    {
                                                                        let _e3185 = uv_b;
                                                                        let _e3186 = uv_b_dx;
                                                                        let _e3187 = uv_b_dy;
                                                                        let _e3188 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3185, _e3186, _e3187);
                                                                        b_2 = _e3188;
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3189 = uv_b;
                                                                let _e3190 = textureSample(layer_b_tex, layer_b_smp, _e3189);
                                                                b_2 = _e3190;
                                                            }
                                                        }
                                                        let _e3191 = flags;
                                                        if ((_e3191 & kFlagSplat) != 0u) {
                                                            {
                                                                let _e3195 = v_uv1_1;
                                                                let _e3196 = textureSample(splat_map_tex, splat_map_smp, _e3195);
                                                                sp = _e3196;
                                                                let _e3198 = sp;
                                                                layer_b_w = clamp(_e3198.x, 0f, 1f);
                                                                let _e3203 = t_1;
                                                                let _e3204 = b_2;
                                                                let _e3205 = layer_b_w;
                                                                t_1 = mix(_e3203, _e3204, vec4(_e3205));
                                                                let _e3208 = flags;
                                                                if ((_e3208 & kFlagLayerC) != 0u) {
                                                                    {
                                                                        let _e3212 = draw;
                                                                        tc = unpack2x16float(bitcast<u32>(_e3212.params.w));
                                                                        let _e3218 = tc;
                                                                        if (abs(_e3218.x) < 0.0001f) {
                                                                            let _e3224 = draw;
                                                                            tc.x = _e3224.tint.z;
                                                                        }
                                                                        let _e3227 = tc;
                                                                        if (abs(_e3227.y) < 0.0001f) {
                                                                            let _e3233 = draw;
                                                                            tc.y = _e3233.tint.w;
                                                                        }
                                                                        let _e3236 = v_uv0_1;
                                                                        let _e3237 = tc;
                                                                        uv_c = (_e3236 * _e3237);
                                                                        let _e3241 = hex_global;
                                                                        if _e3241 {
                                                                            {
                                                                                let _e3242 = uv0_dx_quad;
                                                                                let _e3243 = tc;
                                                                                uv_c_dx = (_e3242 * _e3243);
                                                                                let _e3246 = uv0_dy_quad;
                                                                                let _e3247 = tc;
                                                                                uv_c_dy = (_e3246 * _e3247);
                                                                                let _e3250 = use_hex;
                                                                                if _e3250 {
                                                                                    {
                                                                                        loop {
                                                                                            {
                                                                                                loop {
                                                                                                    {
                                                                                                        let _e3254 = uv_c;
                                                                                                        let _e3257 = hex_tile_setup(_e3254, (&_bw_2));
                                                                                                        _hs = _e3257;
                                                                                                        let _e3258 = _hs;
                                                                                                        let _e3260 = _hs;
                                                                                                        let _e3262 = uv_c_dx;
                                                                                                        let _e3263 = hex_rot_v(_e3260.cs1_, _e3262);
                                                                                                        let _e3264 = _hs;
                                                                                                        let _e3266 = uv_c_dy;
                                                                                                        let _e3267 = hex_rot_v(_e3264.cs1_, _e3266);
                                                                                                        let _e3268 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3258.uv1_, _e3263, _e3267);
                                                                                                        _c1_2 = _e3268;
                                                                                                        let _e3270 = _hs;
                                                                                                        let _e3272 = _hs;
                                                                                                        let _e3274 = uv_c_dx;
                                                                                                        let _e3275 = hex_rot_v(_e3272.cs2_, _e3274);
                                                                                                        let _e3276 = _hs;
                                                                                                        let _e3278 = uv_c_dy;
                                                                                                        let _e3279 = hex_rot_v(_e3276.cs2_, _e3278);
                                                                                                        let _e3280 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3270.uv2_, _e3275, _e3279);
                                                                                                        _c2_2 = _e3280;
                                                                                                        let _e3282 = _hs;
                                                                                                        let _e3284 = _hs;
                                                                                                        let _e3286 = uv_c_dx;
                                                                                                        let _e3287 = hex_rot_v(_e3284.cs3_, _e3286);
                                                                                                        let _e3288 = _hs;
                                                                                                        let _e3290 = uv_c_dy;
                                                                                                        let _e3291 = hex_rot_v(_e3288.cs3_, _e3290);
                                                                                                        let _e3292 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3282.uv3_, _e3287, _e3291);
                                                                                                        _c3_2 = _e3292;
                                                                                                        let _e3294 = _c1_2;
                                                                                                        let _e3295 = _c2_2;
                                                                                                        let _e3296 = _c3_2;
                                                                                                        let _e3297 = _bw_2;
                                                                                                        let _e3298 = hex_tile_weights(_e3294, _e3295, _e3296, _e3297);
                                                                                                        _hw = _e3298;
                                                                                                        let _e3299 = _c1_2;
                                                                                                        let _e3300 = _hw;
                                                                                                        let _e3303 = _c2_2;
                                                                                                        let _e3304 = _hw;
                                                                                                        let _e3308 = _c3_2;
                                                                                                        let _e3309 = _hw;
                                                                                                        c_14 = (((_e3299 * _e3300.x) + (_e3303 * _e3304.y)) + (_e3308 * _e3309.z));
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
                                                                                        let _e3317 = hex_blend;
                                                                                        if (_e3317 < 0.999f) {
                                                                                            {
                                                                                                let _e3320 = uv_c;
                                                                                                let _e3321 = uv_c_dx;
                                                                                                let _e3322 = uv_c_dy;
                                                                                                let _e3323 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3320, _e3321, _e3322);
                                                                                                let _e3324 = c_14;
                                                                                                let _e3325 = hex_blend;
                                                                                                c_14 = mix(_e3323, _e3324, vec4(_e3325));
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                } else {
                                                                                    {
                                                                                        let _e3328 = uv_c;
                                                                                        let _e3329 = uv_c_dx;
                                                                                        let _e3330 = uv_c_dy;
                                                                                        let _e3331 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3328, _e3329, _e3330);
                                                                                        c_14 = _e3331;
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e3332 = uv_c;
                                                                                let _e3333 = textureSample(layer_c_tex, layer_c_smp, _e3332);
                                                                                c_14 = _e3333;
                                                                            }
                                                                        }
                                                                        let _e3334 = sp;
                                                                        let _e3336 = c_14;
                                                                        wc = clamp((_e3334.y * _e3336.w), 0f, 1f);
                                                                        let _e3343 = wc;
                                                                        layer_c_w = _e3343;
                                                                        let _e3344 = t_1;
                                                                        let _e3345 = c_14;
                                                                        let _e3346 = wc;
                                                                        t_1 = mix(_e3344, _e3345, vec4(_e3346));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3353 = eye_dist;
                                                                let _e3358 = flags;
                                                                let _e3363 = flags;
                                                                if (((!(kEnvProbe) && (!(kMobileFast) || (_e3353 < 50f))) && ((_e3358 & kFlagRoad) != 0u)) && ((_e3363 & kFlagRoadNoise) != 0u)) {
                                                                    {
                                                                        let _e3368 = v_uv0_1;
                                                                        let _e3371 = textureSample(splat_map_tex, splat_map_smp, (_e3368 * 0.5f));
                                                                        road_noise_luma = dot(_e3371.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                        let _e3378 = road_noise_luma;
                                                                        noise_edge = ((_e3378 - 0.5f) * 0.3f);
                                                                    }
                                                                }
                                                                let _e3383 = v_colour_1;
                                                                raw_b = clamp(_e3383.x, 0f, 1f);
                                                                let _e3391 = raw_b;
                                                                let _e3396 = raw_b;
                                                                edge_mask_b = (smoothstep(0f, 0.12f, _e3391) * (1f - smoothstep(0.88f, 1f, _e3396)));
                                                                let _e3401 = raw_b;
                                                                let _e3402 = noise_edge;
                                                                let _e3403 = edge_mask_b;
                                                                layer_b_w = clamp((_e3401 + (_e3402 * _e3403)), 0f, 1f);
                                                                let _e3409 = t_1;
                                                                let _e3410 = b_2;
                                                                let _e3411 = layer_b_w;
                                                                t_1 = mix(_e3409, _e3410, vec4(_e3411));
                                                                let _e3414 = flags;
                                                                let _e3418 = flags;
                                                                if (((_e3414 & kFlagRoad) != 0u) && ((_e3418 & kFlagLayerC) != 0u)) {
                                                                    {
                                                                        let _e3423 = draw;
                                                                        tc_1 = unpack2x16float(bitcast<u32>(_e3423.params.w));
                                                                        let _e3429 = tc_1;
                                                                        if (abs(_e3429.x) < 0.0001f) {
                                                                            let _e3435 = draw;
                                                                            tc_1.x = _e3435.tint.z;
                                                                        }
                                                                        let _e3438 = tc_1;
                                                                        if (abs(_e3438.y) < 0.0001f) {
                                                                            let _e3444 = draw;
                                                                            tc_1.y = _e3444.tint.w;
                                                                        }
                                                                        let _e3447 = v_uv0_1;
                                                                        let _e3448 = tc_1;
                                                                        let _e3450 = textureSample(layer_c_tex, layer_c_smp, (_e3447 * _e3448));
                                                                        c_15 = _e3450;
                                                                        let _e3452 = v_colour_1;
                                                                        raw_c = clamp(_e3452.y, 0f, 1f);
                                                                        let _e3460 = raw_c;
                                                                        let _e3465 = raw_c;
                                                                        edge_mask_c = (smoothstep(0f, 0.12f, _e3460) * (1f - smoothstep(0.88f, 1f, _e3465)));
                                                                        let _e3470 = raw_c;
                                                                        let _e3471 = noise_edge;
                                                                        let _e3472 = edge_mask_c;
                                                                        layer_c_w = clamp((_e3470 + (_e3471 * _e3472)), 0f, 1f);
                                                                        let _e3478 = t_1;
                                                                        let _e3479 = c_15;
                                                                        let _e3480 = layer_c_w;
                                                                        t_1 = mix(_e3478, _e3479, vec4(_e3480));
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3487 = flags;
                                                if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e3487 & kFlagRoad) != 0u)) {
                                                    {
                                                        let _e3492 = flags;
                                                        let _e3497 = eye_dist;
                                                        if (((_e3492 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e3497 < 50f))) {
                                                            {
                                                                let _e3502 = road_noise_luma;
                                                                if (_e3502 >= 0f) {
                                                                    let _e3505 = road_noise_luma;
                                                                    local_57 = _e3505;
                                                                } else {
                                                                    let _e3506 = v_uv0_1;
                                                                    let _e3509 = textureSample(splat_map_tex, splat_map_smp, (_e3506 * 0.5f));
                                                                    local_57 = dot(_e3509.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                }
                                                                let _e3517 = local_57;
                                                                rn_spec = _e3517;
                                                                let _e3519 = road_spec_mod;
                                                                let _e3522 = rn_spec;
                                                                road_spec_mod = (_e3519 * mix(0.88f, 1.12f, _e3522));
                                                            }
                                                        }
                                                        let _e3525 = flags;
                                                        let _e3530 = eye_dist;
                                                        if (((_e3525 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e3530 < 85f))) {
                                                            {
                                                                let _e3535 = v_uv1_1;
                                                                let _e3536 = textureSample(spec_map_tex, spec_map_smp, _e3535);
                                                                r_mod = _e3536.xyz;
                                                                let _e3539 = t_1;
                                                                let _e3541 = t_1;
                                                                let _e3547 = r_mod;
                                                                let _e3554 = (_e3541.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e3547), vec3(0.75f), vec3(1.22f)));
                                                                t_1.x = _e3554.x;
                                                                t_1.y = _e3554.y;
                                                                t_1.z = _e3554.z;
                                                                let _e3561 = road_spec_mod;
                                                                let _e3564 = r_mod;
                                                                road_spec_mod = (_e3561 * mix(0.86f, 1.14f, dot(_e3564, vec3(0.3333f))));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3570 = flags;
                                                if ((_e3570 & kFlagVertexLit) != 0u) {
                                                    {
                                                        let _e3574 = v_colour_1;
                                                        vc = max(_e3574.xyz, vec3(0f));
                                                        let _e3580 = t_1;
                                                        let _e3582 = t_1;
                                                        if kMobileFast {
                                                            let _e3584 = vc;
                                                            let _e3585 = vc;
                                                            local_58 = (_e3584 * _e3585);
                                                        } else {
                                                            let _e3587 = vc;
                                                            local_58 = pow(_e3587, vec3(2.2f));
                                                        }
                                                        let _e3592 = local_58;
                                                        let _e3593 = (_e3582.xyz * _e3592);
                                                        t_1.x = _e3593.x;
                                                        t_1.y = _e3593.y;
                                                        t_1.z = _e3593.z;
                                                    }
                                                }
                                            }
                                        } else {
                                            let _e3600 = flags;
                                            if ((_e3600 & kFlagVertexLit) != 0u) {
                                                {
                                                    let _e3604 = v_colour_1;
                                                    vc_1 = max(_e3604.xyz, vec3(0f));
                                                    if kMobileFast {
                                                        let _e3610 = vc_1;
                                                        let _e3611 = vc_1;
                                                        local_59 = (_e3610 * _e3611);
                                                    } else {
                                                        let _e3613 = vc_1;
                                                        local_59 = pow(_e3613, vec3(2.2f));
                                                    }
                                                    let _e3618 = local_59;
                                                    let _e3619 = draw;
                                                    let _e3622 = (_e3618 * _e3619.tint.xyz);
                                                    let _e3623 = v_colour_1;
                                                    t_1 = vec4<f32>(_e3622.x, _e3622.y, _e3622.z, _e3623.w);
                                                }
                                            } else {
                                                {
                                                    let _e3629 = draw;
                                                    let _e3631 = _e3629.tint.xyz;
                                                    t_1 = vec4<f32>(_e3631.x, _e3631.y, _e3631.z, 1f);
                                                }
                                            }
                                        }
                                        let _e3642 = blend_2;
                                        if (((kWorldPassMode == 3i) || (kWorldPassMode == 5i)) && (_e3642 == kAdditive)) {
                                            {
                                                let _e3645 = t_1;
                                                add_col = _e3645;
                                                let _e3647 = flags;
                                                let _e3651 = flags;
                                                let _e3656 = flags;
                                                if ((((_e3647 & kFlagTextured) != 0u) && ((_e3651 & kFlagVertexBlend) != 0u)) && ((_e3656 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e3661 = frame;
                                                        t_sec_1 = _e3661.env_basis_x.w;
                                                        let _e3665 = v_uv0_1;
                                                        let _e3666 = draw;
                                                        base_uv = (_e3665 * _e3666.tint.xy);
                                                        let _e3671 = base_uv;
                                                        let _e3673 = t_sec_1;
                                                        let _e3679 = textureSample(albedo_tex, albedo_smp, (_e3671 + vec2<f32>(0f, (-(_e3673) * 0.78f))));
                                                        f1_ = _e3679;
                                                        let _e3681 = base_uv;
                                                        let _e3687 = t_sec_1;
                                                        let _e3693 = textureSample(albedo_tex, albedo_smp, ((_e3681 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e3687) * 1.24f))));
                                                        f2_ = _e3693;
                                                        let _e3695 = f1_;
                                                        let _e3697 = f2_;
                                                        let _e3701 = mix(_e3695.xyz, _e3697.xyz, vec3(0.42f));
                                                        let _e3702 = f1_;
                                                        let _e3704 = f2_;
                                                        add_col = vec4<f32>(_e3701.x, _e3701.y, _e3701.z, clamp(max(_e3702.w, (_e3704.w * 0.85f)), 0f, 1f));
                                                        let _e3716 = v_uv0_1;
                                                        let _e3717 = draw;
                                                        let _e3722 = t_sec_1;
                                                        let _e3728 = textureSample(layer_b_tex, layer_b_smp, ((_e3716 * _e3717.tint.zw) + vec2<f32>(0f, (-(_e3722) * 0.45f))));
                                                        op = _e3728;
                                                        let _e3731 = add_col;
                                                        let _e3733 = op;
                                                        if (_e3733.w < 0.99f) {
                                                            let _e3737 = op;
                                                            local_60 = _e3737.w;
                                                        } else {
                                                            let _e3739 = op;
                                                            local_60 = dot(_e3739.xyz, vec3(0.3333f));
                                                        }
                                                        let _e3745 = local_60;
                                                        add_col.w = (_e3731.w * clamp(_e3745, 0f, 1f));
                                                        let _e3753 = up_10;
                                                        let _e3754 = sun_8;
                                                        sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e3753, _e3754));
                                                        let _e3758 = sky_col;
                                                        let _e3761 = sun_col;
                                                        let _e3763 = sun_above_a;
                                                        foam_lit = ((_e3758 * 0.78f) + (_e3761 * (0.48f * _e3763)));
                                                        let _e3768 = add_col;
                                                        let _e3770 = add_col;
                                                        let _e3772 = foam_lit;
                                                        let _e3778 = (_e3770.xyz * clamp(_e3772, vec3(0.04f), vec3(1.15f)));
                                                        add_col.x = _e3778.x;
                                                        add_col.y = _e3778.y;
                                                        add_col.z = _e3778.z;
                                                    }
                                                }
                                                let _e3785 = add_col;
                                                let _e3787 = add_col;
                                                let _e3790 = v_colour_1;
                                                let _e3793 = draw;
                                                let _e3797 = v_position_1;
                                                let _e3798 = up_10;
                                                let _e3799 = haze_transmittance(_e3797, _e3798);
                                                add_lin = ((((_e3785.xyz * _e3787.w) * _e3790.w) * _e3793.up.w) * _e3799);
                                                let _e3802 = add_lin;
                                                let _e3803 = out_rgb(_e3802);
                                                out_color = vec4<f32>(_e3803.x, _e3803.y, _e3803.z, 0f);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e3814 = blend_2;
                                                if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e3814 == kCoverage)) {
                                                    {
                                                        let _e3819 = have_early_cutout;
                                                        if ((kWorldPassMode == 2i) && _e3819) {
                                                            {
                                                                let _e3821 = early_a2c_alpha;
                                                                a2c_alpha = _e3821;
                                                            }
                                                        } else {
                                                            {
                                                                let _e3822 = t_1;
                                                                let _e3824 = fwidth(_e3822.w);
                                                                a_fw = clamp(max(_e3824, 0.0001f), 0.015f, 0.16f);
                                                                let _e3831 = t_1;
                                                                if (_e3831.w >= 0.85f) {
                                                                    local_61 = 1f;
                                                                } else {
                                                                    let _e3836 = t_1;
                                                                    let _e3840 = a_fw;
                                                                    local_61 = clamp((((_e3836.w - 0.42f) / _e3840) + 0.5f), 0f, 1f);
                                                                }
                                                                let _e3848 = local_61;
                                                                a2c_alpha = _e3848;
                                                                let _e3849 = flags;
                                                                let _e3853 = t_1;
                                                                let _e3858 = a2c_alpha;
                                                                if ((((_e3849 & kFlagAlphaTest) != 0u) && (_e3853.w < 0.42f)) || (_e3858 <= 0.004f)) {
                                                                    discard;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3862 = flags;
                                                if ((_e3862 & kFlagBillboard) != 0u) {
                                                    let _e3866 = t_1;
                                                    let _e3868 = t_1;
                                                    let _e3871 = v_colour_1;
                                                    let _e3880 = (_e3868.xyz * (1.85f * pow(max(_e3871.xyz, vec3(0f)), vec3(1.35f))));
                                                    t_1.x = _e3880.x;
                                                    t_1.y = _e3880.y;
                                                    t_1.z = _e3880.z;
                                                }
                                                let _e3887 = n_geom;
                                                n_16 = _e3887;
                                                let _e3894 = flags;
                                                let _e3899 = flags;
                                                let _e3904 = flags;
                                                let _e3912 = flags;
                                                if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e3894 & kFlagNormalMap) != 0u)) && ((_e3899 & kFlagBillboard) == 0u)) && ((_e3904 & 12u) != 0u)) && ((_e3912 & kFlagRoadModulate) == 0u)) {
                                                    {
                                                        let _e3917 = flags;
                                                        let _e3924 = flags;
                                                        explicit_norm_b = (((_e3917 & 1081344u) == 0u) && ((_e3924 & kFlagWaterNormalB) != 0u));
                                                        let _e3930 = explicit_norm_b;
                                                        if _e3930 {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        } else {
                                                            let _e3932 = flags;
                                                            if ((_e3932 & kFlagSpecMap) != 0u) {
                                                                {
                                                                    let _e3939 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                                    sp_avg = _e3939;
                                                                    let _e3941 = sp_avg;
                                                                    let _e3945 = sp_avg;
                                                                    let _e3950 = sp_avg;
                                                                    let _e3958 = sp_avg;
                                                                    if ((((_e3941.z < 0.001f) && (_e3945.w > 0.995f)) && (abs((_e3950.x - 0.5f)) < 0.2f)) && (abs((_e3958.y - 0.5f)) < 0.2f)) {
                                                                        {
                                                                            spec_slot_is_norm_b = true;
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3968 = flags;
                                                let _e3973 = flags;
                                                let _e3978 = draw;
                                                if (((!(kEnvProbe) && ((_e3968 & kFlagNormalMap) != 0u)) && ((_e3973 & kFlagBillboard) == 0u)) && (_e3978.params.z < 0.5f)) {
                                                    {
                                                        if kMobileFast {
                                                            let _e3984 = flags;
                                                            if ((_e3984 & kFlagRoad) != 0u) {
                                                                local_62 = 24f;
                                                            } else {
                                                                local_62 = 22f;
                                                            }
                                                            let _e3991 = local_62;
                                                            local_64 = _e3991;
                                                        } else {
                                                            let _e3992 = flags;
                                                            if ((_e3992 & kFlagRoad) != 0u) {
                                                                local_63 = 95f;
                                                            } else {
                                                                local_63 = 75f;
                                                            }
                                                            let _e3999 = local_63;
                                                            local_64 = _e3999;
                                                        }
                                                        let _e4001 = local_64;
                                                        nm_near = _e4001;
                                                        if kMobileFast {
                                                            let _e4003 = flags;
                                                            if ((_e4003 & kFlagRoad) != 0u) {
                                                                local_65 = 44f;
                                                            } else {
                                                                local_65 = 40f;
                                                            }
                                                            let _e4010 = local_65;
                                                            local_67 = _e4010;
                                                        } else {
                                                            let _e4011 = flags;
                                                            if ((_e4011 & kFlagRoad) != 0u) {
                                                                local_66 = 165f;
                                                            } else {
                                                                local_66 = 130f;
                                                            }
                                                            let _e4018 = local_66;
                                                            local_67 = _e4018;
                                                        }
                                                        let _e4020 = local_67;
                                                        nm_far = _e4020;
                                                        let _e4023 = nm_near;
                                                        let _e4024 = nm_far;
                                                        let _e4025 = eye_dist;
                                                        fade_nm = (1f - smoothstep(_e4023, _e4024, _e4025));
                                                        let _e4029 = fade_nm;
                                                        if (_e4029 > 0.001f) {
                                                            {
                                                                let _e4037 = frame;
                                                                hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e4037.shadow_bias.z > 0.5f));
                                                                let _e4044 = v_uv0_1;
                                                                let _e4045 = draw;
                                                                nm_uv = (_e4044 * _e4045.tint.xy);
                                                                let _e4050 = dp1_quad;
                                                                nm_dp1_ = _e4050;
                                                                let _e4052 = dp2_quad;
                                                                nm_dp2_ = _e4052;
                                                                let _e4054 = uv0_dx_quad;
                                                                let _e4055 = draw;
                                                                nm_dx = (_e4054 * _e4055.tint.xy);
                                                                let _e4060 = uv0_dy_quad;
                                                                let _e4061 = draw;
                                                                nm_dy = (_e4060 * _e4061.tint.xy);
                                                                let _e4067 = hex_global_nm;
                                                                if _e4067 {
                                                                    {
                                                                        let _e4068 = use_hex;
                                                                        if _e4068 {
                                                                            {
                                                                                loop {
                                                                                    {
                                                                                        let _e4069 = hex_a;
                                                                                        let _e4071 = hex_a;
                                                                                        let _e4073 = hex_a;
                                                                                        let _e4075 = nm_dx;
                                                                                        let _e4076 = hex_rot_v(_e4073.cs1_, _e4075);
                                                                                        let _e4077 = hex_a;
                                                                                        let _e4079 = nm_dy;
                                                                                        let _e4080 = hex_rot_v(_e4077.cs1_, _e4079);
                                                                                        let _e4081 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4071.uv1_, _e4076, _e4080);
                                                                                        let _e4088 = hex_rot_t(_e4069.cs1_, ((_e4081.xy * 2f) - vec2(1f)));
                                                                                        _n1_ = _e4088;
                                                                                        let _e4090 = hex_a;
                                                                                        let _e4092 = hex_a;
                                                                                        let _e4094 = hex_a;
                                                                                        let _e4096 = nm_dx;
                                                                                        let _e4097 = hex_rot_v(_e4094.cs2_, _e4096);
                                                                                        let _e4098 = hex_a;
                                                                                        let _e4100 = nm_dy;
                                                                                        let _e4101 = hex_rot_v(_e4098.cs2_, _e4100);
                                                                                        let _e4102 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4092.uv2_, _e4097, _e4101);
                                                                                        let _e4109 = hex_rot_t(_e4090.cs2_, ((_e4102.xy * 2f) - vec2(1f)));
                                                                                        _n2_ = _e4109;
                                                                                        let _e4111 = hex_a;
                                                                                        let _e4113 = hex_a;
                                                                                        let _e4115 = hex_a;
                                                                                        let _e4117 = nm_dx;
                                                                                        let _e4118 = hex_rot_v(_e4115.cs3_, _e4117);
                                                                                        let _e4119 = hex_a;
                                                                                        let _e4121 = nm_dy;
                                                                                        let _e4122 = hex_rot_v(_e4119.cs3_, _e4121);
                                                                                        let _e4123 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4113.uv3_, _e4118, _e4122);
                                                                                        let _e4130 = hex_rot_t(_e4111.cs3_, ((_e4123.xy * 2f) - vec2(1f)));
                                                                                        _n3_ = _e4130;
                                                                                        let _e4132 = _n1_;
                                                                                        let _e4133 = hex_w_a;
                                                                                        let _e4136 = _n2_;
                                                                                        let _e4137 = hex_w_a;
                                                                                        let _e4141 = _n3_;
                                                                                        let _e4142 = hex_w_a;
                                                                                        nm_dxy = (((_e4132 * _e4133.x) + (_e4136 * _e4137.y)) + (_e4141 * _e4142.z));
                                                                                    }
                                                                                    if true {
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                let _e4148 = hex_blend;
                                                                                if (_e4148 < 0.999f) {
                                                                                    {
                                                                                        let _e4151 = nm_uv;
                                                                                        let _e4152 = nm_dx;
                                                                                        let _e4153 = nm_dy;
                                                                                        let _e4154 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4151, _e4152, _e4153);
                                                                                        let _e4161 = nm_dxy;
                                                                                        let _e4162 = hex_blend;
                                                                                        nm_dxy = mix(((_e4154.xy * 2f) - vec2(1f)), _e4161, vec2(_e4162));
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e4165 = nm_uv;
                                                                                let _e4166 = nm_dx;
                                                                                let _e4167 = nm_dy;
                                                                                let _e4168 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4165, _e4166, _e4167);
                                                                                nm_dxy = ((_e4168.xy * 2f) - vec2(1f));
                                                                            }
                                                                        }
                                                                    }
                                                                } else {
                                                                    {
                                                                        let _e4175 = nm_uv;
                                                                        let _e4176 = nm_dx;
                                                                        let _e4177 = nm_dy;
                                                                        let _e4178 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4175, _e4176, _e4177);
                                                                        nm_dxy = ((_e4178.xy * 2f) - vec2(1f));
                                                                    }
                                                                }
                                                                let _e4185 = n_geom;
                                                                let _e4186 = nm_dp1_;
                                                                let _e4187 = nm_dp2_;
                                                                let _e4188 = nm_dx;
                                                                let _e4189 = nm_dy;
                                                                let _e4190 = nm_dxy;
                                                                let _e4191 = perturb_normal_dxy_dp_duv(_e4185, _e4186, _e4187, _e4188, _e4189, _e4190);
                                                                np = _e4191;
                                                                let _e4195 = spec_slot_is_norm_b;
                                                                let _e4196 = layer_b_w;
                                                                if (_e4195 && (_e4196 > 0.01f)) {
                                                                    {
                                                                        let _e4200 = uv0_dx_quad;
                                                                        let _e4201 = draw;
                                                                        sb_dx = (_e4200 * _e4201.tint.zw);
                                                                        let _e4206 = uv0_dy_quad;
                                                                        let _e4207 = draw;
                                                                        sb_dy = (_e4206 * _e4207.tint.zw);
                                                                        let _e4213 = hex_global_nm;
                                                                        let _e4214 = use_hex;
                                                                        if (_e4213 && _e4214) {
                                                                            {
                                                                                loop {
                                                                                    {
                                                                                        let _e4216 = hex_b;
                                                                                        let _e4218 = hex_b;
                                                                                        let _e4220 = hex_b;
                                                                                        let _e4222 = sb_dx;
                                                                                        let _e4223 = hex_rot_v(_e4220.cs1_, _e4222);
                                                                                        let _e4224 = hex_b;
                                                                                        let _e4226 = sb_dy;
                                                                                        let _e4227 = hex_rot_v(_e4224.cs1_, _e4226);
                                                                                        let _e4228 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4218.uv1_, _e4223, _e4227);
                                                                                        let _e4235 = hex_rot_t(_e4216.cs1_, ((_e4228.xy * 2f) - vec2(1f)));
                                                                                        _n1_1 = _e4235;
                                                                                        let _e4237 = hex_b;
                                                                                        let _e4239 = hex_b;
                                                                                        let _e4241 = hex_b;
                                                                                        let _e4243 = sb_dx;
                                                                                        let _e4244 = hex_rot_v(_e4241.cs2_, _e4243);
                                                                                        let _e4245 = hex_b;
                                                                                        let _e4247 = sb_dy;
                                                                                        let _e4248 = hex_rot_v(_e4245.cs2_, _e4247);
                                                                                        let _e4249 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4239.uv2_, _e4244, _e4248);
                                                                                        let _e4256 = hex_rot_t(_e4237.cs2_, ((_e4249.xy * 2f) - vec2(1f)));
                                                                                        _n2_1 = _e4256;
                                                                                        let _e4258 = hex_b;
                                                                                        let _e4260 = hex_b;
                                                                                        let _e4262 = hex_b;
                                                                                        let _e4264 = sb_dx;
                                                                                        let _e4265 = hex_rot_v(_e4262.cs3_, _e4264);
                                                                                        let _e4266 = hex_b;
                                                                                        let _e4268 = sb_dy;
                                                                                        let _e4269 = hex_rot_v(_e4266.cs3_, _e4268);
                                                                                        let _e4270 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4260.uv3_, _e4265, _e4269);
                                                                                        let _e4277 = hex_rot_t(_e4258.cs3_, ((_e4270.xy * 2f) - vec2(1f)));
                                                                                        _n3_1 = _e4277;
                                                                                        let _e4279 = _n1_1;
                                                                                        let _e4280 = hex_w_b;
                                                                                        let _e4283 = _n2_1;
                                                                                        let _e4284 = hex_w_b;
                                                                                        let _e4288 = _n3_1;
                                                                                        let _e4289 = hex_w_b;
                                                                                        nm_b_dxy = (((_e4279 * _e4280.x) + (_e4283 * _e4284.y)) + (_e4288 * _e4289.z));
                                                                                    }
                                                                                    if true {
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                let _e4295 = hex_blend;
                                                                                if (_e4295 < 0.999f) {
                                                                                    {
                                                                                        let _e4298 = uv_b_saved;
                                                                                        let _e4299 = sb_dx;
                                                                                        let _e4300 = sb_dy;
                                                                                        let _e4301 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4298, _e4299, _e4300);
                                                                                        let _e4308 = nm_b_dxy;
                                                                                        let _e4309 = hex_blend;
                                                                                        nm_b_dxy = mix(((_e4301.xy * 2f) - vec2(1f)), _e4308, vec2(_e4309));
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e4312 = uv_b_saved;
                                                                                let _e4313 = sb_dx;
                                                                                let _e4314 = sb_dy;
                                                                                let _e4315 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4312, _e4313, _e4314);
                                                                                nm_b_dxy = ((_e4315.xy * 2f) - vec2(1f));
                                                                            }
                                                                        }
                                                                        let _e4322 = n_geom;
                                                                        let _e4323 = dp1_quad;
                                                                        let _e4324 = dp2_quad;
                                                                        let _e4325 = sb_dx;
                                                                        let _e4326 = sb_dy;
                                                                        let _e4327 = nm_b_dxy;
                                                                        let _e4328 = perturb_normal_dxy_dp_duv(_e4322, _e4323, _e4324, _e4325, _e4326, _e4327);
                                                                        np_b = _e4328;
                                                                        let _e4330 = np;
                                                                        np_h0_ = _e4330;
                                                                        let _e4332 = np_b;
                                                                        np_h1_ = _e4332;
                                                                        let _e4334 = np_h0_;
                                                                        let _e4335 = np_h1_;
                                                                        let _e4336 = layer_b_w;
                                                                        np_m = mix(_e4334, _e4335, vec3(_e4336));
                                                                        let _e4340 = np_m;
                                                                        let _e4341 = np_m;
                                                                        np_l2_ = dot(_e4340, _e4341);
                                                                        let _e4344 = np_l2_;
                                                                        if (_e4344 > 0.000001f) {
                                                                            let _e4347 = np_m;
                                                                            let _e4348 = np_l2_;
                                                                            local_68 = vec3<f32>((_e4347 * inverseSqrt(_e4348)));
                                                                        } else {
                                                                            let _e4352 = n_geom;
                                                                            local_68 = _e4352;
                                                                        }
                                                                        let _e4354 = local_68;
                                                                        np = _e4354;
                                                                    }
                                                                }
                                                                let _e4355 = spec_slot_is_norm_b;
                                                                let _e4357 = flags;
                                                                let _e4362 = layer_b_w;
                                                                let _e4365 = layer_c_w;
                                                                if ((!(_e4355) && ((_e4357 & kFlagRoad) != 0u)) && ((_e4362 > 0.01f) || (_e4365 > 0.01f))) {
                                                                    {
                                                                        let _e4370 = nm_strength;
                                                                        let _e4373 = layer_b_w;
                                                                        let _e4377 = layer_c_w;
                                                                        nm_strength = (_e4370 * (mix(1f, 0.58f, _e4373) * mix(1f, 0.45f, _e4377)));
                                                                    }
                                                                }
                                                                let _e4381 = n_geom;
                                                                n_h0_ = _e4381;
                                                                let _e4383 = np;
                                                                n_h1_ = _e4383;
                                                                let _e4385 = n_h0_;
                                                                let _e4386 = n_h1_;
                                                                let _e4387 = fade_nm;
                                                                let _e4388 = nm_strength;
                                                                n_m = mix(_e4385, _e4386, vec3((_e4387 * _e4388)));
                                                                let _e4393 = n_m;
                                                                let _e4394 = n_m;
                                                                n_l2_ = dot(_e4393, _e4394);
                                                                let _e4397 = n_l2_;
                                                                if (_e4397 > 0.000001f) {
                                                                    let _e4400 = n_m;
                                                                    let _e4401 = n_l2_;
                                                                    local_69 = vec3<f32>((_e4400 * inverseSqrt(_e4401)));
                                                                } else {
                                                                    let _e4405 = n_geom;
                                                                    local_69 = _e4405;
                                                                }
                                                                let _e4407 = local_69;
                                                                n_16 = _e4407;
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4411 = flags;
                                                let _e4416 = spec_slot_is_norm_b;
                                                let _e4419 = flags;
                                                let _e4424 = flags;
                                                let _e4432 = flags;
                                                has_real_spec = ((((!(kEnvProbe) && ((_e4411 & kFlagSpecMap) != 0u)) && !(_e4416)) && ((_e4419 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e4424 & 12u) != 0u)) && ((_e4432 & kFlagNormalMap) != 0u))));
                                                let _e4440 = has_real_spec;
                                                if _e4440 {
                                                    {
                                                        let _e4441 = v_uv0_1;
                                                        let _e4442 = draw;
                                                        sp_uv = (_e4441 * _e4442.tint.xy);
                                                        let _e4447 = uv0_dx_quad;
                                                        let _e4448 = draw;
                                                        sp_dx = (_e4447 * _e4448.tint.xy);
                                                        let _e4453 = uv0_dy_quad;
                                                        let _e4454 = draw;
                                                        sp_dy = (_e4453 * _e4454.tint.xy);
                                                        let _e4462 = frame;
                                                        let _e4468 = use_hex;
                                                        if (((kEnableHexTiling && !(kMobileFast)) && (_e4462.shadow_bias.z > 0.5f)) && _e4468) {
                                                            {
                                                                loop {
                                                                    {
                                                                        let _e4470 = hex_a;
                                                                        let _e4472 = hex_a;
                                                                        let _e4474 = sp_dx;
                                                                        let _e4475 = hex_rot_v(_e4472.cs1_, _e4474);
                                                                        let _e4476 = hex_a;
                                                                        let _e4478 = sp_dy;
                                                                        let _e4479 = hex_rot_v(_e4476.cs1_, _e4478);
                                                                        let _e4480 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4470.uv1_, _e4475, _e4479);
                                                                        _s1_ = _e4480;
                                                                        let _e4482 = hex_a;
                                                                        let _e4484 = hex_a;
                                                                        let _e4486 = sp_dx;
                                                                        let _e4487 = hex_rot_v(_e4484.cs2_, _e4486);
                                                                        let _e4488 = hex_a;
                                                                        let _e4490 = sp_dy;
                                                                        let _e4491 = hex_rot_v(_e4488.cs2_, _e4490);
                                                                        let _e4492 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4482.uv2_, _e4487, _e4491);
                                                                        _s2_ = _e4492;
                                                                        let _e4494 = hex_a;
                                                                        let _e4496 = hex_a;
                                                                        let _e4498 = sp_dx;
                                                                        let _e4499 = hex_rot_v(_e4496.cs3_, _e4498);
                                                                        let _e4500 = hex_a;
                                                                        let _e4502 = sp_dy;
                                                                        let _e4503 = hex_rot_v(_e4500.cs3_, _e4502);
                                                                        let _e4504 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4494.uv3_, _e4499, _e4503);
                                                                        _s3_ = _e4504;
                                                                        let _e4506 = _s1_;
                                                                        let _e4507 = hex_w_a;
                                                                        let _e4510 = _s2_;
                                                                        let _e4511 = hex_w_a;
                                                                        let _e4515 = _s3_;
                                                                        let _e4516 = hex_w_a;
                                                                        sp_sample = (((_e4506 * _e4507.x) + (_e4510 * _e4511.y)) + (_e4515 * _e4516.z));
                                                                    }
                                                                    if true {
                                                                        break;
                                                                    }
                                                                }
                                                                let _e4522 = hex_blend;
                                                                if (_e4522 < 0.999f) {
                                                                    {
                                                                        let _e4525 = sp_uv;
                                                                        let _e4526 = sp_dx;
                                                                        let _e4527 = sp_dy;
                                                                        let _e4528 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4525, _e4526, _e4527);
                                                                        let _e4529 = sp_sample;
                                                                        let _e4530 = hex_blend;
                                                                        sp_sample = mix(_e4528, _e4529, vec4(_e4530));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e4533 = sp_uv;
                                                                let _e4534 = sp_dx;
                                                                let _e4535 = sp_dy;
                                                                let _e4536 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4533, _e4534, _e4535);
                                                                sp_sample = _e4536;
                                                            }
                                                        }
                                                        let _e4537 = sp_sample;
                                                        spec_mask = dot(_e4537.xyz, vec3(0.3333f));
                                                    }
                                                }
                                                let _e4548 = flags;
                                                if ((_e4548 & 1097776u) == 0u) {
                                                    {
                                                        let _e4561 = draw;
                                                        lmp = unpack2x16float(bitcast<u32>(_e4561.params.w));
                                                        let _e4567 = lmp;
                                                        let _e4572 = lmp;
                                                        if ((_e4567.y < -0.01f) && (_e4572.y >= -4.5f)) {
                                                            {
                                                                let _e4578 = lmp;
                                                                refl_strength = -(_e4578.y);
                                                                let _e4581 = flags;
                                                                let _e4585 = lmp;
                                                                let _e4590 = lmp;
                                                                if ((((_e4581 & kFlagLightMap) != 0u) && (_e4585.x > 0.01f)) && (_e4590.x <= 6f)) {
                                                                    let _e4595 = lmp;
                                                                    lm_scale = _e4595.x;
                                                                }
                                                            }
                                                        } else {
                                                            let _e4597 = flags;
                                                            let _e4601 = lmp;
                                                            let _e4606 = lmp;
                                                            if ((((_e4597 & kFlagLightMap) != 0u) && (_e4601.x > 0.01f)) && (_e4606.x <= 6f)) {
                                                                {
                                                                    let _e4611 = lmp;
                                                                    lm_scale = _e4611.x;
                                                                    let _e4613 = lmp;
                                                                    let _e4617 = lmp;
                                                                    if ((_e4613.y >= 0f) && (_e4617.y <= 0.5f)) {
                                                                        let _e4622 = lmp;
                                                                        ao_floor = _e4622.y;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4626 = flags;
                                                let _e4630 = flags;
                                                if (((_e4626 & kFlagAoMap) != 0u) && ((_e4630 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e4635 = ao_floor;
                                                        let _e4637 = ao_floor;
                                                        let _e4639 = v_uv2_1;
                                                        let _e4640 = textureSample(ao_map_tex, ao_map_smp, _e4639);
                                                        ao = (_e4635 + ((1f - _e4637) * _e4640.y));
                                                    }
                                                }
                                                let _e4644 = n_16;
                                                let _e4645 = sun_8;
                                                ndl = max(dot(_e4644, _e4645), 0f);
                                                let _e4652 = flags;
                                                is_bb_shadow = ((_e4652 & kFlagBillboard) != 0u);
                                                let _e4657 = shadow_scale;
                                                let _e4660 = is_bb_shadow;
                                                let _e4661 = ndl;
                                                let _e4668 = eye_dist;
                                                if (((_e4657 > 0.001f) && (_e4660 || (_e4661 > 0f))) && ((!(kMobileFast) || kThreeCascades) || (_e4668 < 420f))) {
                                                    {
                                                        let _e4673 = v_position_1;
                                                        let _e4674 = is_bb_shadow;
                                                        if _e4674 {
                                                            let _e4675 = up_10;
                                                            local_70 = _e4675;
                                                        } else {
                                                            let _e4676 = n_geom;
                                                            local_70 = _e4676;
                                                        }
                                                        let _e4678 = local_70;
                                                        let _e4679 = is_bb_shadow;
                                                        let _e4681 = blend_2;
                                                        let _e4686 = blend_2;
                                                        let _e4689 = is_bb_shadow;
                                                        let _e4691 = eye_dist;
                                                        let _e4696 = sun_shadow(_e4673, _e4678, (!(_e4679) && (_e4681 != kCoverage)), ((((kWorldPassMode == 2i) || (_e4686 == kCoverage)) || _e4689) || (kMobileFast && (_e4691 > 24f))));
                                                        s_val = _e4696;
                                                        let _e4698 = is_bb_shadow;
                                                        if _e4698 {
                                                            let _e4701 = s_val;
                                                            local_71 = mix(0.32f, 1f, _e4701);
                                                        } else {
                                                            let _e4703 = s_val;
                                                            local_71 = _e4703;
                                                        }
                                                        let _e4705 = local_71;
                                                        raw_shade = _e4705;
                                                    }
                                                }
                                                let _e4707 = raw_shade;
                                                let _e4708 = shadow_scale;
                                                shade = mix(1f, _e4707, _e4708);
                                                let _e4711 = frame;
                                                if (_e4711.sun_color.w >= 0f) {
                                                    let _e4716 = frame;
                                                    local_72 = max(_e4716.car_light_top.w, 0.01f);
                                                } else {
                                                    local_72 = 1f;
                                                }
                                                let _e4723 = local_72;
                                                ibl_amb = _e4723;
                                                let _e4725 = flags;
                                                let _e4734 = flags;
                                                is_prop_pix = (((_e4725 & 896u) != 0u) && ((_e4734 & kFlagBillboard) == 0u));
                                                let _e4740 = is_prop_pix;
                                                if _e4740 {
                                                    let _e4742 = sky_col;
                                                    let _e4745 = gnd_col;
                                                    local_73 = ((0.7f * _e4742) + (0.3f * _e4745));
                                                } else {
                                                    let _e4748 = gnd_col;
                                                    let _e4749 = sky_col;
                                                    let _e4752 = n_16;
                                                    let _e4753 = up_10;
                                                    local_73 = mix(_e4748, _e4749, vec3((0.5f + (0.5f * dot(_e4752, _e4753)))));
                                                }
                                                let _e4760 = local_73;
                                                hemi_amb = _e4760;
                                                let _e4762 = draw;
                                                let _e4765 = draw;
                                                emissive_force = clamp(((_e4762.params.z - floor((_e4765.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                                let _e4778 = flags;
                                                has_lm = ((_e4778 & kFlagLightMap) != 0u);
                                                let _e4783 = flags;
                                                has_em = ((_e4783 & kFlagEmissiveMap) != 0u);
                                                let _e4791 = has_lm;
                                                if _e4791 {
                                                    {
                                                        let _e4792 = frame;
                                                        let _e4795 = emissive_force;
                                                        lm_gain = max(_e4792.sky_color.w, _e4795);
                                                        let _e4798 = lm_gain;
                                                        if (_e4798 > 0.002f) {
                                                            {
                                                                let _e4801 = v_uv2_1;
                                                                let _e4802 = sample_light_map_clamp(_e4801);
                                                                let _e4804 = lm_gain;
                                                                let _e4805 = lm_scale;
                                                                lm_irrad = (_e4802.xyz * (_e4804 * _e4805));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4808 = blend_2;
                                                let _e4810 = flags;
                                                let _e4820 = flags;
                                                is_terrain_or_road = (((_e4808 == kOpaque) && ((_e4810 & 1048588u) != 0u)) && ((_e4820 & 229424u) == 0u));
                                                let _e4835 = is_terrain_or_road;
                                                let _e4836 = v_colour_1;
                                                if (_e4835 && (_e4836.w < 0.995f)) {
                                                    let _e4841 = v_colour_1;
                                                    let _e4843 = v_colour_1;
                                                    local_74 = (_e4841.w * _e4843.w);
                                                } else {
                                                    local_74 = 1f;
                                                }
                                                let _e4848 = local_74;
                                                vcol_a_dark = _e4848;
                                                let _e4850 = t_1;
                                                let _e4852 = vcol_a_dark;
                                                albedo_shaded = (_e4850.xyz * _e4852);
                                                let _e4855 = sun_col;
                                                let _e4856 = ndl;
                                                let _e4858 = shade;
                                                let _e4860 = hemi_amb;
                                                let _e4862 = ao;
                                                let _e4864 = lm_irrad;
                                                light = (((((_e4855 * _e4856) * _e4858) + _e4860) * _e4862) + _e4864);
                                                let _e4867 = albedo_shaded;
                                                let _e4868 = light;
                                                let _e4870 = draw;
                                                colour_4 = ((_e4867 * _e4868) * _e4870.up.w);
                                                let _e4875 = flags;
                                                is_tree_foliage = ((_e4875 & 393216u) == 393216u);
                                                let _e4885 = flags;
                                                let _e4889 = is_tree_foliage;
                                                is_foliage_sss = (((_e4885 & kFlagBillboard) != 0u) || _e4889);
                                                let _e4892 = is_foliage_sss;
                                                if _e4892 {
                                                    {
                                                        let _e4893 = up_10;
                                                        let _e4894 = sun_8;
                                                        sun_elev_fol = clamp(dot(_e4893, _e4894), 0f, 1f);
                                                        let _e4902 = sun_elev_fol;
                                                        sss_vis = smoothstep(0.02f, 0.22f, _e4902);
                                                        let _e4905 = sss_vis;
                                                        if (_e4905 > 0.001f) {
                                                            {
                                                                let _e4908 = view;
                                                                let _e4909 = sun_8;
                                                                bs_d = clamp(dot(_e4908, -(_e4909)), 0f, 1f);
                                                                let _e4916 = bs_d;
                                                                let _e4917 = bs_d;
                                                                let _e4919 = bs_d;
                                                                back_scatter = ((_e4916 * _e4917) * _e4919);
                                                                let _e4922 = n_16;
                                                                let _e4924 = sun_8;
                                                                rim_wrap = clamp(((dot(-(_e4922), _e4924) * 0.5f) + 0.5f), 0f, 1f);
                                                                let _e4934 = flags;
                                                                if ((_e4934 & kFlagBillboard) != 0u) {
                                                                    local_75 = 0.42f;
                                                                } else {
                                                                    local_75 = 0.3f;
                                                                }
                                                                let _e4941 = local_75;
                                                                let _e4942 = sss_vis;
                                                                sss_gain = (_e4941 * _e4942);
                                                                let _e4945 = t_1;
                                                                let _e4952 = sun_col;
                                                                let _e4954 = back_scatter;
                                                                let _e4957 = rim_wrap;
                                                                let _e4964 = shade;
                                                                let _e4967 = sss_gain;
                                                                let _e4969 = ao;
                                                                fol_sss = ((((((_e4945.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e4952) * ((_e4954 * 0.72f) + (_e4957 * 0.28f))) * mix(0.25f, 1f, _e4964)) * _e4967) * _e4969);
                                                                let _e4972 = colour_4;
                                                                let _e4973 = fol_sss;
                                                                let _e4974 = draw;
                                                                colour_4 = (_e4972 + (_e4973 * _e4974.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4987 = flags;
                                                let _e4992 = flags;
                                                is_road_pix = (((kWorldPassMode != 2i) && ((_e4987 & kFlagRoad) != 0u)) && ((_e4992 & kFlagBillboard) == 0u));
                                                let _e4998 = is_road_pix;
                                                if _e4998 {
                                                    {
                                                        let _e5000 = t_1;
                                                        inv_b = (1f / max(_e5000.z, 0.02f));
                                                        let _e5006 = t_1;
                                                        let _e5008 = inv_b;
                                                        rb_ratio = (_e5006.x * _e5008);
                                                        let _e5011 = t_1;
                                                        let _e5013 = inv_b;
                                                        gb_ratio = (_e5011.y * _e5013);
                                                        let _e5016 = t_1;
                                                        let _e5018 = t_1;
                                                        rg_ratio = (_e5016.x / max(_e5018.y, 0.02f));
                                                        let _e5026 = rb_ratio;
                                                        let _e5030 = gb_ratio;
                                                        let _e5036 = rg_ratio;
                                                        ochre_mask = ((smoothstep(1.35f, 1.9f, _e5026) * smoothstep(1.12f, 1.45f, _e5030)) * (1f - smoothstep(1.75f, 2.35f, _e5036)));
                                                        let _e5041 = has_real_spec;
                                                        if _e5041 {
                                                            let _e5042 = ochre_mask;
                                                            local_76 = (_e5042 * 0.35f);
                                                        } else {
                                                            let _e5045 = ochre_mask;
                                                            local_76 = _e5045;
                                                        }
                                                        let _e5047 = local_76;
                                                        dirt_road = _e5047;
                                                        let _e5051 = dirt_road;
                                                        road_asphalt_w = (1f - (0.85f * _e5051));
                                                        let _e5057 = layer_b_w;
                                                        let _e5061 = layer_c_w;
                                                        let _e5064 = road_asphalt_w;
                                                        road_layer_spec = ((mix(1f, 0.4f, _e5057) * mix(1f, 0.26f, _e5061)) * _e5064);
                                                        let _e5068 = layer_b_w;
                                                        let _e5072 = layer_c_w;
                                                        let _e5077 = dirt_road;
                                                        road_layer_gloss = ((mix(1f, 0.34f, _e5068) * mix(1f, 0.22f, _e5072)) * mix(1f, 0.35f, _e5077));
                                                        if kEnableSsr {
                                                            let _e5082 = spec_mask;
                                                            let _e5085 = road_spec_mod;
                                                            let _e5087 = road_layer_spec;
                                                            surf_gloss = clamp((((0.18f + (0.24f * _e5082)) * _e5085) * _e5087), 0.02f, 0.44f);
                                                        }
                                                        let _e5095 = up_10;
                                                        let _e5096 = sun_8;
                                                        let _e5100 = frame;
                                                        road_day = (smoothstep(-0.04f, 0.16f, dot(_e5095, _e5096)) * (1f - clamp(_e5100.sky_color.w, 0f, 1f)));
                                                        let _e5109 = road_day;
                                                        if (_e5109 > 0.001f) {
                                                            {
                                                                let _e5112 = n_16;
                                                                let _e5113 = view;
                                                                nv_road = clamp(dot(_e5112, _e5113), 0f, 1f);
                                                                let _e5119 = view;
                                                                let _e5121 = n_16;
                                                                road_refl_dir = reflect(-(_e5119), _e5121);
                                                                let _e5124 = road_refl_dir;
                                                                let _e5125 = sun_8;
                                                                rs_dot = max(dot(_e5124, _e5125), 0f);
                                                                let _e5130 = rs_dot;
                                                                let _e5131 = rs_dot;
                                                                rs2_ = (_e5130 * _e5131);
                                                                if kMobileFast {
                                                                    let _e5134 = rs2_;
                                                                    let _e5135 = rs2_;
                                                                    local_77 = (_e5134 * _e5135);
                                                                } else {
                                                                    let _e5137 = rs_dot;
                                                                    local_77 = pow(_e5137, 4.5f);
                                                                }
                                                                let _e5141 = local_77;
                                                                road_sun_align = _e5141;
                                                                let _e5143 = sky_col;
                                                                let _e5144 = ibl_amb;
                                                                let _e5148 = frame;
                                                                let _e5154 = frame;
                                                                let _e5159 = sun_col;
                                                                let _e5163 = road_sun_align;
                                                                road_env_col = mix((((_e5143 * _e5144) * 1.15f) + (_e5148.fog_color.xyz * 0.35f)), max((_e5154.fog_scatter.xyz * 1.45f), (_e5159 * 0.85f)), vec3(_e5163));
                                                                let _e5168 = nv_road;
                                                                omv_rd = (1f - _e5168);
                                                                let _e5171 = omv_rd;
                                                                let _e5172 = omv_rd;
                                                                omv_rd2_ = (_e5171 * _e5172);
                                                                let _e5177 = omv_rd2_;
                                                                let _e5178 = omv_rd2_;
                                                                let _e5182 = road_layer_spec;
                                                                let _e5184 = road_spec_mod;
                                                                let _e5188 = shade;
                                                                let _e5191 = ao;
                                                                let _e5193 = road_day;
                                                                road_env_fres = ((((((0.04f + (0.28f * (_e5177 * _e5178))) * _e5182) * _e5184) * mix(0.45f, 1f, _e5188)) * _e5191) * _e5193);
                                                                let _e5196 = colour_4;
                                                                let _e5197 = road_env_col;
                                                                let _e5198 = road_env_fres;
                                                                let _e5200 = draw;
                                                                colour_4 = (_e5196 + ((_e5197 * _e5198) * _e5200.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e5209 = refl_strength;
                                                let _e5213 = flags;
                                                if (((kWorldPassMode != 2i) && (_e5209 > 0.01f)) && ((_e5213 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e5220 = spec_mask;
                                                        refl_mask = mix(0.75f, 1f, sqrt(clamp(_e5220, 0f, 1f)));
                                                        let _e5226 = is_road_pix;
                                                        if (kEnableSsr && !(_e5226)) {
                                                            let _e5231 = refl_mask;
                                                            surf_gloss = clamp((0.32f + (0.36f * _e5231)), 0.3f, 0.68f);
                                                        }
                                                        let _e5237 = n_16;
                                                        let _e5238 = view;
                                                        nv_r = clamp(dot(_e5237, _e5238), 0f, 1f);
                                                        let _e5244 = view;
                                                        let _e5246 = n_16;
                                                        r_dir_1 = reflect(-(_e5244), _e5246);
                                                        let _e5249 = r_dir_1;
                                                        let _e5250 = up_10;
                                                        r_up_1 = dot(_e5249, _e5250);
                                                        let _e5253 = r_up_1;
                                                        if (_e5253 < 0.04f) {
                                                            let _e5256 = r_dir_1;
                                                            let _e5257 = up_10;
                                                            let _e5259 = r_up_1;
                                                            r_dir_1 = normalize((_e5256 + (_e5257 * (0.04f - _e5259))));
                                                        }
                                                        let _e5266 = refl_strength;
                                                        refl_mip = mix(2.5f, 1.2f, clamp((_e5266 * 0.45f), 0f, 1f));
                                                        let _e5274 = frame;
                                                        if (_e5274.shadow_far_bias.z > 0.5f) {
                                                            let _e5279 = r_dir_1;
                                                            let _e5280 = render_to_game_dir(_e5279);
                                                            let _e5281 = refl_mip;
                                                            let _e5282 = textureSampleLevel(environment_tex, environment_smp, _e5280, _e5281);
                                                            let _e5285 = sanitize_hdr(_e5282.xyz, 32f);
                                                            local_78 = _e5285;
                                                        } else {
                                                            let _e5286 = gnd_col;
                                                            let _e5287 = sky_col;
                                                            let _e5291 = r_dir_1;
                                                            let _e5292 = up_10;
                                                            let _e5297 = ibl_amb;
                                                            local_78 = (mix(_e5286, _e5287, vec3(smoothstep(-0.08f, 0.35f, dot(_e5291, _e5292)))) * _e5297);
                                                        }
                                                        let _e5300 = local_78;
                                                        env_refl = _e5300;
                                                        let _e5302 = n_16;
                                                        let _e5303 = up_10;
                                                        up_fac = clamp(((dot(_e5302, _e5303) * 0.5f) + 0.5f), 0f, 1f);
                                                        let _e5313 = gnd_col;
                                                        let _e5314 = sky_col;
                                                        let _e5317 = up_fac;
                                                        let _e5322 = ibl_amb;
                                                        bounce_floor = ((mix(_e5313, _e5314, vec3((0.25f + (0.55f * _e5317)))) * _e5322) * 0.72f);
                                                        let _e5327 = env_refl;
                                                        let _e5328 = bounce_floor;
                                                        env_refl = max(_e5327, _e5328);
                                                        let _e5331 = nv_r;
                                                        omv_r = (1f - _e5331);
                                                        let _e5336 = omv_r;
                                                        let _e5337 = omv_r;
                                                        let _e5339 = omv_r;
                                                        let _e5343 = refl_mask;
                                                        let _e5345 = refl_strength;
                                                        fres_refl = (((0.15f + (0.65f * ((_e5336 * _e5337) * _e5339))) * _e5343) * clamp((_e5345 * 0.42f), 0.18f, 0.88f));
                                                        let _e5353 = hemi_amb;
                                                        let _e5356 = up_fac;
                                                        let _e5360 = refl_mask;
                                                        satin_sheen = ((_e5353 * (0.07f + (0.08f * _e5356))) * _e5360);
                                                        let _e5363 = colour_4;
                                                        let _e5364 = env_refl;
                                                        let _e5365 = fres_refl;
                                                        let _e5369 = shade;
                                                        let _e5372 = satin_sheen;
                                                        let _e5374 = ao;
                                                        let _e5376 = draw;
                                                        colour_4 = (_e5363 + (((((_e5364 * _e5365) * mix(0.62f, 1f, _e5369)) + _e5372) * _e5374) * _e5376.up.w));
                                                    }
                                                }
                                                let _e5381 = ndl;
                                                let _e5384 = flags;
                                                if ((_e5381 > 0f) && ((_e5384 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e5389 = n_16;
                                                        n_hp = _e5389;
                                                        let _e5391 = view;
                                                        v_hp = _e5391;
                                                        let _e5393 = sun_8;
                                                        s_hp = _e5393;
                                                        let _e5395 = v_hp;
                                                        let _e5396 = s_hp;
                                                        let _e5397 = safe_half_vec(_e5395, _e5396);
                                                        h_v = _e5397;
                                                        let _e5399 = n_hp;
                                                        let _e5400 = v_hp;
                                                        nv_s = clamp(dot(_e5399, _e5400), 0f, 1f);
                                                        let _e5407 = nv_s;
                                                        omv_s = (1f - _e5407);
                                                        let _e5410 = omv_s;
                                                        let _e5411 = omv_s;
                                                        omv_s2_ = (_e5410 * _e5411);
                                                        let _e5414 = is_road_pix;
                                                        if _e5414 {
                                                            {
                                                                let _e5419 = flags;
                                                                if ((_e5419 & 16400u) == 0u) {
                                                                    {
                                                                        let _e5426 = draw;
                                                                        rp = unpack2x16float(bitcast<u32>(_e5426.params.w));
                                                                        let _e5432 = rp;
                                                                        let _e5436 = rp;
                                                                        let _e5441 = rp;
                                                                        let _e5446 = rp;
                                                                        if ((((_e5432.x > 0.01f) && (_e5436.x <= 4f)) && (_e5441.y >= 4f)) && (_e5446.y <= 256f)) {
                                                                            {
                                                                                let _e5451 = rp;
                                                                                road_spec_scale = _e5451.x;
                                                                                let _e5453 = rp;
                                                                                road_gloss = _e5453.y;
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                                if kMobileFast {
                                                                    local_79 = 48f;
                                                                } else {
                                                                    local_79 = 96f;
                                                                }
                                                                let _e5458 = local_79;
                                                                let _e5460 = eye_dist;
                                                                aa_gloss_cap = mix(_e5458, 18f, clamp((_e5460 / 90f), 0f, 1f));
                                                                let _e5468 = road_gloss;
                                                                let _e5469 = road_layer_gloss;
                                                                let _e5473 = aa_gloss_cap;
                                                                eff_gloss = min(max((_e5468 * _e5469), 6f), _e5473);
                                                                if kMobileFast {
                                                                    let _e5478 = omv_s2_;
                                                                    let _e5479 = omv_s2_;
                                                                    local_80 = (_e5478 * _e5479);
                                                                } else {
                                                                    let _e5481 = omv_s;
                                                                    local_80 = pow(_e5481, 3.5f);
                                                                }
                                                                let _e5485 = local_80;
                                                                fres_r = (0.05f + (0.42f * _e5485));
                                                                let _e5489 = n_hp;
                                                                let _e5490 = h_v;
                                                                nh_r = clamp(dot(_e5489, _e5490), 0f, 1f);
                                                                let _e5496 = nh_r;
                                                                let _e5497 = nh_r;
                                                                nh_r2_ = (_e5496 * _e5497);
                                                                let _e5502 = ndl;
                                                                let _e5506 = ndl;
                                                                road_sun_vis = (smoothstep(0f, 0.14f, _e5502) * mix(0.55f, 1f, _e5506));
                                                                if kMobileFast {
                                                                    let _e5510 = nh_r2_;
                                                                    let _e5511 = nh_r2_;
                                                                    local_81 = (_e5510 * _e5511);
                                                                } else {
                                                                    let _e5513 = nh_r;
                                                                    let _e5514 = eff_gloss;
                                                                    let _e5519 = safe_spec_pow(_e5513, max((_e5514 * 0.18f), 3.5f));
                                                                    local_81 = _e5519;
                                                                }
                                                                let _e5521 = local_81;
                                                                broad_spec = _e5521;
                                                                let _e5523 = nh_r;
                                                                let _e5524 = eff_gloss;
                                                                let _e5525 = safe_spec_pow(_e5523, _e5524);
                                                                let _e5528 = broad_spec;
                                                                let _e5532 = road_spec_scale;
                                                                let _e5536 = road_layer_spec;
                                                                let _e5538 = fres_r;
                                                                let _e5540 = spec_mask;
                                                                let _e5542 = road_spec_mod;
                                                                let _e5544 = road_sun_vis;
                                                                let _e5546 = shade;
                                                                spec_r = (((((((((_e5525 * 0.68f) + (_e5528 * 0.26f)) * (_e5532 / 0.72f)) * _e5536) * _e5538) * _e5540) * _e5542) * _e5544) * _e5546);
                                                                let _e5549 = spec_r;
                                                                if kMobileFast {
                                                                    local_82 = 1.15f;
                                                                } else {
                                                                    local_82 = 2.2f;
                                                                }
                                                                let _e5553 = local_82;
                                                                spec_r = min(_e5549, _e5553);
                                                                let _e5555 = colour_4;
                                                                let _e5556 = sun_col;
                                                                let _e5557 = spec_r;
                                                                let _e5560 = draw;
                                                                colour_4 = (_e5555 + ((_e5556 * f32(_e5557)) * _e5560.up.w));
                                                            }
                                                        } else {
                                                            let _e5567 = refl_strength;
                                                            if ((kWorldPassMode != 2i) && (_e5567 > 0.01f)) {
                                                                {
                                                                    let _e5571 = n_hp;
                                                                    let _e5572 = h_v;
                                                                    nh_g = clamp(dot(_e5571, _e5572), 0f, 1f);
                                                                    let _e5580 = omv_s2_;
                                                                    let _e5581 = omv_s;
                                                                    fres_g = (0.14f + (0.48f * (_e5580 * _e5581)));
                                                                    let _e5586 = nh_g;
                                                                    let _e5588 = safe_spec_pow(_e5586, 6.5f);
                                                                    let _e5591 = nh_g;
                                                                    let _e5593 = safe_spec_pow(_e5591, 36f);
                                                                    let _e5597 = fres_g;
                                                                    let _e5599 = refl_mask;
                                                                    let _e5601 = ndl;
                                                                    let _e5603 = shade;
                                                                    spec_g = ((((((_e5588 * 0.42f) + (_e5593 * 0.48f)) * _e5597) * _e5599) * _e5601) * _e5603);
                                                                    let _e5606 = colour_4;
                                                                    let _e5607 = sun_col;
                                                                    let _e5608 = spec_g;
                                                                    let _e5611 = draw;
                                                                    colour_4 = (_e5606 + ((_e5607 * f32(_e5608)) * _e5611.up.w));
                                                                }
                                                            } else {
                                                                let _e5616 = has_real_spec;
                                                                if _e5616 {
                                                                    {
                                                                        let _e5619 = layer_b_w;
                                                                        let _e5623 = layer_c_w;
                                                                        terrain_layer_spec = (mix(1f, 0.5f, _e5619) * mix(1f, 0.36f, _e5623));
                                                                        let _e5629 = layer_b_w;
                                                                        let _e5632 = layer_c_w;
                                                                        terrain_layer_gloss = mix(14f, 8f, clamp(((_e5629 * 0.72f) + (_e5632 * 0.88f)), 0f, 1f));
                                                                        if kEnableSsr {
                                                                            let _e5643 = spec_mask;
                                                                            let _e5646 = terrain_layer_spec;
                                                                            surf_gloss = clamp(((0.05f + (0.08f * _e5643)) * _e5646), 0f, 0.13f);
                                                                        }
                                                                        let _e5653 = omv_s2_;
                                                                        let _e5654 = omv_s2_;
                                                                        fres = (0.03f + (0.12f * (_e5653 * _e5654)));
                                                                        let _e5659 = n_hp;
                                                                        let _e5660 = h_v;
                                                                        let _e5662 = terrain_layer_gloss;
                                                                        let _e5663 = safe_spec_pow(dot(_e5659, _e5660), _e5662);
                                                                        let _e5664 = fres;
                                                                        let _e5666 = spec_mask;
                                                                        let _e5668 = terrain_layer_spec;
                                                                        let _e5670 = ndl;
                                                                        let _e5672 = shade;
                                                                        spec = ((((((_e5663 * _e5664) * _e5666) * _e5668) * _e5670) * _e5672) * 0.22f);
                                                                        let _e5677 = colour_4;
                                                                        let _e5678 = sun_col;
                                                                        let _e5679 = spec;
                                                                        let _e5682 = draw;
                                                                        colour_4 = (_e5677 + ((_e5678 * f32(_e5679)) * _e5682.up.w));
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                if kMobileFast {
                                                    if (kWorldPassMode == 2i) {
                                                        local_83 = 2i;
                                                    } else {
                                                        local_83 = 4i;
                                                    }
                                                    let _e5692 = local_83;
                                                    local_84 = _e5692;
                                                } else {
                                                    local_84 = 24i;
                                                }
                                                let _e5695 = local_84;
                                                hl_cap = _e5695;
                                                let _e5697 = headlights;
                                                let _e5703 = hl_cap;
                                                hl_count = min(i32((_e5697.count_night.x + 0.5f)), _e5703);
                                                let _e5706 = headlights;
                                                hl_night = _e5706.count_night.y;
                                                if (kWorldPassMode == 2i) {
                                                    local_85 = 42f;
                                                } else {
                                                    local_85 = 75f;
                                                }
                                                let _e5715 = local_85;
                                                hl_max_dist = _e5715;
                                                let _e5720 = hl_count;
                                                let _e5724 = hl_night;
                                                if kMobileFast {
                                                    local_86 = 0.02f;
                                                } else {
                                                    local_86 = 0.004f;
                                                }
                                                let _e5728 = local_86;
                                                let _e5732 = eye_dist;
                                                let _e5733 = hl_max_dist;
                                                let _e5735 = flags;
                                                if ((((!(kEnvProbe) && !(kWorldDayOnly)) && (_e5720 > 0i)) && (_e5724 > _e5728)) && (!(kMobileFast) || ((_e5732 < _e5733) && ((_e5735 & kFlagBillboard) == 0u)))) {
                                                    {
                                                        loop {
                                                            let _e5747 = i_6;
                                                            let _e5748 = hl_count;
                                                            if !((_e5747 < _e5748)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e5754 = i_6;
                                                                let _e5757 = headlights.beams[_e5754];
                                                                origin_2 = _e5757.origin_range.xyz;
                                                                let _e5761 = i_6;
                                                                let _e5764 = headlights.beams[_e5761];
                                                                range_2 = _e5764.origin_range.w;
                                                                let _e5768 = v_position_1;
                                                                let _e5769 = origin_2;
                                                                to_p_2 = (_e5768 - _e5769);
                                                                let _e5772 = to_p_2;
                                                                let _e5773 = to_p_2;
                                                                d2_2 = dot(_e5772, _e5773);
                                                                let _e5776 = d2_2;
                                                                let _e5777 = range_2;
                                                                let _e5778 = range_2;
                                                                let _e5781 = d2_2;
                                                                if ((_e5776 >= (_e5777 * _e5778)) || (_e5781 < 0.04f)) {
                                                                    continue;
                                                                }
                                                                let _e5785 = i_6;
                                                                let _e5788 = headlights.beams[_e5785];
                                                                bdir_1 = _e5788.dir_power.xyz;
                                                                let _e5792 = to_p_2;
                                                                let _e5793 = bdir_1;
                                                                fwd_dot = dot(_e5792, _e5793);
                                                                let _e5796 = fwd_dot;
                                                                if (_e5796 <= 0.15f) {
                                                                    continue;
                                                                }
                                                                let _e5799 = i_6;
                                                                let _e5802 = headlights.beams[_e5799];
                                                                let _e5804 = v_position_1;
                                                                c_16 = (_e5802.proj * vec4<f32>(_e5804.x, _e5804.y, _e5804.z, 1f));
                                                                let _e5812 = c_16;
                                                                if (_e5812.w <= 0.05f) {
                                                                    continue;
                                                                }
                                                                let _e5816 = c_16;
                                                                let _e5818 = c_16;
                                                                buv_2 = (((_e5816.xy / vec2(_e5818.w)) * 0.5f) + vec2(0.5f));
                                                                let _e5828 = buv_2;
                                                                let _e5832 = buv_2;
                                                                let _e5837 = buv_2;
                                                                let _e5842 = buv_2;
                                                                if ((((_e5828.x <= 0f) || (_e5832.x >= 1f)) || (_e5837.y <= 0f)) || (_e5842.y >= 1f)) {
                                                                    continue;
                                                                }
                                                                let _e5847 = buv_2;
                                                                let _e5848 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e5847);
                                                                ck_2 = _e5848;
                                                                let _e5850 = ck_2;
                                                                let _e5852 = ck_2;
                                                                let _e5855 = ck_2;
                                                                let _e5858 = ck_2;
                                                                pattern_1 = (max(max(_e5850.x, _e5852.y), _e5855.z) * max(_e5858.w, 0.25f));
                                                                let _e5864 = d2_2;
                                                                dist_2 = sqrt(_e5864);
                                                                let _e5868 = dist_2;
                                                                let _e5869 = range_2;
                                                                att_2 = pow(clamp((1f - (_e5868 / _e5869)), 0f, 1f), 1.35f);
                                                                let _e5880 = buv_2;
                                                                let _e5886 = buv_2;
                                                                let _e5893 = buv_2;
                                                                let _e5900 = buv_2;
                                                                edge_1 = (((smoothstep(0f, 0.08f, _e5880.x) * (1f - smoothstep(0.92f, 1f, _e5886.x))) * smoothstep(0f, 0.08f, _e5893.y)) * (1f - smoothstep(0.92f, 1f, _e5900.y)));
                                                                let _e5906 = n_16;
                                                                let _e5907 = to_p_2;
                                                                let _e5909 = dist_2;
                                                                nl_hl_2 = dot(_e5906, vec3<f32>((-(_e5907) / vec3(_e5909))));
                                                                let _e5918 = nl_hl_2;
                                                                let _e5922 = nl_hl_2;
                                                                facing_2 = (smoothstep(-0.05f, 0.02f, _e5918) * mix(0.35f, 1f, clamp(_e5922, 0f, 1f)));
                                                                let _e5929 = hl_sum;
                                                                let _e5930 = i_6;
                                                                let _e5933 = headlights.beams[_e5930];
                                                                let _e5936 = pattern_1;
                                                                let _e5938 = att_2;
                                                                let _e5940 = edge_1;
                                                                let _e5942 = facing_2;
                                                                let _e5944 = i_6;
                                                                let _e5947 = headlights.beams[_e5944];
                                                                hl_sum = (_e5929 + (((((_e5933.color.xyz * _e5936) * _e5938) * _e5940) * _e5942) * _e5947.dir_power.w));
                                                            }
                                                            continuing {
                                                                let _e5751 = i_6;
                                                                i_6 = (_e5751 + 1i);
                                                            }
                                                        }
                                                        let _e5952 = colour_4;
                                                        let _e5953 = albedo_shaded;
                                                        let _e5954 = hl_sum;
                                                        let _e5956 = hl_night;
                                                        let _e5958 = draw;
                                                        colour_4 = (_e5952 + (((_e5953 * _e5954) * _e5956) * _e5958.up.w));
                                                    }
                                                }
                                                if kMobileFast {
                                                    local_87 = 2i;
                                                } else {
                                                    local_87 = 6i;
                                                }
                                                let _e5966 = local_87;
                                                dyn_cap = _e5966;
                                                let _e5968 = frame;
                                                let _e5975 = dyn_cap;
                                                dyn_count = clamp(i32((_e5968.dyn_light_meta.x + 0.5f)), 0i, _e5975);
                                                let _e5981 = dyn_count;
                                                let _e5985 = flags;
                                                if (((!(kEnvProbe) && !(kWorldDayOnly)) && (_e5981 > 0i)) && ((_e5985 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e5996 = is_road_pix;
                                                        if _e5996 {
                                                            local_88 = 24f;
                                                        } else {
                                                            local_88 = 14f;
                                                        }
                                                        let _e6000 = local_88;
                                                        w_spec_pow = _e6000;
                                                        let _e6002 = is_road_pix;
                                                        if _e6002 {
                                                            let _e6004 = road_layer_spec;
                                                            let _e6006 = road_spec_mod;
                                                            let _e6008 = spec_mask;
                                                            local_91 = (((0.28f * _e6004) * _e6006) * _e6008);
                                                        } else {
                                                            let _e6010 = refl_strength;
                                                            if (_e6010 > 0.01f) {
                                                                let _e6014 = refl_mask;
                                                                local_90 = (0.35f * _e6014);
                                                            } else {
                                                                let _e6016 = has_real_spec;
                                                                if _e6016 {
                                                                    let _e6018 = spec_mask;
                                                                    local_89 = (0.12f * _e6018);
                                                                } else {
                                                                    local_89 = 0f;
                                                                }
                                                                let _e6022 = local_89;
                                                                local_90 = _e6022;
                                                            }
                                                            let _e6024 = local_90;
                                                            local_91 = _e6024;
                                                        }
                                                        let _e6026 = local_91;
                                                        w_spec_gain = _e6026;
                                                        loop {
                                                            let _e6030 = i_7;
                                                            let _e6031 = dyn_count;
                                                            if !((_e6030 < _e6031)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e6037 = i_7;
                                                                let _e6040 = frame.dyn_light_pos[_e6037];
                                                                lpos = _e6040.xyz;
                                                                let _e6043 = i_7;
                                                                let _e6046 = frame.dyn_light_pos[_e6043];
                                                                radius = max(_e6046.w, 0.5f);
                                                                let _e6051 = lpos;
                                                                let _e6052 = v_position_1;
                                                                to_l = (_e6051 - _e6052);
                                                                let _e6055 = to_l;
                                                                let _e6056 = to_l;
                                                                d2_3 = dot(_e6055, _e6056);
                                                                let _e6059 = radius;
                                                                let _e6060 = radius;
                                                                r2_ = (_e6059 * _e6060);
                                                                let _e6063 = d2_3;
                                                                let _e6064 = r2_;
                                                                let _e6066 = d2_3;
                                                                if ((_e6063 >= _e6064) || (_e6066 < 0.0001f)) {
                                                                    continue;
                                                                }
                                                                let _e6070 = d2_3;
                                                                dist_3 = sqrt(_e6070);
                                                                let _e6073 = to_l;
                                                                let _e6074 = dist_3;
                                                                L = vec3<f32>((_e6073 / vec3(_e6074)));
                                                                let _e6079 = n_16;
                                                                let _e6080 = L;
                                                                ndl_l = max(dot(_e6079, _e6080), 0f);
                                                                let _e6085 = ndl_l;
                                                                if (_e6085 <= 0.001f) {
                                                                    continue;
                                                                }
                                                                let _e6088 = d2_3;
                                                                let _e6089 = r2_;
                                                                ratio = f32((_e6088 / _e6089));
                                                                let _e6094 = ratio;
                                                                let _e6095 = ratio;
                                                                win = clamp((1f - (_e6094 * _e6095)), 0f, 1f);
                                                                let _e6102 = win;
                                                                let _e6103 = win;
                                                                let _e6107 = d2_3;
                                                                att_3 = ((_e6102 * _e6103) / f32((1f + (0.28f * _e6107))));
                                                                let _e6113 = i_7;
                                                                let _e6116 = frame.dyn_light_col[_e6113];
                                                                let _e6118 = att_3;
                                                                lcol = (_e6116.xyz * _e6118);
                                                                let _e6121 = dyn_diff;
                                                                let _e6122 = lcol;
                                                                let _e6123 = ndl_l;
                                                                dyn_diff = (_e6121 + (_e6122 * _e6123));
                                                                let _e6127 = w_spec_gain;
                                                                if (!(kMobileFast) && (_e6127 > 0.005f)) {
                                                                    {
                                                                        let _e6131 = L;
                                                                        let _e6132 = view;
                                                                        let _e6133 = safe_half_vec(_e6131, _e6132);
                                                                        H_l = _e6133;
                                                                        let _e6135 = n_16;
                                                                        let _e6136 = H_l;
                                                                        nh_l = clamp(dot(_e6135, _e6136), 0f, 1f);
                                                                        let _e6142 = i_7;
                                                                        let _e6145 = frame.dyn_light_col[_e6142];
                                                                        spec_s = max(_e6145.w, 0f);
                                                                        let _e6150 = dyn_spec;
                                                                        let _e6151 = lcol;
                                                                        let _e6152 = nh_l;
                                                                        let _e6153 = w_spec_pow;
                                                                        let _e6154 = safe_spec_pow(_e6152, _e6153);
                                                                        let _e6157 = w_spec_gain;
                                                                        let _e6158 = ndl_l;
                                                                        let _e6160 = spec_s;
                                                                        dyn_spec = (_e6150 + ((_e6151 * f32(_e6154)) * ((_e6157 * _e6158) * _e6160)));
                                                                    }
                                                                }
                                                            }
                                                            continuing {
                                                                let _e6034 = i_7;
                                                                i_7 = (_e6034 + 1i);
                                                            }
                                                        }
                                                        let _e6164 = colour_4;
                                                        let _e6165 = albedo_shaded;
                                                        let _e6166 = dyn_diff;
                                                        let _e6168 = dyn_spec;
                                                        let _e6170 = ao;
                                                        let _e6172 = draw;
                                                        colour_4 = (_e6164 + ((((_e6165 * _e6166) + _e6168) * _e6170) * _e6172.up.w));
                                                    }
                                                }
                                                let _e6177 = has_em;
                                                if _e6177 {
                                                    {
                                                        let _e6178 = v_emissive_thresh_1;
                                                        let _e6179 = frame;
                                                        lit_flag = step(_e6178, _e6179.sky_color.w);
                                                        let _e6184 = lit_flag;
                                                        let _e6185 = emissive_force;
                                                        em_gain = max(_e6184, _e6185);
                                                        let _e6188 = em_gain;
                                                        if (_e6188 > 0.002f) {
                                                            {
                                                                let _e6191 = v_uv0_1;
                                                                let _e6192 = draw;
                                                                em_uv_1 = (_e6191 * _e6192.tint.xy);
                                                                let _e6197 = has_lm;
                                                                if _e6197 {
                                                                    let _e6198 = em_uv_1;
                                                                    let _e6199 = textureSample(layer_c_tex, layer_c_smp, _e6198);
                                                                    local_92 = _e6199.xyz;
                                                                } else {
                                                                    let _e6201 = em_uv_1;
                                                                    let _e6202 = textureSample(light_map_tex, light_map_smp, _e6201);
                                                                    local_92 = _e6202.xyz;
                                                                }
                                                                let _e6205 = local_92;
                                                                em_1 = _e6205;
                                                                let _e6207 = colour_4;
                                                                let _e6208 = em_1;
                                                                let _e6209 = em_gain;
                                                                let _e6213 = draw;
                                                                colour_4 = (_e6207 + (((_e6208 * _e6209) * 1.6f) * _e6213.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e6222 = frame;
                                                let _e6229 = has_lm;
                                                let _e6230 = has_em;
                                                if (((!(kWorldDayOnly) && (kWorldPassMode != 2i)) && (_e6222.ground_color.w < -0.5f)) && (_e6229 || _e6230)) {
                                                    {
                                                        let _e6233 = draw;
                                                        ip = unpack2x16float(bitcast<u32>(_e6233.params.w));
                                                        let _e6239 = frame;
                                                        amb = _e6239.ambient_color.xyz;
                                                        let _e6243 = has_lm;
                                                        if _e6243 {
                                                            {
                                                                let _e6244 = flags;
                                                                if ((_e6244 & kFlagAoMap) != 0u) {
                                                                    let _e6248 = v_uv2_1;
                                                                    let _e6249 = textureSample(ao_map_tex, ao_map_smp, _e6248);
                                                                    local_93 = _e6249.y;
                                                                } else {
                                                                    local_93 = 1f;
                                                                }
                                                                let _e6253 = local_93;
                                                                ao_i = _e6253;
                                                                let _e6255 = t_1;
                                                                let _e6257 = ip;
                                                                let _e6260 = v_uv2_1;
                                                                let _e6261 = sample_light_map_clamp(_e6260);
                                                                let _e6263 = ao_i;
                                                                let _e6266 = amb;
                                                                colour_4 = ((_e6255.xyz * _e6257.x) * (_e6261.xyz + ((_e6263 + 0.05f) * _e6266)));
                                                                let _e6270 = has_em;
                                                                if _e6270 {
                                                                    let _e6271 = colour_4;
                                                                    let _e6272 = v_uv0_1;
                                                                    let _e6273 = draw;
                                                                    let _e6277 = textureSample(layer_c_tex, layer_c_smp, (_e6272 * _e6273.tint.xy));
                                                                    let _e6279 = ip;
                                                                    colour_4 = (_e6271 + (_e6277.xyz * _e6279.x));
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e6283 = t_1;
                                                                let _e6285 = ip;
                                                                let _e6288 = amb;
                                                                let _e6290 = v_uv0_1;
                                                                let _e6291 = draw;
                                                                let _e6295 = textureSample(light_map_tex, light_map_smp, (_e6290 * _e6291.tint.xy));
                                                                let _e6297 = ip;
                                                                colour_4 = (((_e6283.xyz * _e6285.x) * _e6288) + (_e6295.xyz * _e6297.x));
                                                            }
                                                        }
                                                        let _e6301 = colour_4;
                                                        let _e6302 = draw;
                                                        colour_4 = (_e6301 * _e6302.up.w);
                                                    }
                                                }
                                                let _e6306 = colour_4;
                                                let _e6307 = eye_dist;
                                                let _e6308 = view;
                                                let _e6310 = up_10;
                                                let _e6311 = sun_8;
                                                let _e6312 = apply_haze_dir(_e6306, _e6307, -(_e6308), _e6310, _e6311);
                                                colour_4 = _e6312;
                                                let _e6319 = blend_2;
                                                if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e6319 == kCoverage))) {
                                                    {
                                                        let _e6323 = a2c_alpha;
                                                        alpha = _e6323;
                                                    }
                                                } else {
                                                    let _e6329 = blend_2;
                                                    if (((kWorldPassMode == 3i) || (kWorldPassMode == 5i)) && (_e6329 == kAlpha)) {
                                                        {
                                                            let _e6332 = flags;
                                                            let _e6336 = flags;
                                                            if (((_e6332 & kFlagVertexFade) != 0u) && ((_e6336 & kFlagDecalNoise) != 0u)) {
                                                                {
                                                                    let _e6341 = draw;
                                                                    c4_ = unpack2x16float(bitcast<u32>(_e6341.params.w));
                                                                    let _e6347 = v_uv0_1;
                                                                    let _e6348 = draw;
                                                                    let _e6352 = textureSample(splat_map_tex, splat_map_smp, (_e6347 * _e6348.tint.zw));
                                                                    mask_s = _e6352;
                                                                    let _e6354 = c4_;
                                                                    if (_e6354.y < 0f) {
                                                                        {
                                                                            let _e6358 = mask_s;
                                                                            if (_e6358.w < 0.99f) {
                                                                                let _e6362 = mask_s;
                                                                                local_94 = _e6362.w;
                                                                            } else {
                                                                                let _e6364 = mask_s;
                                                                                local_94 = dot(_e6364.xyz, vec3(0.3333f));
                                                                            }
                                                                            let _e6370 = local_94;
                                                                            mask_val = _e6370;
                                                                            let _e6372 = t_1;
                                                                            let _e6374 = mask_val;
                                                                            let _e6378 = v_colour_1;
                                                                            alpha = ((_e6372.w * _e6374) * smoothstep(0.02f, 0.98f, clamp(_e6378.w, 0f, 1f)));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e6385 = mask_s;
                                                                            if (_e6385.w < 0.99f) {
                                                                                let _e6389 = mask_s;
                                                                                local_95 = _e6389.w;
                                                                            } else {
                                                                                let _e6391 = mask_s;
                                                                                local_95 = dot(_e6391.xyz, vec3(0.3333f));
                                                                            }
                                                                            let _e6397 = local_95;
                                                                            noise_v = _e6397;
                                                                            let _e6399 = c4_;
                                                                            gain = min(abs(_e6399.x), 3.5f);
                                                                            let _e6405 = c4_;
                                                                            namp = min(abs(_e6405.y), 2.5f);
                                                                            let _e6412 = gain;
                                                                            let _e6413 = v_colour_1;
                                                                            let _e6419 = namp;
                                                                            let _e6420 = noise_v;
                                                                            fade = clamp(((0.5f + (_e6412 * (_e6413.w - 0.5f))) - (_e6419 * (_e6420 - 0.5f))), 0f, 1f);
                                                                            let _e6429 = t_1;
                                                                            let _e6431 = fade;
                                                                            alpha = (_e6429.w * _e6431);
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                let _e6433 = flags;
                                                                if ((_e6433 & kFlagRoad) != 0u) {
                                                                    {
                                                                        let _e6438 = v_colour_1;
                                                                        let _e6447 = eye_dist;
                                                                        alpha = ((1f - clamp(_e6438.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e6447))));
                                                                    }
                                                                } else {
                                                                    let _e6452 = flags;
                                                                    if ((_e6452 & kFlagVertexLit) != 0u) {
                                                                        {
                                                                            let _e6456 = t_1;
                                                                            alpha = clamp(_e6456.w, 0f, 1f);
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e6461 = t_1;
                                                                            let _e6463 = flags;
                                                                            if ((_e6463 & kFlagVertexFade) != 0u) {
                                                                                let _e6467 = v_colour_1;
                                                                                local_96 = _e6467.x;
                                                                            } else {
                                                                                let _e6469 = v_colour_1;
                                                                                local_96 = _e6469.w;
                                                                            }
                                                                            let _e6472 = local_96;
                                                                            alpha = (_e6461.w * _e6472);
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e6474 = colour_4;
                                                let _e6475 = out_rgb(_e6474);
                                                encoded_2 = _e6475;
                                                let _e6477 = blend_2;
                                                if (_e6477 == kAlpha) {
                                                    {
                                                        let _e6479 = encoded_2;
                                                        let _e6480 = alpha;
                                                        let _e6481 = (_e6479 * _e6480);
                                                        let _e6482 = alpha;
                                                        out_color = vec4<f32>(_e6481.x, _e6481.y, _e6481.z, _e6482);
                                                        return;
                                                    }
                                                } else {
                                                    let _e6487 = blend_2;
                                                    if ((_e6487 == kOpaque) && kLinearOut) {
                                                        {
                                                            let _e6490 = encoded_2;
                                                            let _e6491 = surf_gloss;
                                                            out_color = vec4<f32>(_e6490.x, _e6490.y, _e6490.z, _e6491);
                                                            return;
                                                        }
                                                    } else {
                                                        {
                                                            let _e6496 = encoded_2;
                                                            let _e6497 = alpha;
                                                            out_color = vec4<f32>(_e6496.x, _e6496.y, _e6496.z, _e6497);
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
    let _e298 = out_color;
    return FragmentOutput(_e298);
}
