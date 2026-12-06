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
    var day_haze: f32;
    var min_aerial: f32;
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
            let _e282 = up_7;
            let _e283 = sun_5;
            let _e287 = frame;
            day_haze = (smoothstep(-0.02f, 0.16f, dot(_e282, _e283)) * (1f - clamp(_e287.sky_color.w, 0f, 1f)));
            let _e296 = fog_dist_1;
            let _e299 = day_haze;
            min_aerial = clamp(((_e296 * 0.3f) * _e299), 0f, 0.42f);
            let _e305 = fog_dist_1;
            let _e307 = h_smooth_1;
            let _e308 = frame;
            let _e314 = min_aerial;
            fog_amt_1 = clamp(max((_e305 * (1f - (_e307 * _e308.fog_params.w))), _e314), 0f, 1f);
            let _e320 = d_2;
            sc_dist = clamp((_e320 / 10000f), 0f, 1f);
            let _e327 = frame;
            fog_col = _e327.fog_color.xyz;
            let _e332 = fog_amt_1;
            let _e335 = sc_dist;
            if (!(kMobileFast) || ((_e332 > 0.02f) && (_e335 > 0.02f))) {
                {
                    let _e340 = view_dir_1;
                    let _e341 = sun_5;
                    let _e346 = frame;
                    sc_ang = pow(clamp(dot(_e340, _e341), 0f, 1f), max(_e346.fog_scatter.w, 1f));
                    let _e353 = fog_col;
                    let _e354 = frame;
                    let _e357 = sc_dist;
                    let _e358 = sc_ang;
                    fog_col = mix(_e353, _e354.fog_scatter.xyz, vec3((_e357 * _e358)));
                }
            }
            let _e362 = colour_1;
            let _e364 = fog_amt_1;
            let _e367 = fog_amt_1;
            let _e368 = fog_col;
            return ((_e362 * (1f - _e364)) + (_e367 * _e368));
        }
    }
    let _e372 = d_2;
    f_2 = (kFogMax * (1f - exp((-(max((_e372 - kFogNear), 0f)) / 1786f))));
    let _e387 = colour_1;
    let _e388 = view_dir_1;
    let _e389 = up_7;
    let _e390 = sun_5;
    let _e391 = haze_colour(_e388, _e389, _e390);
    let _e392 = f_2;
    return mix(_e387, _e391, vec3(_e392));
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
                local_9 = 1.35f;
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
    var bb_day_bounce: f32;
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
    var cov_day_bounce: f32;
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
    var is_fol_soft: bool;
    var local_70: vec3<f32>;
    var s_val: f32;
    var local_71: f32;
    var shade: f32;
    var local_72: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_73: f32;
    var day_bounce: f32;
    var local_74: vec3<f32>;
    var local_75: f32;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_76: f32;
    var vcol_a_dark: f32;
    var albedo_shaded: vec3<f32>;
    var local_77: vec3<f32>;
    var sh_amb_mod: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var is_tree_foliage: bool;
    var is_foliage_sss: bool;
    var sun_elev_fol: f32;
    var sss_vis: f32;
    var bs_d: f32;
    var back_scatter: f32;
    var rim_wrap: f32;
    var local_78: f32;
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
    var local_79: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_80: f32;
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
    var local_81: vec3<f32>;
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
    var local_82: f32;
    var aa_gloss_cap: f32;
    var eff_gloss: f32;
    var local_83: f32;
    var fres_r: f32;
    var nh_r: f32;
    var nh_r2_: f32;
    var road_sun_vis: f32;
    var local_84: f32;
    var broad_spec: f32;
    var spec_r: f32;
    var local_85: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var inv_bt: f32;
    var ochre_t: f32;
    var matte_soil: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_86: i32;
    var local_87: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_88: f32;
    var hl_max_dist: f32;
    var local_89: f32;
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
    var local_90: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_91: f32;
    var w_spec_pow: f32;
    var local_92: f32;
    var local_93: f32;
    var local_94: f32;
    var w_spec_gain: f32;
    var local_95: f32;
    var day_sun_w: f32;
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
    var raw_lc: vec3<f32>;
    var is_red_brake: bool;
    var local_96: f32;
    var dyn_day_atten: f32;
    var lcol: vec3<f32>;
    var H_l: vec3<f32>;
    var nh_l: f32;
    var spec_s: f32;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv_1: vec2<f32>;
    var local_97: vec3<f32>;
    var em_1: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_98: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_99: f32;
    var mask_val: f32;
    var local_100: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var local_101: f32;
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
                    let _e683 = bb_up;
                    let _e684 = bb_sun;
                    let _e688 = frame;
                    bb_day_bounce = (smoothstep(-0.02f, 0.18f, dot(_e683, _e684)) * (1f - clamp(_e688.sky_color.w, 0f, 1f)));
                    let _e697 = bb_gnd_col;
                    let _e698 = bb_sky_col;
                    let _e701 = bb_n;
                    let _e702 = bb_up;
                    let _e710 = bb_day_bounce;
                    bb_hemi = (mix(_e697, _e698, vec3((0.5f + (0.5f * dot(_e701, _e702))))) * mix(1f, 1.24f, _e710));
                    let _e714 = bb_albedo;
                    let _e715 = bb_sun_col;
                    let _e718 = bb_day_bounce;
                    let _e721 = bb_ndl;
                    let _e723 = bb_shade;
                    let _e725 = bb_hemi;
                    let _e728 = draw;
                    bb_col = ((_e714 * ((((_e715 * mix(1f, 1.36f, _e718)) * _e721) * _e723) + _e725)) * _e728.up.w);
                    let _e735 = bb_up;
                    let _e736 = bb_sun;
                    bb_sss_vis = smoothstep(0.02f, 0.22f, clamp(dot(_e735, _e736), 0f, 1f));
                    let _e743 = bb_sss_vis;
                    if (_e743 > 0.001f) {
                        {
                            let _e746 = bb_view;
                            let _e747 = bb_sun;
                            bb_bsd = clamp(dot(_e746, -(_e747)), 0f, 1f);
                            let _e754 = bb_bsd;
                            bb_bs = pow(_e754, 1.8f);
                            let _e758 = bb_n;
                            let _e760 = bb_sun;
                            bb_rw = clamp(((dot(-(_e758), _e760) * 0.5f) + 0.5f), 0f, 1f);
                            let _e770 = bb_col;
                            let _e771 = bb_albedo;
                            let _e777 = bb_sun_col;
                            let _e779 = bb_bs;
                            let _e782 = bb_rw;
                            let _e789 = bb_shade;
                            let _e793 = bb_sss_vis;
                            let _e796 = draw;
                            bb_col = (_e770 + ((((((_e771 * vec3<f32>(1.26f, 1.08f, 0.74f)) * _e777) * ((_e779 * 0.62f) + (_e782 * 0.38f))) * mix(0.5f, 1f, _e789)) * (0.66f * _e793)) * _e796.up.w));
                        }
                    }
                    let _e801 = bb_col;
                    let _e802 = bb_eye_dist;
                    let _e803 = bb_view;
                    let _e805 = bb_up;
                    let _e806 = bb_sun;
                    let _e807 = apply_haze_dir(_e801, _e802, -(_e803), _e805, _e806);
                    bb_col = _e807;
                    let _e808 = bb_col;
                    let _e809 = out_rgb(_e808);
                    let _e810 = early_a2c_alpha;
                    out_color = vec4<f32>(_e809.x, _e809.y, _e809.z, _e810);
                    return;
                }
            } else {
                if (kMobileFast && (kWorldPassMode == 2i)) {
                    {
                        let _e818 = draw;
                        cov_up = _e818.up.xyz;
                        let _e822 = draw;
                        cov_sun = _e822.sun.xyz;
                        let _e826 = frame;
                        let _e829 = v_position_1;
                        cov_to_eye = (_e826.eye.xyz - _e829);
                        let _e832 = cov_to_eye;
                        cov_eye_dist = length(_e832);
                        let _e835 = cov_to_eye;
                        let _e836 = cov_eye_dist;
                        cov_view = vec3<f32>((_e835 / vec3(max(_e836, 0.0001f))));
                        let _e843 = v_normal_1;
                        let _e844 = v_normal_1;
                        if (dot(_e843, _e844) > 0.00000001f) {
                            let _e848 = v_normal_1;
                            local_31 = normalize(_e848);
                        } else {
                            let _e850 = cov_up;
                            local_31 = _e850;
                        }
                        let _e852 = local_31;
                        cov_n = _e852;
                        let _e854 = cov_n;
                        let _e855 = cov_view;
                        if (dot(_e854, _e855) < 0f) {
                            let _e859 = cov_n;
                            cov_n = -(_e859);
                        }
                        let _e861 = have_early_cutout;
                        if _e861 {
                            let _e862 = early_cutout_t;
                            local_33 = _e862;
                        } else {
                            let _e863 = flags;
                            if ((_e863 & kFlagTextured) != 0u) {
                                let _e867 = v_uv0_1;
                                let _e868 = draw;
                                let _e872 = textureSample(albedo_tex, albedo_smp, (_e867 * _e868.tint.xy));
                                local_32 = _e872;
                            } else {
                                let _e873 = draw;
                                let _e875 = _e873.tint.xyz;
                                local_32 = vec4<f32>(_e875.x, _e875.y, _e875.z, 1f);
                            }
                            let _e882 = local_32;
                            local_33 = _e882;
                        }
                        let _e884 = local_33;
                        cov_t = _e884;
                        let _e886 = flags;
                        if ((_e886 & kFlagVertexLit) != 0u) {
                            {
                                let _e890 = v_colour_1;
                                cvc = max(_e890.xyz, vec3(0f));
                                let _e896 = cov_t;
                                let _e898 = cov_t;
                                let _e900 = cvc;
                                let _e901 = cvc;
                                let _e903 = (_e898.xyz * (_e900 * _e901));
                                cov_t.x = _e903.x;
                                cov_t.y = _e903.y;
                                cov_t.z = _e903.z;
                            }
                        }
                        let _e910 = flags;
                        if ((_e910 & kFlagAoMap) != 0u) {
                            let _e916 = v_uv2_1;
                            let _e917 = textureSample(ao_map_tex, ao_map_smp, _e916);
                            local_34 = (0.05f + (0.95f * _e917.y));
                        } else {
                            local_34 = 1f;
                        }
                        let _e923 = local_34;
                        cov_ao = _e923;
                        let _e925 = frame;
                        if (_e925.sun_color.w >= 0f) {
                            let _e930 = frame;
                            local_35 = _e930.sun_color.xyz;
                        } else {
                            local_35 = kSunColour;
                        }
                        let _e934 = local_35;
                        cov_sun_col = _e934;
                        let _e936 = frame;
                        if (_e936.sun_color.w >= 0f) {
                            let _e941 = frame;
                            local_36 = _e941.sky_color.xyz;
                        } else {
                            local_36 = kSkyColour;
                        }
                        let _e945 = local_36;
                        cov_sky_col = _e945;
                        let _e947 = frame;
                        if (_e947.sun_color.w >= 0f) {
                            let _e952 = frame;
                            local_37 = _e952.ground_color.xyz;
                        } else {
                            local_37 = kGroundColour;
                        }
                        let _e956 = local_37;
                        cov_gnd_col = _e956;
                        let _e958 = frame;
                        if (_e958.sun_color.w >= 0f) {
                            let _e963 = frame;
                            local_38 = clamp(_e963.sun_color.w, 0f, 1f);
                        } else {
                            let _e969 = frame;
                            local_38 = clamp(_e969.shadow.z, 0f, 1f);
                        }
                        let _e976 = local_38;
                        cov_sh_scale = _e976;
                        let _e978 = cov_n;
                        let _e979 = cov_sun;
                        cov_ndl = max(dot(_e978, _e979), 0f);
                        let _e986 = cov_sh_scale;
                        let _e989 = cov_ndl;
                        let _e995 = cov_eye_dist;
                        if (((_e986 > 0.001f) && (_e989 > 0f)) && ((!(kMobileFast) || kThreeCascades) || (_e995 < 420f))) {
                            {
                                let _e1000 = v_position_1;
                                let _e1001 = cov_n;
                                let _e1004 = sun_shadow(_e1000, _e1001, false, true);
                                cov_raw_sh = _e1004;
                            }
                        }
                        let _e1006 = cov_raw_sh;
                        let _e1007 = cov_sh_scale;
                        cov_shade = mix(1f, _e1006, _e1007);
                        let _e1010 = flags;
                        cov_is_prop = ((_e1010 & 896u) != 0u);
                        let _e1023 = cov_up;
                        let _e1024 = cov_sun;
                        let _e1028 = frame;
                        cov_day_bounce = (smoothstep(-0.02f, 0.18f, dot(_e1023, _e1024)) * (1f - clamp(_e1028.sky_color.w, 0f, 1f)));
                        let _e1037 = cov_is_prop;
                        if _e1037 {
                            let _e1039 = cov_sky_col;
                            let _e1042 = cov_gnd_col;
                            local_39 = ((0.7f * _e1039) + (0.3f * _e1042));
                        } else {
                            let _e1045 = cov_gnd_col;
                            let _e1046 = cov_sky_col;
                            let _e1049 = cov_n;
                            let _e1050 = cov_up;
                            local_39 = mix(_e1045, _e1046, vec3((0.5f + (0.5f * dot(_e1049, _e1050)))));
                        }
                        let _e1057 = local_39;
                        let _e1060 = cov_day_bounce;
                        cov_hemi = (_e1057 * mix(1f, 1.24f, _e1060));
                        let _e1064 = cov_t;
                        let _e1066 = cov_sun_col;
                        let _e1069 = cov_day_bounce;
                        let _e1072 = cov_ndl;
                        let _e1074 = cov_shade;
                        let _e1076 = cov_hemi;
                        let _e1078 = cov_ao;
                        let _e1081 = draw;
                        cov_col = ((_e1064.xyz * (((((_e1066 * mix(1f, 1.36f, _e1069)) * _e1072) * _e1074) + _e1076) * _e1078)) * _e1081.up.w);
                        let _e1086 = flags;
                        if ((_e1086 & 393216u) == 393216u) {
                            {
                                let _e1097 = cov_up;
                                let _e1098 = cov_sun;
                                cov_sss_vis = smoothstep(0.02f, 0.22f, clamp(dot(_e1097, _e1098), 0f, 1f));
                                let _e1105 = cov_sss_vis;
                                if (_e1105 > 0.001f) {
                                    {
                                        let _e1108 = cov_view;
                                        let _e1109 = cov_sun;
                                        cbsd = clamp(dot(_e1108, -(_e1109)), 0f, 1f);
                                        let _e1116 = cbsd;
                                        cbs = pow(_e1116, 1.8f);
                                        let _e1120 = cov_n;
                                        let _e1122 = cov_sun;
                                        crw = clamp(((dot(-(_e1120), _e1122) * 0.5f) + 0.5f), 0f, 1f);
                                        let _e1132 = cov_col;
                                        let _e1133 = cov_t;
                                        let _e1140 = cov_sun_col;
                                        let _e1142 = cbs;
                                        let _e1145 = crw;
                                        let _e1152 = cov_shade;
                                        let _e1156 = cov_sss_vis;
                                        let _e1159 = cov_ao;
                                        let _e1161 = draw;
                                        cov_col = (_e1132 + (((((((_e1133.xyz * vec3<f32>(1.26f, 1.08f, 0.74f)) * _e1140) * ((_e1142 * 0.62f) + (_e1145 * 0.38f))) * mix(0.5f, 1f, _e1152)) * (0.72f * _e1156)) * _e1159) * _e1161.up.w));
                                    }
                                }
                            }
                        }
                        let _e1169 = cov_eye_dist;
                        if ((!(kEnvProbe) && !(kWorldDayOnly)) && (_e1169 < 42f)) {
                            {
                                let _e1173 = headlights;
                                chl_count = min(i32((_e1173.count_night.x + 0.5f)), 2i);
                                let _e1182 = headlights;
                                chl_night = _e1182.count_night.y;
                                let _e1186 = chl_count;
                                let _e1189 = chl_night;
                                if ((_e1186 > 0i) && (_e1189 > 0.02f)) {
                                    {
                                        loop {
                                            let _e1198 = i_4;
                                            let _e1199 = chl_count;
                                            if !((_e1198 < _e1199)) {
                                                break;
                                            }
                                            {
                                                let _e1205 = i_4;
                                                let _e1208 = headlights.beams[_e1205];
                                                origin = _e1208.origin_range.xyz;
                                                let _e1212 = i_4;
                                                let _e1215 = headlights.beams[_e1212];
                                                range = _e1215.origin_range.w;
                                                let _e1219 = v_position_1;
                                                let _e1220 = origin;
                                                to_p = (_e1219 - _e1220);
                                                let _e1223 = to_p;
                                                let _e1224 = to_p;
                                                d2_ = dot(_e1223, _e1224);
                                                let _e1227 = d2_;
                                                let _e1228 = range;
                                                let _e1229 = range;
                                                let _e1232 = d2_;
                                                if ((_e1227 >= (_e1228 * _e1229)) || (_e1232 < 0.04f)) {
                                                    continue;
                                                }
                                                let _e1236 = to_p;
                                                let _e1237 = i_4;
                                                let _e1240 = headlights.beams[_e1237];
                                                if (dot(_e1236, _e1240.dir_power.xyz) <= 0.15f) {
                                                    continue;
                                                }
                                                let _e1246 = i_4;
                                                let _e1249 = headlights.beams[_e1246];
                                                let _e1251 = v_position_1;
                                                c_11 = (_e1249.proj * vec4<f32>(_e1251.x, _e1251.y, _e1251.z, 1f));
                                                let _e1259 = c_11;
                                                if (_e1259.w <= 0.05f) {
                                                    continue;
                                                }
                                                let _e1263 = c_11;
                                                let _e1265 = c_11;
                                                buv = (((_e1263.xy / vec2(_e1265.w)) * 0.5f) + vec2(0.5f));
                                                let _e1275 = buv;
                                                let _e1279 = buv;
                                                let _e1284 = buv;
                                                let _e1289 = buv;
                                                if ((((_e1275.x <= 0f) || (_e1279.x >= 1f)) || (_e1284.y <= 0f)) || (_e1289.y >= 1f)) {
                                                    continue;
                                                }
                                                let _e1294 = buv;
                                                let _e1295 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e1294);
                                                ck = _e1295;
                                                let _e1297 = ck;
                                                let _e1299 = ck;
                                                let _e1302 = ck;
                                                let _e1305 = ck;
                                                pat = (max(max(_e1297.x, _e1299.y), _e1302.z) * max(_e1305.w, 0.25f));
                                                let _e1311 = d2_;
                                                dist = sqrt(_e1311);
                                                let _e1315 = dist;
                                                let _e1316 = range;
                                                att = pow(clamp((1f - (_e1315 / _e1316)), 0f, 1f), 1.35f);
                                                let _e1325 = cov_n;
                                                let _e1326 = to_p;
                                                let _e1328 = dist;
                                                nl_hl = dot(_e1325, vec3<f32>((-(_e1326) / vec3(_e1328))));
                                                let _e1337 = nl_hl;
                                                let _e1341 = nl_hl;
                                                facing = (smoothstep(-0.05f, 0.02f, _e1337) * mix(0.35f, 1f, clamp(_e1341, 0f, 1f)));
                                                let _e1348 = chl_sum;
                                                let _e1349 = i_4;
                                                let _e1352 = headlights.beams[_e1349];
                                                let _e1355 = pat;
                                                let _e1357 = att;
                                                let _e1359 = facing;
                                                let _e1361 = i_4;
                                                let _e1364 = headlights.beams[_e1361];
                                                chl_sum = (_e1348 + ((((_e1352.color.xyz * _e1355) * _e1357) * _e1359) * _e1364.dir_power.w));
                                            }
                                            continuing {
                                                let _e1202 = i_4;
                                                i_4 = (_e1202 + 1i);
                                            }
                                        }
                                        let _e1369 = cov_col;
                                        let _e1370 = cov_t;
                                        let _e1372 = chl_sum;
                                        let _e1374 = chl_night;
                                        let _e1376 = draw;
                                        cov_col = (_e1369 + (((_e1370.xyz * _e1372) * _e1374) * _e1376.up.w));
                                    }
                                }
                            }
                        }
                        let _e1381 = flags;
                        if ((_e1381 & kFlagEmissiveMap) != 0u) {
                            {
                                let _e1385 = draw;
                                let _e1388 = draw;
                                em_f = clamp(((_e1385.params.z - floor((_e1388.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                let _e1401 = v_emissive_thresh_1;
                                let _e1402 = frame;
                                let _e1406 = em_f;
                                em_g = max(step(_e1401, _e1402.sky_color.w), _e1406);
                                let _e1409 = em_g;
                                if (_e1409 > 0.002f) {
                                    {
                                        let _e1412 = v_uv0_1;
                                        let _e1413 = draw;
                                        em_uv = (_e1412 * _e1413.tint.xy);
                                        let _e1418 = flags;
                                        if ((_e1418 & kFlagLightMap) != 0u) {
                                            let _e1422 = em_uv;
                                            let _e1423 = textureSample(layer_c_tex, layer_c_smp, _e1422);
                                            local_40 = _e1423.xyz;
                                        } else {
                                            let _e1425 = em_uv;
                                            let _e1426 = textureSample(light_map_tex, light_map_smp, _e1425);
                                            local_40 = _e1426.xyz;
                                        }
                                        let _e1429 = local_40;
                                        em = _e1429;
                                        let _e1431 = cov_col;
                                        let _e1432 = em;
                                        let _e1433 = em_g;
                                        let _e1437 = draw;
                                        cov_col = (_e1431 + (((_e1432 * _e1433) * 1.6f) * _e1437.up.w));
                                    }
                                }
                            }
                        }
                        let _e1442 = cov_col;
                        let _e1443 = cov_eye_dist;
                        let _e1444 = cov_view;
                        let _e1446 = cov_up;
                        let _e1447 = cov_sun;
                        let _e1448 = apply_haze_dir(_e1442, _e1443, -(_e1444), _e1446, _e1447);
                        cov_col = _e1448;
                        let _e1449 = cov_col;
                        let _e1450 = out_rgb(_e1449);
                        let _e1451 = early_a2c_alpha;
                        out_color = vec4<f32>(_e1450.x, _e1450.y, _e1450.z, _e1451);
                        return;
                    }
                } else {
                    {
                        let _e1458 = flags;
                        if ((kWorldPassMode != 2i) && ((_e1458 & kFlagUnlitVertexColor) != 0u)) {
                            {
                                let _e1463 = flags;
                                if ((_e1463 & kFlagTextured) != 0u) {
                                    {
                                        let _e1467 = draw;
                                        up_led = normalize(_e1467.up.xyz);
                                        let _e1472 = draw;
                                        sun_led = normalize(_e1472.sun.xyz);
                                        let _e1477 = frame;
                                        t_led = max(_e1477.env_basis_x.w, 0f);
                                        let _e1483 = draw;
                                        mask_rep = clamp(_e1483.tint.z, 4f, 128f);
                                        let _e1490 = v_uv0_1;
                                        anim_uv = _e1490;
                                        let _e1494 = draw;
                                        if (_e1494.tint.w < 1.5f) {
                                            {
                                                let _e1503 = t_led;
                                                if (_e1503 < 1.5f) {
                                                    {
                                                        row_idx = 0i;
                                                        let _e1509 = t_led;
                                                        beat = (1f + (0.3f * exp((-(fract((_e1509 / 1.5f))) * 4f))));
                                                    }
                                                } else {
                                                    let _e1519 = t_led;
                                                    if (_e1519 < 3f) {
                                                        {
                                                            row_idx = 1i;
                                                            let _e1525 = t_led;
                                                            beat = (1f + (0.3f * exp((-(fract(((_e1525 - 1.5f) / 1.5f))) * 4f))));
                                                        }
                                                    } else {
                                                        let _e1537 = t_led;
                                                        if (_e1537 < 4f) {
                                                            {
                                                                row_idx = 2i;
                                                                let _e1543 = t_led;
                                                                beat = (1.05f + (0.38f * exp((-(fract(_e1543)) * 4.5f))));
                                                            }
                                                        } else {
                                                            let _e1551 = t_led;
                                                            if (_e1551 < 5f) {
                                                                {
                                                                    row_idx = 3i;
                                                                    let _e1557 = t_led;
                                                                    beat = (1.1f + (0.42f * exp((-(fract(_e1557)) * 4.5f))));
                                                                }
                                                            } else {
                                                                let _e1565 = t_led;
                                                                if (_e1565 < 6f) {
                                                                    {
                                                                        row_idx = 4i;
                                                                        let _e1571 = t_led;
                                                                        beat = (1.15f + (0.48f * exp((-(fract(_e1571)) * 4.5f))));
                                                                    }
                                                                } else {
                                                                    let _e1579 = t_led;
                                                                    if (_e1579 < 10.5f) {
                                                                        {
                                                                            let _e1583 = t_led;
                                                                            row_idx = (5i + i32(floor((fract((_e1583 * 2.5f)) * 2f))));
                                                                            let _e1594 = t_led;
                                                                            beat = (1.25f + (0.3f * sin((_e1594 * 15.707963f))));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            row_idx = 7i;
                                                                            let _e1603 = t_led;
                                                                            beat = (0.95f + (0.08f * sin((_e1603 * 2.2f))));
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e1609 = v_uv0_1;
                                                let _e1611 = v_uv0_1;
                                                let _e1613 = row_idx;
                                                anim_uv = vec2<f32>(_e1609.x, fract((_e1611.y + (f32(_e1613) * 0.125f))));
                                                let _e1621 = beat;
                                                emissive_boost = (1.55f * _e1621);
                                            }
                                        } else {
                                            {
                                                let _e1623 = t_led;
                                                let _e1626 = floor((_e1623 * 0.75f));
                                                frame_idx = i32((_e1626 - (floor((_e1626 / 16f)) * 16f)));
                                                let _e1634 = frame_idx;
                                                col_i = (_e1634 % 8i);
                                                let _e1638 = frame_idx;
                                                row_i = (_e1638 / 8i);
                                                let _e1642 = v_uv0_1;
                                                let _e1644 = col_i;
                                                let _e1650 = v_uv0_1;
                                                let _e1652 = row_i;
                                                anim_uv = vec2<f32>(fract((_e1642.x + (f32(_e1644) * 0.125f))), fract((_e1650.y + (f32(_e1652) * 0.5f))));
                                                emissive_boost = 1.3f;
                                            }
                                        }
                                        let _e1660 = anim_uv;
                                        let _e1661 = textureSample(albedo_tex, albedo_smp, _e1660);
                                        led_rgb = _e1661.xyz;
                                        let _e1664 = flags;
                                        if ((_e1664 & kFlagVertexBlend) != 0u) {
                                            {
                                                let _e1668 = v_uv0_1;
                                                let _e1669 = mask_rep;
                                                let _e1671 = textureSample(layer_b_tex, layer_b_smp, (_e1668 * _e1669));
                                                mask_rgb = _e1671.xyz;
                                                let _e1674 = mask_rgb;
                                                mask_luma = clamp(dot(_e1674, vec3(0.3333f)), 0f, 1f);
                                                let _e1682 = led_rgb;
                                                let _e1685 = mask_luma;
                                                led_rgb = (_e1682 * mix(0.62f, 1.18f, _e1685));
                                            }
                                        }
                                        let _e1688 = led_rgb;
                                        let _e1689 = emissive_boost;
                                        let _e1691 = draw;
                                        led_col = ((_e1688 * _e1689) * _e1691.up.w);
                                        let _e1696 = led_col;
                                        let _e1697 = v_position_1;
                                        let _e1698 = up_led;
                                        let _e1699 = sun_led;
                                        let _e1700 = apply_haze(_e1696, _e1697, _e1698, _e1699);
                                        led_col = _e1700;
                                        let _e1701 = led_col;
                                        let _e1702 = out_rgb(_e1701);
                                        if kLinearOut {
                                            local_41 = 0f;
                                        } else {
                                            local_41 = 1f;
                                        }
                                        let _e1706 = local_41;
                                        out_color = vec4<f32>(_e1702.x, _e1702.y, _e1702.z, _e1706);
                                        return;
                                    }
                                } else {
                                    let _e1711 = draw;
                                    if (_e1711.params.w > 1.5f) {
                                        {
                                            let _e1716 = v_colour_1;
                                            t_lo = clamp(((_e1716.x - 0.17255f) / 0.58039f), 0f, 1f);
                                            let _e1730 = t_lo;
                                            g_expected = (0.57647f + (0.06667f * _e1730));
                                            let _e1734 = g_expected;
                                            let _e1735 = v_colour_1;
                                            t_hi = clamp(((_e1734 - _e1735.y) / 0.4902f), 0f, 1f);
                                            let _e1747 = t_lo;
                                            let _e1748 = t_hi;
                                            u_heat = (0.5f * (_e1747 + _e1748));
                                            let _e1772 = srgb_green;
                                            let _e1773 = srgb_yellow;
                                            let _e1776 = u_heat;
                                            srgb_col = mix(_e1772, _e1773, vec3(smoothstep(0f, 0.48f, _e1776)));
                                            let _e1781 = srgb_col;
                                            let _e1782 = srgb_orange;
                                            let _e1785 = u_heat;
                                            srgb_col = mix(_e1781, _e1782, vec3(smoothstep(0.46f, 0.76f, _e1785)));
                                            let _e1789 = srgb_col;
                                            let _e1790 = srgb_red;
                                            let _e1793 = u_heat;
                                            srgb_col = mix(_e1789, _e1790, vec3(smoothstep(0.72f, 1f, _e1793)));
                                            let _e1801 = v_uv0_1;
                                            au = abs(_e1801.x);
                                            let _e1805 = v_uv0_1;
                                            let _e1807 = au;
                                            let _e1808 = kChevronSweep;
                                            chev_s = (_e1805.y + (_e1807 * _e1808));
                                            let _e1812 = chev_s;
                                            let _e1813 = kChevronPitch;
                                            cell_u = (_e1812 / _e1813);
                                            let _e1816 = cell_u;
                                            phase = f32(fract(_e1816));
                                            let _e1820 = cell_u;
                                            let _e1821 = fwidth(_e1820);
                                            aa_s = max(_e1821, 0.012f);
                                            let _e1825 = v_uv0_1;
                                            let _e1827 = fwidth(_e1825.x);
                                            aa_u = f32(max(_e1827, 0.014f));
                                            let _e1834 = aa_u;
                                            let _e1837 = aa_u;
                                            let _e1839 = au;
                                            lat_ribbon = (1f - smoothstep((0.6f - _e1834), (0.96f + _e1837), _e1839));
                                            let _e1846 = au;
                                            spine_soft = (1f - smoothstep(0f, 0.72f, _e1846));
                                            let _e1851 = aa_u;
                                            let _e1854 = au;
                                            let _e1859 = aa_u;
                                            let _e1861 = au;
                                            edge_frame = (smoothstep((0.76f - _e1851), 0.88f, _e1854) * (1f - smoothstep(0.9f, (0.98f + _e1859), _e1861)));
                                            let _e1866 = au;
                                            wing_taper = (_e1866 * 0.055f);
                                            let _e1871 = wing_taper;
                                            let _e1873 = aa_s;
                                            let _e1878 = wing_taper;
                                            let _e1880 = aa_s;
                                            let _e1884 = phase;
                                            back_edge = smoothstep(((0.46f + _e1871) - (_e1873 * 0.85f)), ((0.51f + _e1878) + (_e1880 * 0.85f)), _e1884);
                                            let _e1889 = aa_s;
                                            let _e1894 = aa_s;
                                            let _e1898 = phase;
                                            front_edge = (1f - smoothstep((0.84f - (_e1889 * 0.85f)), (0.89f + (_e1894 * 0.85f)), _e1898));
                                            let _e1902 = back_edge;
                                            let _e1903 = front_edge;
                                            chev_raw = (_e1902 * _e1903);
                                            let _e1908 = aa_s;
                                            far_filter = smoothstep(0.18f, 0.48f, _e1908);
                                            let _e1911 = chev_raw;
                                            let _e1913 = far_filter;
                                            chev_mask = mix(_e1911, 0.38f, _e1913);
                                            let _e1918 = aa_u;
                                            let _e1921 = aa_u;
                                            let _e1923 = au;
                                            chev_lat = (1f - smoothstep((0.74f - _e1918), (0.94f + _e1921), _e1923));
                                            let _e1927 = chev_mask;
                                            let _e1928 = chev_lat;
                                            chev = (_e1927 * _e1928);
                                            let _e1933 = phase;
                                            let _e1935 = front_edge;
                                            let _e1938 = far_filter;
                                            let _e1941 = chev_lat;
                                            lead_rim = (((smoothstep(0.68f, 0.85f, _e1933) * _e1935) * (1f - _e1938)) * _e1941);
                                            let _e1944 = lead_rim;
                                            let _e1947 = chev;
                                            let _e1951 = spine_soft;
                                            highlight = clamp((((_e1944 * 0.42f) + (_e1947 * 0.18f)) + (_e1951 * 0.1f)), 0f, 0.55f);
                                            let _e1959 = srgb_col;
                                            let _e1960 = srgb_col;
                                            let _e1969 = highlight;
                                            srgb_lit = mix(_e1959, min((_e1960 + vec3<f32>(0.18f, 0.18f, 0.16f)), vec3(1f)), vec3(_e1969));
                                            let _e1973 = srgb_lit;
                                            let _e1976 = edge_frame;
                                            srgb_lit = (_e1973 * (1f - (0.35f * _e1976)));
                                            let _e1980 = srgb_lit;
                                            lin_col = pow(max(_e1980, vec3(0f)), vec3(2.2f));
                                            let _e1988 = frame;
                                            night_k = clamp(_e1988.sky_color.w, 0f, 1f);
                                            let _e1997 = night_k;
                                            tod_gain = mix(2.15f, 0.92f, _e1997);
                                            let _e2004 = u_heat;
                                            brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e2004));
                                            let _e2008 = lat_ribbon;
                                            let _e2011 = spine_soft;
                                            let _e2015 = edge_frame;
                                            ribbon_a = ((_e2008 * (0.34f + (0.12f * _e2011))) + (_e2015 * 0.22f));
                                            let _e2020 = chev;
                                            chev_a = (_e2020 * 0.56f);
                                            let _e2024 = ribbon_a;
                                            let _e2025 = chev_a;
                                            let _e2027 = brake_presence;
                                            shape_a = clamp(((_e2024 + _e2025) * _e2027), 0f, 0.9f);
                                            let _e2033 = shape_a;
                                            let _e2034 = v_colour_1;
                                            a_3 = (_e2033 * _e2034.w);
                                            let _e2038 = a_3;
                                            if (_e2038 > 0.004f) {
                                                let _e2041 = lin_col;
                                                let _e2042 = draw;
                                                let _e2046 = tod_gain;
                                                let _e2048 = out_rgb(((_e2041 * _e2042.up.w) * _e2046));
                                                local_42 = _e2048;
                                            } else {
                                                local_42 = vec3(0f);
                                            }
                                            let _e2052 = local_42;
                                            encoded = _e2052;
                                            let _e2054 = encoded;
                                            let _e2055 = a_3;
                                            let _e2056 = (_e2054 * _e2055);
                                            let _e2057 = a_3;
                                            out_color = vec4<f32>(_e2056.x, _e2056.y, _e2056.z, _e2057);
                                            return;
                                        }
                                    } else {
                                        {
                                            let _e2062 = v_colour_1;
                                            c_12 = pow(_e2062.xyz, vec3(2.2f));
                                            let _e2068 = c_12;
                                            let _e2069 = draw;
                                            let _e2073 = out_rgb((_e2068 * _e2069.up.w));
                                            encoded_1 = _e2073;
                                            let _e2075 = v_colour_1;
                                            a_4 = _e2075.w;
                                            let _e2078 = encoded_1;
                                            let _e2079 = a_4;
                                            let _e2080 = (_e2078 * _e2079);
                                            let _e2081 = a_4;
                                            out_color = vec4<f32>(_e2080.x, _e2080.y, _e2080.z, _e2081);
                                            return;
                                        }
                                    }
                                }
                            }
                        } else {
                            {
                                let _e2086 = draw;
                                up_10 = normalize(_e2086.up.xyz);
                                let _e2091 = draw;
                                sun_8 = normalize(_e2091.sun.xyz);
                                let _e2096 = frame;
                                let _e2099 = v_position_1;
                                to_eye = (_e2096.eye.xyz - _e2099);
                                let _e2102 = to_eye;
                                eye_dist = length(_e2102);
                                let _e2105 = to_eye;
                                let _e2106 = eye_dist;
                                view = vec3<f32>((_e2105 / vec3(max(_e2106, 0.0001f))));
                                let _e2114 = v_normal_1;
                                let _e2115 = v_normal_1;
                                if (dot(_e2114, _e2115) > 0.00000001f) {
                                    {
                                        let _e2119 = v_normal_1;
                                        n_geom = normalize(_e2119);
                                    }
                                } else {
                                    {
                                        let _e2121 = dp1_quad;
                                        let _e2122 = dp2_quad;
                                        fn_ = cross(_e2121, _e2122);
                                        let _e2125 = fn_;
                                        let _e2126 = fn_;
                                        if (dot(_e2125, _e2126) > 0.0000000001f) {
                                            let _e2130 = fn_;
                                            local_43 = vec3<f32>(normalize(_e2130));
                                        } else {
                                            let _e2133 = up_10;
                                            local_43 = _e2133;
                                        }
                                        let _e2135 = local_43;
                                        n_geom = _e2135;
                                    }
                                }
                                let _e2136 = blend_2;
                                let _e2138 = flags;
                                let _e2143 = flags;
                                let _e2148 = n_geom;
                                let _e2149 = view;
                                if ((((_e2136 == kCoverage) || ((_e2138 & kFlagAnimFlag) != 0u)) && ((_e2143 & kFlagBillboard) == 0u)) && (dot(_e2148, _e2149) < 0f)) {
                                    {
                                        let _e2154 = n_geom;
                                        n_geom = -(_e2154);
                                    }
                                }
                                let _e2156 = frame;
                                if (_e2156.sun_color.w >= 0f) {
                                    let _e2161 = frame;
                                    local_44 = _e2161.sun_color.xyz;
                                } else {
                                    local_44 = kSunColour;
                                }
                                let _e2165 = local_44;
                                sun_col = _e2165;
                                let _e2167 = frame;
                                if (_e2167.sun_color.w >= 0f) {
                                    let _e2172 = frame;
                                    local_45 = _e2172.sky_color.xyz;
                                } else {
                                    local_45 = kSkyColour;
                                }
                                let _e2176 = local_45;
                                sky_col = _e2176;
                                let _e2178 = frame;
                                if (_e2178.sun_color.w >= 0f) {
                                    let _e2183 = frame;
                                    local_46 = _e2183.ground_color.xyz;
                                } else {
                                    local_46 = kGroundColour;
                                }
                                let _e2187 = local_46;
                                gnd_col = _e2187;
                                let _e2189 = frame;
                                if (_e2189.sun_color.w >= 0f) {
                                    let _e2194 = frame;
                                    local_47 = clamp(_e2194.sun_color.w, 0f, 1f);
                                } else {
                                    let _e2200 = frame;
                                    local_47 = clamp(_e2200.shadow.z, 0f, 1f);
                                }
                                let _e2207 = local_47;
                                shadow_scale = _e2207;
                                let _e2211 = flags;
                                if ((kWorldPassMode == 3i) && ((_e2211 & kFlagWater) != 0u)) {
                                    {
                                        let _e2216 = frame;
                                        t_sec = _e2216.env_basis_x.w;
                                        let _e2220 = v_uv2_1;
                                        wp = _e2220;
                                        let _e2222 = frame;
                                        t_x = normalize(_e2222.env_basis_x.xyz);
                                        let _e2227 = frame;
                                        t_z = normalize(_e2227.env_basis_z.xyz);
                                        let _e2232 = t_x;
                                        let _e2233 = n_geom;
                                        let _e2234 = t_x;
                                        let _e2235 = n_geom;
                                        t_proj = (_e2232 - (_e2233 * dot(_e2234, _e2235)));
                                        let _e2240 = t_proj;
                                        let _e2241 = t_proj;
                                        if (dot(_e2240, _e2241) > 0.0001f) {
                                            let _e2245 = t_proj;
                                            local_48 = normalize(_e2245);
                                        } else {
                                            let _e2247 = t_z;
                                            local_48 = _e2247;
                                        }
                                        let _e2249 = local_48;
                                        t_hat = _e2249;
                                        let _e2251 = n_geom;
                                        let _e2252 = t_hat;
                                        b_hat = normalize(cross(_e2251, _e2252));
                                        let _e2256 = uv0_dx_quad;
                                        let _e2258 = uv0_dy_quad;
                                        has_authored_flow_uv = ((length(_e2256) + length(_e2258)) > 0.00001f);
                                        let _e2264 = n_geom;
                                        nw = _e2264;
                                        let _e2266 = flags;
                                        if ((_e2266 & kFlagNormalMap) != 0u) {
                                            {
                                                let _e2272 = has_authored_flow_uv;
                                                if _e2272 {
                                                    {
                                                        let _e2273 = v_uv0_1;
                                                        let _e2276 = t_sec;
                                                        wuv_a = ((_e2273 * 50f) + (_e2276 * vec2<f32>(0.1f, 0.01f)));
                                                        let _e2282 = v_uv0_1;
                                                        let _e2285 = t_sec;
                                                        wuv_b = ((_e2282 * 30f) + (_e2285 * vec2<f32>(0.1f, 0.015f)));
                                                    }
                                                } else {
                                                    {
                                                        let _e2291 = wp;
                                                        let _e2294 = t_sec;
                                                        wuv_a = ((_e2291 * 0.145f) + (_e2294 * vec2<f32>(0.1f, 0.01f)));
                                                        let _e2300 = wp;
                                                        let _e2303 = t_sec;
                                                        wuv_b = ((_e2300 * 0.09f) + (_e2303 * vec2<f32>(0.1f, 0.015f)));
                                                    }
                                                }
                                                let _e2309 = wuv_a;
                                                let _e2310 = textureSample(normal_map_tex, normal_map_smp, _e2309);
                                                na = _e2310.xy;
                                                let _e2313 = flags;
                                                if ((_e2313 & kFlagWaterNormalB) != 0u) {
                                                    let _e2317 = wuv_b;
                                                    let _e2318 = textureSample(layer_b_tex, layer_b_smp, _e2317);
                                                    local_49 = _e2318.xy;
                                                } else {
                                                    let _e2320 = wuv_b;
                                                    let _e2321 = textureSample(normal_map_tex, normal_map_smp, _e2320);
                                                    local_49 = _e2321.xy;
                                                }
                                                let _e2324 = local_49;
                                                nb = _e2324;
                                                let _e2326 = nb;
                                                let _e2327 = na;
                                                let _e2328 = water_overlay(_e2326, _e2327);
                                                nm = _e2328;
                                                let _e2331 = nm;
                                                t_xy = ((2f * _e2331) - vec2(1f));
                                                let _e2338 = t_xy;
                                                let _e2339 = t_xy;
                                                t_zn = sqrt(max((1f - dot(_e2338, _e2339)), 0f));
                                                let _e2346 = t_hat;
                                                let _e2348 = t_xy;
                                                let _e2351 = b_hat;
                                                let _e2352 = t_xy;
                                                let _e2356 = n_geom;
                                                let _e2357 = t_zn;
                                                n_ts = normalize((((-(_e2346) * _e2348.x) + (_e2351 * _e2352.y)) + (_e2356 * _e2357)));
                                                let _e2362 = n_geom;
                                                let _e2363 = n_ts;
                                                nw = normalize(mix(_e2362, _e2363, vec3(0.1f)));
                                            }
                                        } else {
                                            {
                                                let _e2368 = wp;
                                                let _e2373 = t_sec;
                                                s0_ = (dot(_e2368, vec2<f32>(0.82f, 0.28f)) - (_e2373 * 1.25f));
                                                let _e2378 = wp;
                                                let _e2384 = t_sec;
                                                s1_ = (dot(_e2378, vec2<f32>(-0.44f, 1.18f)) - (_e2384 * 1.65f));
                                                let _e2390 = s0_;
                                                let _e2396 = s1_;
                                                let _e2403 = s0_;
                                                let _e2409 = s1_;
                                                grad = vec2<f32>((((0.82f * cos(_e2390)) * 0.08f) - ((0.44f * cos(_e2396)) * 0.06f)), (((0.28f * cos(_e2403)) * 0.08f) + ((1.18f * cos(_e2409)) * 0.06f)));
                                                let _e2417 = n_geom;
                                                let _e2418 = t_hat;
                                                let _e2419 = grad;
                                                let _e2422 = b_hat;
                                                let _e2423 = grad;
                                                nw = normalize((_e2417 + ((_e2418 * _e2419.x) + (_e2422 * _e2423.y))));
                                            }
                                        }
                                        let _e2431 = view;
                                        let _e2432 = nw;
                                        fresnel = clamp((0.6f * (1f - abs(dot(_e2431, _e2432)))), 0f, 1f);
                                        let _e2441 = view;
                                        let _e2443 = nw;
                                        r_dir = reflect(-(_e2441), _e2443);
                                        let _e2446 = r_dir;
                                        let _e2447 = up_10;
                                        r_up = dot(_e2446, _e2447);
                                        let _e2450 = r_up;
                                        if (_e2450 < 0.02f) {
                                            {
                                                let _e2453 = r_dir;
                                                let _e2454 = up_10;
                                                let _e2456 = r_up;
                                                r_dir = normalize((_e2453 + (_e2454 * (0.02f - _e2456))));
                                            }
                                        }
                                        let _e2461 = frame;
                                        if (_e2461.shadow_far_bias.z > 0.5f) {
                                            let _e2466 = r_dir;
                                            let _e2467 = render_to_game_dir(_e2466);
                                            let _e2469 = textureSampleLevel(environment_tex, environment_smp, _e2467, 0.25f);
                                            let _e2472 = sanitize_hdr(_e2469.xyz, 32f);
                                            local_50 = _e2472;
                                        } else {
                                            let _e2473 = r_dir;
                                            let _e2474 = up_10;
                                            let _e2475 = sun_8;
                                            let _e2476 = sky_colour(_e2473, _e2474, _e2475);
                                            let _e2478 = sanitize_hdr(_e2476, 32f);
                                            local_50 = _e2478;
                                        }
                                        let _e2480 = local_50;
                                        refl = _e2480;
                                        let _e2483 = sky_col;
                                        let _e2486 = gnd_col;
                                        amb_w = ((0.7f * _e2483) + (0.3f * _e2486));
                                        let _e2490 = amb_w;
                                        let _e2491 = sun_col;
                                        e_lit = clamp((_e2490 + _e2491), vec3(0f), vec3(1f));
                                        let _e2507 = fresnel;
                                        c_body = mix(vec3<f32>(0.00121f, 0.00121f, 0.00182f), vec3<f32>(0.04971f, 0.05448f, 0.0648f), vec3(_e2507));
                                        let _e2511 = e_lit;
                                        let _e2512 = c_body;
                                        let _e2513 = refl;
                                        let _e2514 = fresnel;
                                        c_base = (_e2511 * (_e2512 + ((_e2513 * _e2514) * 0.9f)));
                                        let _e2524 = up_10;
                                        let _e2525 = sun_8;
                                        sun_above = smoothstep(-0.04f, 0.14f, dot(_e2524, _e2525));
                                        let _e2529 = view;
                                        let _e2530 = sun_8;
                                        let _e2531 = safe_half_vec(_e2529, _e2530);
                                        h_w = _e2531;
                                        let _e2533 = nw;
                                        let _e2534 = h_w;
                                        nh_3 = clamp(dot(_e2533, _e2534), 0f, 1f);
                                        let _e2540 = shadow_scale;
                                        if (_e2540 > 0.001f) {
                                            let _e2544 = v_position_1;
                                            let _e2545 = n_geom;
                                            let _e2546 = sun_shadow_pcf(_e2544, _e2545);
                                            let _e2547 = shadow_scale;
                                            local_51 = mix(1f, _e2546, _e2547);
                                        } else {
                                            local_51 = 1f;
                                        }
                                        let _e2551 = local_51;
                                        shade_w = _e2551;
                                        let _e2553 = sun_col;
                                        let _e2554 = nh_3;
                                        let _e2556 = safe_spec_pow_hp(_e2554, 1300f);
                                        let _e2560 = fresnel;
                                        let _e2565 = shade_w;
                                        let _e2567 = sun_above;
                                        spec_col = ((((_e2553 * f32(_e2556)) * ((0.2f * _e2560) * 8f)) * _e2565) * _e2567);
                                        let _e2570 = c_base;
                                        let _e2571 = spec_col;
                                        w_col = (_e2570 + _e2571);
                                        if kMobileFast {
                                            local_52 = 4i;
                                        } else {
                                            local_52 = 24i;
                                        }
                                        let _e2577 = local_52;
                                        hl_cap_w = _e2577;
                                        let _e2579 = headlights;
                                        let _e2585 = hl_cap_w;
                                        hl_count_w = min(i32((_e2579.count_night.x + 0.5f)), _e2585);
                                        let _e2588 = headlights;
                                        hl_night_w = _e2588.count_night.y;
                                        let _e2593 = hl_count_w;
                                        let _e2597 = hl_night_w;
                                        if kMobileFast {
                                            local_53 = 0.02f;
                                        } else {
                                            local_53 = 0.004f;
                                        }
                                        let _e2601 = local_53;
                                        let _e2605 = eye_dist;
                                        if (((!(kEnvProbe) && (_e2593 > 0i)) && (_e2597 > _e2601)) && (!(kMobileFast) || (_e2605 < 110f))) {
                                            {
                                                loop {
                                                    let _e2615 = i_5;
                                                    let _e2616 = hl_count_w;
                                                    if !((_e2615 < _e2616)) {
                                                        break;
                                                    }
                                                    {
                                                        let _e2622 = i_5;
                                                        let _e2625 = headlights.beams[_e2622];
                                                        origin_1 = _e2625.origin_range.xyz;
                                                        let _e2629 = i_5;
                                                        let _e2632 = headlights.beams[_e2629];
                                                        range_1 = _e2632.origin_range.w;
                                                        let _e2636 = v_position_1;
                                                        let _e2637 = origin_1;
                                                        to_p_1 = (_e2636 - _e2637);
                                                        let _e2640 = to_p_1;
                                                        let _e2641 = to_p_1;
                                                        d2_1 = dot(_e2640, _e2641);
                                                        let _e2644 = d2_1;
                                                        let _e2645 = range_1;
                                                        let _e2646 = range_1;
                                                        let _e2649 = d2_1;
                                                        if ((_e2644 >= (_e2645 * _e2646)) || (_e2649 < 0.04f)) {
                                                            continue;
                                                        }
                                                        let _e2653 = i_5;
                                                        let _e2656 = headlights.beams[_e2653];
                                                        bdir = _e2656.dir_power.xyz;
                                                        let _e2660 = to_p_1;
                                                        let _e2661 = bdir;
                                                        if (dot(_e2660, _e2661) <= 0.15f) {
                                                            continue;
                                                        }
                                                        let _e2665 = i_5;
                                                        let _e2668 = headlights.beams[_e2665];
                                                        let _e2670 = v_position_1;
                                                        c_13 = (_e2668.proj * vec4<f32>(_e2670.x, _e2670.y, _e2670.z, 1f));
                                                        let _e2678 = c_13;
                                                        if (_e2678.w <= 0.05f) {
                                                            continue;
                                                        }
                                                        let _e2682 = c_13;
                                                        let _e2684 = c_13;
                                                        buv_1 = (((_e2682.xy / vec2(_e2684.w)) * 0.5f) + vec2(0.5f));
                                                        let _e2694 = buv_1;
                                                        let _e2698 = buv_1;
                                                        let _e2703 = buv_1;
                                                        let _e2708 = buv_1;
                                                        if ((((_e2694.x <= 0f) || (_e2698.x >= 1f)) || (_e2703.y <= 0f)) || (_e2708.y >= 1f)) {
                                                            continue;
                                                        }
                                                        let _e2713 = buv_1;
                                                        let _e2714 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2713);
                                                        ck_1 = _e2714;
                                                        let _e2716 = ck_1;
                                                        let _e2718 = ck_1;
                                                        let _e2721 = ck_1;
                                                        let _e2724 = ck_1;
                                                        pattern = (max(max(_e2716.x, _e2718.y), _e2721.z) * max(_e2724.w, 0.25f));
                                                        let _e2730 = d2_1;
                                                        dist_1 = sqrt(_e2730);
                                                        let _e2734 = dist_1;
                                                        let _e2735 = range_1;
                                                        att_1 = pow(clamp((1f - (_e2734 / _e2735)), 0f, 1f), 1.35f);
                                                        let _e2746 = buv_1;
                                                        let _e2752 = buv_1;
                                                        let _e2759 = buv_1;
                                                        let _e2766 = buv_1;
                                                        edge = (((smoothstep(0f, 0.08f, _e2746.x) * (1f - smoothstep(0.92f, 1f, _e2752.x))) * smoothstep(0f, 0.08f, _e2759.y)) * (1f - smoothstep(0.92f, 1f, _e2766.y)));
                                                        let _e2772 = to_p_1;
                                                        let _e2774 = dist_1;
                                                        l_w = vec3<f32>((-(_e2772) / vec3(_e2774)));
                                                        let _e2779 = nw;
                                                        let _e2780 = l_w;
                                                        nl_hl_1 = max(dot(_e2779, _e2780), 0f);
                                                        let _e2788 = n_geom;
                                                        let _e2789 = l_w;
                                                        let _e2794 = nl_hl_1;
                                                        facing_1 = (smoothstep(-0.05f, 0.02f, dot(_e2788, _e2789)) * mix(0.28f, 1f, _e2794));
                                                        let _e2798 = view;
                                                        let _e2799 = l_w;
                                                        let _e2800 = safe_half_vec(_e2798, _e2799);
                                                        h_hl = _e2800;
                                                        let _e2802 = nw;
                                                        let _e2803 = h_hl;
                                                        let _e2806 = safe_spec_pow(dot(_e2802, _e2803), 48f);
                                                        spec_hl = (f32(_e2806) * 0.65f);
                                                        let _e2811 = i_5;
                                                        let _e2814 = headlights.beams[_e2811];
                                                        let _e2817 = pattern;
                                                        let _e2818 = att_1;
                                                        let _e2820 = edge;
                                                        let _e2822 = i_5;
                                                        let _e2825 = headlights.beams[_e2822];
                                                        beam_c = (_e2814.color.xyz * (((_e2817 * _e2818) * _e2820) * _e2825.dir_power.w));
                                                        let _e2831 = hl_w_sum;
                                                        let _e2832 = beam_c;
                                                        let _e2837 = facing_1;
                                                        let _e2839 = spec_hl;
                                                        let _e2843 = fresnel;
                                                        hl_w_sum = (_e2831 + (_e2832 * ((vec3<f32>(0.08f, 0.14f, 0.15f) * _e2837) + (vec3(_e2839) * (0.35f + (0.65f * _e2843))))));
                                                    }
                                                    continuing {
                                                        let _e2619 = i_5;
                                                        i_5 = (_e2619 + 1i);
                                                    }
                                                }
                                                let _e2850 = w_col;
                                                let _e2851 = hl_w_sum;
                                                let _e2852 = hl_night_w;
                                                w_col = (_e2850 + (_e2851 * _e2852));
                                            }
                                        }
                                        let _e2855 = w_col;
                                        let _e2856 = draw;
                                        w_col = (_e2855 * _e2856.up.w);
                                        let _e2860 = w_col;
                                        let _e2861 = v_position_1;
                                        let _e2862 = up_10;
                                        let _e2863 = sun_8;
                                        let _e2864 = apply_haze(_e2860, _e2861, _e2862, _e2863);
                                        w_col = _e2864;
                                        let _e2865 = w_col;
                                        let _e2866 = out_rgb(_e2865);
                                        w_enc = _e2866;
                                        let _e2868 = has_authored_flow_uv;
                                        let _e2870 = v_colour_1;
                                        let _e2875 = v_colour_1;
                                        let _e2880 = v_colour_1;
                                        let _e2885 = v_colour_1;
                                        is_fallback_water = ((((!(_e2868) && (_e2870.x > 0.995f)) && (_e2875.y > 0.995f)) && (_e2880.z > 0.995f)) && (_e2885.w > 0.995f));
                                        let _e2891 = is_fallback_water;
                                        if _e2891 {
                                            local_54 = 0.72f;
                                        } else {
                                            let _e2893 = v_colour_1;
                                            local_54 = clamp(_e2893.y, 0f, 1f);
                                        }
                                        let _e2899 = local_54;
                                        base_opac = _e2899;
                                        let _e2901 = base_opac;
                                        let _e2903 = fresnel;
                                        wa = clamp(mix(_e2901, 1f, _e2903), 0f, 1f);
                                        let _e2909 = blend_2;
                                        let _e2911 = wa;
                                        if ((_e2909 == kAlpha) && (_e2911 < 0.004f)) {
                                            discard;
                                        }
                                        let _e2915 = blend_2;
                                        if (_e2915 == kAlpha) {
                                            let _e2917 = w_enc;
                                            let _e2918 = wa;
                                            let _e2919 = (_e2917 * _e2918);
                                            let _e2920 = wa;
                                            local_55 = vec4<f32>(_e2919.x, _e2919.y, _e2919.z, _e2920);
                                        } else {
                                            let _e2925 = w_enc;
                                            local_55 = vec4<f32>(_e2925.x, _e2925.y, _e2925.z, 1f);
                                        }
                                        let _e2932 = local_55;
                                        out_color = _e2932;
                                        return;
                                    }
                                } else {
                                    {
                                        let _e2950 = v_uv0_1;
                                        let _e2951 = draw;
                                        uv_b_saved = (_e2950 * _e2951.tint.zw);
                                        let _e2967 = flags;
                                        if ((_e2967 & kFlagTextured) != 0u) {
                                            {
                                                let _e2978 = frame;
                                                hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e2978.shadow_bias.z > 0.5f));
                                                let _e2985 = hex_global;
                                                let _e2986 = flags;
                                                let _e2994 = flags;
                                                if ((_e2985 && ((_e2986 & 12u) != 0u)) && ((_e2994 & 1048608u) == 0u)) {
                                                    {
                                                        let _e3004 = n_geom;
                                                        let _e3005 = up_10;
                                                        ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e3004, _e3005)));
                                                        let _e3013 = eye_dist;
                                                        dist_w = (1f - smoothstep(180f, 220f, f32(_e3013)));
                                                        let _e3018 = ny_w;
                                                        let _e3019 = dist_w;
                                                        hex_blend = (_e3018 * _e3019);
                                                    }
                                                }
                                                let _e3021 = hex_blend;
                                                use_hex = (_e3021 > 0.001f);
                                                let _e3024 = v_uv0_1;
                                                let _e3025 = draw;
                                                uv_a = (_e3024 * _e3025.tint.xy);
                                                let _e3030 = hex_global;
                                                if _e3030 {
                                                    {
                                                        let _e3031 = uv0_dx_quad;
                                                        let _e3032 = draw;
                                                        uv_a_dx = (_e3031 * _e3032.tint.xy);
                                                        let _e3037 = uv0_dy_quad;
                                                        let _e3038 = draw;
                                                        uv_a_dy = (_e3037 * _e3038.tint.xy);
                                                        let _e3043 = use_hex;
                                                        if _e3043 {
                                                            {
                                                                loop {
                                                                    {
                                                                        let _e3045 = uv_a;
                                                                        let _e3048 = hex_tile_setup(_e3045, (&_bw));
                                                                        hex_a = _e3048;
                                                                        let _e3049 = hex_a;
                                                                        let _e3051 = hex_a;
                                                                        let _e3053 = uv_a_dx;
                                                                        let _e3054 = hex_rot_v(_e3051.cs1_, _e3053);
                                                                        let _e3055 = hex_a;
                                                                        let _e3057 = uv_a_dy;
                                                                        let _e3058 = hex_rot_v(_e3055.cs1_, _e3057);
                                                                        let _e3059 = textureSampleGrad(albedo_tex, albedo_smp, _e3049.uv1_, _e3054, _e3058);
                                                                        _c1_ = _e3059;
                                                                        let _e3061 = hex_a;
                                                                        let _e3063 = hex_a;
                                                                        let _e3065 = uv_a_dx;
                                                                        let _e3066 = hex_rot_v(_e3063.cs2_, _e3065);
                                                                        let _e3067 = hex_a;
                                                                        let _e3069 = uv_a_dy;
                                                                        let _e3070 = hex_rot_v(_e3067.cs2_, _e3069);
                                                                        let _e3071 = textureSampleGrad(albedo_tex, albedo_smp, _e3061.uv2_, _e3066, _e3070);
                                                                        _c2_ = _e3071;
                                                                        let _e3073 = hex_a;
                                                                        let _e3075 = hex_a;
                                                                        let _e3077 = uv_a_dx;
                                                                        let _e3078 = hex_rot_v(_e3075.cs3_, _e3077);
                                                                        let _e3079 = hex_a;
                                                                        let _e3081 = uv_a_dy;
                                                                        let _e3082 = hex_rot_v(_e3079.cs3_, _e3081);
                                                                        let _e3083 = textureSampleGrad(albedo_tex, albedo_smp, _e3073.uv3_, _e3078, _e3082);
                                                                        _c3_ = _e3083;
                                                                        let _e3085 = _c1_;
                                                                        let _e3086 = _c2_;
                                                                        let _e3087 = _c3_;
                                                                        let _e3088 = _bw;
                                                                        let _e3089 = hex_tile_weights(_e3085, _e3086, _e3087, _e3088);
                                                                        hex_w_a = _e3089;
                                                                        let _e3090 = _c1_;
                                                                        let _e3091 = hex_w_a;
                                                                        let _e3094 = _c2_;
                                                                        let _e3095 = hex_w_a;
                                                                        let _e3099 = _c3_;
                                                                        let _e3100 = hex_w_a;
                                                                        t_1 = (((_e3090 * _e3091.x) + (_e3094 * _e3095.y)) + (_e3099 * _e3100.z));
                                                                    }
                                                                    if true {
                                                                        break;
                                                                    }
                                                                }
                                                                let _e3106 = hex_blend;
                                                                if (_e3106 < 0.999f) {
                                                                    {
                                                                        let _e3109 = uv_a;
                                                                        let _e3110 = uv_a_dx;
                                                                        let _e3111 = uv_a_dy;
                                                                        let _e3112 = textureSampleGrad(albedo_tex, albedo_smp, _e3109, _e3110, _e3111);
                                                                        let _e3113 = t_1;
                                                                        let _e3114 = hex_blend;
                                                                        t_1 = mix(_e3112, _e3113, vec4(_e3114));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3117 = uv_a;
                                                                let _e3118 = uv_a_dx;
                                                                let _e3119 = uv_a_dy;
                                                                let _e3120 = textureSampleGrad(albedo_tex, albedo_smp, _e3117, _e3118, _e3119);
                                                                t_1 = _e3120;
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    {
                                                        let _e3123 = have_early_cutout;
                                                        if ((kWorldPassMode == 2i) && _e3123) {
                                                            let _e3125 = early_cutout_t;
                                                            local_56 = _e3125;
                                                        } else {
                                                            let _e3126 = uv_a;
                                                            let _e3127 = textureSample(albedo_tex, albedo_smp, _e3126);
                                                            local_56 = _e3127;
                                                        }
                                                        let _e3129 = local_56;
                                                        t_1 = _e3129;
                                                    }
                                                }
                                                let _e3132 = flags;
                                                if ((kWorldPassMode != 2i) && ((_e3132 & 12u) != 0u)) {
                                                    {
                                                        let _e3140 = v_uv0_1;
                                                        let _e3141 = draw;
                                                        uv_b = (_e3140 * _e3141.tint.zw);
                                                        let _e3146 = uv_b;
                                                        uv_b_saved = _e3146;
                                                        let _e3148 = hex_global;
                                                        if _e3148 {
                                                            {
                                                                let _e3149 = uv0_dx_quad;
                                                                let _e3150 = draw;
                                                                uv_b_dx = (_e3149 * _e3150.tint.zw);
                                                                let _e3155 = uv0_dy_quad;
                                                                let _e3156 = draw;
                                                                uv_b_dy = (_e3155 * _e3156.tint.zw);
                                                                let _e3161 = use_hex;
                                                                if _e3161 {
                                                                    {
                                                                        loop {
                                                                            {
                                                                                let _e3163 = uv_b;
                                                                                let _e3166 = hex_tile_setup(_e3163, (&_bw_1));
                                                                                hex_b = _e3166;
                                                                                let _e3167 = hex_b;
                                                                                let _e3169 = hex_b;
                                                                                let _e3171 = uv_b_dx;
                                                                                let _e3172 = hex_rot_v(_e3169.cs1_, _e3171);
                                                                                let _e3173 = hex_b;
                                                                                let _e3175 = uv_b_dy;
                                                                                let _e3176 = hex_rot_v(_e3173.cs1_, _e3175);
                                                                                let _e3177 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3167.uv1_, _e3172, _e3176);
                                                                                _c1_1 = _e3177;
                                                                                let _e3179 = hex_b;
                                                                                let _e3181 = hex_b;
                                                                                let _e3183 = uv_b_dx;
                                                                                let _e3184 = hex_rot_v(_e3181.cs2_, _e3183);
                                                                                let _e3185 = hex_b;
                                                                                let _e3187 = uv_b_dy;
                                                                                let _e3188 = hex_rot_v(_e3185.cs2_, _e3187);
                                                                                let _e3189 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3179.uv2_, _e3184, _e3188);
                                                                                _c2_1 = _e3189;
                                                                                let _e3191 = hex_b;
                                                                                let _e3193 = hex_b;
                                                                                let _e3195 = uv_b_dx;
                                                                                let _e3196 = hex_rot_v(_e3193.cs3_, _e3195);
                                                                                let _e3197 = hex_b;
                                                                                let _e3199 = uv_b_dy;
                                                                                let _e3200 = hex_rot_v(_e3197.cs3_, _e3199);
                                                                                let _e3201 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3191.uv3_, _e3196, _e3200);
                                                                                _c3_1 = _e3201;
                                                                                let _e3203 = _c1_1;
                                                                                let _e3204 = _c2_1;
                                                                                let _e3205 = _c3_1;
                                                                                let _e3206 = _bw_1;
                                                                                let _e3207 = hex_tile_weights(_e3203, _e3204, _e3205, _e3206);
                                                                                hex_w_b = _e3207;
                                                                                let _e3208 = _c1_1;
                                                                                let _e3209 = hex_w_b;
                                                                                let _e3212 = _c2_1;
                                                                                let _e3213 = hex_w_b;
                                                                                let _e3217 = _c3_1;
                                                                                let _e3218 = hex_w_b;
                                                                                b_2 = (((_e3208 * _e3209.x) + (_e3212 * _e3213.y)) + (_e3217 * _e3218.z));
                                                                            }
                                                                            if true {
                                                                                break;
                                                                            }
                                                                        }
                                                                        let _e3224 = hex_blend;
                                                                        if (_e3224 < 0.999f) {
                                                                            {
                                                                                let _e3227 = uv_b;
                                                                                let _e3228 = uv_b_dx;
                                                                                let _e3229 = uv_b_dy;
                                                                                let _e3230 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3227, _e3228, _e3229);
                                                                                let _e3231 = b_2;
                                                                                let _e3232 = hex_blend;
                                                                                b_2 = mix(_e3230, _e3231, vec4(_e3232));
                                                                            }
                                                                        }
                                                                    }
                                                                } else {
                                                                    {
                                                                        let _e3235 = uv_b;
                                                                        let _e3236 = uv_b_dx;
                                                                        let _e3237 = uv_b_dy;
                                                                        let _e3238 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3235, _e3236, _e3237);
                                                                        b_2 = _e3238;
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3239 = uv_b;
                                                                let _e3240 = textureSample(layer_b_tex, layer_b_smp, _e3239);
                                                                b_2 = _e3240;
                                                            }
                                                        }
                                                        let _e3241 = flags;
                                                        if ((_e3241 & kFlagSplat) != 0u) {
                                                            {
                                                                let _e3245 = v_uv1_1;
                                                                let _e3246 = textureSample(splat_map_tex, splat_map_smp, _e3245);
                                                                sp = _e3246;
                                                                let _e3248 = sp;
                                                                layer_b_w = clamp(_e3248.x, 0f, 1f);
                                                                let _e3253 = t_1;
                                                                let _e3254 = b_2;
                                                                let _e3255 = layer_b_w;
                                                                t_1 = mix(_e3253, _e3254, vec4(_e3255));
                                                                let _e3258 = flags;
                                                                if ((_e3258 & kFlagLayerC) != 0u) {
                                                                    {
                                                                        let _e3262 = draw;
                                                                        tc = unpack2x16float(bitcast<u32>(_e3262.params.w));
                                                                        let _e3268 = tc;
                                                                        if (abs(_e3268.x) < 0.0001f) {
                                                                            let _e3274 = draw;
                                                                            tc.x = _e3274.tint.z;
                                                                        }
                                                                        let _e3277 = tc;
                                                                        if (abs(_e3277.y) < 0.0001f) {
                                                                            let _e3283 = draw;
                                                                            tc.y = _e3283.tint.w;
                                                                        }
                                                                        let _e3286 = v_uv0_1;
                                                                        let _e3287 = tc;
                                                                        uv_c = (_e3286 * _e3287);
                                                                        let _e3291 = hex_global;
                                                                        if _e3291 {
                                                                            {
                                                                                let _e3292 = uv0_dx_quad;
                                                                                let _e3293 = tc;
                                                                                uv_c_dx = (_e3292 * _e3293);
                                                                                let _e3296 = uv0_dy_quad;
                                                                                let _e3297 = tc;
                                                                                uv_c_dy = (_e3296 * _e3297);
                                                                                let _e3300 = use_hex;
                                                                                if _e3300 {
                                                                                    {
                                                                                        loop {
                                                                                            {
                                                                                                loop {
                                                                                                    {
                                                                                                        let _e3304 = uv_c;
                                                                                                        let _e3307 = hex_tile_setup(_e3304, (&_bw_2));
                                                                                                        _hs = _e3307;
                                                                                                        let _e3308 = _hs;
                                                                                                        let _e3310 = _hs;
                                                                                                        let _e3312 = uv_c_dx;
                                                                                                        let _e3313 = hex_rot_v(_e3310.cs1_, _e3312);
                                                                                                        let _e3314 = _hs;
                                                                                                        let _e3316 = uv_c_dy;
                                                                                                        let _e3317 = hex_rot_v(_e3314.cs1_, _e3316);
                                                                                                        let _e3318 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3308.uv1_, _e3313, _e3317);
                                                                                                        _c1_2 = _e3318;
                                                                                                        let _e3320 = _hs;
                                                                                                        let _e3322 = _hs;
                                                                                                        let _e3324 = uv_c_dx;
                                                                                                        let _e3325 = hex_rot_v(_e3322.cs2_, _e3324);
                                                                                                        let _e3326 = _hs;
                                                                                                        let _e3328 = uv_c_dy;
                                                                                                        let _e3329 = hex_rot_v(_e3326.cs2_, _e3328);
                                                                                                        let _e3330 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3320.uv2_, _e3325, _e3329);
                                                                                                        _c2_2 = _e3330;
                                                                                                        let _e3332 = _hs;
                                                                                                        let _e3334 = _hs;
                                                                                                        let _e3336 = uv_c_dx;
                                                                                                        let _e3337 = hex_rot_v(_e3334.cs3_, _e3336);
                                                                                                        let _e3338 = _hs;
                                                                                                        let _e3340 = uv_c_dy;
                                                                                                        let _e3341 = hex_rot_v(_e3338.cs3_, _e3340);
                                                                                                        let _e3342 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3332.uv3_, _e3337, _e3341);
                                                                                                        _c3_2 = _e3342;
                                                                                                        let _e3344 = _c1_2;
                                                                                                        let _e3345 = _c2_2;
                                                                                                        let _e3346 = _c3_2;
                                                                                                        let _e3347 = _bw_2;
                                                                                                        let _e3348 = hex_tile_weights(_e3344, _e3345, _e3346, _e3347);
                                                                                                        _hw = _e3348;
                                                                                                        let _e3349 = _c1_2;
                                                                                                        let _e3350 = _hw;
                                                                                                        let _e3353 = _c2_2;
                                                                                                        let _e3354 = _hw;
                                                                                                        let _e3358 = _c3_2;
                                                                                                        let _e3359 = _hw;
                                                                                                        c_14 = (((_e3349 * _e3350.x) + (_e3353 * _e3354.y)) + (_e3358 * _e3359.z));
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
                                                                                        let _e3367 = hex_blend;
                                                                                        if (_e3367 < 0.999f) {
                                                                                            {
                                                                                                let _e3370 = uv_c;
                                                                                                let _e3371 = uv_c_dx;
                                                                                                let _e3372 = uv_c_dy;
                                                                                                let _e3373 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3370, _e3371, _e3372);
                                                                                                let _e3374 = c_14;
                                                                                                let _e3375 = hex_blend;
                                                                                                c_14 = mix(_e3373, _e3374, vec4(_e3375));
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                } else {
                                                                                    {
                                                                                        let _e3378 = uv_c;
                                                                                        let _e3379 = uv_c_dx;
                                                                                        let _e3380 = uv_c_dy;
                                                                                        let _e3381 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3378, _e3379, _e3380);
                                                                                        c_14 = _e3381;
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e3382 = uv_c;
                                                                                let _e3383 = textureSample(layer_c_tex, layer_c_smp, _e3382);
                                                                                c_14 = _e3383;
                                                                            }
                                                                        }
                                                                        let _e3384 = sp;
                                                                        let _e3386 = c_14;
                                                                        wc = clamp((_e3384.y * _e3386.w), 0f, 1f);
                                                                        let _e3393 = wc;
                                                                        layer_c_w = _e3393;
                                                                        let _e3394 = t_1;
                                                                        let _e3395 = c_14;
                                                                        let _e3396 = wc;
                                                                        t_1 = mix(_e3394, _e3395, vec4(_e3396));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3403 = eye_dist;
                                                                let _e3408 = flags;
                                                                let _e3413 = flags;
                                                                if (((!(kEnvProbe) && (!(kMobileFast) || (_e3403 < 50f))) && ((_e3408 & kFlagRoad) != 0u)) && ((_e3413 & kFlagRoadNoise) != 0u)) {
                                                                    {
                                                                        let _e3418 = v_uv0_1;
                                                                        let _e3421 = textureSample(splat_map_tex, splat_map_smp, (_e3418 * 0.5f));
                                                                        road_noise_luma = dot(_e3421.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                        let _e3428 = road_noise_luma;
                                                                        noise_edge = ((_e3428 - 0.5f) * 0.3f);
                                                                    }
                                                                }
                                                                let _e3433 = v_colour_1;
                                                                raw_b = clamp(_e3433.x, 0f, 1f);
                                                                let _e3441 = raw_b;
                                                                let _e3446 = raw_b;
                                                                edge_mask_b = (smoothstep(0f, 0.12f, _e3441) * (1f - smoothstep(0.88f, 1f, _e3446)));
                                                                let _e3451 = raw_b;
                                                                let _e3452 = noise_edge;
                                                                let _e3453 = edge_mask_b;
                                                                layer_b_w = clamp((_e3451 + (_e3452 * _e3453)), 0f, 1f);
                                                                let _e3459 = t_1;
                                                                let _e3460 = b_2;
                                                                let _e3461 = layer_b_w;
                                                                t_1 = mix(_e3459, _e3460, vec4(_e3461));
                                                                let _e3464 = flags;
                                                                let _e3468 = flags;
                                                                if (((_e3464 & kFlagRoad) != 0u) && ((_e3468 & kFlagLayerC) != 0u)) {
                                                                    {
                                                                        let _e3473 = draw;
                                                                        tc_1 = unpack2x16float(bitcast<u32>(_e3473.params.w));
                                                                        let _e3479 = tc_1;
                                                                        if (abs(_e3479.x) < 0.0001f) {
                                                                            let _e3485 = draw;
                                                                            tc_1.x = _e3485.tint.z;
                                                                        }
                                                                        let _e3488 = tc_1;
                                                                        if (abs(_e3488.y) < 0.0001f) {
                                                                            let _e3494 = draw;
                                                                            tc_1.y = _e3494.tint.w;
                                                                        }
                                                                        let _e3497 = v_uv0_1;
                                                                        let _e3498 = tc_1;
                                                                        let _e3500 = textureSample(layer_c_tex, layer_c_smp, (_e3497 * _e3498));
                                                                        c_15 = _e3500;
                                                                        let _e3502 = v_colour_1;
                                                                        raw_c = clamp(_e3502.y, 0f, 1f);
                                                                        let _e3510 = raw_c;
                                                                        let _e3515 = raw_c;
                                                                        edge_mask_c = (smoothstep(0f, 0.12f, _e3510) * (1f - smoothstep(0.88f, 1f, _e3515)));
                                                                        let _e3520 = raw_c;
                                                                        let _e3521 = noise_edge;
                                                                        let _e3522 = edge_mask_c;
                                                                        layer_c_w = clamp((_e3520 + (_e3521 * _e3522)), 0f, 1f);
                                                                        let _e3528 = t_1;
                                                                        let _e3529 = c_15;
                                                                        let _e3530 = layer_c_w;
                                                                        t_1 = mix(_e3528, _e3529, vec4(_e3530));
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3537 = flags;
                                                if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e3537 & kFlagRoad) != 0u)) {
                                                    {
                                                        let _e3542 = flags;
                                                        let _e3547 = eye_dist;
                                                        if (((_e3542 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e3547 < 50f))) {
                                                            {
                                                                let _e3552 = road_noise_luma;
                                                                if (_e3552 >= 0f) {
                                                                    let _e3555 = road_noise_luma;
                                                                    local_57 = _e3555;
                                                                } else {
                                                                    let _e3556 = v_uv0_1;
                                                                    let _e3559 = textureSample(splat_map_tex, splat_map_smp, (_e3556 * 0.5f));
                                                                    local_57 = dot(_e3559.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                }
                                                                let _e3567 = local_57;
                                                                rn_spec = _e3567;
                                                                let _e3569 = road_spec_mod;
                                                                let _e3572 = rn_spec;
                                                                road_spec_mod = (_e3569 * mix(0.88f, 1.12f, _e3572));
                                                            }
                                                        }
                                                        let _e3575 = flags;
                                                        let _e3580 = eye_dist;
                                                        if (((_e3575 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e3580 < 85f))) {
                                                            {
                                                                let _e3585 = v_uv1_1;
                                                                let _e3586 = textureSample(spec_map_tex, spec_map_smp, _e3585);
                                                                r_mod = _e3586.xyz;
                                                                let _e3589 = t_1;
                                                                let _e3591 = t_1;
                                                                let _e3597 = r_mod;
                                                                let _e3604 = (_e3591.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e3597), vec3(0.75f), vec3(1.22f)));
                                                                t_1.x = _e3604.x;
                                                                t_1.y = _e3604.y;
                                                                t_1.z = _e3604.z;
                                                                let _e3611 = road_spec_mod;
                                                                let _e3614 = r_mod;
                                                                road_spec_mod = (_e3611 * mix(0.86f, 1.14f, dot(_e3614, vec3(0.3333f))));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3620 = flags;
                                                if ((_e3620 & kFlagVertexLit) != 0u) {
                                                    {
                                                        let _e3624 = v_colour_1;
                                                        vc = max(_e3624.xyz, vec3(0f));
                                                        let _e3630 = t_1;
                                                        let _e3632 = t_1;
                                                        if kMobileFast {
                                                            let _e3634 = vc;
                                                            let _e3635 = vc;
                                                            local_58 = (_e3634 * _e3635);
                                                        } else {
                                                            let _e3637 = vc;
                                                            local_58 = pow(_e3637, vec3(2.2f));
                                                        }
                                                        let _e3642 = local_58;
                                                        let _e3643 = (_e3632.xyz * _e3642);
                                                        t_1.x = _e3643.x;
                                                        t_1.y = _e3643.y;
                                                        t_1.z = _e3643.z;
                                                    }
                                                }
                                            }
                                        } else {
                                            let _e3650 = flags;
                                            if ((_e3650 & kFlagVertexLit) != 0u) {
                                                {
                                                    let _e3654 = v_colour_1;
                                                    vc_1 = max(_e3654.xyz, vec3(0f));
                                                    if kMobileFast {
                                                        let _e3660 = vc_1;
                                                        let _e3661 = vc_1;
                                                        local_59 = (_e3660 * _e3661);
                                                    } else {
                                                        let _e3663 = vc_1;
                                                        local_59 = pow(_e3663, vec3(2.2f));
                                                    }
                                                    let _e3668 = local_59;
                                                    let _e3669 = draw;
                                                    let _e3672 = (_e3668 * _e3669.tint.xyz);
                                                    let _e3673 = v_colour_1;
                                                    t_1 = vec4<f32>(_e3672.x, _e3672.y, _e3672.z, _e3673.w);
                                                }
                                            } else {
                                                {
                                                    let _e3679 = draw;
                                                    let _e3681 = _e3679.tint.xyz;
                                                    t_1 = vec4<f32>(_e3681.x, _e3681.y, _e3681.z, 1f);
                                                }
                                            }
                                        }
                                        let _e3692 = blend_2;
                                        if (((kWorldPassMode == 3i) || (kWorldPassMode == 5i)) && (_e3692 == kAdditive)) {
                                            {
                                                let _e3695 = t_1;
                                                add_col = _e3695;
                                                let _e3697 = flags;
                                                let _e3701 = flags;
                                                let _e3706 = flags;
                                                if ((((_e3697 & kFlagTextured) != 0u) && ((_e3701 & kFlagVertexBlend) != 0u)) && ((_e3706 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e3711 = frame;
                                                        t_sec_1 = _e3711.env_basis_x.w;
                                                        let _e3715 = v_uv0_1;
                                                        let _e3716 = draw;
                                                        base_uv = (_e3715 * _e3716.tint.xy);
                                                        let _e3721 = base_uv;
                                                        let _e3723 = t_sec_1;
                                                        let _e3729 = textureSample(albedo_tex, albedo_smp, (_e3721 + vec2<f32>(0f, (-(_e3723) * 0.78f))));
                                                        f1_ = _e3729;
                                                        let _e3731 = base_uv;
                                                        let _e3737 = t_sec_1;
                                                        let _e3743 = textureSample(albedo_tex, albedo_smp, ((_e3731 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e3737) * 1.24f))));
                                                        f2_ = _e3743;
                                                        let _e3745 = f1_;
                                                        let _e3747 = f2_;
                                                        let _e3751 = mix(_e3745.xyz, _e3747.xyz, vec3(0.42f));
                                                        let _e3752 = f1_;
                                                        let _e3754 = f2_;
                                                        add_col = vec4<f32>(_e3751.x, _e3751.y, _e3751.z, clamp(max(_e3752.w, (_e3754.w * 0.85f)), 0f, 1f));
                                                        let _e3766 = v_uv0_1;
                                                        let _e3767 = draw;
                                                        let _e3772 = t_sec_1;
                                                        let _e3778 = textureSample(layer_b_tex, layer_b_smp, ((_e3766 * _e3767.tint.zw) + vec2<f32>(0f, (-(_e3772) * 0.45f))));
                                                        op = _e3778;
                                                        let _e3781 = add_col;
                                                        let _e3783 = op;
                                                        if (_e3783.w < 0.99f) {
                                                            let _e3787 = op;
                                                            local_60 = _e3787.w;
                                                        } else {
                                                            let _e3789 = op;
                                                            local_60 = dot(_e3789.xyz, vec3(0.3333f));
                                                        }
                                                        let _e3795 = local_60;
                                                        add_col.w = (_e3781.w * clamp(_e3795, 0f, 1f));
                                                        let _e3803 = up_10;
                                                        let _e3804 = sun_8;
                                                        sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e3803, _e3804));
                                                        let _e3808 = sky_col;
                                                        let _e3811 = sun_col;
                                                        let _e3813 = sun_above_a;
                                                        foam_lit = ((_e3808 * 0.78f) + (_e3811 * (0.48f * _e3813)));
                                                        let _e3818 = add_col;
                                                        let _e3820 = add_col;
                                                        let _e3822 = foam_lit;
                                                        let _e3828 = (_e3820.xyz * clamp(_e3822, vec3(0.04f), vec3(1.15f)));
                                                        add_col.x = _e3828.x;
                                                        add_col.y = _e3828.y;
                                                        add_col.z = _e3828.z;
                                                    }
                                                }
                                                let _e3835 = add_col;
                                                let _e3837 = add_col;
                                                let _e3840 = v_colour_1;
                                                let _e3843 = draw;
                                                let _e3847 = v_position_1;
                                                let _e3848 = up_10;
                                                let _e3849 = haze_transmittance(_e3847, _e3848);
                                                add_lin = ((((_e3835.xyz * _e3837.w) * _e3840.w) * _e3843.up.w) * _e3849);
                                                let _e3852 = add_lin;
                                                let _e3853 = out_rgb(_e3852);
                                                out_color = vec4<f32>(_e3853.x, _e3853.y, _e3853.z, 0f);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e3864 = blend_2;
                                                if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e3864 == kCoverage)) {
                                                    {
                                                        let _e3869 = have_early_cutout;
                                                        if ((kWorldPassMode == 2i) && _e3869) {
                                                            {
                                                                let _e3871 = early_a2c_alpha;
                                                                a2c_alpha = _e3871;
                                                            }
                                                        } else {
                                                            {
                                                                let _e3872 = t_1;
                                                                let _e3874 = fwidth(_e3872.w);
                                                                a_fw = clamp(max(_e3874, 0.0001f), 0.015f, 0.16f);
                                                                let _e3881 = t_1;
                                                                if (_e3881.w >= 0.85f) {
                                                                    local_61 = 1f;
                                                                } else {
                                                                    let _e3886 = t_1;
                                                                    let _e3890 = a_fw;
                                                                    local_61 = clamp((((_e3886.w - 0.42f) / _e3890) + 0.5f), 0f, 1f);
                                                                }
                                                                let _e3898 = local_61;
                                                                a2c_alpha = _e3898;
                                                                let _e3899 = flags;
                                                                let _e3903 = t_1;
                                                                let _e3908 = a2c_alpha;
                                                                if ((((_e3899 & kFlagAlphaTest) != 0u) && (_e3903.w < 0.42f)) || (_e3908 <= 0.004f)) {
                                                                    discard;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3912 = flags;
                                                if ((_e3912 & kFlagBillboard) != 0u) {
                                                    let _e3916 = t_1;
                                                    let _e3918 = t_1;
                                                    let _e3921 = v_colour_1;
                                                    let _e3930 = (_e3918.xyz * (1.85f * pow(max(_e3921.xyz, vec3(0f)), vec3(1.35f))));
                                                    t_1.x = _e3930.x;
                                                    t_1.y = _e3930.y;
                                                    t_1.z = _e3930.z;
                                                }
                                                let _e3937 = n_geom;
                                                n_16 = _e3937;
                                                let _e3944 = flags;
                                                let _e3949 = flags;
                                                let _e3954 = flags;
                                                let _e3962 = flags;
                                                if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e3944 & kFlagNormalMap) != 0u)) && ((_e3949 & kFlagBillboard) == 0u)) && ((_e3954 & 12u) != 0u)) && ((_e3962 & kFlagRoadModulate) == 0u)) {
                                                    {
                                                        let _e3967 = flags;
                                                        let _e3974 = flags;
                                                        explicit_norm_b = (((_e3967 & 1081344u) == 0u) && ((_e3974 & kFlagWaterNormalB) != 0u));
                                                        let _e3980 = explicit_norm_b;
                                                        if _e3980 {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        } else {
                                                            let _e3982 = flags;
                                                            if ((_e3982 & kFlagSpecMap) != 0u) {
                                                                {
                                                                    let _e3989 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                                    sp_avg = _e3989;
                                                                    let _e3991 = sp_avg;
                                                                    let _e3995 = sp_avg;
                                                                    let _e4000 = sp_avg;
                                                                    let _e4008 = sp_avg;
                                                                    if ((((_e3991.z < 0.001f) && (_e3995.w > 0.995f)) && (abs((_e4000.x - 0.5f)) < 0.2f)) && (abs((_e4008.y - 0.5f)) < 0.2f)) {
                                                                        {
                                                                            spec_slot_is_norm_b = true;
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4018 = flags;
                                                let _e4023 = flags;
                                                let _e4028 = draw;
                                                if (((!(kEnvProbe) && ((_e4018 & kFlagNormalMap) != 0u)) && ((_e4023 & kFlagBillboard) == 0u)) && (_e4028.params.z < 0.5f)) {
                                                    {
                                                        if kMobileFast {
                                                            let _e4034 = flags;
                                                            if ((_e4034 & kFlagRoad) != 0u) {
                                                                local_62 = 24f;
                                                            } else {
                                                                local_62 = 22f;
                                                            }
                                                            let _e4041 = local_62;
                                                            local_64 = _e4041;
                                                        } else {
                                                            let _e4042 = flags;
                                                            if ((_e4042 & kFlagRoad) != 0u) {
                                                                local_63 = 95f;
                                                            } else {
                                                                local_63 = 75f;
                                                            }
                                                            let _e4049 = local_63;
                                                            local_64 = _e4049;
                                                        }
                                                        let _e4051 = local_64;
                                                        nm_near = _e4051;
                                                        if kMobileFast {
                                                            let _e4053 = flags;
                                                            if ((_e4053 & kFlagRoad) != 0u) {
                                                                local_65 = 44f;
                                                            } else {
                                                                local_65 = 40f;
                                                            }
                                                            let _e4060 = local_65;
                                                            local_67 = _e4060;
                                                        } else {
                                                            let _e4061 = flags;
                                                            if ((_e4061 & kFlagRoad) != 0u) {
                                                                local_66 = 165f;
                                                            } else {
                                                                local_66 = 130f;
                                                            }
                                                            let _e4068 = local_66;
                                                            local_67 = _e4068;
                                                        }
                                                        let _e4070 = local_67;
                                                        nm_far = _e4070;
                                                        let _e4073 = nm_near;
                                                        let _e4074 = nm_far;
                                                        let _e4075 = eye_dist;
                                                        fade_nm = (1f - smoothstep(_e4073, _e4074, _e4075));
                                                        let _e4079 = fade_nm;
                                                        if (_e4079 > 0.001f) {
                                                            {
                                                                let _e4087 = frame;
                                                                hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e4087.shadow_bias.z > 0.5f));
                                                                let _e4094 = v_uv0_1;
                                                                let _e4095 = draw;
                                                                nm_uv = (_e4094 * _e4095.tint.xy);
                                                                let _e4100 = dp1_quad;
                                                                nm_dp1_ = _e4100;
                                                                let _e4102 = dp2_quad;
                                                                nm_dp2_ = _e4102;
                                                                let _e4104 = uv0_dx_quad;
                                                                let _e4105 = draw;
                                                                nm_dx = (_e4104 * _e4105.tint.xy);
                                                                let _e4110 = uv0_dy_quad;
                                                                let _e4111 = draw;
                                                                nm_dy = (_e4110 * _e4111.tint.xy);
                                                                let _e4117 = hex_global_nm;
                                                                if _e4117 {
                                                                    {
                                                                        let _e4118 = use_hex;
                                                                        if _e4118 {
                                                                            {
                                                                                loop {
                                                                                    {
                                                                                        let _e4119 = hex_a;
                                                                                        let _e4121 = hex_a;
                                                                                        let _e4123 = hex_a;
                                                                                        let _e4125 = nm_dx;
                                                                                        let _e4126 = hex_rot_v(_e4123.cs1_, _e4125);
                                                                                        let _e4127 = hex_a;
                                                                                        let _e4129 = nm_dy;
                                                                                        let _e4130 = hex_rot_v(_e4127.cs1_, _e4129);
                                                                                        let _e4131 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4121.uv1_, _e4126, _e4130);
                                                                                        let _e4138 = hex_rot_t(_e4119.cs1_, ((_e4131.xy * 2f) - vec2(1f)));
                                                                                        _n1_ = _e4138;
                                                                                        let _e4140 = hex_a;
                                                                                        let _e4142 = hex_a;
                                                                                        let _e4144 = hex_a;
                                                                                        let _e4146 = nm_dx;
                                                                                        let _e4147 = hex_rot_v(_e4144.cs2_, _e4146);
                                                                                        let _e4148 = hex_a;
                                                                                        let _e4150 = nm_dy;
                                                                                        let _e4151 = hex_rot_v(_e4148.cs2_, _e4150);
                                                                                        let _e4152 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4142.uv2_, _e4147, _e4151);
                                                                                        let _e4159 = hex_rot_t(_e4140.cs2_, ((_e4152.xy * 2f) - vec2(1f)));
                                                                                        _n2_ = _e4159;
                                                                                        let _e4161 = hex_a;
                                                                                        let _e4163 = hex_a;
                                                                                        let _e4165 = hex_a;
                                                                                        let _e4167 = nm_dx;
                                                                                        let _e4168 = hex_rot_v(_e4165.cs3_, _e4167);
                                                                                        let _e4169 = hex_a;
                                                                                        let _e4171 = nm_dy;
                                                                                        let _e4172 = hex_rot_v(_e4169.cs3_, _e4171);
                                                                                        let _e4173 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4163.uv3_, _e4168, _e4172);
                                                                                        let _e4180 = hex_rot_t(_e4161.cs3_, ((_e4173.xy * 2f) - vec2(1f)));
                                                                                        _n3_ = _e4180;
                                                                                        let _e4182 = _n1_;
                                                                                        let _e4183 = hex_w_a;
                                                                                        let _e4186 = _n2_;
                                                                                        let _e4187 = hex_w_a;
                                                                                        let _e4191 = _n3_;
                                                                                        let _e4192 = hex_w_a;
                                                                                        nm_dxy = (((_e4182 * _e4183.x) + (_e4186 * _e4187.y)) + (_e4191 * _e4192.z));
                                                                                    }
                                                                                    if true {
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                let _e4198 = hex_blend;
                                                                                if (_e4198 < 0.999f) {
                                                                                    {
                                                                                        let _e4201 = nm_uv;
                                                                                        let _e4202 = nm_dx;
                                                                                        let _e4203 = nm_dy;
                                                                                        let _e4204 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4201, _e4202, _e4203);
                                                                                        let _e4211 = nm_dxy;
                                                                                        let _e4212 = hex_blend;
                                                                                        nm_dxy = mix(((_e4204.xy * 2f) - vec2(1f)), _e4211, vec2(_e4212));
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e4215 = nm_uv;
                                                                                let _e4216 = nm_dx;
                                                                                let _e4217 = nm_dy;
                                                                                let _e4218 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4215, _e4216, _e4217);
                                                                                nm_dxy = ((_e4218.xy * 2f) - vec2(1f));
                                                                            }
                                                                        }
                                                                    }
                                                                } else {
                                                                    {
                                                                        let _e4225 = nm_uv;
                                                                        let _e4226 = nm_dx;
                                                                        let _e4227 = nm_dy;
                                                                        let _e4228 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4225, _e4226, _e4227);
                                                                        nm_dxy = ((_e4228.xy * 2f) - vec2(1f));
                                                                    }
                                                                }
                                                                let _e4235 = n_geom;
                                                                let _e4236 = nm_dp1_;
                                                                let _e4237 = nm_dp2_;
                                                                let _e4238 = nm_dx;
                                                                let _e4239 = nm_dy;
                                                                let _e4240 = nm_dxy;
                                                                let _e4241 = perturb_normal_dxy_dp_duv(_e4235, _e4236, _e4237, _e4238, _e4239, _e4240);
                                                                np = _e4241;
                                                                let _e4245 = spec_slot_is_norm_b;
                                                                let _e4246 = layer_b_w;
                                                                if (_e4245 && (_e4246 > 0.01f)) {
                                                                    {
                                                                        let _e4250 = uv0_dx_quad;
                                                                        let _e4251 = draw;
                                                                        sb_dx = (_e4250 * _e4251.tint.zw);
                                                                        let _e4256 = uv0_dy_quad;
                                                                        let _e4257 = draw;
                                                                        sb_dy = (_e4256 * _e4257.tint.zw);
                                                                        let _e4263 = hex_global_nm;
                                                                        let _e4264 = use_hex;
                                                                        if (_e4263 && _e4264) {
                                                                            {
                                                                                loop {
                                                                                    {
                                                                                        let _e4266 = hex_b;
                                                                                        let _e4268 = hex_b;
                                                                                        let _e4270 = hex_b;
                                                                                        let _e4272 = sb_dx;
                                                                                        let _e4273 = hex_rot_v(_e4270.cs1_, _e4272);
                                                                                        let _e4274 = hex_b;
                                                                                        let _e4276 = sb_dy;
                                                                                        let _e4277 = hex_rot_v(_e4274.cs1_, _e4276);
                                                                                        let _e4278 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4268.uv1_, _e4273, _e4277);
                                                                                        let _e4285 = hex_rot_t(_e4266.cs1_, ((_e4278.xy * 2f) - vec2(1f)));
                                                                                        _n1_1 = _e4285;
                                                                                        let _e4287 = hex_b;
                                                                                        let _e4289 = hex_b;
                                                                                        let _e4291 = hex_b;
                                                                                        let _e4293 = sb_dx;
                                                                                        let _e4294 = hex_rot_v(_e4291.cs2_, _e4293);
                                                                                        let _e4295 = hex_b;
                                                                                        let _e4297 = sb_dy;
                                                                                        let _e4298 = hex_rot_v(_e4295.cs2_, _e4297);
                                                                                        let _e4299 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4289.uv2_, _e4294, _e4298);
                                                                                        let _e4306 = hex_rot_t(_e4287.cs2_, ((_e4299.xy * 2f) - vec2(1f)));
                                                                                        _n2_1 = _e4306;
                                                                                        let _e4308 = hex_b;
                                                                                        let _e4310 = hex_b;
                                                                                        let _e4312 = hex_b;
                                                                                        let _e4314 = sb_dx;
                                                                                        let _e4315 = hex_rot_v(_e4312.cs3_, _e4314);
                                                                                        let _e4316 = hex_b;
                                                                                        let _e4318 = sb_dy;
                                                                                        let _e4319 = hex_rot_v(_e4316.cs3_, _e4318);
                                                                                        let _e4320 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4310.uv3_, _e4315, _e4319);
                                                                                        let _e4327 = hex_rot_t(_e4308.cs3_, ((_e4320.xy * 2f) - vec2(1f)));
                                                                                        _n3_1 = _e4327;
                                                                                        let _e4329 = _n1_1;
                                                                                        let _e4330 = hex_w_b;
                                                                                        let _e4333 = _n2_1;
                                                                                        let _e4334 = hex_w_b;
                                                                                        let _e4338 = _n3_1;
                                                                                        let _e4339 = hex_w_b;
                                                                                        nm_b_dxy = (((_e4329 * _e4330.x) + (_e4333 * _e4334.y)) + (_e4338 * _e4339.z));
                                                                                    }
                                                                                    if true {
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                let _e4345 = hex_blend;
                                                                                if (_e4345 < 0.999f) {
                                                                                    {
                                                                                        let _e4348 = uv_b_saved;
                                                                                        let _e4349 = sb_dx;
                                                                                        let _e4350 = sb_dy;
                                                                                        let _e4351 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4348, _e4349, _e4350);
                                                                                        let _e4358 = nm_b_dxy;
                                                                                        let _e4359 = hex_blend;
                                                                                        nm_b_dxy = mix(((_e4351.xy * 2f) - vec2(1f)), _e4358, vec2(_e4359));
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e4362 = uv_b_saved;
                                                                                let _e4363 = sb_dx;
                                                                                let _e4364 = sb_dy;
                                                                                let _e4365 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4362, _e4363, _e4364);
                                                                                nm_b_dxy = ((_e4365.xy * 2f) - vec2(1f));
                                                                            }
                                                                        }
                                                                        let _e4372 = n_geom;
                                                                        let _e4373 = dp1_quad;
                                                                        let _e4374 = dp2_quad;
                                                                        let _e4375 = sb_dx;
                                                                        let _e4376 = sb_dy;
                                                                        let _e4377 = nm_b_dxy;
                                                                        let _e4378 = perturb_normal_dxy_dp_duv(_e4372, _e4373, _e4374, _e4375, _e4376, _e4377);
                                                                        np_b = _e4378;
                                                                        let _e4380 = np;
                                                                        np_h0_ = _e4380;
                                                                        let _e4382 = np_b;
                                                                        np_h1_ = _e4382;
                                                                        let _e4384 = np_h0_;
                                                                        let _e4385 = np_h1_;
                                                                        let _e4386 = layer_b_w;
                                                                        np_m = mix(_e4384, _e4385, vec3(_e4386));
                                                                        let _e4390 = np_m;
                                                                        let _e4391 = np_m;
                                                                        np_l2_ = dot(_e4390, _e4391);
                                                                        let _e4394 = np_l2_;
                                                                        if (_e4394 > 0.000001f) {
                                                                            let _e4397 = np_m;
                                                                            let _e4398 = np_l2_;
                                                                            local_68 = vec3<f32>((_e4397 * inverseSqrt(_e4398)));
                                                                        } else {
                                                                            let _e4402 = n_geom;
                                                                            local_68 = _e4402;
                                                                        }
                                                                        let _e4404 = local_68;
                                                                        np = _e4404;
                                                                    }
                                                                }
                                                                let _e4405 = spec_slot_is_norm_b;
                                                                let _e4407 = flags;
                                                                let _e4412 = layer_b_w;
                                                                let _e4415 = layer_c_w;
                                                                if ((!(_e4405) && ((_e4407 & kFlagRoad) != 0u)) && ((_e4412 > 0.01f) || (_e4415 > 0.01f))) {
                                                                    {
                                                                        let _e4420 = nm_strength;
                                                                        let _e4423 = layer_b_w;
                                                                        let _e4427 = layer_c_w;
                                                                        nm_strength = (_e4420 * (mix(1f, 0.58f, _e4423) * mix(1f, 0.45f, _e4427)));
                                                                    }
                                                                }
                                                                let _e4431 = n_geom;
                                                                n_h0_ = _e4431;
                                                                let _e4433 = np;
                                                                n_h1_ = _e4433;
                                                                let _e4435 = n_h0_;
                                                                let _e4436 = n_h1_;
                                                                let _e4437 = fade_nm;
                                                                let _e4438 = nm_strength;
                                                                n_m = mix(_e4435, _e4436, vec3((_e4437 * _e4438)));
                                                                let _e4443 = n_m;
                                                                let _e4444 = n_m;
                                                                n_l2_ = dot(_e4443, _e4444);
                                                                let _e4447 = n_l2_;
                                                                if (_e4447 > 0.000001f) {
                                                                    let _e4450 = n_m;
                                                                    let _e4451 = n_l2_;
                                                                    local_69 = vec3<f32>((_e4450 * inverseSqrt(_e4451)));
                                                                } else {
                                                                    let _e4455 = n_geom;
                                                                    local_69 = _e4455;
                                                                }
                                                                let _e4457 = local_69;
                                                                n_16 = _e4457;
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4461 = flags;
                                                let _e4466 = spec_slot_is_norm_b;
                                                let _e4469 = flags;
                                                let _e4474 = flags;
                                                let _e4482 = flags;
                                                has_real_spec = ((((!(kEnvProbe) && ((_e4461 & kFlagSpecMap) != 0u)) && !(_e4466)) && ((_e4469 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e4474 & 12u) != 0u)) && ((_e4482 & kFlagNormalMap) != 0u))));
                                                let _e4490 = has_real_spec;
                                                if _e4490 {
                                                    {
                                                        let _e4491 = v_uv0_1;
                                                        let _e4492 = draw;
                                                        sp_uv = (_e4491 * _e4492.tint.xy);
                                                        let _e4497 = uv0_dx_quad;
                                                        let _e4498 = draw;
                                                        sp_dx = (_e4497 * _e4498.tint.xy);
                                                        let _e4503 = uv0_dy_quad;
                                                        let _e4504 = draw;
                                                        sp_dy = (_e4503 * _e4504.tint.xy);
                                                        let _e4512 = frame;
                                                        let _e4518 = use_hex;
                                                        if (((kEnableHexTiling && !(kMobileFast)) && (_e4512.shadow_bias.z > 0.5f)) && _e4518) {
                                                            {
                                                                loop {
                                                                    {
                                                                        let _e4520 = hex_a;
                                                                        let _e4522 = hex_a;
                                                                        let _e4524 = sp_dx;
                                                                        let _e4525 = hex_rot_v(_e4522.cs1_, _e4524);
                                                                        let _e4526 = hex_a;
                                                                        let _e4528 = sp_dy;
                                                                        let _e4529 = hex_rot_v(_e4526.cs1_, _e4528);
                                                                        let _e4530 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4520.uv1_, _e4525, _e4529);
                                                                        _s1_ = _e4530;
                                                                        let _e4532 = hex_a;
                                                                        let _e4534 = hex_a;
                                                                        let _e4536 = sp_dx;
                                                                        let _e4537 = hex_rot_v(_e4534.cs2_, _e4536);
                                                                        let _e4538 = hex_a;
                                                                        let _e4540 = sp_dy;
                                                                        let _e4541 = hex_rot_v(_e4538.cs2_, _e4540);
                                                                        let _e4542 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4532.uv2_, _e4537, _e4541);
                                                                        _s2_ = _e4542;
                                                                        let _e4544 = hex_a;
                                                                        let _e4546 = hex_a;
                                                                        let _e4548 = sp_dx;
                                                                        let _e4549 = hex_rot_v(_e4546.cs3_, _e4548);
                                                                        let _e4550 = hex_a;
                                                                        let _e4552 = sp_dy;
                                                                        let _e4553 = hex_rot_v(_e4550.cs3_, _e4552);
                                                                        let _e4554 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4544.uv3_, _e4549, _e4553);
                                                                        _s3_ = _e4554;
                                                                        let _e4556 = _s1_;
                                                                        let _e4557 = hex_w_a;
                                                                        let _e4560 = _s2_;
                                                                        let _e4561 = hex_w_a;
                                                                        let _e4565 = _s3_;
                                                                        let _e4566 = hex_w_a;
                                                                        sp_sample = (((_e4556 * _e4557.x) + (_e4560 * _e4561.y)) + (_e4565 * _e4566.z));
                                                                    }
                                                                    if true {
                                                                        break;
                                                                    }
                                                                }
                                                                let _e4572 = hex_blend;
                                                                if (_e4572 < 0.999f) {
                                                                    {
                                                                        let _e4575 = sp_uv;
                                                                        let _e4576 = sp_dx;
                                                                        let _e4577 = sp_dy;
                                                                        let _e4578 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4575, _e4576, _e4577);
                                                                        let _e4579 = sp_sample;
                                                                        let _e4580 = hex_blend;
                                                                        sp_sample = mix(_e4578, _e4579, vec4(_e4580));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e4583 = sp_uv;
                                                                let _e4584 = sp_dx;
                                                                let _e4585 = sp_dy;
                                                                let _e4586 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4583, _e4584, _e4585);
                                                                sp_sample = _e4586;
                                                            }
                                                        }
                                                        let _e4587 = sp_sample;
                                                        spec_mask = dot(_e4587.xyz, vec3(0.3333f));
                                                    }
                                                }
                                                let _e4598 = flags;
                                                if ((_e4598 & 1097776u) == 0u) {
                                                    {
                                                        let _e4611 = draw;
                                                        lmp = unpack2x16float(bitcast<u32>(_e4611.params.w));
                                                        let _e4617 = lmp;
                                                        let _e4622 = lmp;
                                                        if ((_e4617.y < -0.01f) && (_e4622.y >= -4.5f)) {
                                                            {
                                                                let _e4628 = lmp;
                                                                refl_strength = -(_e4628.y);
                                                                let _e4631 = flags;
                                                                let _e4635 = lmp;
                                                                let _e4640 = lmp;
                                                                if ((((_e4631 & kFlagLightMap) != 0u) && (_e4635.x > 0.01f)) && (_e4640.x <= 6f)) {
                                                                    let _e4645 = lmp;
                                                                    lm_scale = _e4645.x;
                                                                }
                                                            }
                                                        } else {
                                                            let _e4647 = flags;
                                                            let _e4651 = lmp;
                                                            let _e4656 = lmp;
                                                            if ((((_e4647 & kFlagLightMap) != 0u) && (_e4651.x > 0.01f)) && (_e4656.x <= 6f)) {
                                                                {
                                                                    let _e4661 = lmp;
                                                                    lm_scale = _e4661.x;
                                                                    let _e4663 = lmp;
                                                                    let _e4667 = lmp;
                                                                    if ((_e4663.y >= 0f) && (_e4667.y <= 0.5f)) {
                                                                        let _e4672 = lmp;
                                                                        ao_floor = _e4672.y;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4676 = flags;
                                                let _e4680 = flags;
                                                if (((_e4676 & kFlagAoMap) != 0u) && ((_e4680 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e4685 = ao_floor;
                                                        let _e4687 = ao_floor;
                                                        let _e4689 = v_uv2_1;
                                                        let _e4690 = textureSample(ao_map_tex, ao_map_smp, _e4689);
                                                        ao = (_e4685 + ((1f - _e4687) * _e4690.y));
                                                    }
                                                }
                                                let _e4694 = n_16;
                                                let _e4695 = sun_8;
                                                ndl = max(dot(_e4694, _e4695), 0f);
                                                let _e4702 = flags;
                                                is_bb_shadow = ((_e4702 & kFlagBillboard) != 0u);
                                                let _e4707 = is_bb_shadow;
                                                let _e4708 = flags;
                                                is_fol_soft = (_e4707 || ((_e4708 & 393216u) == 393216u));
                                                let _e4719 = shadow_scale;
                                                let _e4722 = is_bb_shadow;
                                                let _e4723 = ndl;
                                                let _e4730 = eye_dist;
                                                if (((_e4719 > 0.001f) && (_e4722 || (_e4723 > 0f))) && ((!(kMobileFast) || kThreeCascades) || (_e4730 < 420f))) {
                                                    {
                                                        let _e4735 = v_position_1;
                                                        let _e4736 = is_bb_shadow;
                                                        if _e4736 {
                                                            let _e4737 = up_10;
                                                            local_70 = _e4737;
                                                        } else {
                                                            let _e4738 = n_geom;
                                                            local_70 = _e4738;
                                                        }
                                                        let _e4740 = local_70;
                                                        let _e4741 = is_bb_shadow;
                                                        let _e4743 = blend_2;
                                                        let _e4748 = blend_2;
                                                        let _e4751 = is_bb_shadow;
                                                        let _e4753 = eye_dist;
                                                        let _e4758 = sun_shadow(_e4735, _e4740, (!(_e4741) && (_e4743 != kCoverage)), ((((kWorldPassMode == 2i) || (_e4748 == kCoverage)) || _e4751) || (kMobileFast && (_e4753 > 24f))));
                                                        s_val = _e4758;
                                                        let _e4760 = is_fol_soft;
                                                        if _e4760 {
                                                            let _e4763 = s_val;
                                                            local_71 = mix(0.38f, 1f, _e4763);
                                                        } else {
                                                            let _e4765 = s_val;
                                                            local_71 = _e4765;
                                                        }
                                                        let _e4767 = local_71;
                                                        raw_shade = _e4767;
                                                    }
                                                }
                                                let _e4769 = raw_shade;
                                                let _e4770 = shadow_scale;
                                                shade = mix(1f, _e4769, _e4770);
                                                let _e4773 = frame;
                                                if (_e4773.sun_color.w >= 0f) {
                                                    let _e4778 = frame;
                                                    local_72 = max(_e4778.car_light_top.w, 0.01f);
                                                } else {
                                                    local_72 = 1f;
                                                }
                                                let _e4785 = local_72;
                                                ibl_amb = _e4785;
                                                let _e4787 = flags;
                                                let _e4796 = flags;
                                                is_prop_pix = (((_e4787 & 896u) != 0u) && ((_e4796 & kFlagBillboard) == 0u));
                                                let _e4802 = frame;
                                                if (_e4802.ground_color.w >= -0.5f) {
                                                    local_73 = 1f;
                                                } else {
                                                    local_73 = 0f;
                                                }
                                                let _e4811 = local_73;
                                                let _e4815 = up_10;
                                                let _e4816 = sun_8;
                                                let _e4821 = frame;
                                                day_bounce = ((_e4811 * smoothstep(-0.02f, 0.18f, dot(_e4815, _e4816))) * (1f - clamp(_e4821.sky_color.w, 0f, 1f)));
                                                let _e4830 = is_prop_pix;
                                                if _e4830 {
                                                    let _e4832 = sky_col;
                                                    let _e4835 = gnd_col;
                                                    local_74 = ((0.7f * _e4832) + (0.3f * _e4835));
                                                } else {
                                                    let _e4838 = gnd_col;
                                                    let _e4839 = sky_col;
                                                    let _e4842 = n_16;
                                                    let _e4843 = up_10;
                                                    local_74 = mix(_e4838, _e4839, vec3((0.5f + (0.5f * dot(_e4842, _e4843)))));
                                                }
                                                let _e4850 = local_74;
                                                let _e4852 = is_prop_pix;
                                                if _e4852 {
                                                    local_75 = 1.24f;
                                                } else {
                                                    local_75 = 1.14f;
                                                }
                                                let _e4856 = local_75;
                                                let _e4857 = day_bounce;
                                                hemi_amb = (_e4850 * mix(1f, _e4856, _e4857));
                                                let _e4861 = draw;
                                                let _e4864 = draw;
                                                emissive_force = clamp(((_e4861.params.z - floor((_e4864.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                                let _e4877 = flags;
                                                has_lm = ((_e4877 & kFlagLightMap) != 0u);
                                                let _e4882 = flags;
                                                has_em = ((_e4882 & kFlagEmissiveMap) != 0u);
                                                let _e4890 = has_lm;
                                                if _e4890 {
                                                    {
                                                        let _e4891 = frame;
                                                        let _e4894 = emissive_force;
                                                        lm_gain = max(_e4891.sky_color.w, _e4894);
                                                        let _e4897 = lm_gain;
                                                        if (_e4897 > 0.002f) {
                                                            {
                                                                let _e4900 = v_uv2_1;
                                                                let _e4901 = sample_light_map_clamp(_e4900);
                                                                let _e4903 = lm_gain;
                                                                let _e4904 = lm_scale;
                                                                lm_irrad = (_e4901.xyz * (_e4903 * _e4904));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4907 = blend_2;
                                                let _e4909 = flags;
                                                let _e4919 = flags;
                                                is_terrain_or_road = (((_e4907 == kOpaque) && ((_e4909 & 1048588u) != 0u)) && ((_e4919 & 229424u) == 0u));
                                                let _e4934 = is_terrain_or_road;
                                                let _e4935 = v_colour_1;
                                                if (_e4934 && (_e4935.w < 0.995f)) {
                                                    let _e4940 = v_colour_1;
                                                    let _e4942 = v_colour_1;
                                                    local_76 = (_e4940.w * _e4942.w);
                                                } else {
                                                    local_76 = 1f;
                                                }
                                                let _e4947 = local_76;
                                                vcol_a_dark = _e4947;
                                                let _e4949 = t_1;
                                                let _e4951 = vcol_a_dark;
                                                albedo_shaded = (_e4949.xyz * _e4951);
                                                let _e4954 = is_prop_pix;
                                                let _e4956 = is_fol_soft;
                                                let _e4959 = shadow_scale;
                                                if ((!(_e4954) && !(_e4956)) && (_e4959 > 0.001f)) {
                                                    let _e4964 = shade;
                                                    let _e4966 = shadow_scale;
                                                    let _e4968 = shadow_ambient_tint(((1f - _e4964) * _e4966));
                                                    let _e4971 = shade;
                                                    local_77 = (_e4968 * mix(0.86f, 1f, _e4971));
                                                } else {
                                                    local_77 = vec3(1f);
                                                }
                                                let _e4977 = local_77;
                                                sh_amb_mod = _e4977;
                                                let _e4979 = sun_col;
                                                let _e4982 = day_bounce;
                                                let _e4985 = ndl;
                                                let _e4987 = shade;
                                                let _e4989 = hemi_amb;
                                                let _e4990 = sh_amb_mod;
                                                let _e4993 = ao;
                                                let _e4995 = lm_irrad;
                                                light = ((((((_e4979 * mix(1f, 1.36f, _e4982)) * _e4985) * _e4987) + (_e4989 * _e4990)) * _e4993) + _e4995);
                                                let _e4998 = albedo_shaded;
                                                let _e4999 = light;
                                                let _e5001 = draw;
                                                colour_4 = ((_e4998 * _e4999) * _e5001.up.w);
                                                let _e5006 = flags;
                                                is_tree_foliage = ((_e5006 & 393216u) == 393216u);
                                                let _e5016 = flags;
                                                let _e5023 = is_tree_foliage;
                                                is_foliage_sss = (((_e5016 & 262176u) != 0u) || _e5023);
                                                let _e5026 = is_foliage_sss;
                                                if _e5026 {
                                                    {
                                                        let _e5027 = up_10;
                                                        let _e5028 = sun_8;
                                                        sun_elev_fol = clamp(dot(_e5027, _e5028), 0f, 1f);
                                                        let _e5036 = sun_elev_fol;
                                                        sss_vis = smoothstep(0.02f, 0.22f, _e5036);
                                                        let _e5039 = sss_vis;
                                                        if (_e5039 > 0.001f) {
                                                            {
                                                                let _e5042 = view;
                                                                let _e5043 = sun_8;
                                                                bs_d = clamp(dot(_e5042, -(_e5043)), 0f, 1f);
                                                                let _e5050 = bs_d;
                                                                back_scatter = pow(_e5050, 1.8f);
                                                                let _e5054 = n_16;
                                                                let _e5056 = sun_8;
                                                                rim_wrap = clamp(((dot(-(_e5054), _e5056) * 0.5f) + 0.5f), 0f, 1f);
                                                                let _e5066 = flags;
                                                                if ((_e5066 & kFlagBillboard) != 0u) {
                                                                    local_78 = 0.92f;
                                                                } else {
                                                                    local_78 = 1.02f;
                                                                }
                                                                let _e5073 = local_78;
                                                                let _e5074 = sss_vis;
                                                                sss_gain = (_e5073 * _e5074);
                                                                let _e5077 = t_1;
                                                                let _e5084 = sun_col;
                                                                let _e5086 = back_scatter;
                                                                let _e5089 = rim_wrap;
                                                                let _e5096 = shade;
                                                                let _e5099 = sss_gain;
                                                                let _e5101 = ao;
                                                                fol_sss = ((((((_e5077.xyz * vec3<f32>(1.28f, 1.1f, 0.76f)) * _e5084) * ((_e5086 * 0.58f) + (_e5089 * 0.42f))) * mix(0.6f, 1f, _e5096)) * _e5099) * _e5101);
                                                                let _e5104 = colour_4;
                                                                let _e5105 = fol_sss;
                                                                let _e5106 = draw;
                                                                colour_4 = (_e5104 + (_e5105 * _e5106.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e5119 = flags;
                                                let _e5124 = flags;
                                                is_road_pix = (((kWorldPassMode != 2i) && ((_e5119 & kFlagRoad) != 0u)) && ((_e5124 & kFlagBillboard) == 0u));
                                                let _e5130 = is_road_pix;
                                                if _e5130 {
                                                    {
                                                        let _e5132 = t_1;
                                                        inv_b = (1f / max(_e5132.z, 0.02f));
                                                        let _e5138 = t_1;
                                                        let _e5140 = inv_b;
                                                        rb_ratio = (_e5138.x * _e5140);
                                                        let _e5143 = t_1;
                                                        let _e5145 = inv_b;
                                                        gb_ratio = (_e5143.y * _e5145);
                                                        let _e5148 = t_1;
                                                        let _e5150 = t_1;
                                                        rg_ratio = (_e5148.x / max(_e5150.y, 0.02f));
                                                        let _e5158 = rb_ratio;
                                                        let _e5162 = gb_ratio;
                                                        let _e5168 = rg_ratio;
                                                        ochre_mask = ((smoothstep(1.3f, 1.85f, _e5158) * smoothstep(1.1f, 1.42f, _e5162)) * (1f - smoothstep(1.75f, 2.35f, _e5168)));
                                                        let _e5173 = has_real_spec;
                                                        if _e5173 {
                                                            let _e5174 = ochre_mask;
                                                            local_79 = (_e5174 * 0.78f);
                                                        } else {
                                                            let _e5177 = ochre_mask;
                                                            local_79 = _e5177;
                                                        }
                                                        let _e5179 = local_79;
                                                        dirt_road = _e5179;
                                                        let _e5183 = dirt_road;
                                                        road_asphalt_w = (1f - (0.86f * _e5183));
                                                        let _e5189 = layer_b_w;
                                                        let _e5193 = layer_c_w;
                                                        let _e5196 = road_asphalt_w;
                                                        road_layer_spec = ((mix(1f, 0.4f, _e5189) * mix(1f, 0.26f, _e5193)) * _e5196);
                                                        let _e5200 = layer_b_w;
                                                        let _e5204 = layer_c_w;
                                                        let _e5209 = dirt_road;
                                                        road_layer_gloss = ((mix(1f, 0.34f, _e5200) * mix(1f, 0.22f, _e5204)) * mix(1f, 0.25f, _e5209));
                                                        if kEnableSsr {
                                                            let _e5214 = spec_mask;
                                                            let _e5217 = road_spec_mod;
                                                            let _e5219 = road_layer_spec;
                                                            surf_gloss = clamp((((0.18f + (0.24f * _e5214)) * _e5217) * _e5219), 0.02f, 0.44f);
                                                        }
                                                        let _e5227 = up_10;
                                                        let _e5228 = sun_8;
                                                        let _e5232 = frame;
                                                        road_day = (smoothstep(-0.04f, 0.16f, dot(_e5227, _e5228)) * (1f - clamp(_e5232.sky_color.w, 0f, 1f)));
                                                        let _e5241 = road_day;
                                                        if (_e5241 > 0.001f) {
                                                            {
                                                                let _e5244 = n_16;
                                                                let _e5245 = view;
                                                                nv_road = clamp(dot(_e5244, _e5245), 0f, 1f);
                                                                let _e5251 = view;
                                                                let _e5253 = n_16;
                                                                road_refl_dir = reflect(-(_e5251), _e5253);
                                                                let _e5256 = road_refl_dir;
                                                                let _e5257 = sun_8;
                                                                rs_dot = max(dot(_e5256, _e5257), 0f);
                                                                let _e5262 = rs_dot;
                                                                let _e5263 = rs_dot;
                                                                rs2_ = (_e5262 * _e5263);
                                                                if kMobileFast {
                                                                    let _e5266 = rs2_;
                                                                    let _e5267 = rs2_;
                                                                    local_80 = (_e5266 * _e5267);
                                                                } else {
                                                                    let _e5269 = rs_dot;
                                                                    local_80 = pow(_e5269, 4.5f);
                                                                }
                                                                let _e5273 = local_80;
                                                                road_sun_align = _e5273;
                                                                let _e5275 = gnd_col;
                                                                let _e5276 = sky_col;
                                                                let _e5280 = ibl_amb;
                                                                let _e5284 = frame;
                                                                let _e5290 = frame;
                                                                let _e5295 = sun_col;
                                                                let _e5299 = road_sun_align;
                                                                road_env_col = mix((((mix(_e5275, _e5276, vec3(0.58f)) * _e5280) * 1.05f) + (_e5284.fog_color.xyz * 0.2f)), max((_e5290.fog_scatter.xyz * 1.35f), (_e5295 * 0.85f)), vec3(_e5299));
                                                                let _e5304 = nv_road;
                                                                omv_rd = (1f - _e5304);
                                                                let _e5307 = omv_rd;
                                                                let _e5308 = omv_rd;
                                                                omv_rd2_ = (_e5307 * _e5308);
                                                                let _e5313 = omv_rd2_;
                                                                let _e5314 = omv_rd2_;
                                                                let _e5318 = road_layer_spec;
                                                                let _e5320 = road_spec_mod;
                                                                let _e5324 = shade;
                                                                let _e5327 = ao;
                                                                let _e5329 = road_day;
                                                                road_env_fres = ((((((0.02f + (0.13f * (_e5313 * _e5314))) * _e5318) * _e5320) * mix(0.2f, 1f, _e5324)) * _e5327) * _e5329);
                                                                let _e5332 = colour_4;
                                                                let _e5333 = road_env_col;
                                                                let _e5334 = road_env_fres;
                                                                let _e5336 = draw;
                                                                colour_4 = (_e5332 + ((_e5333 * _e5334) * _e5336.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e5345 = refl_strength;
                                                let _e5349 = flags;
                                                if (((kWorldPassMode != 2i) && (_e5345 > 0.01f)) && ((_e5349 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e5356 = spec_mask;
                                                        refl_mask = mix(0.75f, 1f, sqrt(clamp(_e5356, 0f, 1f)));
                                                        let _e5362 = is_road_pix;
                                                        if (kEnableSsr && !(_e5362)) {
                                                            let _e5367 = refl_mask;
                                                            surf_gloss = clamp((0.32f + (0.36f * _e5367)), 0.3f, 0.68f);
                                                        }
                                                        let _e5373 = n_16;
                                                        let _e5374 = view;
                                                        nv_r = clamp(dot(_e5373, _e5374), 0f, 1f);
                                                        let _e5380 = view;
                                                        let _e5382 = n_16;
                                                        r_dir_1 = reflect(-(_e5380), _e5382);
                                                        let _e5385 = r_dir_1;
                                                        let _e5386 = up_10;
                                                        r_up_1 = dot(_e5385, _e5386);
                                                        let _e5389 = r_up_1;
                                                        if (_e5389 < 0.04f) {
                                                            let _e5392 = r_dir_1;
                                                            let _e5393 = up_10;
                                                            let _e5395 = r_up_1;
                                                            r_dir_1 = normalize((_e5392 + (_e5393 * (0.04f - _e5395))));
                                                        }
                                                        let _e5402 = refl_strength;
                                                        refl_mip = mix(2.5f, 1.2f, clamp((_e5402 * 0.45f), 0f, 1f));
                                                        let _e5410 = frame;
                                                        if (_e5410.shadow_far_bias.z > 0.5f) {
                                                            let _e5415 = r_dir_1;
                                                            let _e5416 = render_to_game_dir(_e5415);
                                                            let _e5417 = refl_mip;
                                                            let _e5418 = textureSampleLevel(environment_tex, environment_smp, _e5416, _e5417);
                                                            let _e5421 = sanitize_hdr(_e5418.xyz, 32f);
                                                            local_81 = _e5421;
                                                        } else {
                                                            let _e5422 = gnd_col;
                                                            let _e5423 = sky_col;
                                                            let _e5427 = r_dir_1;
                                                            let _e5428 = up_10;
                                                            let _e5433 = ibl_amb;
                                                            local_81 = (mix(_e5422, _e5423, vec3(smoothstep(-0.08f, 0.35f, dot(_e5427, _e5428)))) * _e5433);
                                                        }
                                                        let _e5436 = local_81;
                                                        env_refl = _e5436;
                                                        let _e5438 = n_16;
                                                        let _e5439 = up_10;
                                                        up_fac = clamp(((dot(_e5438, _e5439) * 0.5f) + 0.5f), 0f, 1f);
                                                        let _e5449 = gnd_col;
                                                        let _e5450 = sky_col;
                                                        let _e5453 = up_fac;
                                                        let _e5458 = ibl_amb;
                                                        bounce_floor = ((mix(_e5449, _e5450, vec3((0.25f + (0.55f * _e5453)))) * _e5458) * 0.72f);
                                                        let _e5463 = env_refl;
                                                        let _e5464 = bounce_floor;
                                                        env_refl = max(_e5463, _e5464);
                                                        let _e5467 = nv_r;
                                                        omv_r = (1f - _e5467);
                                                        let _e5472 = omv_r;
                                                        let _e5473 = omv_r;
                                                        let _e5475 = omv_r;
                                                        let _e5479 = refl_mask;
                                                        let _e5481 = refl_strength;
                                                        fres_refl = (((0.15f + (0.65f * ((_e5472 * _e5473) * _e5475))) * _e5479) * clamp((_e5481 * 0.42f), 0.18f, 0.88f));
                                                        let _e5489 = hemi_amb;
                                                        let _e5492 = up_fac;
                                                        let _e5496 = refl_mask;
                                                        satin_sheen = ((_e5489 * (0.07f + (0.08f * _e5492))) * _e5496);
                                                        let _e5499 = colour_4;
                                                        let _e5500 = env_refl;
                                                        let _e5501 = fres_refl;
                                                        let _e5505 = shade;
                                                        let _e5508 = satin_sheen;
                                                        let _e5510 = ao;
                                                        let _e5512 = draw;
                                                        colour_4 = (_e5499 + (((((_e5500 * _e5501) * mix(0.62f, 1f, _e5505)) + _e5508) * _e5510) * _e5512.up.w));
                                                    }
                                                }
                                                let _e5517 = ndl;
                                                let _e5520 = flags;
                                                if ((_e5517 > 0f) && ((_e5520 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e5525 = n_16;
                                                        n_hp = _e5525;
                                                        let _e5527 = view;
                                                        v_hp = _e5527;
                                                        let _e5529 = sun_8;
                                                        s_hp = _e5529;
                                                        let _e5531 = v_hp;
                                                        let _e5532 = s_hp;
                                                        let _e5533 = safe_half_vec(_e5531, _e5532);
                                                        h_v = _e5533;
                                                        let _e5535 = n_hp;
                                                        let _e5536 = v_hp;
                                                        nv_s = clamp(dot(_e5535, _e5536), 0f, 1f);
                                                        let _e5543 = nv_s;
                                                        omv_s = (1f - _e5543);
                                                        let _e5546 = omv_s;
                                                        let _e5547 = omv_s;
                                                        omv_s2_ = (_e5546 * _e5547);
                                                        let _e5550 = is_road_pix;
                                                        if _e5550 {
                                                            {
                                                                let _e5555 = flags;
                                                                if ((_e5555 & 16400u) == 0u) {
                                                                    {
                                                                        let _e5562 = draw;
                                                                        rp = unpack2x16float(bitcast<u32>(_e5562.params.w));
                                                                        let _e5568 = rp;
                                                                        let _e5572 = rp;
                                                                        let _e5577 = rp;
                                                                        let _e5582 = rp;
                                                                        if ((((_e5568.x > 0.01f) && (_e5572.x <= 4f)) && (_e5577.y >= 4f)) && (_e5582.y <= 256f)) {
                                                                            {
                                                                                let _e5587 = rp;
                                                                                road_spec_scale = _e5587.x;
                                                                                let _e5589 = rp;
                                                                                road_gloss = _e5589.y;
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                                if kMobileFast {
                                                                    local_82 = 48f;
                                                                } else {
                                                                    local_82 = 96f;
                                                                }
                                                                let _e5594 = local_82;
                                                                let _e5596 = eye_dist;
                                                                aa_gloss_cap = mix(_e5594, 18f, clamp((_e5596 / 90f), 0f, 1f));
                                                                let _e5604 = road_gloss;
                                                                let _e5605 = road_layer_gloss;
                                                                let _e5609 = aa_gloss_cap;
                                                                eff_gloss = min(max((_e5604 * _e5605), 6f), _e5609);
                                                                if kMobileFast {
                                                                    let _e5614 = omv_s2_;
                                                                    let _e5615 = omv_s2_;
                                                                    local_83 = (_e5614 * _e5615);
                                                                } else {
                                                                    let _e5617 = omv_s;
                                                                    local_83 = pow(_e5617, 3.5f);
                                                                }
                                                                let _e5621 = local_83;
                                                                fres_r = (0.05f + (0.42f * _e5621));
                                                                let _e5625 = n_hp;
                                                                let _e5626 = h_v;
                                                                nh_r = clamp(dot(_e5625, _e5626), 0f, 1f);
                                                                let _e5632 = nh_r;
                                                                let _e5633 = nh_r;
                                                                nh_r2_ = (_e5632 * _e5633);
                                                                let _e5638 = ndl;
                                                                let _e5642 = ndl;
                                                                road_sun_vis = (smoothstep(0f, 0.14f, _e5638) * mix(0.55f, 1f, _e5642));
                                                                if kMobileFast {
                                                                    let _e5646 = nh_r2_;
                                                                    let _e5647 = nh_r2_;
                                                                    local_84 = (_e5646 * _e5647);
                                                                } else {
                                                                    let _e5649 = nh_r;
                                                                    let _e5650 = eff_gloss;
                                                                    let _e5655 = safe_spec_pow(_e5649, max((_e5650 * 0.18f), 3.5f));
                                                                    local_84 = _e5655;
                                                                }
                                                                let _e5657 = local_84;
                                                                broad_spec = _e5657;
                                                                let _e5659 = nh_r;
                                                                let _e5660 = eff_gloss;
                                                                let _e5661 = safe_spec_pow(_e5659, _e5660);
                                                                let _e5664 = broad_spec;
                                                                let _e5668 = road_spec_scale;
                                                                let _e5672 = road_layer_spec;
                                                                let _e5674 = fres_r;
                                                                let _e5676 = spec_mask;
                                                                let _e5678 = road_spec_mod;
                                                                let _e5680 = road_sun_vis;
                                                                let _e5682 = shade;
                                                                spec_r = (((((((((_e5661 * 0.68f) + (_e5664 * 0.26f)) * (_e5668 / 0.72f)) * _e5672) * _e5674) * _e5676) * _e5678) * _e5680) * _e5682);
                                                                let _e5685 = spec_r;
                                                                if kMobileFast {
                                                                    local_85 = 1.15f;
                                                                } else {
                                                                    local_85 = 2.2f;
                                                                }
                                                                let _e5689 = local_85;
                                                                spec_r = min(_e5685, _e5689);
                                                                let _e5691 = colour_4;
                                                                let _e5692 = sun_col;
                                                                let _e5693 = spec_r;
                                                                let _e5696 = draw;
                                                                colour_4 = (_e5691 + ((_e5692 * f32(_e5693)) * _e5696.up.w));
                                                            }
                                                        } else {
                                                            let _e5703 = refl_strength;
                                                            if ((kWorldPassMode != 2i) && (_e5703 > 0.01f)) {
                                                                {
                                                                    let _e5707 = n_hp;
                                                                    let _e5708 = h_v;
                                                                    nh_g = clamp(dot(_e5707, _e5708), 0f, 1f);
                                                                    let _e5716 = omv_s2_;
                                                                    let _e5717 = omv_s;
                                                                    fres_g = (0.14f + (0.48f * (_e5716 * _e5717)));
                                                                    let _e5722 = nh_g;
                                                                    let _e5724 = safe_spec_pow(_e5722, 6.5f);
                                                                    let _e5727 = nh_g;
                                                                    let _e5729 = safe_spec_pow(_e5727, 36f);
                                                                    let _e5733 = fres_g;
                                                                    let _e5735 = refl_mask;
                                                                    let _e5737 = ndl;
                                                                    let _e5739 = shade;
                                                                    spec_g = ((((((_e5724 * 0.42f) + (_e5729 * 0.48f)) * _e5733) * _e5735) * _e5737) * _e5739);
                                                                    let _e5742 = colour_4;
                                                                    let _e5743 = sun_col;
                                                                    let _e5744 = spec_g;
                                                                    let _e5747 = draw;
                                                                    colour_4 = (_e5742 + ((_e5743 * f32(_e5744)) * _e5747.up.w));
                                                                }
                                                            } else {
                                                                let _e5752 = has_real_spec;
                                                                if _e5752 {
                                                                    {
                                                                        let _e5754 = t_1;
                                                                        inv_bt = (1f / max(_e5754.z, 0.02f));
                                                                        let _e5762 = t_1;
                                                                        let _e5764 = inv_bt;
                                                                        let _e5769 = t_1;
                                                                        let _e5771 = inv_bt;
                                                                        let _e5778 = t_1;
                                                                        let _e5780 = t_1;
                                                                        ochre_t = ((smoothstep(1.3f, 1.85f, (_e5762.x * _e5764)) * smoothstep(1.1f, 1.42f, (_e5769.y * _e5771))) * (1f - smoothstep(1.75f, 2.35f, (_e5778.x / max(_e5780.y, 0.02f)))));
                                                                        let _e5791 = ochre_t;
                                                                        matte_soil = mix(1f, 0.52f, _e5791);
                                                                        let _e5796 = layer_b_w;
                                                                        let _e5800 = layer_c_w;
                                                                        let _e5803 = matte_soil;
                                                                        terrain_layer_spec = ((mix(1f, 0.5f, _e5796) * mix(1f, 0.36f, _e5800)) * _e5803);
                                                                        let _e5808 = layer_b_w;
                                                                        let _e5811 = layer_c_w;
                                                                        let _e5821 = ochre_t;
                                                                        terrain_layer_gloss = (mix(14f, 8f, clamp(((_e5808 * 0.72f) + (_e5811 * 0.88f)), 0f, 1f)) * mix(1f, 0.45f, _e5821));
                                                                        if kEnableSsr {
                                                                            let _e5827 = spec_mask;
                                                                            let _e5830 = terrain_layer_spec;
                                                                            surf_gloss = clamp(((0.05f + (0.08f * _e5827)) * _e5830), 0f, 0.13f);
                                                                        }
                                                                        let _e5837 = omv_s2_;
                                                                        let _e5838 = omv_s2_;
                                                                        fres = (0.03f + (0.12f * (_e5837 * _e5838)));
                                                                        let _e5843 = n_hp;
                                                                        let _e5844 = h_v;
                                                                        let _e5846 = terrain_layer_gloss;
                                                                        let _e5847 = safe_spec_pow(dot(_e5843, _e5844), _e5846);
                                                                        let _e5848 = fres;
                                                                        let _e5850 = spec_mask;
                                                                        let _e5852 = terrain_layer_spec;
                                                                        let _e5854 = ndl;
                                                                        let _e5856 = shade;
                                                                        spec = ((((((_e5847 * _e5848) * _e5850) * _e5852) * _e5854) * _e5856) * 0.22f);
                                                                        let _e5861 = colour_4;
                                                                        let _e5862 = sun_col;
                                                                        let _e5863 = spec;
                                                                        let _e5866 = draw;
                                                                        colour_4 = (_e5861 + ((_e5862 * f32(_e5863)) * _e5866.up.w));
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                if kMobileFast {
                                                    if (kWorldPassMode == 2i) {
                                                        local_86 = 2i;
                                                    } else {
                                                        local_86 = 4i;
                                                    }
                                                    let _e5876 = local_86;
                                                    local_87 = _e5876;
                                                } else {
                                                    local_87 = 24i;
                                                }
                                                let _e5879 = local_87;
                                                hl_cap = _e5879;
                                                let _e5881 = headlights;
                                                let _e5887 = hl_cap;
                                                hl_count = min(i32((_e5881.count_night.x + 0.5f)), _e5887);
                                                let _e5890 = headlights;
                                                hl_night = _e5890.count_night.y;
                                                if (kWorldPassMode == 2i) {
                                                    local_88 = 42f;
                                                } else {
                                                    local_88 = 75f;
                                                }
                                                let _e5899 = local_88;
                                                hl_max_dist = _e5899;
                                                let _e5904 = hl_count;
                                                let _e5908 = hl_night;
                                                if kMobileFast {
                                                    local_89 = 0.02f;
                                                } else {
                                                    local_89 = 0.004f;
                                                }
                                                let _e5912 = local_89;
                                                let _e5916 = eye_dist;
                                                let _e5917 = hl_max_dist;
                                                let _e5919 = flags;
                                                if ((((!(kEnvProbe) && !(kWorldDayOnly)) && (_e5904 > 0i)) && (_e5908 > _e5912)) && (!(kMobileFast) || ((_e5916 < _e5917) && ((_e5919 & kFlagBillboard) == 0u)))) {
                                                    {
                                                        loop {
                                                            let _e5931 = i_6;
                                                            let _e5932 = hl_count;
                                                            if !((_e5931 < _e5932)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e5938 = i_6;
                                                                let _e5941 = headlights.beams[_e5938];
                                                                origin_2 = _e5941.origin_range.xyz;
                                                                let _e5945 = i_6;
                                                                let _e5948 = headlights.beams[_e5945];
                                                                range_2 = _e5948.origin_range.w;
                                                                let _e5952 = v_position_1;
                                                                let _e5953 = origin_2;
                                                                to_p_2 = (_e5952 - _e5953);
                                                                let _e5956 = to_p_2;
                                                                let _e5957 = to_p_2;
                                                                d2_2 = dot(_e5956, _e5957);
                                                                let _e5960 = d2_2;
                                                                let _e5961 = range_2;
                                                                let _e5962 = range_2;
                                                                let _e5965 = d2_2;
                                                                if ((_e5960 >= (_e5961 * _e5962)) || (_e5965 < 0.04f)) {
                                                                    continue;
                                                                }
                                                                let _e5969 = i_6;
                                                                let _e5972 = headlights.beams[_e5969];
                                                                bdir_1 = _e5972.dir_power.xyz;
                                                                let _e5976 = to_p_2;
                                                                let _e5977 = bdir_1;
                                                                fwd_dot = dot(_e5976, _e5977);
                                                                let _e5980 = fwd_dot;
                                                                if (_e5980 <= 0.15f) {
                                                                    continue;
                                                                }
                                                                let _e5983 = i_6;
                                                                let _e5986 = headlights.beams[_e5983];
                                                                let _e5988 = v_position_1;
                                                                c_16 = (_e5986.proj * vec4<f32>(_e5988.x, _e5988.y, _e5988.z, 1f));
                                                                let _e5996 = c_16;
                                                                if (_e5996.w <= 0.05f) {
                                                                    continue;
                                                                }
                                                                let _e6000 = c_16;
                                                                let _e6002 = c_16;
                                                                buv_2 = (((_e6000.xy / vec2(_e6002.w)) * 0.5f) + vec2(0.5f));
                                                                let _e6012 = buv_2;
                                                                let _e6016 = buv_2;
                                                                let _e6021 = buv_2;
                                                                let _e6026 = buv_2;
                                                                if ((((_e6012.x <= 0f) || (_e6016.x >= 1f)) || (_e6021.y <= 0f)) || (_e6026.y >= 1f)) {
                                                                    continue;
                                                                }
                                                                let _e6031 = buv_2;
                                                                let _e6032 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e6031);
                                                                ck_2 = _e6032;
                                                                let _e6034 = ck_2;
                                                                let _e6036 = ck_2;
                                                                let _e6039 = ck_2;
                                                                let _e6042 = ck_2;
                                                                pattern_1 = (max(max(_e6034.x, _e6036.y), _e6039.z) * max(_e6042.w, 0.25f));
                                                                let _e6048 = d2_2;
                                                                dist_2 = sqrt(_e6048);
                                                                let _e6052 = dist_2;
                                                                let _e6053 = range_2;
                                                                att_2 = pow(clamp((1f - (_e6052 / _e6053)), 0f, 1f), 1.35f);
                                                                let _e6064 = buv_2;
                                                                let _e6070 = buv_2;
                                                                let _e6077 = buv_2;
                                                                let _e6084 = buv_2;
                                                                edge_1 = (((smoothstep(0f, 0.08f, _e6064.x) * (1f - smoothstep(0.92f, 1f, _e6070.x))) * smoothstep(0f, 0.08f, _e6077.y)) * (1f - smoothstep(0.92f, 1f, _e6084.y)));
                                                                let _e6090 = n_16;
                                                                let _e6091 = to_p_2;
                                                                let _e6093 = dist_2;
                                                                nl_hl_2 = dot(_e6090, vec3<f32>((-(_e6091) / vec3(_e6093))));
                                                                let _e6102 = nl_hl_2;
                                                                let _e6106 = nl_hl_2;
                                                                facing_2 = (smoothstep(-0.05f, 0.02f, _e6102) * mix(0.35f, 1f, clamp(_e6106, 0f, 1f)));
                                                                let _e6113 = hl_sum;
                                                                let _e6114 = i_6;
                                                                let _e6117 = headlights.beams[_e6114];
                                                                let _e6120 = pattern_1;
                                                                let _e6122 = att_2;
                                                                let _e6124 = edge_1;
                                                                let _e6126 = facing_2;
                                                                let _e6128 = i_6;
                                                                let _e6131 = headlights.beams[_e6128];
                                                                hl_sum = (_e6113 + (((((_e6117.color.xyz * _e6120) * _e6122) * _e6124) * _e6126) * _e6131.dir_power.w));
                                                            }
                                                            continuing {
                                                                let _e5935 = i_6;
                                                                i_6 = (_e5935 + 1i);
                                                            }
                                                        }
                                                        let _e6136 = colour_4;
                                                        let _e6137 = albedo_shaded;
                                                        let _e6138 = hl_sum;
                                                        let _e6140 = hl_night;
                                                        let _e6142 = draw;
                                                        colour_4 = (_e6136 + (((_e6137 * _e6138) * _e6140) * _e6142.up.w));
                                                    }
                                                }
                                                if kMobileFast {
                                                    local_90 = 2i;
                                                } else {
                                                    local_90 = 6i;
                                                }
                                                let _e6150 = local_90;
                                                dyn_cap = _e6150;
                                                let _e6152 = frame;
                                                let _e6159 = dyn_cap;
                                                dyn_count = clamp(i32((_e6152.dyn_light_meta.x + 0.5f)), 0i, _e6159);
                                                let _e6165 = dyn_count;
                                                let _e6169 = flags;
                                                if (((!(kEnvProbe) && !(kWorldDayOnly)) && (_e6165 > 0i)) && ((_e6169 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e6180 = is_road_pix;
                                                        if _e6180 {
                                                            local_91 = 24f;
                                                        } else {
                                                            local_91 = 14f;
                                                        }
                                                        let _e6184 = local_91;
                                                        w_spec_pow = _e6184;
                                                        let _e6186 = is_road_pix;
                                                        if _e6186 {
                                                            let _e6188 = road_layer_spec;
                                                            let _e6190 = road_spec_mod;
                                                            let _e6192 = spec_mask;
                                                            local_94 = (((0.28f * _e6188) * _e6190) * _e6192);
                                                        } else {
                                                            let _e6194 = refl_strength;
                                                            if (_e6194 > 0.01f) {
                                                                let _e6198 = refl_mask;
                                                                local_93 = (0.35f * _e6198);
                                                            } else {
                                                                let _e6200 = has_real_spec;
                                                                if _e6200 {
                                                                    let _e6202 = spec_mask;
                                                                    local_92 = (0.12f * _e6202);
                                                                } else {
                                                                    local_92 = 0f;
                                                                }
                                                                let _e6206 = local_92;
                                                                local_93 = _e6206;
                                                            }
                                                            let _e6208 = local_93;
                                                            local_94 = _e6208;
                                                        }
                                                        let _e6210 = local_94;
                                                        w_spec_gain = _e6210;
                                                        let _e6212 = frame;
                                                        if (_e6212.ground_color.w >= -0.5f) {
                                                            local_95 = 1f;
                                                        } else {
                                                            local_95 = 0f;
                                                        }
                                                        let _e6221 = local_95;
                                                        let _e6224 = up_10;
                                                        let _e6225 = sun_8;
                                                        let _e6230 = frame;
                                                        day_sun_w = ((_e6221 * smoothstep(0.06f, 0.3f, dot(_e6224, _e6225))) * (1f - clamp(_e6230.sky_color.w, 0f, 1f)));
                                                        loop {
                                                            let _e6241 = i_7;
                                                            let _e6242 = dyn_count;
                                                            if !((_e6241 < _e6242)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e6248 = i_7;
                                                                let _e6251 = frame.dyn_light_pos[_e6248];
                                                                lpos = _e6251.xyz;
                                                                let _e6254 = i_7;
                                                                let _e6257 = frame.dyn_light_pos[_e6254];
                                                                radius = max(_e6257.w, 0.5f);
                                                                let _e6262 = lpos;
                                                                let _e6263 = v_position_1;
                                                                to_l = (_e6262 - _e6263);
                                                                let _e6266 = to_l;
                                                                let _e6267 = to_l;
                                                                d2_3 = dot(_e6266, _e6267);
                                                                let _e6270 = radius;
                                                                let _e6271 = radius;
                                                                r2_ = (_e6270 * _e6271);
                                                                let _e6274 = d2_3;
                                                                let _e6275 = r2_;
                                                                let _e6277 = d2_3;
                                                                if ((_e6274 >= _e6275) || (_e6277 < 0.0001f)) {
                                                                    continue;
                                                                }
                                                                let _e6281 = d2_3;
                                                                dist_3 = sqrt(_e6281);
                                                                let _e6284 = to_l;
                                                                let _e6285 = dist_3;
                                                                L = vec3<f32>((_e6284 / vec3(_e6285)));
                                                                let _e6290 = n_16;
                                                                let _e6291 = L;
                                                                ndl_l = max(dot(_e6290, _e6291), 0f);
                                                                let _e6296 = ndl_l;
                                                                if (_e6296 <= 0.001f) {
                                                                    continue;
                                                                }
                                                                let _e6299 = d2_3;
                                                                let _e6300 = r2_;
                                                                ratio = f32((_e6299 / _e6300));
                                                                let _e6305 = ratio;
                                                                let _e6306 = ratio;
                                                                win = clamp((1f - (_e6305 * _e6306)), 0f, 1f);
                                                                let _e6313 = win;
                                                                let _e6314 = win;
                                                                let _e6318 = d2_3;
                                                                att_3 = ((_e6313 * _e6314) / f32((1f + (0.28f * _e6318))));
                                                                let _e6324 = i_7;
                                                                let _e6327 = frame.dyn_light_col[_e6324];
                                                                raw_lc = _e6327.xyz;
                                                                let _e6330 = raw_lc;
                                                                let _e6332 = raw_lc;
                                                                let _e6337 = raw_lc;
                                                                let _e6339 = raw_lc;
                                                                is_red_brake = ((_e6330.x > (_e6332.y * 4.5f)) && (_e6337.x > (_e6339.z * 6f)));
                                                                let _e6346 = is_red_brake;
                                                                if _e6346 {
                                                                    let _e6349 = day_sun_w;
                                                                    local_96 = mix(1f, 0.05f, _e6349);
                                                                } else {
                                                                    let _e6353 = day_sun_w;
                                                                    local_96 = mix(1f, 0.65f, _e6353);
                                                                }
                                                                let _e6356 = local_96;
                                                                dyn_day_atten = _e6356;
                                                                let _e6358 = raw_lc;
                                                                let _e6359 = att_3;
                                                                let _e6360 = dyn_day_atten;
                                                                lcol = (_e6358 * (_e6359 * _e6360));
                                                                let _e6364 = dyn_diff;
                                                                let _e6365 = lcol;
                                                                let _e6366 = ndl_l;
                                                                dyn_diff = (_e6364 + (_e6365 * _e6366));
                                                                let _e6370 = w_spec_gain;
                                                                if (!(kMobileFast) && (_e6370 > 0.005f)) {
                                                                    {
                                                                        let _e6374 = L;
                                                                        let _e6375 = view;
                                                                        let _e6376 = safe_half_vec(_e6374, _e6375);
                                                                        H_l = _e6376;
                                                                        let _e6378 = n_16;
                                                                        let _e6379 = H_l;
                                                                        nh_l = clamp(dot(_e6378, _e6379), 0f, 1f);
                                                                        let _e6385 = i_7;
                                                                        let _e6388 = frame.dyn_light_col[_e6385];
                                                                        spec_s = max(_e6388.w, 0f);
                                                                        let _e6393 = dyn_spec;
                                                                        let _e6394 = lcol;
                                                                        let _e6395 = nh_l;
                                                                        let _e6396 = w_spec_pow;
                                                                        let _e6397 = safe_spec_pow(_e6395, _e6396);
                                                                        let _e6400 = w_spec_gain;
                                                                        let _e6401 = ndl_l;
                                                                        let _e6403 = spec_s;
                                                                        dyn_spec = (_e6393 + ((_e6394 * f32(_e6397)) * ((_e6400 * _e6401) * _e6403)));
                                                                    }
                                                                }
                                                            }
                                                            continuing {
                                                                let _e6245 = i_7;
                                                                i_7 = (_e6245 + 1i);
                                                            }
                                                        }
                                                        let _e6407 = colour_4;
                                                        let _e6408 = albedo_shaded;
                                                        let _e6409 = dyn_diff;
                                                        let _e6411 = dyn_spec;
                                                        let _e6413 = ao;
                                                        let _e6415 = draw;
                                                        colour_4 = (_e6407 + ((((_e6408 * _e6409) + _e6411) * _e6413) * _e6415.up.w));
                                                    }
                                                }
                                                let _e6420 = has_em;
                                                if _e6420 {
                                                    {
                                                        let _e6421 = v_emissive_thresh_1;
                                                        let _e6422 = frame;
                                                        lit_flag = step(_e6421, _e6422.sky_color.w);
                                                        let _e6427 = lit_flag;
                                                        let _e6428 = emissive_force;
                                                        em_gain = max(_e6427, _e6428);
                                                        let _e6431 = em_gain;
                                                        if (_e6431 > 0.002f) {
                                                            {
                                                                let _e6434 = v_uv0_1;
                                                                let _e6435 = draw;
                                                                em_uv_1 = (_e6434 * _e6435.tint.xy);
                                                                let _e6440 = has_lm;
                                                                if _e6440 {
                                                                    let _e6441 = em_uv_1;
                                                                    let _e6442 = textureSample(layer_c_tex, layer_c_smp, _e6441);
                                                                    local_97 = _e6442.xyz;
                                                                } else {
                                                                    let _e6444 = em_uv_1;
                                                                    let _e6445 = textureSample(light_map_tex, light_map_smp, _e6444);
                                                                    local_97 = _e6445.xyz;
                                                                }
                                                                let _e6448 = local_97;
                                                                em_1 = _e6448;
                                                                let _e6450 = colour_4;
                                                                let _e6451 = em_1;
                                                                let _e6452 = em_gain;
                                                                let _e6456 = draw;
                                                                colour_4 = (_e6450 + (((_e6451 * _e6452) * 1.6f) * _e6456.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e6465 = frame;
                                                let _e6472 = has_lm;
                                                let _e6473 = has_em;
                                                if (((!(kWorldDayOnly) && (kWorldPassMode != 2i)) && (_e6465.ground_color.w < -0.5f)) && (_e6472 || _e6473)) {
                                                    {
                                                        let _e6476 = draw;
                                                        ip = unpack2x16float(bitcast<u32>(_e6476.params.w));
                                                        let _e6482 = frame;
                                                        amb = _e6482.ambient_color.xyz;
                                                        let _e6486 = has_lm;
                                                        if _e6486 {
                                                            {
                                                                let _e6487 = flags;
                                                                if ((_e6487 & kFlagAoMap) != 0u) {
                                                                    let _e6491 = v_uv2_1;
                                                                    let _e6492 = textureSample(ao_map_tex, ao_map_smp, _e6491);
                                                                    local_98 = _e6492.y;
                                                                } else {
                                                                    local_98 = 1f;
                                                                }
                                                                let _e6496 = local_98;
                                                                ao_i = _e6496;
                                                                let _e6498 = t_1;
                                                                let _e6500 = ip;
                                                                let _e6503 = v_uv2_1;
                                                                let _e6504 = sample_light_map_clamp(_e6503);
                                                                let _e6506 = ao_i;
                                                                let _e6509 = amb;
                                                                colour_4 = ((_e6498.xyz * _e6500.x) * (_e6504.xyz + ((_e6506 + 0.05f) * _e6509)));
                                                                let _e6513 = has_em;
                                                                if _e6513 {
                                                                    let _e6514 = colour_4;
                                                                    let _e6515 = v_uv0_1;
                                                                    let _e6516 = draw;
                                                                    let _e6520 = textureSample(layer_c_tex, layer_c_smp, (_e6515 * _e6516.tint.xy));
                                                                    let _e6522 = ip;
                                                                    colour_4 = (_e6514 + (_e6520.xyz * _e6522.x));
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e6526 = t_1;
                                                                let _e6528 = ip;
                                                                let _e6531 = amb;
                                                                let _e6533 = v_uv0_1;
                                                                let _e6534 = draw;
                                                                let _e6538 = textureSample(light_map_tex, light_map_smp, (_e6533 * _e6534.tint.xy));
                                                                let _e6540 = ip;
                                                                colour_4 = (((_e6526.xyz * _e6528.x) * _e6531) + (_e6538.xyz * _e6540.x));
                                                            }
                                                        }
                                                        let _e6544 = colour_4;
                                                        let _e6545 = draw;
                                                        colour_4 = (_e6544 * _e6545.up.w);
                                                    }
                                                }
                                                let _e6549 = colour_4;
                                                let _e6550 = eye_dist;
                                                let _e6551 = view;
                                                let _e6553 = up_10;
                                                let _e6554 = sun_8;
                                                let _e6555 = apply_haze_dir(_e6549, _e6550, -(_e6551), _e6553, _e6554);
                                                colour_4 = _e6555;
                                                let _e6562 = blend_2;
                                                if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e6562 == kCoverage))) {
                                                    {
                                                        let _e6566 = a2c_alpha;
                                                        alpha = _e6566;
                                                    }
                                                } else {
                                                    let _e6572 = blend_2;
                                                    if (((kWorldPassMode == 3i) || (kWorldPassMode == 5i)) && (_e6572 == kAlpha)) {
                                                        {
                                                            let _e6575 = flags;
                                                            let _e6579 = flags;
                                                            if (((_e6575 & kFlagVertexFade) != 0u) && ((_e6579 & kFlagDecalNoise) != 0u)) {
                                                                {
                                                                    let _e6584 = draw;
                                                                    c4_ = unpack2x16float(bitcast<u32>(_e6584.params.w));
                                                                    let _e6590 = v_uv0_1;
                                                                    let _e6591 = draw;
                                                                    let _e6595 = textureSample(splat_map_tex, splat_map_smp, (_e6590 * _e6591.tint.zw));
                                                                    mask_s = _e6595;
                                                                    let _e6597 = c4_;
                                                                    if (_e6597.y < 0f) {
                                                                        {
                                                                            let _e6601 = mask_s;
                                                                            if (_e6601.w < 0.99f) {
                                                                                let _e6605 = mask_s;
                                                                                local_99 = _e6605.w;
                                                                            } else {
                                                                                let _e6607 = mask_s;
                                                                                local_99 = dot(_e6607.xyz, vec3(0.3333f));
                                                                            }
                                                                            let _e6613 = local_99;
                                                                            mask_val = _e6613;
                                                                            let _e6615 = t_1;
                                                                            let _e6617 = mask_val;
                                                                            let _e6621 = v_colour_1;
                                                                            alpha = ((_e6615.w * _e6617) * smoothstep(0.02f, 0.98f, clamp(_e6621.w, 0f, 1f)));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e6628 = mask_s;
                                                                            if (_e6628.w < 0.99f) {
                                                                                let _e6632 = mask_s;
                                                                                local_100 = _e6632.w;
                                                                            } else {
                                                                                let _e6634 = mask_s;
                                                                                local_100 = dot(_e6634.xyz, vec3(0.3333f));
                                                                            }
                                                                            let _e6640 = local_100;
                                                                            noise_v = _e6640;
                                                                            let _e6642 = c4_;
                                                                            gain = min(abs(_e6642.x), 3.5f);
                                                                            let _e6648 = c4_;
                                                                            namp = min(abs(_e6648.y), 2.5f);
                                                                            let _e6655 = gain;
                                                                            let _e6656 = v_colour_1;
                                                                            let _e6662 = namp;
                                                                            let _e6663 = noise_v;
                                                                            fade = clamp(((0.5f + (_e6655 * (_e6656.w - 0.5f))) - (_e6662 * (_e6663 - 0.5f))), 0f, 1f);
                                                                            let _e6672 = t_1;
                                                                            let _e6674 = fade;
                                                                            alpha = (_e6672.w * _e6674);
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                let _e6676 = flags;
                                                                if ((_e6676 & kFlagRoad) != 0u) {
                                                                    {
                                                                        let _e6681 = v_colour_1;
                                                                        let _e6690 = eye_dist;
                                                                        alpha = ((1f - clamp(_e6681.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e6690))));
                                                                    }
                                                                } else {
                                                                    let _e6695 = flags;
                                                                    if ((_e6695 & kFlagVertexLit) != 0u) {
                                                                        {
                                                                            let _e6699 = t_1;
                                                                            alpha = clamp(_e6699.w, 0f, 1f);
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e6704 = t_1;
                                                                            let _e6706 = flags;
                                                                            if ((_e6706 & kFlagVertexFade) != 0u) {
                                                                                let _e6710 = v_colour_1;
                                                                                local_101 = _e6710.x;
                                                                            } else {
                                                                                let _e6712 = v_colour_1;
                                                                                local_101 = _e6712.w;
                                                                            }
                                                                            let _e6715 = local_101;
                                                                            alpha = (_e6704.w * _e6715);
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e6717 = colour_4;
                                                let _e6718 = out_rgb(_e6717);
                                                encoded_2 = _e6718;
                                                let _e6720 = blend_2;
                                                if (_e6720 == kAlpha) {
                                                    {
                                                        let _e6722 = encoded_2;
                                                        let _e6723 = alpha;
                                                        let _e6724 = (_e6722 * _e6723);
                                                        let _e6725 = alpha;
                                                        out_color = vec4<f32>(_e6724.x, _e6724.y, _e6724.z, _e6725);
                                                        return;
                                                    }
                                                } else {
                                                    let _e6730 = blend_2;
                                                    if ((_e6730 == kOpaque) && kLinearOut) {
                                                        {
                                                            let _e6733 = encoded_2;
                                                            let _e6734 = surf_gloss;
                                                            out_color = vec4<f32>(_e6733.x, _e6733.y, _e6733.z, _e6734);
                                                            return;
                                                        }
                                                    } else {
                                                        {
                                                            let _e6739 = encoded_2;
                                                            let _e6740 = alpha;
                                                            out_color = vec4<f32>(_e6739.x, _e6739.y, _e6739.z, _e6740);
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
