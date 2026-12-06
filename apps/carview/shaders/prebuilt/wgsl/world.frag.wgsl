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
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_75: f32;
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
    var local_76: f32;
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
    var local_77: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_78: f32;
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
    var local_79: vec3<f32>;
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
    var local_80: f32;
    var aa_gloss_cap: f32;
    var eff_gloss: f32;
    var local_81: f32;
    var fres_r: f32;
    var nh_r: f32;
    var nh_r2_: f32;
    var road_sun_vis: f32;
    var local_82: f32;
    var broad_spec: f32;
    var spec_r: f32;
    var local_83: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_84: i32;
    var local_85: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_86: f32;
    var hl_max_dist: f32;
    var local_87: f32;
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
    var local_88: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_89: f32;
    var w_spec_pow: f32;
    var local_90: f32;
    var local_91: f32;
    var local_92: f32;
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
    var local_93: vec3<f32>;
    var em_1: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_94: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_95: f32;
    var mask_val: f32;
    var local_96: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var local_97: f32;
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
                    bb_hemi = (mix(_e697, _e698, vec3((0.5f + (0.5f * dot(_e701, _e702))))) * mix(1f, 1.38f, _e710));
                    let _e714 = bb_albedo;
                    let _e715 = bb_sun_col;
                    let _e718 = bb_day_bounce;
                    let _e721 = bb_ndl;
                    let _e723 = bb_shade;
                    let _e725 = bb_hemi;
                    let _e728 = draw;
                    bb_col = ((_e714 * ((((_e715 * mix(1f, 1.14f, _e718)) * _e721) * _e723) + _e725)) * _e728.up.w);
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
                            let _e755 = bb_bsd;
                            let _e757 = bb_bsd;
                            bb_bs = ((_e754 * _e755) * _e757);
                            let _e760 = bb_n;
                            let _e762 = bb_sun;
                            bb_rw = clamp(((dot(-(_e760), _e762) * 0.5f) + 0.5f), 0f, 1f);
                            let _e772 = bb_col;
                            let _e773 = bb_albedo;
                            let _e779 = bb_sun_col;
                            let _e781 = bb_bs;
                            let _e784 = bb_rw;
                            let _e791 = bb_shade;
                            let _e795 = bb_sss_vis;
                            let _e798 = draw;
                            bb_col = (_e772 + ((((((_e773 * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e779) * ((_e781 * 0.72f) + (_e784 * 0.28f))) * mix(0.25f, 1f, _e791)) * (0.42f * _e795)) * _e798.up.w));
                        }
                    }
                    let _e803 = bb_col;
                    let _e804 = bb_eye_dist;
                    let _e805 = bb_view;
                    let _e807 = bb_up;
                    let _e808 = bb_sun;
                    let _e809 = apply_haze_dir(_e803, _e804, -(_e805), _e807, _e808);
                    bb_col = _e809;
                    let _e810 = bb_col;
                    let _e811 = out_rgb(_e810);
                    let _e812 = early_a2c_alpha;
                    out_color = vec4<f32>(_e811.x, _e811.y, _e811.z, _e812);
                    return;
                }
            } else {
                if (kMobileFast && (kWorldPassMode == 2i)) {
                    {
                        let _e820 = draw;
                        cov_up = _e820.up.xyz;
                        let _e824 = draw;
                        cov_sun = _e824.sun.xyz;
                        let _e828 = frame;
                        let _e831 = v_position_1;
                        cov_to_eye = (_e828.eye.xyz - _e831);
                        let _e834 = cov_to_eye;
                        cov_eye_dist = length(_e834);
                        let _e837 = cov_to_eye;
                        let _e838 = cov_eye_dist;
                        cov_view = vec3<f32>((_e837 / vec3(max(_e838, 0.0001f))));
                        let _e845 = v_normal_1;
                        let _e846 = v_normal_1;
                        if (dot(_e845, _e846) > 0.00000001f) {
                            let _e850 = v_normal_1;
                            local_31 = normalize(_e850);
                        } else {
                            let _e852 = cov_up;
                            local_31 = _e852;
                        }
                        let _e854 = local_31;
                        cov_n = _e854;
                        let _e856 = cov_n;
                        let _e857 = cov_view;
                        if (dot(_e856, _e857) < 0f) {
                            let _e861 = cov_n;
                            cov_n = -(_e861);
                        }
                        let _e863 = have_early_cutout;
                        if _e863 {
                            let _e864 = early_cutout_t;
                            local_33 = _e864;
                        } else {
                            let _e865 = flags;
                            if ((_e865 & kFlagTextured) != 0u) {
                                let _e869 = v_uv0_1;
                                let _e870 = draw;
                                let _e874 = textureSample(albedo_tex, albedo_smp, (_e869 * _e870.tint.xy));
                                local_32 = _e874;
                            } else {
                                let _e875 = draw;
                                let _e877 = _e875.tint.xyz;
                                local_32 = vec4<f32>(_e877.x, _e877.y, _e877.z, 1f);
                            }
                            let _e884 = local_32;
                            local_33 = _e884;
                        }
                        let _e886 = local_33;
                        cov_t = _e886;
                        let _e888 = flags;
                        if ((_e888 & kFlagVertexLit) != 0u) {
                            {
                                let _e892 = v_colour_1;
                                cvc = max(_e892.xyz, vec3(0f));
                                let _e898 = cov_t;
                                let _e900 = cov_t;
                                let _e902 = cvc;
                                let _e903 = cvc;
                                let _e905 = (_e900.xyz * (_e902 * _e903));
                                cov_t.x = _e905.x;
                                cov_t.y = _e905.y;
                                cov_t.z = _e905.z;
                            }
                        }
                        let _e912 = flags;
                        if ((_e912 & kFlagAoMap) != 0u) {
                            let _e918 = v_uv2_1;
                            let _e919 = textureSample(ao_map_tex, ao_map_smp, _e918);
                            local_34 = (0.05f + (0.95f * _e919.y));
                        } else {
                            local_34 = 1f;
                        }
                        let _e925 = local_34;
                        cov_ao = _e925;
                        let _e927 = frame;
                        if (_e927.sun_color.w >= 0f) {
                            let _e932 = frame;
                            local_35 = _e932.sun_color.xyz;
                        } else {
                            local_35 = kSunColour;
                        }
                        let _e936 = local_35;
                        cov_sun_col = _e936;
                        let _e938 = frame;
                        if (_e938.sun_color.w >= 0f) {
                            let _e943 = frame;
                            local_36 = _e943.sky_color.xyz;
                        } else {
                            local_36 = kSkyColour;
                        }
                        let _e947 = local_36;
                        cov_sky_col = _e947;
                        let _e949 = frame;
                        if (_e949.sun_color.w >= 0f) {
                            let _e954 = frame;
                            local_37 = _e954.ground_color.xyz;
                        } else {
                            local_37 = kGroundColour;
                        }
                        let _e958 = local_37;
                        cov_gnd_col = _e958;
                        let _e960 = frame;
                        if (_e960.sun_color.w >= 0f) {
                            let _e965 = frame;
                            local_38 = clamp(_e965.sun_color.w, 0f, 1f);
                        } else {
                            let _e971 = frame;
                            local_38 = clamp(_e971.shadow.z, 0f, 1f);
                        }
                        let _e978 = local_38;
                        cov_sh_scale = _e978;
                        let _e980 = cov_n;
                        let _e981 = cov_sun;
                        cov_ndl = max(dot(_e980, _e981), 0f);
                        let _e988 = cov_sh_scale;
                        let _e991 = cov_ndl;
                        let _e997 = cov_eye_dist;
                        if (((_e988 > 0.001f) && (_e991 > 0f)) && ((!(kMobileFast) || kThreeCascades) || (_e997 < 420f))) {
                            {
                                let _e1002 = v_position_1;
                                let _e1003 = cov_n;
                                let _e1006 = sun_shadow(_e1002, _e1003, false, true);
                                cov_raw_sh = _e1006;
                            }
                        }
                        let _e1008 = cov_raw_sh;
                        let _e1009 = cov_sh_scale;
                        cov_shade = mix(1f, _e1008, _e1009);
                        let _e1012 = flags;
                        cov_is_prop = ((_e1012 & 896u) != 0u);
                        let _e1025 = cov_up;
                        let _e1026 = cov_sun;
                        let _e1030 = frame;
                        cov_day_bounce = (smoothstep(-0.02f, 0.18f, dot(_e1025, _e1026)) * (1f - clamp(_e1030.sky_color.w, 0f, 1f)));
                        let _e1039 = cov_is_prop;
                        if _e1039 {
                            let _e1041 = cov_sky_col;
                            let _e1044 = cov_gnd_col;
                            local_39 = ((0.7f * _e1041) + (0.3f * _e1044));
                        } else {
                            let _e1047 = cov_gnd_col;
                            let _e1048 = cov_sky_col;
                            let _e1051 = cov_n;
                            let _e1052 = cov_up;
                            local_39 = mix(_e1047, _e1048, vec3((0.5f + (0.5f * dot(_e1051, _e1052)))));
                        }
                        let _e1059 = local_39;
                        let _e1062 = cov_day_bounce;
                        cov_hemi = (_e1059 * mix(1f, 1.38f, _e1062));
                        let _e1066 = cov_t;
                        let _e1068 = cov_sun_col;
                        let _e1071 = cov_day_bounce;
                        let _e1074 = cov_ndl;
                        let _e1076 = cov_shade;
                        let _e1078 = cov_hemi;
                        let _e1080 = cov_ao;
                        let _e1083 = draw;
                        cov_col = ((_e1066.xyz * (((((_e1068 * mix(1f, 1.14f, _e1071)) * _e1074) * _e1076) + _e1078) * _e1080)) * _e1083.up.w);
                        let _e1088 = flags;
                        if ((_e1088 & 393216u) == 393216u) {
                            {
                                let _e1099 = cov_up;
                                let _e1100 = cov_sun;
                                cov_sss_vis = smoothstep(0.02f, 0.22f, clamp(dot(_e1099, _e1100), 0f, 1f));
                                let _e1107 = cov_sss_vis;
                                if (_e1107 > 0.001f) {
                                    {
                                        let _e1110 = cov_view;
                                        let _e1111 = cov_sun;
                                        cbsd = clamp(dot(_e1110, -(_e1111)), 0f, 1f);
                                        let _e1118 = cbsd;
                                        let _e1119 = cbsd;
                                        let _e1121 = cbsd;
                                        cbs = ((_e1118 * _e1119) * _e1121);
                                        let _e1124 = cov_n;
                                        let _e1126 = cov_sun;
                                        crw = clamp(((dot(-(_e1124), _e1126) * 0.5f) + 0.5f), 0f, 1f);
                                        let _e1136 = cov_col;
                                        let _e1137 = cov_t;
                                        let _e1144 = cov_sun_col;
                                        let _e1146 = cbs;
                                        let _e1149 = crw;
                                        let _e1156 = cov_shade;
                                        let _e1160 = cov_sss_vis;
                                        let _e1163 = cov_ao;
                                        let _e1165 = draw;
                                        cov_col = (_e1136 + (((((((_e1137.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e1144) * ((_e1146 * 0.72f) + (_e1149 * 0.28f))) * mix(0.25f, 1f, _e1156)) * (0.3f * _e1160)) * _e1163) * _e1165.up.w));
                                    }
                                }
                            }
                        }
                        let _e1173 = cov_eye_dist;
                        if ((!(kEnvProbe) && !(kWorldDayOnly)) && (_e1173 < 42f)) {
                            {
                                let _e1177 = headlights;
                                chl_count = min(i32((_e1177.count_night.x + 0.5f)), 2i);
                                let _e1186 = headlights;
                                chl_night = _e1186.count_night.y;
                                let _e1190 = chl_count;
                                let _e1193 = chl_night;
                                if ((_e1190 > 0i) && (_e1193 > 0.02f)) {
                                    {
                                        loop {
                                            let _e1202 = i_4;
                                            let _e1203 = chl_count;
                                            if !((_e1202 < _e1203)) {
                                                break;
                                            }
                                            {
                                                let _e1209 = i_4;
                                                let _e1212 = headlights.beams[_e1209];
                                                origin = _e1212.origin_range.xyz;
                                                let _e1216 = i_4;
                                                let _e1219 = headlights.beams[_e1216];
                                                range = _e1219.origin_range.w;
                                                let _e1223 = v_position_1;
                                                let _e1224 = origin;
                                                to_p = (_e1223 - _e1224);
                                                let _e1227 = to_p;
                                                let _e1228 = to_p;
                                                d2_ = dot(_e1227, _e1228);
                                                let _e1231 = d2_;
                                                let _e1232 = range;
                                                let _e1233 = range;
                                                let _e1236 = d2_;
                                                if ((_e1231 >= (_e1232 * _e1233)) || (_e1236 < 0.04f)) {
                                                    continue;
                                                }
                                                let _e1240 = to_p;
                                                let _e1241 = i_4;
                                                let _e1244 = headlights.beams[_e1241];
                                                if (dot(_e1240, _e1244.dir_power.xyz) <= 0.15f) {
                                                    continue;
                                                }
                                                let _e1250 = i_4;
                                                let _e1253 = headlights.beams[_e1250];
                                                let _e1255 = v_position_1;
                                                c_11 = (_e1253.proj * vec4<f32>(_e1255.x, _e1255.y, _e1255.z, 1f));
                                                let _e1263 = c_11;
                                                if (_e1263.w <= 0.05f) {
                                                    continue;
                                                }
                                                let _e1267 = c_11;
                                                let _e1269 = c_11;
                                                buv = (((_e1267.xy / vec2(_e1269.w)) * 0.5f) + vec2(0.5f));
                                                let _e1279 = buv;
                                                let _e1283 = buv;
                                                let _e1288 = buv;
                                                let _e1293 = buv;
                                                if ((((_e1279.x <= 0f) || (_e1283.x >= 1f)) || (_e1288.y <= 0f)) || (_e1293.y >= 1f)) {
                                                    continue;
                                                }
                                                let _e1298 = buv;
                                                let _e1299 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e1298);
                                                ck = _e1299;
                                                let _e1301 = ck;
                                                let _e1303 = ck;
                                                let _e1306 = ck;
                                                let _e1309 = ck;
                                                pat = (max(max(_e1301.x, _e1303.y), _e1306.z) * max(_e1309.w, 0.25f));
                                                let _e1315 = d2_;
                                                dist = sqrt(_e1315);
                                                let _e1319 = dist;
                                                let _e1320 = range;
                                                att = pow(clamp((1f - (_e1319 / _e1320)), 0f, 1f), 1.35f);
                                                let _e1329 = cov_n;
                                                let _e1330 = to_p;
                                                let _e1332 = dist;
                                                nl_hl = dot(_e1329, vec3<f32>((-(_e1330) / vec3(_e1332))));
                                                let _e1341 = nl_hl;
                                                let _e1345 = nl_hl;
                                                facing = (smoothstep(-0.05f, 0.02f, _e1341) * mix(0.35f, 1f, clamp(_e1345, 0f, 1f)));
                                                let _e1352 = chl_sum;
                                                let _e1353 = i_4;
                                                let _e1356 = headlights.beams[_e1353];
                                                let _e1359 = pat;
                                                let _e1361 = att;
                                                let _e1363 = facing;
                                                let _e1365 = i_4;
                                                let _e1368 = headlights.beams[_e1365];
                                                chl_sum = (_e1352 + ((((_e1356.color.xyz * _e1359) * _e1361) * _e1363) * _e1368.dir_power.w));
                                            }
                                            continuing {
                                                let _e1206 = i_4;
                                                i_4 = (_e1206 + 1i);
                                            }
                                        }
                                        let _e1373 = cov_col;
                                        let _e1374 = cov_t;
                                        let _e1376 = chl_sum;
                                        let _e1378 = chl_night;
                                        let _e1380 = draw;
                                        cov_col = (_e1373 + (((_e1374.xyz * _e1376) * _e1378) * _e1380.up.w));
                                    }
                                }
                            }
                        }
                        let _e1385 = flags;
                        if ((_e1385 & kFlagEmissiveMap) != 0u) {
                            {
                                let _e1389 = draw;
                                let _e1392 = draw;
                                em_f = clamp(((_e1389.params.z - floor((_e1392.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                let _e1405 = v_emissive_thresh_1;
                                let _e1406 = frame;
                                let _e1410 = em_f;
                                em_g = max(step(_e1405, _e1406.sky_color.w), _e1410);
                                let _e1413 = em_g;
                                if (_e1413 > 0.002f) {
                                    {
                                        let _e1416 = v_uv0_1;
                                        let _e1417 = draw;
                                        em_uv = (_e1416 * _e1417.tint.xy);
                                        let _e1422 = flags;
                                        if ((_e1422 & kFlagLightMap) != 0u) {
                                            let _e1426 = em_uv;
                                            let _e1427 = textureSample(layer_c_tex, layer_c_smp, _e1426);
                                            local_40 = _e1427.xyz;
                                        } else {
                                            let _e1429 = em_uv;
                                            let _e1430 = textureSample(light_map_tex, light_map_smp, _e1429);
                                            local_40 = _e1430.xyz;
                                        }
                                        let _e1433 = local_40;
                                        em = _e1433;
                                        let _e1435 = cov_col;
                                        let _e1436 = em;
                                        let _e1437 = em_g;
                                        let _e1441 = draw;
                                        cov_col = (_e1435 + (((_e1436 * _e1437) * 1.6f) * _e1441.up.w));
                                    }
                                }
                            }
                        }
                        let _e1446 = cov_col;
                        let _e1447 = cov_eye_dist;
                        let _e1448 = cov_view;
                        let _e1450 = cov_up;
                        let _e1451 = cov_sun;
                        let _e1452 = apply_haze_dir(_e1446, _e1447, -(_e1448), _e1450, _e1451);
                        cov_col = _e1452;
                        let _e1453 = cov_col;
                        let _e1454 = out_rgb(_e1453);
                        let _e1455 = early_a2c_alpha;
                        out_color = vec4<f32>(_e1454.x, _e1454.y, _e1454.z, _e1455);
                        return;
                    }
                } else {
                    {
                        let _e1462 = flags;
                        if ((kWorldPassMode != 2i) && ((_e1462 & kFlagUnlitVertexColor) != 0u)) {
                            {
                                let _e1467 = flags;
                                if ((_e1467 & kFlagTextured) != 0u) {
                                    {
                                        let _e1471 = draw;
                                        up_led = normalize(_e1471.up.xyz);
                                        let _e1476 = draw;
                                        sun_led = normalize(_e1476.sun.xyz);
                                        let _e1481 = frame;
                                        t_led = max(_e1481.env_basis_x.w, 0f);
                                        let _e1487 = draw;
                                        mask_rep = clamp(_e1487.tint.z, 4f, 128f);
                                        let _e1494 = v_uv0_1;
                                        anim_uv = _e1494;
                                        let _e1498 = draw;
                                        if (_e1498.tint.w < 1.5f) {
                                            {
                                                let _e1507 = t_led;
                                                if (_e1507 < 1.5f) {
                                                    {
                                                        row_idx = 0i;
                                                        let _e1513 = t_led;
                                                        beat = (1f + (0.3f * exp((-(fract((_e1513 / 1.5f))) * 4f))));
                                                    }
                                                } else {
                                                    let _e1523 = t_led;
                                                    if (_e1523 < 3f) {
                                                        {
                                                            row_idx = 1i;
                                                            let _e1529 = t_led;
                                                            beat = (1f + (0.3f * exp((-(fract(((_e1529 - 1.5f) / 1.5f))) * 4f))));
                                                        }
                                                    } else {
                                                        let _e1541 = t_led;
                                                        if (_e1541 < 4f) {
                                                            {
                                                                row_idx = 2i;
                                                                let _e1547 = t_led;
                                                                beat = (1.05f + (0.38f * exp((-(fract(_e1547)) * 4.5f))));
                                                            }
                                                        } else {
                                                            let _e1555 = t_led;
                                                            if (_e1555 < 5f) {
                                                                {
                                                                    row_idx = 3i;
                                                                    let _e1561 = t_led;
                                                                    beat = (1.1f + (0.42f * exp((-(fract(_e1561)) * 4.5f))));
                                                                }
                                                            } else {
                                                                let _e1569 = t_led;
                                                                if (_e1569 < 6f) {
                                                                    {
                                                                        row_idx = 4i;
                                                                        let _e1575 = t_led;
                                                                        beat = (1.15f + (0.48f * exp((-(fract(_e1575)) * 4.5f))));
                                                                    }
                                                                } else {
                                                                    let _e1583 = t_led;
                                                                    if (_e1583 < 10.5f) {
                                                                        {
                                                                            let _e1587 = t_led;
                                                                            row_idx = (5i + i32(floor((fract((_e1587 * 2.5f)) * 2f))));
                                                                            let _e1598 = t_led;
                                                                            beat = (1.25f + (0.3f * sin((_e1598 * 15.707963f))));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            row_idx = 7i;
                                                                            let _e1607 = t_led;
                                                                            beat = (0.95f + (0.08f * sin((_e1607 * 2.2f))));
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e1613 = v_uv0_1;
                                                let _e1615 = v_uv0_1;
                                                let _e1617 = row_idx;
                                                anim_uv = vec2<f32>(_e1613.x, fract((_e1615.y + (f32(_e1617) * 0.125f))));
                                                let _e1625 = beat;
                                                emissive_boost = (1.55f * _e1625);
                                            }
                                        } else {
                                            {
                                                let _e1627 = t_led;
                                                let _e1630 = floor((_e1627 * 0.75f));
                                                frame_idx = i32((_e1630 - (floor((_e1630 / 16f)) * 16f)));
                                                let _e1638 = frame_idx;
                                                col_i = (_e1638 % 8i);
                                                let _e1642 = frame_idx;
                                                row_i = (_e1642 / 8i);
                                                let _e1646 = v_uv0_1;
                                                let _e1648 = col_i;
                                                let _e1654 = v_uv0_1;
                                                let _e1656 = row_i;
                                                anim_uv = vec2<f32>(fract((_e1646.x + (f32(_e1648) * 0.125f))), fract((_e1654.y + (f32(_e1656) * 0.5f))));
                                                emissive_boost = 1.3f;
                                            }
                                        }
                                        let _e1664 = anim_uv;
                                        let _e1665 = textureSample(albedo_tex, albedo_smp, _e1664);
                                        led_rgb = _e1665.xyz;
                                        let _e1668 = flags;
                                        if ((_e1668 & kFlagVertexBlend) != 0u) {
                                            {
                                                let _e1672 = v_uv0_1;
                                                let _e1673 = mask_rep;
                                                let _e1675 = textureSample(layer_b_tex, layer_b_smp, (_e1672 * _e1673));
                                                mask_rgb = _e1675.xyz;
                                                let _e1678 = mask_rgb;
                                                mask_luma = clamp(dot(_e1678, vec3(0.3333f)), 0f, 1f);
                                                let _e1686 = led_rgb;
                                                let _e1689 = mask_luma;
                                                led_rgb = (_e1686 * mix(0.62f, 1.18f, _e1689));
                                            }
                                        }
                                        let _e1692 = led_rgb;
                                        let _e1693 = emissive_boost;
                                        let _e1695 = draw;
                                        led_col = ((_e1692 * _e1693) * _e1695.up.w);
                                        let _e1700 = led_col;
                                        let _e1701 = v_position_1;
                                        let _e1702 = up_led;
                                        let _e1703 = sun_led;
                                        let _e1704 = apply_haze(_e1700, _e1701, _e1702, _e1703);
                                        led_col = _e1704;
                                        let _e1705 = led_col;
                                        let _e1706 = out_rgb(_e1705);
                                        if kLinearOut {
                                            local_41 = 0f;
                                        } else {
                                            local_41 = 1f;
                                        }
                                        let _e1710 = local_41;
                                        out_color = vec4<f32>(_e1706.x, _e1706.y, _e1706.z, _e1710);
                                        return;
                                    }
                                } else {
                                    let _e1715 = draw;
                                    if (_e1715.params.w > 1.5f) {
                                        {
                                            let _e1720 = v_colour_1;
                                            t_lo = clamp(((_e1720.x - 0.17255f) / 0.58039f), 0f, 1f);
                                            let _e1734 = t_lo;
                                            g_expected = (0.57647f + (0.06667f * _e1734));
                                            let _e1738 = g_expected;
                                            let _e1739 = v_colour_1;
                                            t_hi = clamp(((_e1738 - _e1739.y) / 0.4902f), 0f, 1f);
                                            let _e1751 = t_lo;
                                            let _e1752 = t_hi;
                                            u_heat = (0.5f * (_e1751 + _e1752));
                                            let _e1776 = srgb_green;
                                            let _e1777 = srgb_yellow;
                                            let _e1780 = u_heat;
                                            srgb_col = mix(_e1776, _e1777, vec3(smoothstep(0f, 0.48f, _e1780)));
                                            let _e1785 = srgb_col;
                                            let _e1786 = srgb_orange;
                                            let _e1789 = u_heat;
                                            srgb_col = mix(_e1785, _e1786, vec3(smoothstep(0.46f, 0.76f, _e1789)));
                                            let _e1793 = srgb_col;
                                            let _e1794 = srgb_red;
                                            let _e1797 = u_heat;
                                            srgb_col = mix(_e1793, _e1794, vec3(smoothstep(0.72f, 1f, _e1797)));
                                            let _e1805 = v_uv0_1;
                                            au = abs(_e1805.x);
                                            let _e1809 = v_uv0_1;
                                            let _e1811 = au;
                                            let _e1812 = kChevronSweep;
                                            chev_s = (_e1809.y + (_e1811 * _e1812));
                                            let _e1816 = chev_s;
                                            let _e1817 = kChevronPitch;
                                            cell_u = (_e1816 / _e1817);
                                            let _e1820 = cell_u;
                                            phase = f32(fract(_e1820));
                                            let _e1824 = cell_u;
                                            let _e1825 = fwidth(_e1824);
                                            aa_s = max(_e1825, 0.012f);
                                            let _e1829 = v_uv0_1;
                                            let _e1831 = fwidth(_e1829.x);
                                            aa_u = f32(max(_e1831, 0.014f));
                                            let _e1838 = aa_u;
                                            let _e1841 = aa_u;
                                            let _e1843 = au;
                                            lat_ribbon = (1f - smoothstep((0.6f - _e1838), (0.96f + _e1841), _e1843));
                                            let _e1850 = au;
                                            spine_soft = (1f - smoothstep(0f, 0.72f, _e1850));
                                            let _e1855 = aa_u;
                                            let _e1858 = au;
                                            let _e1863 = aa_u;
                                            let _e1865 = au;
                                            edge_frame = (smoothstep((0.76f - _e1855), 0.88f, _e1858) * (1f - smoothstep(0.9f, (0.98f + _e1863), _e1865)));
                                            let _e1870 = au;
                                            wing_taper = (_e1870 * 0.055f);
                                            let _e1875 = wing_taper;
                                            let _e1877 = aa_s;
                                            let _e1882 = wing_taper;
                                            let _e1884 = aa_s;
                                            let _e1888 = phase;
                                            back_edge = smoothstep(((0.46f + _e1875) - (_e1877 * 0.85f)), ((0.51f + _e1882) + (_e1884 * 0.85f)), _e1888);
                                            let _e1893 = aa_s;
                                            let _e1898 = aa_s;
                                            let _e1902 = phase;
                                            front_edge = (1f - smoothstep((0.84f - (_e1893 * 0.85f)), (0.89f + (_e1898 * 0.85f)), _e1902));
                                            let _e1906 = back_edge;
                                            let _e1907 = front_edge;
                                            chev_raw = (_e1906 * _e1907);
                                            let _e1912 = aa_s;
                                            far_filter = smoothstep(0.18f, 0.48f, _e1912);
                                            let _e1915 = chev_raw;
                                            let _e1917 = far_filter;
                                            chev_mask = mix(_e1915, 0.38f, _e1917);
                                            let _e1922 = aa_u;
                                            let _e1925 = aa_u;
                                            let _e1927 = au;
                                            chev_lat = (1f - smoothstep((0.74f - _e1922), (0.94f + _e1925), _e1927));
                                            let _e1931 = chev_mask;
                                            let _e1932 = chev_lat;
                                            chev = (_e1931 * _e1932);
                                            let _e1937 = phase;
                                            let _e1939 = front_edge;
                                            let _e1942 = far_filter;
                                            let _e1945 = chev_lat;
                                            lead_rim = (((smoothstep(0.68f, 0.85f, _e1937) * _e1939) * (1f - _e1942)) * _e1945);
                                            let _e1948 = lead_rim;
                                            let _e1951 = chev;
                                            let _e1955 = spine_soft;
                                            highlight = clamp((((_e1948 * 0.42f) + (_e1951 * 0.18f)) + (_e1955 * 0.1f)), 0f, 0.55f);
                                            let _e1963 = srgb_col;
                                            let _e1964 = srgb_col;
                                            let _e1973 = highlight;
                                            srgb_lit = mix(_e1963, min((_e1964 + vec3<f32>(0.18f, 0.18f, 0.16f)), vec3(1f)), vec3(_e1973));
                                            let _e1977 = srgb_lit;
                                            let _e1980 = edge_frame;
                                            srgb_lit = (_e1977 * (1f - (0.35f * _e1980)));
                                            let _e1984 = srgb_lit;
                                            lin_col = pow(max(_e1984, vec3(0f)), vec3(2.2f));
                                            let _e1992 = frame;
                                            night_k = clamp(_e1992.sky_color.w, 0f, 1f);
                                            let _e2001 = night_k;
                                            tod_gain = mix(2.15f, 0.92f, _e2001);
                                            let _e2008 = u_heat;
                                            brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e2008));
                                            let _e2012 = lat_ribbon;
                                            let _e2015 = spine_soft;
                                            let _e2019 = edge_frame;
                                            ribbon_a = ((_e2012 * (0.34f + (0.12f * _e2015))) + (_e2019 * 0.22f));
                                            let _e2024 = chev;
                                            chev_a = (_e2024 * 0.56f);
                                            let _e2028 = ribbon_a;
                                            let _e2029 = chev_a;
                                            let _e2031 = brake_presence;
                                            shape_a = clamp(((_e2028 + _e2029) * _e2031), 0f, 0.9f);
                                            let _e2037 = shape_a;
                                            let _e2038 = v_colour_1;
                                            a_3 = (_e2037 * _e2038.w);
                                            let _e2042 = a_3;
                                            if (_e2042 > 0.004f) {
                                                let _e2045 = lin_col;
                                                let _e2046 = draw;
                                                let _e2050 = tod_gain;
                                                let _e2052 = out_rgb(((_e2045 * _e2046.up.w) * _e2050));
                                                local_42 = _e2052;
                                            } else {
                                                local_42 = vec3(0f);
                                            }
                                            let _e2056 = local_42;
                                            encoded = _e2056;
                                            let _e2058 = encoded;
                                            let _e2059 = a_3;
                                            let _e2060 = (_e2058 * _e2059);
                                            let _e2061 = a_3;
                                            out_color = vec4<f32>(_e2060.x, _e2060.y, _e2060.z, _e2061);
                                            return;
                                        }
                                    } else {
                                        {
                                            let _e2066 = v_colour_1;
                                            c_12 = pow(_e2066.xyz, vec3(2.2f));
                                            let _e2072 = c_12;
                                            let _e2073 = draw;
                                            let _e2077 = out_rgb((_e2072 * _e2073.up.w));
                                            encoded_1 = _e2077;
                                            let _e2079 = v_colour_1;
                                            a_4 = _e2079.w;
                                            let _e2082 = encoded_1;
                                            let _e2083 = a_4;
                                            let _e2084 = (_e2082 * _e2083);
                                            let _e2085 = a_4;
                                            out_color = vec4<f32>(_e2084.x, _e2084.y, _e2084.z, _e2085);
                                            return;
                                        }
                                    }
                                }
                            }
                        } else {
                            {
                                let _e2090 = draw;
                                up_10 = normalize(_e2090.up.xyz);
                                let _e2095 = draw;
                                sun_8 = normalize(_e2095.sun.xyz);
                                let _e2100 = frame;
                                let _e2103 = v_position_1;
                                to_eye = (_e2100.eye.xyz - _e2103);
                                let _e2106 = to_eye;
                                eye_dist = length(_e2106);
                                let _e2109 = to_eye;
                                let _e2110 = eye_dist;
                                view = vec3<f32>((_e2109 / vec3(max(_e2110, 0.0001f))));
                                let _e2118 = v_normal_1;
                                let _e2119 = v_normal_1;
                                if (dot(_e2118, _e2119) > 0.00000001f) {
                                    {
                                        let _e2123 = v_normal_1;
                                        n_geom = normalize(_e2123);
                                    }
                                } else {
                                    {
                                        let _e2125 = dp1_quad;
                                        let _e2126 = dp2_quad;
                                        fn_ = cross(_e2125, _e2126);
                                        let _e2129 = fn_;
                                        let _e2130 = fn_;
                                        if (dot(_e2129, _e2130) > 0.0000000001f) {
                                            let _e2134 = fn_;
                                            local_43 = vec3<f32>(normalize(_e2134));
                                        } else {
                                            let _e2137 = up_10;
                                            local_43 = _e2137;
                                        }
                                        let _e2139 = local_43;
                                        n_geom = _e2139;
                                    }
                                }
                                let _e2140 = blend_2;
                                let _e2142 = flags;
                                let _e2147 = flags;
                                let _e2152 = n_geom;
                                let _e2153 = view;
                                if ((((_e2140 == kCoverage) || ((_e2142 & kFlagAnimFlag) != 0u)) && ((_e2147 & kFlagBillboard) == 0u)) && (dot(_e2152, _e2153) < 0f)) {
                                    {
                                        let _e2158 = n_geom;
                                        n_geom = -(_e2158);
                                    }
                                }
                                let _e2160 = frame;
                                if (_e2160.sun_color.w >= 0f) {
                                    let _e2165 = frame;
                                    local_44 = _e2165.sun_color.xyz;
                                } else {
                                    local_44 = kSunColour;
                                }
                                let _e2169 = local_44;
                                sun_col = _e2169;
                                let _e2171 = frame;
                                if (_e2171.sun_color.w >= 0f) {
                                    let _e2176 = frame;
                                    local_45 = _e2176.sky_color.xyz;
                                } else {
                                    local_45 = kSkyColour;
                                }
                                let _e2180 = local_45;
                                sky_col = _e2180;
                                let _e2182 = frame;
                                if (_e2182.sun_color.w >= 0f) {
                                    let _e2187 = frame;
                                    local_46 = _e2187.ground_color.xyz;
                                } else {
                                    local_46 = kGroundColour;
                                }
                                let _e2191 = local_46;
                                gnd_col = _e2191;
                                let _e2193 = frame;
                                if (_e2193.sun_color.w >= 0f) {
                                    let _e2198 = frame;
                                    local_47 = clamp(_e2198.sun_color.w, 0f, 1f);
                                } else {
                                    let _e2204 = frame;
                                    local_47 = clamp(_e2204.shadow.z, 0f, 1f);
                                }
                                let _e2211 = local_47;
                                shadow_scale = _e2211;
                                let _e2215 = flags;
                                if ((kWorldPassMode == 3i) && ((_e2215 & kFlagWater) != 0u)) {
                                    {
                                        let _e2220 = frame;
                                        t_sec = _e2220.env_basis_x.w;
                                        let _e2224 = v_uv2_1;
                                        wp = _e2224;
                                        let _e2226 = frame;
                                        t_x = normalize(_e2226.env_basis_x.xyz);
                                        let _e2231 = frame;
                                        t_z = normalize(_e2231.env_basis_z.xyz);
                                        let _e2236 = t_x;
                                        let _e2237 = n_geom;
                                        let _e2238 = t_x;
                                        let _e2239 = n_geom;
                                        t_proj = (_e2236 - (_e2237 * dot(_e2238, _e2239)));
                                        let _e2244 = t_proj;
                                        let _e2245 = t_proj;
                                        if (dot(_e2244, _e2245) > 0.0001f) {
                                            let _e2249 = t_proj;
                                            local_48 = normalize(_e2249);
                                        } else {
                                            let _e2251 = t_z;
                                            local_48 = _e2251;
                                        }
                                        let _e2253 = local_48;
                                        t_hat = _e2253;
                                        let _e2255 = n_geom;
                                        let _e2256 = t_hat;
                                        b_hat = normalize(cross(_e2255, _e2256));
                                        let _e2260 = uv0_dx_quad;
                                        let _e2262 = uv0_dy_quad;
                                        has_authored_flow_uv = ((length(_e2260) + length(_e2262)) > 0.00001f);
                                        let _e2268 = n_geom;
                                        nw = _e2268;
                                        let _e2270 = flags;
                                        if ((_e2270 & kFlagNormalMap) != 0u) {
                                            {
                                                let _e2276 = has_authored_flow_uv;
                                                if _e2276 {
                                                    {
                                                        let _e2277 = v_uv0_1;
                                                        let _e2280 = t_sec;
                                                        wuv_a = ((_e2277 * 50f) + (_e2280 * vec2<f32>(0.1f, 0.01f)));
                                                        let _e2286 = v_uv0_1;
                                                        let _e2289 = t_sec;
                                                        wuv_b = ((_e2286 * 30f) + (_e2289 * vec2<f32>(0.1f, 0.015f)));
                                                    }
                                                } else {
                                                    {
                                                        let _e2295 = wp;
                                                        let _e2298 = t_sec;
                                                        wuv_a = ((_e2295 * 0.145f) + (_e2298 * vec2<f32>(0.1f, 0.01f)));
                                                        let _e2304 = wp;
                                                        let _e2307 = t_sec;
                                                        wuv_b = ((_e2304 * 0.09f) + (_e2307 * vec2<f32>(0.1f, 0.015f)));
                                                    }
                                                }
                                                let _e2313 = wuv_a;
                                                let _e2314 = textureSample(normal_map_tex, normal_map_smp, _e2313);
                                                na = _e2314.xy;
                                                let _e2317 = flags;
                                                if ((_e2317 & kFlagWaterNormalB) != 0u) {
                                                    let _e2321 = wuv_b;
                                                    let _e2322 = textureSample(layer_b_tex, layer_b_smp, _e2321);
                                                    local_49 = _e2322.xy;
                                                } else {
                                                    let _e2324 = wuv_b;
                                                    let _e2325 = textureSample(normal_map_tex, normal_map_smp, _e2324);
                                                    local_49 = _e2325.xy;
                                                }
                                                let _e2328 = local_49;
                                                nb = _e2328;
                                                let _e2330 = nb;
                                                let _e2331 = na;
                                                let _e2332 = water_overlay(_e2330, _e2331);
                                                nm = _e2332;
                                                let _e2335 = nm;
                                                t_xy = ((2f * _e2335) - vec2(1f));
                                                let _e2342 = t_xy;
                                                let _e2343 = t_xy;
                                                t_zn = sqrt(max((1f - dot(_e2342, _e2343)), 0f));
                                                let _e2350 = t_hat;
                                                let _e2352 = t_xy;
                                                let _e2355 = b_hat;
                                                let _e2356 = t_xy;
                                                let _e2360 = n_geom;
                                                let _e2361 = t_zn;
                                                n_ts = normalize((((-(_e2350) * _e2352.x) + (_e2355 * _e2356.y)) + (_e2360 * _e2361)));
                                                let _e2366 = n_geom;
                                                let _e2367 = n_ts;
                                                nw = normalize(mix(_e2366, _e2367, vec3(0.1f)));
                                            }
                                        } else {
                                            {
                                                let _e2372 = wp;
                                                let _e2377 = t_sec;
                                                s0_ = (dot(_e2372, vec2<f32>(0.82f, 0.28f)) - (_e2377 * 1.25f));
                                                let _e2382 = wp;
                                                let _e2388 = t_sec;
                                                s1_ = (dot(_e2382, vec2<f32>(-0.44f, 1.18f)) - (_e2388 * 1.65f));
                                                let _e2394 = s0_;
                                                let _e2400 = s1_;
                                                let _e2407 = s0_;
                                                let _e2413 = s1_;
                                                grad = vec2<f32>((((0.82f * cos(_e2394)) * 0.08f) - ((0.44f * cos(_e2400)) * 0.06f)), (((0.28f * cos(_e2407)) * 0.08f) + ((1.18f * cos(_e2413)) * 0.06f)));
                                                let _e2421 = n_geom;
                                                let _e2422 = t_hat;
                                                let _e2423 = grad;
                                                let _e2426 = b_hat;
                                                let _e2427 = grad;
                                                nw = normalize((_e2421 + ((_e2422 * _e2423.x) + (_e2426 * _e2427.y))));
                                            }
                                        }
                                        let _e2435 = view;
                                        let _e2436 = nw;
                                        fresnel = clamp((0.6f * (1f - abs(dot(_e2435, _e2436)))), 0f, 1f);
                                        let _e2445 = view;
                                        let _e2447 = nw;
                                        r_dir = reflect(-(_e2445), _e2447);
                                        let _e2450 = r_dir;
                                        let _e2451 = up_10;
                                        r_up = dot(_e2450, _e2451);
                                        let _e2454 = r_up;
                                        if (_e2454 < 0.02f) {
                                            {
                                                let _e2457 = r_dir;
                                                let _e2458 = up_10;
                                                let _e2460 = r_up;
                                                r_dir = normalize((_e2457 + (_e2458 * (0.02f - _e2460))));
                                            }
                                        }
                                        let _e2465 = frame;
                                        if (_e2465.shadow_far_bias.z > 0.5f) {
                                            let _e2470 = r_dir;
                                            let _e2471 = render_to_game_dir(_e2470);
                                            let _e2473 = textureSampleLevel(environment_tex, environment_smp, _e2471, 0.25f);
                                            let _e2476 = sanitize_hdr(_e2473.xyz, 32f);
                                            local_50 = _e2476;
                                        } else {
                                            let _e2477 = r_dir;
                                            let _e2478 = up_10;
                                            let _e2479 = sun_8;
                                            let _e2480 = sky_colour(_e2477, _e2478, _e2479);
                                            let _e2482 = sanitize_hdr(_e2480, 32f);
                                            local_50 = _e2482;
                                        }
                                        let _e2484 = local_50;
                                        refl = _e2484;
                                        let _e2487 = sky_col;
                                        let _e2490 = gnd_col;
                                        amb_w = ((0.7f * _e2487) + (0.3f * _e2490));
                                        let _e2494 = amb_w;
                                        let _e2495 = sun_col;
                                        e_lit = clamp((_e2494 + _e2495), vec3(0f), vec3(1f));
                                        let _e2511 = fresnel;
                                        c_body = mix(vec3<f32>(0.00121f, 0.00121f, 0.00182f), vec3<f32>(0.04971f, 0.05448f, 0.0648f), vec3(_e2511));
                                        let _e2515 = e_lit;
                                        let _e2516 = c_body;
                                        let _e2517 = refl;
                                        let _e2518 = fresnel;
                                        c_base = (_e2515 * (_e2516 + ((_e2517 * _e2518) * 0.9f)));
                                        let _e2528 = up_10;
                                        let _e2529 = sun_8;
                                        sun_above = smoothstep(-0.04f, 0.14f, dot(_e2528, _e2529));
                                        let _e2533 = view;
                                        let _e2534 = sun_8;
                                        let _e2535 = safe_half_vec(_e2533, _e2534);
                                        h_w = _e2535;
                                        let _e2537 = nw;
                                        let _e2538 = h_w;
                                        nh_3 = clamp(dot(_e2537, _e2538), 0f, 1f);
                                        let _e2544 = shadow_scale;
                                        if (_e2544 > 0.001f) {
                                            let _e2548 = v_position_1;
                                            let _e2549 = n_geom;
                                            let _e2550 = sun_shadow_pcf(_e2548, _e2549);
                                            let _e2551 = shadow_scale;
                                            local_51 = mix(1f, _e2550, _e2551);
                                        } else {
                                            local_51 = 1f;
                                        }
                                        let _e2555 = local_51;
                                        shade_w = _e2555;
                                        let _e2557 = sun_col;
                                        let _e2558 = nh_3;
                                        let _e2560 = safe_spec_pow_hp(_e2558, 1300f);
                                        let _e2564 = fresnel;
                                        let _e2569 = shade_w;
                                        let _e2571 = sun_above;
                                        spec_col = ((((_e2557 * f32(_e2560)) * ((0.2f * _e2564) * 8f)) * _e2569) * _e2571);
                                        let _e2574 = c_base;
                                        let _e2575 = spec_col;
                                        w_col = (_e2574 + _e2575);
                                        if kMobileFast {
                                            local_52 = 4i;
                                        } else {
                                            local_52 = 24i;
                                        }
                                        let _e2581 = local_52;
                                        hl_cap_w = _e2581;
                                        let _e2583 = headlights;
                                        let _e2589 = hl_cap_w;
                                        hl_count_w = min(i32((_e2583.count_night.x + 0.5f)), _e2589);
                                        let _e2592 = headlights;
                                        hl_night_w = _e2592.count_night.y;
                                        let _e2597 = hl_count_w;
                                        let _e2601 = hl_night_w;
                                        if kMobileFast {
                                            local_53 = 0.02f;
                                        } else {
                                            local_53 = 0.004f;
                                        }
                                        let _e2605 = local_53;
                                        let _e2609 = eye_dist;
                                        if (((!(kEnvProbe) && (_e2597 > 0i)) && (_e2601 > _e2605)) && (!(kMobileFast) || (_e2609 < 110f))) {
                                            {
                                                loop {
                                                    let _e2619 = i_5;
                                                    let _e2620 = hl_count_w;
                                                    if !((_e2619 < _e2620)) {
                                                        break;
                                                    }
                                                    {
                                                        let _e2626 = i_5;
                                                        let _e2629 = headlights.beams[_e2626];
                                                        origin_1 = _e2629.origin_range.xyz;
                                                        let _e2633 = i_5;
                                                        let _e2636 = headlights.beams[_e2633];
                                                        range_1 = _e2636.origin_range.w;
                                                        let _e2640 = v_position_1;
                                                        let _e2641 = origin_1;
                                                        to_p_1 = (_e2640 - _e2641);
                                                        let _e2644 = to_p_1;
                                                        let _e2645 = to_p_1;
                                                        d2_1 = dot(_e2644, _e2645);
                                                        let _e2648 = d2_1;
                                                        let _e2649 = range_1;
                                                        let _e2650 = range_1;
                                                        let _e2653 = d2_1;
                                                        if ((_e2648 >= (_e2649 * _e2650)) || (_e2653 < 0.04f)) {
                                                            continue;
                                                        }
                                                        let _e2657 = i_5;
                                                        let _e2660 = headlights.beams[_e2657];
                                                        bdir = _e2660.dir_power.xyz;
                                                        let _e2664 = to_p_1;
                                                        let _e2665 = bdir;
                                                        if (dot(_e2664, _e2665) <= 0.15f) {
                                                            continue;
                                                        }
                                                        let _e2669 = i_5;
                                                        let _e2672 = headlights.beams[_e2669];
                                                        let _e2674 = v_position_1;
                                                        c_13 = (_e2672.proj * vec4<f32>(_e2674.x, _e2674.y, _e2674.z, 1f));
                                                        let _e2682 = c_13;
                                                        if (_e2682.w <= 0.05f) {
                                                            continue;
                                                        }
                                                        let _e2686 = c_13;
                                                        let _e2688 = c_13;
                                                        buv_1 = (((_e2686.xy / vec2(_e2688.w)) * 0.5f) + vec2(0.5f));
                                                        let _e2698 = buv_1;
                                                        let _e2702 = buv_1;
                                                        let _e2707 = buv_1;
                                                        let _e2712 = buv_1;
                                                        if ((((_e2698.x <= 0f) || (_e2702.x >= 1f)) || (_e2707.y <= 0f)) || (_e2712.y >= 1f)) {
                                                            continue;
                                                        }
                                                        let _e2717 = buv_1;
                                                        let _e2718 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2717);
                                                        ck_1 = _e2718;
                                                        let _e2720 = ck_1;
                                                        let _e2722 = ck_1;
                                                        let _e2725 = ck_1;
                                                        let _e2728 = ck_1;
                                                        pattern = (max(max(_e2720.x, _e2722.y), _e2725.z) * max(_e2728.w, 0.25f));
                                                        let _e2734 = d2_1;
                                                        dist_1 = sqrt(_e2734);
                                                        let _e2738 = dist_1;
                                                        let _e2739 = range_1;
                                                        att_1 = pow(clamp((1f - (_e2738 / _e2739)), 0f, 1f), 1.35f);
                                                        let _e2750 = buv_1;
                                                        let _e2756 = buv_1;
                                                        let _e2763 = buv_1;
                                                        let _e2770 = buv_1;
                                                        edge = (((smoothstep(0f, 0.08f, _e2750.x) * (1f - smoothstep(0.92f, 1f, _e2756.x))) * smoothstep(0f, 0.08f, _e2763.y)) * (1f - smoothstep(0.92f, 1f, _e2770.y)));
                                                        let _e2776 = to_p_1;
                                                        let _e2778 = dist_1;
                                                        l_w = vec3<f32>((-(_e2776) / vec3(_e2778)));
                                                        let _e2783 = nw;
                                                        let _e2784 = l_w;
                                                        nl_hl_1 = max(dot(_e2783, _e2784), 0f);
                                                        let _e2792 = n_geom;
                                                        let _e2793 = l_w;
                                                        let _e2798 = nl_hl_1;
                                                        facing_1 = (smoothstep(-0.05f, 0.02f, dot(_e2792, _e2793)) * mix(0.28f, 1f, _e2798));
                                                        let _e2802 = view;
                                                        let _e2803 = l_w;
                                                        let _e2804 = safe_half_vec(_e2802, _e2803);
                                                        h_hl = _e2804;
                                                        let _e2806 = nw;
                                                        let _e2807 = h_hl;
                                                        let _e2810 = safe_spec_pow(dot(_e2806, _e2807), 48f);
                                                        spec_hl = (f32(_e2810) * 0.65f);
                                                        let _e2815 = i_5;
                                                        let _e2818 = headlights.beams[_e2815];
                                                        let _e2821 = pattern;
                                                        let _e2822 = att_1;
                                                        let _e2824 = edge;
                                                        let _e2826 = i_5;
                                                        let _e2829 = headlights.beams[_e2826];
                                                        beam_c = (_e2818.color.xyz * (((_e2821 * _e2822) * _e2824) * _e2829.dir_power.w));
                                                        let _e2835 = hl_w_sum;
                                                        let _e2836 = beam_c;
                                                        let _e2841 = facing_1;
                                                        let _e2843 = spec_hl;
                                                        let _e2847 = fresnel;
                                                        hl_w_sum = (_e2835 + (_e2836 * ((vec3<f32>(0.08f, 0.14f, 0.15f) * _e2841) + (vec3(_e2843) * (0.35f + (0.65f * _e2847))))));
                                                    }
                                                    continuing {
                                                        let _e2623 = i_5;
                                                        i_5 = (_e2623 + 1i);
                                                    }
                                                }
                                                let _e2854 = w_col;
                                                let _e2855 = hl_w_sum;
                                                let _e2856 = hl_night_w;
                                                w_col = (_e2854 + (_e2855 * _e2856));
                                            }
                                        }
                                        let _e2859 = w_col;
                                        let _e2860 = draw;
                                        w_col = (_e2859 * _e2860.up.w);
                                        let _e2864 = w_col;
                                        let _e2865 = v_position_1;
                                        let _e2866 = up_10;
                                        let _e2867 = sun_8;
                                        let _e2868 = apply_haze(_e2864, _e2865, _e2866, _e2867);
                                        w_col = _e2868;
                                        let _e2869 = w_col;
                                        let _e2870 = out_rgb(_e2869);
                                        w_enc = _e2870;
                                        let _e2872 = has_authored_flow_uv;
                                        let _e2874 = v_colour_1;
                                        let _e2879 = v_colour_1;
                                        let _e2884 = v_colour_1;
                                        let _e2889 = v_colour_1;
                                        is_fallback_water = ((((!(_e2872) && (_e2874.x > 0.995f)) && (_e2879.y > 0.995f)) && (_e2884.z > 0.995f)) && (_e2889.w > 0.995f));
                                        let _e2895 = is_fallback_water;
                                        if _e2895 {
                                            local_54 = 0.72f;
                                        } else {
                                            let _e2897 = v_colour_1;
                                            local_54 = clamp(_e2897.y, 0f, 1f);
                                        }
                                        let _e2903 = local_54;
                                        base_opac = _e2903;
                                        let _e2905 = base_opac;
                                        let _e2907 = fresnel;
                                        wa = clamp(mix(_e2905, 1f, _e2907), 0f, 1f);
                                        let _e2913 = blend_2;
                                        let _e2915 = wa;
                                        if ((_e2913 == kAlpha) && (_e2915 < 0.004f)) {
                                            discard;
                                        }
                                        let _e2919 = blend_2;
                                        if (_e2919 == kAlpha) {
                                            let _e2921 = w_enc;
                                            let _e2922 = wa;
                                            let _e2923 = (_e2921 * _e2922);
                                            let _e2924 = wa;
                                            local_55 = vec4<f32>(_e2923.x, _e2923.y, _e2923.z, _e2924);
                                        } else {
                                            let _e2929 = w_enc;
                                            local_55 = vec4<f32>(_e2929.x, _e2929.y, _e2929.z, 1f);
                                        }
                                        let _e2936 = local_55;
                                        out_color = _e2936;
                                        return;
                                    }
                                } else {
                                    {
                                        let _e2954 = v_uv0_1;
                                        let _e2955 = draw;
                                        uv_b_saved = (_e2954 * _e2955.tint.zw);
                                        let _e2971 = flags;
                                        if ((_e2971 & kFlagTextured) != 0u) {
                                            {
                                                let _e2982 = frame;
                                                hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e2982.shadow_bias.z > 0.5f));
                                                let _e2989 = hex_global;
                                                let _e2990 = flags;
                                                let _e2998 = flags;
                                                if ((_e2989 && ((_e2990 & 12u) != 0u)) && ((_e2998 & 1048608u) == 0u)) {
                                                    {
                                                        let _e3008 = n_geom;
                                                        let _e3009 = up_10;
                                                        ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e3008, _e3009)));
                                                        let _e3017 = eye_dist;
                                                        dist_w = (1f - smoothstep(180f, 220f, f32(_e3017)));
                                                        let _e3022 = ny_w;
                                                        let _e3023 = dist_w;
                                                        hex_blend = (_e3022 * _e3023);
                                                    }
                                                }
                                                let _e3025 = hex_blend;
                                                use_hex = (_e3025 > 0.001f);
                                                let _e3028 = v_uv0_1;
                                                let _e3029 = draw;
                                                uv_a = (_e3028 * _e3029.tint.xy);
                                                let _e3034 = hex_global;
                                                if _e3034 {
                                                    {
                                                        let _e3035 = uv0_dx_quad;
                                                        let _e3036 = draw;
                                                        uv_a_dx = (_e3035 * _e3036.tint.xy);
                                                        let _e3041 = uv0_dy_quad;
                                                        let _e3042 = draw;
                                                        uv_a_dy = (_e3041 * _e3042.tint.xy);
                                                        let _e3047 = use_hex;
                                                        if _e3047 {
                                                            {
                                                                loop {
                                                                    {
                                                                        let _e3049 = uv_a;
                                                                        let _e3052 = hex_tile_setup(_e3049, (&_bw));
                                                                        hex_a = _e3052;
                                                                        let _e3053 = hex_a;
                                                                        let _e3055 = hex_a;
                                                                        let _e3057 = uv_a_dx;
                                                                        let _e3058 = hex_rot_v(_e3055.cs1_, _e3057);
                                                                        let _e3059 = hex_a;
                                                                        let _e3061 = uv_a_dy;
                                                                        let _e3062 = hex_rot_v(_e3059.cs1_, _e3061);
                                                                        let _e3063 = textureSampleGrad(albedo_tex, albedo_smp, _e3053.uv1_, _e3058, _e3062);
                                                                        _c1_ = _e3063;
                                                                        let _e3065 = hex_a;
                                                                        let _e3067 = hex_a;
                                                                        let _e3069 = uv_a_dx;
                                                                        let _e3070 = hex_rot_v(_e3067.cs2_, _e3069);
                                                                        let _e3071 = hex_a;
                                                                        let _e3073 = uv_a_dy;
                                                                        let _e3074 = hex_rot_v(_e3071.cs2_, _e3073);
                                                                        let _e3075 = textureSampleGrad(albedo_tex, albedo_smp, _e3065.uv2_, _e3070, _e3074);
                                                                        _c2_ = _e3075;
                                                                        let _e3077 = hex_a;
                                                                        let _e3079 = hex_a;
                                                                        let _e3081 = uv_a_dx;
                                                                        let _e3082 = hex_rot_v(_e3079.cs3_, _e3081);
                                                                        let _e3083 = hex_a;
                                                                        let _e3085 = uv_a_dy;
                                                                        let _e3086 = hex_rot_v(_e3083.cs3_, _e3085);
                                                                        let _e3087 = textureSampleGrad(albedo_tex, albedo_smp, _e3077.uv3_, _e3082, _e3086);
                                                                        _c3_ = _e3087;
                                                                        let _e3089 = _c1_;
                                                                        let _e3090 = _c2_;
                                                                        let _e3091 = _c3_;
                                                                        let _e3092 = _bw;
                                                                        let _e3093 = hex_tile_weights(_e3089, _e3090, _e3091, _e3092);
                                                                        hex_w_a = _e3093;
                                                                        let _e3094 = _c1_;
                                                                        let _e3095 = hex_w_a;
                                                                        let _e3098 = _c2_;
                                                                        let _e3099 = hex_w_a;
                                                                        let _e3103 = _c3_;
                                                                        let _e3104 = hex_w_a;
                                                                        t_1 = (((_e3094 * _e3095.x) + (_e3098 * _e3099.y)) + (_e3103 * _e3104.z));
                                                                    }
                                                                    if true {
                                                                        break;
                                                                    }
                                                                }
                                                                let _e3110 = hex_blend;
                                                                if (_e3110 < 0.999f) {
                                                                    {
                                                                        let _e3113 = uv_a;
                                                                        let _e3114 = uv_a_dx;
                                                                        let _e3115 = uv_a_dy;
                                                                        let _e3116 = textureSampleGrad(albedo_tex, albedo_smp, _e3113, _e3114, _e3115);
                                                                        let _e3117 = t_1;
                                                                        let _e3118 = hex_blend;
                                                                        t_1 = mix(_e3116, _e3117, vec4(_e3118));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3121 = uv_a;
                                                                let _e3122 = uv_a_dx;
                                                                let _e3123 = uv_a_dy;
                                                                let _e3124 = textureSampleGrad(albedo_tex, albedo_smp, _e3121, _e3122, _e3123);
                                                                t_1 = _e3124;
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    {
                                                        let _e3127 = have_early_cutout;
                                                        if ((kWorldPassMode == 2i) && _e3127) {
                                                            let _e3129 = early_cutout_t;
                                                            local_56 = _e3129;
                                                        } else {
                                                            let _e3130 = uv_a;
                                                            let _e3131 = textureSample(albedo_tex, albedo_smp, _e3130);
                                                            local_56 = _e3131;
                                                        }
                                                        let _e3133 = local_56;
                                                        t_1 = _e3133;
                                                    }
                                                }
                                                let _e3136 = flags;
                                                if ((kWorldPassMode != 2i) && ((_e3136 & 12u) != 0u)) {
                                                    {
                                                        let _e3144 = v_uv0_1;
                                                        let _e3145 = draw;
                                                        uv_b = (_e3144 * _e3145.tint.zw);
                                                        let _e3150 = uv_b;
                                                        uv_b_saved = _e3150;
                                                        let _e3152 = hex_global;
                                                        if _e3152 {
                                                            {
                                                                let _e3153 = uv0_dx_quad;
                                                                let _e3154 = draw;
                                                                uv_b_dx = (_e3153 * _e3154.tint.zw);
                                                                let _e3159 = uv0_dy_quad;
                                                                let _e3160 = draw;
                                                                uv_b_dy = (_e3159 * _e3160.tint.zw);
                                                                let _e3165 = use_hex;
                                                                if _e3165 {
                                                                    {
                                                                        loop {
                                                                            {
                                                                                let _e3167 = uv_b;
                                                                                let _e3170 = hex_tile_setup(_e3167, (&_bw_1));
                                                                                hex_b = _e3170;
                                                                                let _e3171 = hex_b;
                                                                                let _e3173 = hex_b;
                                                                                let _e3175 = uv_b_dx;
                                                                                let _e3176 = hex_rot_v(_e3173.cs1_, _e3175);
                                                                                let _e3177 = hex_b;
                                                                                let _e3179 = uv_b_dy;
                                                                                let _e3180 = hex_rot_v(_e3177.cs1_, _e3179);
                                                                                let _e3181 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3171.uv1_, _e3176, _e3180);
                                                                                _c1_1 = _e3181;
                                                                                let _e3183 = hex_b;
                                                                                let _e3185 = hex_b;
                                                                                let _e3187 = uv_b_dx;
                                                                                let _e3188 = hex_rot_v(_e3185.cs2_, _e3187);
                                                                                let _e3189 = hex_b;
                                                                                let _e3191 = uv_b_dy;
                                                                                let _e3192 = hex_rot_v(_e3189.cs2_, _e3191);
                                                                                let _e3193 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3183.uv2_, _e3188, _e3192);
                                                                                _c2_1 = _e3193;
                                                                                let _e3195 = hex_b;
                                                                                let _e3197 = hex_b;
                                                                                let _e3199 = uv_b_dx;
                                                                                let _e3200 = hex_rot_v(_e3197.cs3_, _e3199);
                                                                                let _e3201 = hex_b;
                                                                                let _e3203 = uv_b_dy;
                                                                                let _e3204 = hex_rot_v(_e3201.cs3_, _e3203);
                                                                                let _e3205 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3195.uv3_, _e3200, _e3204);
                                                                                _c3_1 = _e3205;
                                                                                let _e3207 = _c1_1;
                                                                                let _e3208 = _c2_1;
                                                                                let _e3209 = _c3_1;
                                                                                let _e3210 = _bw_1;
                                                                                let _e3211 = hex_tile_weights(_e3207, _e3208, _e3209, _e3210);
                                                                                hex_w_b = _e3211;
                                                                                let _e3212 = _c1_1;
                                                                                let _e3213 = hex_w_b;
                                                                                let _e3216 = _c2_1;
                                                                                let _e3217 = hex_w_b;
                                                                                let _e3221 = _c3_1;
                                                                                let _e3222 = hex_w_b;
                                                                                b_2 = (((_e3212 * _e3213.x) + (_e3216 * _e3217.y)) + (_e3221 * _e3222.z));
                                                                            }
                                                                            if true {
                                                                                break;
                                                                            }
                                                                        }
                                                                        let _e3228 = hex_blend;
                                                                        if (_e3228 < 0.999f) {
                                                                            {
                                                                                let _e3231 = uv_b;
                                                                                let _e3232 = uv_b_dx;
                                                                                let _e3233 = uv_b_dy;
                                                                                let _e3234 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3231, _e3232, _e3233);
                                                                                let _e3235 = b_2;
                                                                                let _e3236 = hex_blend;
                                                                                b_2 = mix(_e3234, _e3235, vec4(_e3236));
                                                                            }
                                                                        }
                                                                    }
                                                                } else {
                                                                    {
                                                                        let _e3239 = uv_b;
                                                                        let _e3240 = uv_b_dx;
                                                                        let _e3241 = uv_b_dy;
                                                                        let _e3242 = textureSampleGrad(layer_b_tex, layer_b_smp, _e3239, _e3240, _e3241);
                                                                        b_2 = _e3242;
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3243 = uv_b;
                                                                let _e3244 = textureSample(layer_b_tex, layer_b_smp, _e3243);
                                                                b_2 = _e3244;
                                                            }
                                                        }
                                                        let _e3245 = flags;
                                                        if ((_e3245 & kFlagSplat) != 0u) {
                                                            {
                                                                let _e3249 = v_uv1_1;
                                                                let _e3250 = textureSample(splat_map_tex, splat_map_smp, _e3249);
                                                                sp = _e3250;
                                                                let _e3252 = sp;
                                                                layer_b_w = clamp(_e3252.x, 0f, 1f);
                                                                let _e3257 = t_1;
                                                                let _e3258 = b_2;
                                                                let _e3259 = layer_b_w;
                                                                t_1 = mix(_e3257, _e3258, vec4(_e3259));
                                                                let _e3262 = flags;
                                                                if ((_e3262 & kFlagLayerC) != 0u) {
                                                                    {
                                                                        let _e3266 = draw;
                                                                        tc = unpack2x16float(bitcast<u32>(_e3266.params.w));
                                                                        let _e3272 = tc;
                                                                        if (abs(_e3272.x) < 0.0001f) {
                                                                            let _e3278 = draw;
                                                                            tc.x = _e3278.tint.z;
                                                                        }
                                                                        let _e3281 = tc;
                                                                        if (abs(_e3281.y) < 0.0001f) {
                                                                            let _e3287 = draw;
                                                                            tc.y = _e3287.tint.w;
                                                                        }
                                                                        let _e3290 = v_uv0_1;
                                                                        let _e3291 = tc;
                                                                        uv_c = (_e3290 * _e3291);
                                                                        let _e3295 = hex_global;
                                                                        if _e3295 {
                                                                            {
                                                                                let _e3296 = uv0_dx_quad;
                                                                                let _e3297 = tc;
                                                                                uv_c_dx = (_e3296 * _e3297);
                                                                                let _e3300 = uv0_dy_quad;
                                                                                let _e3301 = tc;
                                                                                uv_c_dy = (_e3300 * _e3301);
                                                                                let _e3304 = use_hex;
                                                                                if _e3304 {
                                                                                    {
                                                                                        loop {
                                                                                            {
                                                                                                loop {
                                                                                                    {
                                                                                                        let _e3308 = uv_c;
                                                                                                        let _e3311 = hex_tile_setup(_e3308, (&_bw_2));
                                                                                                        _hs = _e3311;
                                                                                                        let _e3312 = _hs;
                                                                                                        let _e3314 = _hs;
                                                                                                        let _e3316 = uv_c_dx;
                                                                                                        let _e3317 = hex_rot_v(_e3314.cs1_, _e3316);
                                                                                                        let _e3318 = _hs;
                                                                                                        let _e3320 = uv_c_dy;
                                                                                                        let _e3321 = hex_rot_v(_e3318.cs1_, _e3320);
                                                                                                        let _e3322 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3312.uv1_, _e3317, _e3321);
                                                                                                        _c1_2 = _e3322;
                                                                                                        let _e3324 = _hs;
                                                                                                        let _e3326 = _hs;
                                                                                                        let _e3328 = uv_c_dx;
                                                                                                        let _e3329 = hex_rot_v(_e3326.cs2_, _e3328);
                                                                                                        let _e3330 = _hs;
                                                                                                        let _e3332 = uv_c_dy;
                                                                                                        let _e3333 = hex_rot_v(_e3330.cs2_, _e3332);
                                                                                                        let _e3334 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3324.uv2_, _e3329, _e3333);
                                                                                                        _c2_2 = _e3334;
                                                                                                        let _e3336 = _hs;
                                                                                                        let _e3338 = _hs;
                                                                                                        let _e3340 = uv_c_dx;
                                                                                                        let _e3341 = hex_rot_v(_e3338.cs3_, _e3340);
                                                                                                        let _e3342 = _hs;
                                                                                                        let _e3344 = uv_c_dy;
                                                                                                        let _e3345 = hex_rot_v(_e3342.cs3_, _e3344);
                                                                                                        let _e3346 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3336.uv3_, _e3341, _e3345);
                                                                                                        _c3_2 = _e3346;
                                                                                                        let _e3348 = _c1_2;
                                                                                                        let _e3349 = _c2_2;
                                                                                                        let _e3350 = _c3_2;
                                                                                                        let _e3351 = _bw_2;
                                                                                                        let _e3352 = hex_tile_weights(_e3348, _e3349, _e3350, _e3351);
                                                                                                        _hw = _e3352;
                                                                                                        let _e3353 = _c1_2;
                                                                                                        let _e3354 = _hw;
                                                                                                        let _e3357 = _c2_2;
                                                                                                        let _e3358 = _hw;
                                                                                                        let _e3362 = _c3_2;
                                                                                                        let _e3363 = _hw;
                                                                                                        c_14 = (((_e3353 * _e3354.x) + (_e3357 * _e3358.y)) + (_e3362 * _e3363.z));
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
                                                                                        let _e3371 = hex_blend;
                                                                                        if (_e3371 < 0.999f) {
                                                                                            {
                                                                                                let _e3374 = uv_c;
                                                                                                let _e3375 = uv_c_dx;
                                                                                                let _e3376 = uv_c_dy;
                                                                                                let _e3377 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3374, _e3375, _e3376);
                                                                                                let _e3378 = c_14;
                                                                                                let _e3379 = hex_blend;
                                                                                                c_14 = mix(_e3377, _e3378, vec4(_e3379));
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                } else {
                                                                                    {
                                                                                        let _e3382 = uv_c;
                                                                                        let _e3383 = uv_c_dx;
                                                                                        let _e3384 = uv_c_dy;
                                                                                        let _e3385 = textureSampleGrad(layer_c_tex, layer_c_smp, _e3382, _e3383, _e3384);
                                                                                        c_14 = _e3385;
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e3386 = uv_c;
                                                                                let _e3387 = textureSample(layer_c_tex, layer_c_smp, _e3386);
                                                                                c_14 = _e3387;
                                                                            }
                                                                        }
                                                                        let _e3388 = sp;
                                                                        let _e3390 = c_14;
                                                                        wc = clamp((_e3388.y * _e3390.w), 0f, 1f);
                                                                        let _e3397 = wc;
                                                                        layer_c_w = _e3397;
                                                                        let _e3398 = t_1;
                                                                        let _e3399 = c_14;
                                                                        let _e3400 = wc;
                                                                        t_1 = mix(_e3398, _e3399, vec4(_e3400));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3407 = eye_dist;
                                                                let _e3412 = flags;
                                                                let _e3417 = flags;
                                                                if (((!(kEnvProbe) && (!(kMobileFast) || (_e3407 < 50f))) && ((_e3412 & kFlagRoad) != 0u)) && ((_e3417 & kFlagRoadNoise) != 0u)) {
                                                                    {
                                                                        let _e3422 = v_uv0_1;
                                                                        let _e3425 = textureSample(splat_map_tex, splat_map_smp, (_e3422 * 0.5f));
                                                                        road_noise_luma = dot(_e3425.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                        let _e3432 = road_noise_luma;
                                                                        noise_edge = ((_e3432 - 0.5f) * 0.3f);
                                                                    }
                                                                }
                                                                let _e3437 = v_colour_1;
                                                                raw_b = clamp(_e3437.x, 0f, 1f);
                                                                let _e3445 = raw_b;
                                                                let _e3450 = raw_b;
                                                                edge_mask_b = (smoothstep(0f, 0.12f, _e3445) * (1f - smoothstep(0.88f, 1f, _e3450)));
                                                                let _e3455 = raw_b;
                                                                let _e3456 = noise_edge;
                                                                let _e3457 = edge_mask_b;
                                                                layer_b_w = clamp((_e3455 + (_e3456 * _e3457)), 0f, 1f);
                                                                let _e3463 = t_1;
                                                                let _e3464 = b_2;
                                                                let _e3465 = layer_b_w;
                                                                t_1 = mix(_e3463, _e3464, vec4(_e3465));
                                                                let _e3468 = flags;
                                                                let _e3472 = flags;
                                                                if (((_e3468 & kFlagRoad) != 0u) && ((_e3472 & kFlagLayerC) != 0u)) {
                                                                    {
                                                                        let _e3477 = draw;
                                                                        tc_1 = unpack2x16float(bitcast<u32>(_e3477.params.w));
                                                                        let _e3483 = tc_1;
                                                                        if (abs(_e3483.x) < 0.0001f) {
                                                                            let _e3489 = draw;
                                                                            tc_1.x = _e3489.tint.z;
                                                                        }
                                                                        let _e3492 = tc_1;
                                                                        if (abs(_e3492.y) < 0.0001f) {
                                                                            let _e3498 = draw;
                                                                            tc_1.y = _e3498.tint.w;
                                                                        }
                                                                        let _e3501 = v_uv0_1;
                                                                        let _e3502 = tc_1;
                                                                        let _e3504 = textureSample(layer_c_tex, layer_c_smp, (_e3501 * _e3502));
                                                                        c_15 = _e3504;
                                                                        let _e3506 = v_colour_1;
                                                                        raw_c = clamp(_e3506.y, 0f, 1f);
                                                                        let _e3514 = raw_c;
                                                                        let _e3519 = raw_c;
                                                                        edge_mask_c = (smoothstep(0f, 0.12f, _e3514) * (1f - smoothstep(0.88f, 1f, _e3519)));
                                                                        let _e3524 = raw_c;
                                                                        let _e3525 = noise_edge;
                                                                        let _e3526 = edge_mask_c;
                                                                        layer_c_w = clamp((_e3524 + (_e3525 * _e3526)), 0f, 1f);
                                                                        let _e3532 = t_1;
                                                                        let _e3533 = c_15;
                                                                        let _e3534 = layer_c_w;
                                                                        t_1 = mix(_e3532, _e3533, vec4(_e3534));
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3541 = flags;
                                                if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e3541 & kFlagRoad) != 0u)) {
                                                    {
                                                        let _e3546 = flags;
                                                        let _e3551 = eye_dist;
                                                        if (((_e3546 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e3551 < 50f))) {
                                                            {
                                                                let _e3556 = road_noise_luma;
                                                                if (_e3556 >= 0f) {
                                                                    let _e3559 = road_noise_luma;
                                                                    local_57 = _e3559;
                                                                } else {
                                                                    let _e3560 = v_uv0_1;
                                                                    let _e3563 = textureSample(splat_map_tex, splat_map_smp, (_e3560 * 0.5f));
                                                                    local_57 = dot(_e3563.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                }
                                                                let _e3571 = local_57;
                                                                rn_spec = _e3571;
                                                                let _e3573 = road_spec_mod;
                                                                let _e3576 = rn_spec;
                                                                road_spec_mod = (_e3573 * mix(0.88f, 1.12f, _e3576));
                                                            }
                                                        }
                                                        let _e3579 = flags;
                                                        let _e3584 = eye_dist;
                                                        if (((_e3579 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e3584 < 85f))) {
                                                            {
                                                                let _e3589 = v_uv1_1;
                                                                let _e3590 = textureSample(spec_map_tex, spec_map_smp, _e3589);
                                                                r_mod = _e3590.xyz;
                                                                let _e3593 = t_1;
                                                                let _e3595 = t_1;
                                                                let _e3601 = r_mod;
                                                                let _e3608 = (_e3595.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e3601), vec3(0.75f), vec3(1.22f)));
                                                                t_1.x = _e3608.x;
                                                                t_1.y = _e3608.y;
                                                                t_1.z = _e3608.z;
                                                                let _e3615 = road_spec_mod;
                                                                let _e3618 = r_mod;
                                                                road_spec_mod = (_e3615 * mix(0.86f, 1.14f, dot(_e3618, vec3(0.3333f))));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3624 = flags;
                                                if ((_e3624 & kFlagVertexLit) != 0u) {
                                                    {
                                                        let _e3628 = v_colour_1;
                                                        vc = max(_e3628.xyz, vec3(0f));
                                                        let _e3634 = t_1;
                                                        let _e3636 = t_1;
                                                        if kMobileFast {
                                                            let _e3638 = vc;
                                                            let _e3639 = vc;
                                                            local_58 = (_e3638 * _e3639);
                                                        } else {
                                                            let _e3641 = vc;
                                                            local_58 = pow(_e3641, vec3(2.2f));
                                                        }
                                                        let _e3646 = local_58;
                                                        let _e3647 = (_e3636.xyz * _e3646);
                                                        t_1.x = _e3647.x;
                                                        t_1.y = _e3647.y;
                                                        t_1.z = _e3647.z;
                                                    }
                                                }
                                            }
                                        } else {
                                            let _e3654 = flags;
                                            if ((_e3654 & kFlagVertexLit) != 0u) {
                                                {
                                                    let _e3658 = v_colour_1;
                                                    vc_1 = max(_e3658.xyz, vec3(0f));
                                                    if kMobileFast {
                                                        let _e3664 = vc_1;
                                                        let _e3665 = vc_1;
                                                        local_59 = (_e3664 * _e3665);
                                                    } else {
                                                        let _e3667 = vc_1;
                                                        local_59 = pow(_e3667, vec3(2.2f));
                                                    }
                                                    let _e3672 = local_59;
                                                    let _e3673 = draw;
                                                    let _e3676 = (_e3672 * _e3673.tint.xyz);
                                                    let _e3677 = v_colour_1;
                                                    t_1 = vec4<f32>(_e3676.x, _e3676.y, _e3676.z, _e3677.w);
                                                }
                                            } else {
                                                {
                                                    let _e3683 = draw;
                                                    let _e3685 = _e3683.tint.xyz;
                                                    t_1 = vec4<f32>(_e3685.x, _e3685.y, _e3685.z, 1f);
                                                }
                                            }
                                        }
                                        let _e3696 = blend_2;
                                        if (((kWorldPassMode == 3i) || (kWorldPassMode == 5i)) && (_e3696 == kAdditive)) {
                                            {
                                                let _e3699 = t_1;
                                                add_col = _e3699;
                                                let _e3701 = flags;
                                                let _e3705 = flags;
                                                let _e3710 = flags;
                                                if ((((_e3701 & kFlagTextured) != 0u) && ((_e3705 & kFlagVertexBlend) != 0u)) && ((_e3710 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e3715 = frame;
                                                        t_sec_1 = _e3715.env_basis_x.w;
                                                        let _e3719 = v_uv0_1;
                                                        let _e3720 = draw;
                                                        base_uv = (_e3719 * _e3720.tint.xy);
                                                        let _e3725 = base_uv;
                                                        let _e3727 = t_sec_1;
                                                        let _e3733 = textureSample(albedo_tex, albedo_smp, (_e3725 + vec2<f32>(0f, (-(_e3727) * 0.78f))));
                                                        f1_ = _e3733;
                                                        let _e3735 = base_uv;
                                                        let _e3741 = t_sec_1;
                                                        let _e3747 = textureSample(albedo_tex, albedo_smp, ((_e3735 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e3741) * 1.24f))));
                                                        f2_ = _e3747;
                                                        let _e3749 = f1_;
                                                        let _e3751 = f2_;
                                                        let _e3755 = mix(_e3749.xyz, _e3751.xyz, vec3(0.42f));
                                                        let _e3756 = f1_;
                                                        let _e3758 = f2_;
                                                        add_col = vec4<f32>(_e3755.x, _e3755.y, _e3755.z, clamp(max(_e3756.w, (_e3758.w * 0.85f)), 0f, 1f));
                                                        let _e3770 = v_uv0_1;
                                                        let _e3771 = draw;
                                                        let _e3776 = t_sec_1;
                                                        let _e3782 = textureSample(layer_b_tex, layer_b_smp, ((_e3770 * _e3771.tint.zw) + vec2<f32>(0f, (-(_e3776) * 0.45f))));
                                                        op = _e3782;
                                                        let _e3785 = add_col;
                                                        let _e3787 = op;
                                                        if (_e3787.w < 0.99f) {
                                                            let _e3791 = op;
                                                            local_60 = _e3791.w;
                                                        } else {
                                                            let _e3793 = op;
                                                            local_60 = dot(_e3793.xyz, vec3(0.3333f));
                                                        }
                                                        let _e3799 = local_60;
                                                        add_col.w = (_e3785.w * clamp(_e3799, 0f, 1f));
                                                        let _e3807 = up_10;
                                                        let _e3808 = sun_8;
                                                        sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e3807, _e3808));
                                                        let _e3812 = sky_col;
                                                        let _e3815 = sun_col;
                                                        let _e3817 = sun_above_a;
                                                        foam_lit = ((_e3812 * 0.78f) + (_e3815 * (0.48f * _e3817)));
                                                        let _e3822 = add_col;
                                                        let _e3824 = add_col;
                                                        let _e3826 = foam_lit;
                                                        let _e3832 = (_e3824.xyz * clamp(_e3826, vec3(0.04f), vec3(1.15f)));
                                                        add_col.x = _e3832.x;
                                                        add_col.y = _e3832.y;
                                                        add_col.z = _e3832.z;
                                                    }
                                                }
                                                let _e3839 = add_col;
                                                let _e3841 = add_col;
                                                let _e3844 = v_colour_1;
                                                let _e3847 = draw;
                                                let _e3851 = v_position_1;
                                                let _e3852 = up_10;
                                                let _e3853 = haze_transmittance(_e3851, _e3852);
                                                add_lin = ((((_e3839.xyz * _e3841.w) * _e3844.w) * _e3847.up.w) * _e3853);
                                                let _e3856 = add_lin;
                                                let _e3857 = out_rgb(_e3856);
                                                out_color = vec4<f32>(_e3857.x, _e3857.y, _e3857.z, 0f);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e3868 = blend_2;
                                                if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e3868 == kCoverage)) {
                                                    {
                                                        let _e3873 = have_early_cutout;
                                                        if ((kWorldPassMode == 2i) && _e3873) {
                                                            {
                                                                let _e3875 = early_a2c_alpha;
                                                                a2c_alpha = _e3875;
                                                            }
                                                        } else {
                                                            {
                                                                let _e3876 = t_1;
                                                                let _e3878 = fwidth(_e3876.w);
                                                                a_fw = clamp(max(_e3878, 0.0001f), 0.015f, 0.16f);
                                                                let _e3885 = t_1;
                                                                if (_e3885.w >= 0.85f) {
                                                                    local_61 = 1f;
                                                                } else {
                                                                    let _e3890 = t_1;
                                                                    let _e3894 = a_fw;
                                                                    local_61 = clamp((((_e3890.w - 0.42f) / _e3894) + 0.5f), 0f, 1f);
                                                                }
                                                                let _e3902 = local_61;
                                                                a2c_alpha = _e3902;
                                                                let _e3903 = flags;
                                                                let _e3907 = t_1;
                                                                let _e3912 = a2c_alpha;
                                                                if ((((_e3903 & kFlagAlphaTest) != 0u) && (_e3907.w < 0.42f)) || (_e3912 <= 0.004f)) {
                                                                    discard;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3916 = flags;
                                                if ((_e3916 & kFlagBillboard) != 0u) {
                                                    let _e3920 = t_1;
                                                    let _e3922 = t_1;
                                                    let _e3925 = v_colour_1;
                                                    let _e3934 = (_e3922.xyz * (1.85f * pow(max(_e3925.xyz, vec3(0f)), vec3(1.35f))));
                                                    t_1.x = _e3934.x;
                                                    t_1.y = _e3934.y;
                                                    t_1.z = _e3934.z;
                                                }
                                                let _e3941 = n_geom;
                                                n_16 = _e3941;
                                                let _e3948 = flags;
                                                let _e3953 = flags;
                                                let _e3958 = flags;
                                                let _e3966 = flags;
                                                if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e3948 & kFlagNormalMap) != 0u)) && ((_e3953 & kFlagBillboard) == 0u)) && ((_e3958 & 12u) != 0u)) && ((_e3966 & kFlagRoadModulate) == 0u)) {
                                                    {
                                                        let _e3971 = flags;
                                                        let _e3978 = flags;
                                                        explicit_norm_b = (((_e3971 & 1081344u) == 0u) && ((_e3978 & kFlagWaterNormalB) != 0u));
                                                        let _e3984 = explicit_norm_b;
                                                        if _e3984 {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        } else {
                                                            let _e3986 = flags;
                                                            if ((_e3986 & kFlagSpecMap) != 0u) {
                                                                {
                                                                    let _e3993 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                                    sp_avg = _e3993;
                                                                    let _e3995 = sp_avg;
                                                                    let _e3999 = sp_avg;
                                                                    let _e4004 = sp_avg;
                                                                    let _e4012 = sp_avg;
                                                                    if ((((_e3995.z < 0.001f) && (_e3999.w > 0.995f)) && (abs((_e4004.x - 0.5f)) < 0.2f)) && (abs((_e4012.y - 0.5f)) < 0.2f)) {
                                                                        {
                                                                            spec_slot_is_norm_b = true;
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4022 = flags;
                                                let _e4027 = flags;
                                                let _e4032 = draw;
                                                if (((!(kEnvProbe) && ((_e4022 & kFlagNormalMap) != 0u)) && ((_e4027 & kFlagBillboard) == 0u)) && (_e4032.params.z < 0.5f)) {
                                                    {
                                                        if kMobileFast {
                                                            let _e4038 = flags;
                                                            if ((_e4038 & kFlagRoad) != 0u) {
                                                                local_62 = 24f;
                                                            } else {
                                                                local_62 = 22f;
                                                            }
                                                            let _e4045 = local_62;
                                                            local_64 = _e4045;
                                                        } else {
                                                            let _e4046 = flags;
                                                            if ((_e4046 & kFlagRoad) != 0u) {
                                                                local_63 = 95f;
                                                            } else {
                                                                local_63 = 75f;
                                                            }
                                                            let _e4053 = local_63;
                                                            local_64 = _e4053;
                                                        }
                                                        let _e4055 = local_64;
                                                        nm_near = _e4055;
                                                        if kMobileFast {
                                                            let _e4057 = flags;
                                                            if ((_e4057 & kFlagRoad) != 0u) {
                                                                local_65 = 44f;
                                                            } else {
                                                                local_65 = 40f;
                                                            }
                                                            let _e4064 = local_65;
                                                            local_67 = _e4064;
                                                        } else {
                                                            let _e4065 = flags;
                                                            if ((_e4065 & kFlagRoad) != 0u) {
                                                                local_66 = 165f;
                                                            } else {
                                                                local_66 = 130f;
                                                            }
                                                            let _e4072 = local_66;
                                                            local_67 = _e4072;
                                                        }
                                                        let _e4074 = local_67;
                                                        nm_far = _e4074;
                                                        let _e4077 = nm_near;
                                                        let _e4078 = nm_far;
                                                        let _e4079 = eye_dist;
                                                        fade_nm = (1f - smoothstep(_e4077, _e4078, _e4079));
                                                        let _e4083 = fade_nm;
                                                        if (_e4083 > 0.001f) {
                                                            {
                                                                let _e4091 = frame;
                                                                hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e4091.shadow_bias.z > 0.5f));
                                                                let _e4098 = v_uv0_1;
                                                                let _e4099 = draw;
                                                                nm_uv = (_e4098 * _e4099.tint.xy);
                                                                let _e4104 = dp1_quad;
                                                                nm_dp1_ = _e4104;
                                                                let _e4106 = dp2_quad;
                                                                nm_dp2_ = _e4106;
                                                                let _e4108 = uv0_dx_quad;
                                                                let _e4109 = draw;
                                                                nm_dx = (_e4108 * _e4109.tint.xy);
                                                                let _e4114 = uv0_dy_quad;
                                                                let _e4115 = draw;
                                                                nm_dy = (_e4114 * _e4115.tint.xy);
                                                                let _e4121 = hex_global_nm;
                                                                if _e4121 {
                                                                    {
                                                                        let _e4122 = use_hex;
                                                                        if _e4122 {
                                                                            {
                                                                                loop {
                                                                                    {
                                                                                        let _e4123 = hex_a;
                                                                                        let _e4125 = hex_a;
                                                                                        let _e4127 = hex_a;
                                                                                        let _e4129 = nm_dx;
                                                                                        let _e4130 = hex_rot_v(_e4127.cs1_, _e4129);
                                                                                        let _e4131 = hex_a;
                                                                                        let _e4133 = nm_dy;
                                                                                        let _e4134 = hex_rot_v(_e4131.cs1_, _e4133);
                                                                                        let _e4135 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4125.uv1_, _e4130, _e4134);
                                                                                        let _e4142 = hex_rot_t(_e4123.cs1_, ((_e4135.xy * 2f) - vec2(1f)));
                                                                                        _n1_ = _e4142;
                                                                                        let _e4144 = hex_a;
                                                                                        let _e4146 = hex_a;
                                                                                        let _e4148 = hex_a;
                                                                                        let _e4150 = nm_dx;
                                                                                        let _e4151 = hex_rot_v(_e4148.cs2_, _e4150);
                                                                                        let _e4152 = hex_a;
                                                                                        let _e4154 = nm_dy;
                                                                                        let _e4155 = hex_rot_v(_e4152.cs2_, _e4154);
                                                                                        let _e4156 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4146.uv2_, _e4151, _e4155);
                                                                                        let _e4163 = hex_rot_t(_e4144.cs2_, ((_e4156.xy * 2f) - vec2(1f)));
                                                                                        _n2_ = _e4163;
                                                                                        let _e4165 = hex_a;
                                                                                        let _e4167 = hex_a;
                                                                                        let _e4169 = hex_a;
                                                                                        let _e4171 = nm_dx;
                                                                                        let _e4172 = hex_rot_v(_e4169.cs3_, _e4171);
                                                                                        let _e4173 = hex_a;
                                                                                        let _e4175 = nm_dy;
                                                                                        let _e4176 = hex_rot_v(_e4173.cs3_, _e4175);
                                                                                        let _e4177 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4167.uv3_, _e4172, _e4176);
                                                                                        let _e4184 = hex_rot_t(_e4165.cs3_, ((_e4177.xy * 2f) - vec2(1f)));
                                                                                        _n3_ = _e4184;
                                                                                        let _e4186 = _n1_;
                                                                                        let _e4187 = hex_w_a;
                                                                                        let _e4190 = _n2_;
                                                                                        let _e4191 = hex_w_a;
                                                                                        let _e4195 = _n3_;
                                                                                        let _e4196 = hex_w_a;
                                                                                        nm_dxy = (((_e4186 * _e4187.x) + (_e4190 * _e4191.y)) + (_e4195 * _e4196.z));
                                                                                    }
                                                                                    if true {
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                let _e4202 = hex_blend;
                                                                                if (_e4202 < 0.999f) {
                                                                                    {
                                                                                        let _e4205 = nm_uv;
                                                                                        let _e4206 = nm_dx;
                                                                                        let _e4207 = nm_dy;
                                                                                        let _e4208 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4205, _e4206, _e4207);
                                                                                        let _e4215 = nm_dxy;
                                                                                        let _e4216 = hex_blend;
                                                                                        nm_dxy = mix(((_e4208.xy * 2f) - vec2(1f)), _e4215, vec2(_e4216));
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e4219 = nm_uv;
                                                                                let _e4220 = nm_dx;
                                                                                let _e4221 = nm_dy;
                                                                                let _e4222 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4219, _e4220, _e4221);
                                                                                nm_dxy = ((_e4222.xy * 2f) - vec2(1f));
                                                                            }
                                                                        }
                                                                    }
                                                                } else {
                                                                    {
                                                                        let _e4229 = nm_uv;
                                                                        let _e4230 = nm_dx;
                                                                        let _e4231 = nm_dy;
                                                                        let _e4232 = textureSampleGrad(normal_map_tex, normal_map_smp, _e4229, _e4230, _e4231);
                                                                        nm_dxy = ((_e4232.xy * 2f) - vec2(1f));
                                                                    }
                                                                }
                                                                let _e4239 = n_geom;
                                                                let _e4240 = nm_dp1_;
                                                                let _e4241 = nm_dp2_;
                                                                let _e4242 = nm_dx;
                                                                let _e4243 = nm_dy;
                                                                let _e4244 = nm_dxy;
                                                                let _e4245 = perturb_normal_dxy_dp_duv(_e4239, _e4240, _e4241, _e4242, _e4243, _e4244);
                                                                np = _e4245;
                                                                let _e4249 = spec_slot_is_norm_b;
                                                                let _e4250 = layer_b_w;
                                                                if (_e4249 && (_e4250 > 0.01f)) {
                                                                    {
                                                                        let _e4254 = uv0_dx_quad;
                                                                        let _e4255 = draw;
                                                                        sb_dx = (_e4254 * _e4255.tint.zw);
                                                                        let _e4260 = uv0_dy_quad;
                                                                        let _e4261 = draw;
                                                                        sb_dy = (_e4260 * _e4261.tint.zw);
                                                                        let _e4267 = hex_global_nm;
                                                                        let _e4268 = use_hex;
                                                                        if (_e4267 && _e4268) {
                                                                            {
                                                                                loop {
                                                                                    {
                                                                                        let _e4270 = hex_b;
                                                                                        let _e4272 = hex_b;
                                                                                        let _e4274 = hex_b;
                                                                                        let _e4276 = sb_dx;
                                                                                        let _e4277 = hex_rot_v(_e4274.cs1_, _e4276);
                                                                                        let _e4278 = hex_b;
                                                                                        let _e4280 = sb_dy;
                                                                                        let _e4281 = hex_rot_v(_e4278.cs1_, _e4280);
                                                                                        let _e4282 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4272.uv1_, _e4277, _e4281);
                                                                                        let _e4289 = hex_rot_t(_e4270.cs1_, ((_e4282.xy * 2f) - vec2(1f)));
                                                                                        _n1_1 = _e4289;
                                                                                        let _e4291 = hex_b;
                                                                                        let _e4293 = hex_b;
                                                                                        let _e4295 = hex_b;
                                                                                        let _e4297 = sb_dx;
                                                                                        let _e4298 = hex_rot_v(_e4295.cs2_, _e4297);
                                                                                        let _e4299 = hex_b;
                                                                                        let _e4301 = sb_dy;
                                                                                        let _e4302 = hex_rot_v(_e4299.cs2_, _e4301);
                                                                                        let _e4303 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4293.uv2_, _e4298, _e4302);
                                                                                        let _e4310 = hex_rot_t(_e4291.cs2_, ((_e4303.xy * 2f) - vec2(1f)));
                                                                                        _n2_1 = _e4310;
                                                                                        let _e4312 = hex_b;
                                                                                        let _e4314 = hex_b;
                                                                                        let _e4316 = hex_b;
                                                                                        let _e4318 = sb_dx;
                                                                                        let _e4319 = hex_rot_v(_e4316.cs3_, _e4318);
                                                                                        let _e4320 = hex_b;
                                                                                        let _e4322 = sb_dy;
                                                                                        let _e4323 = hex_rot_v(_e4320.cs3_, _e4322);
                                                                                        let _e4324 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4314.uv3_, _e4319, _e4323);
                                                                                        let _e4331 = hex_rot_t(_e4312.cs3_, ((_e4324.xy * 2f) - vec2(1f)));
                                                                                        _n3_1 = _e4331;
                                                                                        let _e4333 = _n1_1;
                                                                                        let _e4334 = hex_w_b;
                                                                                        let _e4337 = _n2_1;
                                                                                        let _e4338 = hex_w_b;
                                                                                        let _e4342 = _n3_1;
                                                                                        let _e4343 = hex_w_b;
                                                                                        nm_b_dxy = (((_e4333 * _e4334.x) + (_e4337 * _e4338.y)) + (_e4342 * _e4343.z));
                                                                                    }
                                                                                    if true {
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                let _e4349 = hex_blend;
                                                                                if (_e4349 < 0.999f) {
                                                                                    {
                                                                                        let _e4352 = uv_b_saved;
                                                                                        let _e4353 = sb_dx;
                                                                                        let _e4354 = sb_dy;
                                                                                        let _e4355 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4352, _e4353, _e4354);
                                                                                        let _e4362 = nm_b_dxy;
                                                                                        let _e4363 = hex_blend;
                                                                                        nm_b_dxy = mix(((_e4355.xy * 2f) - vec2(1f)), _e4362, vec2(_e4363));
                                                                                    }
                                                                                }
                                                                            }
                                                                        } else {
                                                                            {
                                                                                let _e4366 = uv_b_saved;
                                                                                let _e4367 = sb_dx;
                                                                                let _e4368 = sb_dy;
                                                                                let _e4369 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4366, _e4367, _e4368);
                                                                                nm_b_dxy = ((_e4369.xy * 2f) - vec2(1f));
                                                                            }
                                                                        }
                                                                        let _e4376 = n_geom;
                                                                        let _e4377 = dp1_quad;
                                                                        let _e4378 = dp2_quad;
                                                                        let _e4379 = sb_dx;
                                                                        let _e4380 = sb_dy;
                                                                        let _e4381 = nm_b_dxy;
                                                                        let _e4382 = perturb_normal_dxy_dp_duv(_e4376, _e4377, _e4378, _e4379, _e4380, _e4381);
                                                                        np_b = _e4382;
                                                                        let _e4384 = np;
                                                                        np_h0_ = _e4384;
                                                                        let _e4386 = np_b;
                                                                        np_h1_ = _e4386;
                                                                        let _e4388 = np_h0_;
                                                                        let _e4389 = np_h1_;
                                                                        let _e4390 = layer_b_w;
                                                                        np_m = mix(_e4388, _e4389, vec3(_e4390));
                                                                        let _e4394 = np_m;
                                                                        let _e4395 = np_m;
                                                                        np_l2_ = dot(_e4394, _e4395);
                                                                        let _e4398 = np_l2_;
                                                                        if (_e4398 > 0.000001f) {
                                                                            let _e4401 = np_m;
                                                                            let _e4402 = np_l2_;
                                                                            local_68 = vec3<f32>((_e4401 * inverseSqrt(_e4402)));
                                                                        } else {
                                                                            let _e4406 = n_geom;
                                                                            local_68 = _e4406;
                                                                        }
                                                                        let _e4408 = local_68;
                                                                        np = _e4408;
                                                                    }
                                                                }
                                                                let _e4409 = spec_slot_is_norm_b;
                                                                let _e4411 = flags;
                                                                let _e4416 = layer_b_w;
                                                                let _e4419 = layer_c_w;
                                                                if ((!(_e4409) && ((_e4411 & kFlagRoad) != 0u)) && ((_e4416 > 0.01f) || (_e4419 > 0.01f))) {
                                                                    {
                                                                        let _e4424 = nm_strength;
                                                                        let _e4427 = layer_b_w;
                                                                        let _e4431 = layer_c_w;
                                                                        nm_strength = (_e4424 * (mix(1f, 0.58f, _e4427) * mix(1f, 0.45f, _e4431)));
                                                                    }
                                                                }
                                                                let _e4435 = n_geom;
                                                                n_h0_ = _e4435;
                                                                let _e4437 = np;
                                                                n_h1_ = _e4437;
                                                                let _e4439 = n_h0_;
                                                                let _e4440 = n_h1_;
                                                                let _e4441 = fade_nm;
                                                                let _e4442 = nm_strength;
                                                                n_m = mix(_e4439, _e4440, vec3((_e4441 * _e4442)));
                                                                let _e4447 = n_m;
                                                                let _e4448 = n_m;
                                                                n_l2_ = dot(_e4447, _e4448);
                                                                let _e4451 = n_l2_;
                                                                if (_e4451 > 0.000001f) {
                                                                    let _e4454 = n_m;
                                                                    let _e4455 = n_l2_;
                                                                    local_69 = vec3<f32>((_e4454 * inverseSqrt(_e4455)));
                                                                } else {
                                                                    let _e4459 = n_geom;
                                                                    local_69 = _e4459;
                                                                }
                                                                let _e4461 = local_69;
                                                                n_16 = _e4461;
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4465 = flags;
                                                let _e4470 = spec_slot_is_norm_b;
                                                let _e4473 = flags;
                                                let _e4478 = flags;
                                                let _e4486 = flags;
                                                has_real_spec = ((((!(kEnvProbe) && ((_e4465 & kFlagSpecMap) != 0u)) && !(_e4470)) && ((_e4473 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e4478 & 12u) != 0u)) && ((_e4486 & kFlagNormalMap) != 0u))));
                                                let _e4494 = has_real_spec;
                                                if _e4494 {
                                                    {
                                                        let _e4495 = v_uv0_1;
                                                        let _e4496 = draw;
                                                        sp_uv = (_e4495 * _e4496.tint.xy);
                                                        let _e4501 = uv0_dx_quad;
                                                        let _e4502 = draw;
                                                        sp_dx = (_e4501 * _e4502.tint.xy);
                                                        let _e4507 = uv0_dy_quad;
                                                        let _e4508 = draw;
                                                        sp_dy = (_e4507 * _e4508.tint.xy);
                                                        let _e4516 = frame;
                                                        let _e4522 = use_hex;
                                                        if (((kEnableHexTiling && !(kMobileFast)) && (_e4516.shadow_bias.z > 0.5f)) && _e4522) {
                                                            {
                                                                loop {
                                                                    {
                                                                        let _e4524 = hex_a;
                                                                        let _e4526 = hex_a;
                                                                        let _e4528 = sp_dx;
                                                                        let _e4529 = hex_rot_v(_e4526.cs1_, _e4528);
                                                                        let _e4530 = hex_a;
                                                                        let _e4532 = sp_dy;
                                                                        let _e4533 = hex_rot_v(_e4530.cs1_, _e4532);
                                                                        let _e4534 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4524.uv1_, _e4529, _e4533);
                                                                        _s1_ = _e4534;
                                                                        let _e4536 = hex_a;
                                                                        let _e4538 = hex_a;
                                                                        let _e4540 = sp_dx;
                                                                        let _e4541 = hex_rot_v(_e4538.cs2_, _e4540);
                                                                        let _e4542 = hex_a;
                                                                        let _e4544 = sp_dy;
                                                                        let _e4545 = hex_rot_v(_e4542.cs2_, _e4544);
                                                                        let _e4546 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4536.uv2_, _e4541, _e4545);
                                                                        _s2_ = _e4546;
                                                                        let _e4548 = hex_a;
                                                                        let _e4550 = hex_a;
                                                                        let _e4552 = sp_dx;
                                                                        let _e4553 = hex_rot_v(_e4550.cs3_, _e4552);
                                                                        let _e4554 = hex_a;
                                                                        let _e4556 = sp_dy;
                                                                        let _e4557 = hex_rot_v(_e4554.cs3_, _e4556);
                                                                        let _e4558 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4548.uv3_, _e4553, _e4557);
                                                                        _s3_ = _e4558;
                                                                        let _e4560 = _s1_;
                                                                        let _e4561 = hex_w_a;
                                                                        let _e4564 = _s2_;
                                                                        let _e4565 = hex_w_a;
                                                                        let _e4569 = _s3_;
                                                                        let _e4570 = hex_w_a;
                                                                        sp_sample = (((_e4560 * _e4561.x) + (_e4564 * _e4565.y)) + (_e4569 * _e4570.z));
                                                                    }
                                                                    if true {
                                                                        break;
                                                                    }
                                                                }
                                                                let _e4576 = hex_blend;
                                                                if (_e4576 < 0.999f) {
                                                                    {
                                                                        let _e4579 = sp_uv;
                                                                        let _e4580 = sp_dx;
                                                                        let _e4581 = sp_dy;
                                                                        let _e4582 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4579, _e4580, _e4581);
                                                                        let _e4583 = sp_sample;
                                                                        let _e4584 = hex_blend;
                                                                        sp_sample = mix(_e4582, _e4583, vec4(_e4584));
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e4587 = sp_uv;
                                                                let _e4588 = sp_dx;
                                                                let _e4589 = sp_dy;
                                                                let _e4590 = textureSampleGrad(spec_map_tex, spec_map_smp, _e4587, _e4588, _e4589);
                                                                sp_sample = _e4590;
                                                            }
                                                        }
                                                        let _e4591 = sp_sample;
                                                        spec_mask = dot(_e4591.xyz, vec3(0.3333f));
                                                    }
                                                }
                                                let _e4602 = flags;
                                                if ((_e4602 & 1097776u) == 0u) {
                                                    {
                                                        let _e4615 = draw;
                                                        lmp = unpack2x16float(bitcast<u32>(_e4615.params.w));
                                                        let _e4621 = lmp;
                                                        let _e4626 = lmp;
                                                        if ((_e4621.y < -0.01f) && (_e4626.y >= -4.5f)) {
                                                            {
                                                                let _e4632 = lmp;
                                                                refl_strength = -(_e4632.y);
                                                                let _e4635 = flags;
                                                                let _e4639 = lmp;
                                                                let _e4644 = lmp;
                                                                if ((((_e4635 & kFlagLightMap) != 0u) && (_e4639.x > 0.01f)) && (_e4644.x <= 6f)) {
                                                                    let _e4649 = lmp;
                                                                    lm_scale = _e4649.x;
                                                                }
                                                            }
                                                        } else {
                                                            let _e4651 = flags;
                                                            let _e4655 = lmp;
                                                            let _e4660 = lmp;
                                                            if ((((_e4651 & kFlagLightMap) != 0u) && (_e4655.x > 0.01f)) && (_e4660.x <= 6f)) {
                                                                {
                                                                    let _e4665 = lmp;
                                                                    lm_scale = _e4665.x;
                                                                    let _e4667 = lmp;
                                                                    let _e4671 = lmp;
                                                                    if ((_e4667.y >= 0f) && (_e4671.y <= 0.5f)) {
                                                                        let _e4676 = lmp;
                                                                        ao_floor = _e4676.y;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4680 = flags;
                                                let _e4684 = flags;
                                                if (((_e4680 & kFlagAoMap) != 0u) && ((_e4684 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e4689 = ao_floor;
                                                        let _e4691 = ao_floor;
                                                        let _e4693 = v_uv2_1;
                                                        let _e4694 = textureSample(ao_map_tex, ao_map_smp, _e4693);
                                                        ao = (_e4689 + ((1f - _e4691) * _e4694.y));
                                                    }
                                                }
                                                let _e4698 = n_16;
                                                let _e4699 = sun_8;
                                                ndl = max(dot(_e4698, _e4699), 0f);
                                                let _e4706 = flags;
                                                is_bb_shadow = ((_e4706 & kFlagBillboard) != 0u);
                                                let _e4711 = shadow_scale;
                                                let _e4714 = is_bb_shadow;
                                                let _e4715 = ndl;
                                                let _e4722 = eye_dist;
                                                if (((_e4711 > 0.001f) && (_e4714 || (_e4715 > 0f))) && ((!(kMobileFast) || kThreeCascades) || (_e4722 < 420f))) {
                                                    {
                                                        let _e4727 = v_position_1;
                                                        let _e4728 = is_bb_shadow;
                                                        if _e4728 {
                                                            let _e4729 = up_10;
                                                            local_70 = _e4729;
                                                        } else {
                                                            let _e4730 = n_geom;
                                                            local_70 = _e4730;
                                                        }
                                                        let _e4732 = local_70;
                                                        let _e4733 = is_bb_shadow;
                                                        let _e4735 = blend_2;
                                                        let _e4740 = blend_2;
                                                        let _e4743 = is_bb_shadow;
                                                        let _e4745 = eye_dist;
                                                        let _e4750 = sun_shadow(_e4727, _e4732, (!(_e4733) && (_e4735 != kCoverage)), ((((kWorldPassMode == 2i) || (_e4740 == kCoverage)) || _e4743) || (kMobileFast && (_e4745 > 24f))));
                                                        s_val = _e4750;
                                                        let _e4752 = is_bb_shadow;
                                                        if _e4752 {
                                                            let _e4755 = s_val;
                                                            local_71 = mix(0.32f, 1f, _e4755);
                                                        } else {
                                                            let _e4757 = s_val;
                                                            local_71 = _e4757;
                                                        }
                                                        let _e4759 = local_71;
                                                        raw_shade = _e4759;
                                                    }
                                                }
                                                let _e4761 = raw_shade;
                                                let _e4762 = shadow_scale;
                                                shade = mix(1f, _e4761, _e4762);
                                                let _e4765 = frame;
                                                if (_e4765.sun_color.w >= 0f) {
                                                    let _e4770 = frame;
                                                    local_72 = max(_e4770.car_light_top.w, 0.01f);
                                                } else {
                                                    local_72 = 1f;
                                                }
                                                let _e4777 = local_72;
                                                ibl_amb = _e4777;
                                                let _e4779 = flags;
                                                let _e4788 = flags;
                                                is_prop_pix = (((_e4779 & 896u) != 0u) && ((_e4788 & kFlagBillboard) == 0u));
                                                let _e4794 = frame;
                                                if (_e4794.ground_color.w >= -0.5f) {
                                                    local_73 = 1f;
                                                } else {
                                                    local_73 = 0f;
                                                }
                                                let _e4803 = local_73;
                                                let _e4807 = up_10;
                                                let _e4808 = sun_8;
                                                let _e4813 = frame;
                                                day_bounce = ((_e4803 * smoothstep(-0.02f, 0.18f, dot(_e4807, _e4808))) * (1f - clamp(_e4813.sky_color.w, 0f, 1f)));
                                                let _e4822 = is_prop_pix;
                                                if _e4822 {
                                                    let _e4824 = sky_col;
                                                    let _e4827 = gnd_col;
                                                    local_74 = ((0.7f * _e4824) + (0.3f * _e4827));
                                                } else {
                                                    let _e4830 = gnd_col;
                                                    let _e4831 = sky_col;
                                                    let _e4834 = n_16;
                                                    let _e4835 = up_10;
                                                    local_74 = mix(_e4830, _e4831, vec3((0.5f + (0.5f * dot(_e4834, _e4835)))));
                                                }
                                                let _e4842 = local_74;
                                                let _e4845 = day_bounce;
                                                hemi_amb = (_e4842 * mix(1f, 1.38f, _e4845));
                                                let _e4849 = draw;
                                                let _e4852 = draw;
                                                emissive_force = clamp(((_e4849.params.z - floor((_e4852.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                                let _e4865 = flags;
                                                has_lm = ((_e4865 & kFlagLightMap) != 0u);
                                                let _e4870 = flags;
                                                has_em = ((_e4870 & kFlagEmissiveMap) != 0u);
                                                let _e4878 = has_lm;
                                                if _e4878 {
                                                    {
                                                        let _e4879 = frame;
                                                        let _e4882 = emissive_force;
                                                        lm_gain = max(_e4879.sky_color.w, _e4882);
                                                        let _e4885 = lm_gain;
                                                        if (_e4885 > 0.002f) {
                                                            {
                                                                let _e4888 = v_uv2_1;
                                                                let _e4889 = sample_light_map_clamp(_e4888);
                                                                let _e4891 = lm_gain;
                                                                let _e4892 = lm_scale;
                                                                lm_irrad = (_e4889.xyz * (_e4891 * _e4892));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e4895 = blend_2;
                                                let _e4897 = flags;
                                                let _e4907 = flags;
                                                is_terrain_or_road = (((_e4895 == kOpaque) && ((_e4897 & 1048588u) != 0u)) && ((_e4907 & 229424u) == 0u));
                                                let _e4922 = is_terrain_or_road;
                                                let _e4923 = v_colour_1;
                                                if (_e4922 && (_e4923.w < 0.995f)) {
                                                    let _e4928 = v_colour_1;
                                                    let _e4930 = v_colour_1;
                                                    local_75 = (_e4928.w * _e4930.w);
                                                } else {
                                                    local_75 = 1f;
                                                }
                                                let _e4935 = local_75;
                                                vcol_a_dark = _e4935;
                                                let _e4937 = t_1;
                                                let _e4939 = vcol_a_dark;
                                                albedo_shaded = (_e4937.xyz * _e4939);
                                                let _e4942 = sun_col;
                                                let _e4945 = day_bounce;
                                                let _e4948 = ndl;
                                                let _e4950 = shade;
                                                let _e4952 = hemi_amb;
                                                let _e4954 = ao;
                                                let _e4956 = lm_irrad;
                                                light = ((((((_e4942 * mix(1f, 1.14f, _e4945)) * _e4948) * _e4950) + _e4952) * _e4954) + _e4956);
                                                let _e4959 = albedo_shaded;
                                                let _e4960 = light;
                                                let _e4962 = draw;
                                                colour_4 = ((_e4959 * _e4960) * _e4962.up.w);
                                                let _e4967 = flags;
                                                is_tree_foliage = ((_e4967 & 393216u) == 393216u);
                                                let _e4977 = flags;
                                                let _e4981 = is_tree_foliage;
                                                is_foliage_sss = (((_e4977 & kFlagBillboard) != 0u) || _e4981);
                                                let _e4984 = is_foliage_sss;
                                                if _e4984 {
                                                    {
                                                        let _e4985 = up_10;
                                                        let _e4986 = sun_8;
                                                        sun_elev_fol = clamp(dot(_e4985, _e4986), 0f, 1f);
                                                        let _e4994 = sun_elev_fol;
                                                        sss_vis = smoothstep(0.02f, 0.22f, _e4994);
                                                        let _e4997 = sss_vis;
                                                        if (_e4997 > 0.001f) {
                                                            {
                                                                let _e5000 = view;
                                                                let _e5001 = sun_8;
                                                                bs_d = clamp(dot(_e5000, -(_e5001)), 0f, 1f);
                                                                let _e5008 = bs_d;
                                                                let _e5009 = bs_d;
                                                                let _e5011 = bs_d;
                                                                back_scatter = ((_e5008 * _e5009) * _e5011);
                                                                let _e5014 = n_16;
                                                                let _e5016 = sun_8;
                                                                rim_wrap = clamp(((dot(-(_e5014), _e5016) * 0.5f) + 0.5f), 0f, 1f);
                                                                let _e5026 = flags;
                                                                if ((_e5026 & kFlagBillboard) != 0u) {
                                                                    local_76 = 0.42f;
                                                                } else {
                                                                    local_76 = 0.3f;
                                                                }
                                                                let _e5033 = local_76;
                                                                let _e5034 = sss_vis;
                                                                sss_gain = (_e5033 * _e5034);
                                                                let _e5037 = t_1;
                                                                let _e5044 = sun_col;
                                                                let _e5046 = back_scatter;
                                                                let _e5049 = rim_wrap;
                                                                let _e5056 = shade;
                                                                let _e5059 = sss_gain;
                                                                let _e5061 = ao;
                                                                fol_sss = ((((((_e5037.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e5044) * ((_e5046 * 0.72f) + (_e5049 * 0.28f))) * mix(0.25f, 1f, _e5056)) * _e5059) * _e5061);
                                                                let _e5064 = colour_4;
                                                                let _e5065 = fol_sss;
                                                                let _e5066 = draw;
                                                                colour_4 = (_e5064 + (_e5065 * _e5066.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e5079 = flags;
                                                let _e5084 = flags;
                                                is_road_pix = (((kWorldPassMode != 2i) && ((_e5079 & kFlagRoad) != 0u)) && ((_e5084 & kFlagBillboard) == 0u));
                                                let _e5090 = is_road_pix;
                                                if _e5090 {
                                                    {
                                                        let _e5092 = t_1;
                                                        inv_b = (1f / max(_e5092.z, 0.02f));
                                                        let _e5098 = t_1;
                                                        let _e5100 = inv_b;
                                                        rb_ratio = (_e5098.x * _e5100);
                                                        let _e5103 = t_1;
                                                        let _e5105 = inv_b;
                                                        gb_ratio = (_e5103.y * _e5105);
                                                        let _e5108 = t_1;
                                                        let _e5110 = t_1;
                                                        rg_ratio = (_e5108.x / max(_e5110.y, 0.02f));
                                                        let _e5118 = rb_ratio;
                                                        let _e5122 = gb_ratio;
                                                        let _e5128 = rg_ratio;
                                                        ochre_mask = ((smoothstep(1.35f, 1.9f, _e5118) * smoothstep(1.12f, 1.45f, _e5122)) * (1f - smoothstep(1.75f, 2.35f, _e5128)));
                                                        let _e5133 = has_real_spec;
                                                        if _e5133 {
                                                            let _e5134 = ochre_mask;
                                                            local_77 = (_e5134 * 0.35f);
                                                        } else {
                                                            let _e5137 = ochre_mask;
                                                            local_77 = _e5137;
                                                        }
                                                        let _e5139 = local_77;
                                                        dirt_road = _e5139;
                                                        let _e5143 = dirt_road;
                                                        road_asphalt_w = (1f - (0.85f * _e5143));
                                                        let _e5149 = layer_b_w;
                                                        let _e5153 = layer_c_w;
                                                        let _e5156 = road_asphalt_w;
                                                        road_layer_spec = ((mix(1f, 0.4f, _e5149) * mix(1f, 0.26f, _e5153)) * _e5156);
                                                        let _e5160 = layer_b_w;
                                                        let _e5164 = layer_c_w;
                                                        let _e5169 = dirt_road;
                                                        road_layer_gloss = ((mix(1f, 0.34f, _e5160) * mix(1f, 0.22f, _e5164)) * mix(1f, 0.35f, _e5169));
                                                        if kEnableSsr {
                                                            let _e5174 = spec_mask;
                                                            let _e5177 = road_spec_mod;
                                                            let _e5179 = road_layer_spec;
                                                            surf_gloss = clamp((((0.18f + (0.24f * _e5174)) * _e5177) * _e5179), 0.02f, 0.44f);
                                                        }
                                                        let _e5187 = up_10;
                                                        let _e5188 = sun_8;
                                                        let _e5192 = frame;
                                                        road_day = (smoothstep(-0.04f, 0.16f, dot(_e5187, _e5188)) * (1f - clamp(_e5192.sky_color.w, 0f, 1f)));
                                                        let _e5201 = road_day;
                                                        if (_e5201 > 0.001f) {
                                                            {
                                                                let _e5204 = n_16;
                                                                let _e5205 = view;
                                                                nv_road = clamp(dot(_e5204, _e5205), 0f, 1f);
                                                                let _e5211 = view;
                                                                let _e5213 = n_16;
                                                                road_refl_dir = reflect(-(_e5211), _e5213);
                                                                let _e5216 = road_refl_dir;
                                                                let _e5217 = sun_8;
                                                                rs_dot = max(dot(_e5216, _e5217), 0f);
                                                                let _e5222 = rs_dot;
                                                                let _e5223 = rs_dot;
                                                                rs2_ = (_e5222 * _e5223);
                                                                if kMobileFast {
                                                                    let _e5226 = rs2_;
                                                                    let _e5227 = rs2_;
                                                                    local_78 = (_e5226 * _e5227);
                                                                } else {
                                                                    let _e5229 = rs_dot;
                                                                    local_78 = pow(_e5229, 4.5f);
                                                                }
                                                                let _e5233 = local_78;
                                                                road_sun_align = _e5233;
                                                                let _e5235 = sky_col;
                                                                let _e5236 = ibl_amb;
                                                                let _e5240 = frame;
                                                                let _e5246 = frame;
                                                                let _e5251 = sun_col;
                                                                let _e5255 = road_sun_align;
                                                                road_env_col = mix((((_e5235 * _e5236) * 1.15f) + (_e5240.fog_color.xyz * 0.35f)), max((_e5246.fog_scatter.xyz * 1.45f), (_e5251 * 0.85f)), vec3(_e5255));
                                                                let _e5260 = nv_road;
                                                                omv_rd = (1f - _e5260);
                                                                let _e5263 = omv_rd;
                                                                let _e5264 = omv_rd;
                                                                omv_rd2_ = (_e5263 * _e5264);
                                                                let _e5269 = omv_rd2_;
                                                                let _e5270 = omv_rd2_;
                                                                let _e5274 = road_layer_spec;
                                                                let _e5276 = road_spec_mod;
                                                                let _e5280 = shade;
                                                                let _e5283 = ao;
                                                                let _e5285 = road_day;
                                                                road_env_fres = ((((((0.04f + (0.28f * (_e5269 * _e5270))) * _e5274) * _e5276) * mix(0.45f, 1f, _e5280)) * _e5283) * _e5285);
                                                                let _e5288 = colour_4;
                                                                let _e5289 = road_env_col;
                                                                let _e5290 = road_env_fres;
                                                                let _e5292 = draw;
                                                                colour_4 = (_e5288 + ((_e5289 * _e5290) * _e5292.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e5301 = refl_strength;
                                                let _e5305 = flags;
                                                if (((kWorldPassMode != 2i) && (_e5301 > 0.01f)) && ((_e5305 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e5312 = spec_mask;
                                                        refl_mask = mix(0.75f, 1f, sqrt(clamp(_e5312, 0f, 1f)));
                                                        let _e5318 = is_road_pix;
                                                        if (kEnableSsr && !(_e5318)) {
                                                            let _e5323 = refl_mask;
                                                            surf_gloss = clamp((0.32f + (0.36f * _e5323)), 0.3f, 0.68f);
                                                        }
                                                        let _e5329 = n_16;
                                                        let _e5330 = view;
                                                        nv_r = clamp(dot(_e5329, _e5330), 0f, 1f);
                                                        let _e5336 = view;
                                                        let _e5338 = n_16;
                                                        r_dir_1 = reflect(-(_e5336), _e5338);
                                                        let _e5341 = r_dir_1;
                                                        let _e5342 = up_10;
                                                        r_up_1 = dot(_e5341, _e5342);
                                                        let _e5345 = r_up_1;
                                                        if (_e5345 < 0.04f) {
                                                            let _e5348 = r_dir_1;
                                                            let _e5349 = up_10;
                                                            let _e5351 = r_up_1;
                                                            r_dir_1 = normalize((_e5348 + (_e5349 * (0.04f - _e5351))));
                                                        }
                                                        let _e5358 = refl_strength;
                                                        refl_mip = mix(2.5f, 1.2f, clamp((_e5358 * 0.45f), 0f, 1f));
                                                        let _e5366 = frame;
                                                        if (_e5366.shadow_far_bias.z > 0.5f) {
                                                            let _e5371 = r_dir_1;
                                                            let _e5372 = render_to_game_dir(_e5371);
                                                            let _e5373 = refl_mip;
                                                            let _e5374 = textureSampleLevel(environment_tex, environment_smp, _e5372, _e5373);
                                                            let _e5377 = sanitize_hdr(_e5374.xyz, 32f);
                                                            local_79 = _e5377;
                                                        } else {
                                                            let _e5378 = gnd_col;
                                                            let _e5379 = sky_col;
                                                            let _e5383 = r_dir_1;
                                                            let _e5384 = up_10;
                                                            let _e5389 = ibl_amb;
                                                            local_79 = (mix(_e5378, _e5379, vec3(smoothstep(-0.08f, 0.35f, dot(_e5383, _e5384)))) * _e5389);
                                                        }
                                                        let _e5392 = local_79;
                                                        env_refl = _e5392;
                                                        let _e5394 = n_16;
                                                        let _e5395 = up_10;
                                                        up_fac = clamp(((dot(_e5394, _e5395) * 0.5f) + 0.5f), 0f, 1f);
                                                        let _e5405 = gnd_col;
                                                        let _e5406 = sky_col;
                                                        let _e5409 = up_fac;
                                                        let _e5414 = ibl_amb;
                                                        bounce_floor = ((mix(_e5405, _e5406, vec3((0.25f + (0.55f * _e5409)))) * _e5414) * 0.72f);
                                                        let _e5419 = env_refl;
                                                        let _e5420 = bounce_floor;
                                                        env_refl = max(_e5419, _e5420);
                                                        let _e5423 = nv_r;
                                                        omv_r = (1f - _e5423);
                                                        let _e5428 = omv_r;
                                                        let _e5429 = omv_r;
                                                        let _e5431 = omv_r;
                                                        let _e5435 = refl_mask;
                                                        let _e5437 = refl_strength;
                                                        fres_refl = (((0.15f + (0.65f * ((_e5428 * _e5429) * _e5431))) * _e5435) * clamp((_e5437 * 0.42f), 0.18f, 0.88f));
                                                        let _e5445 = hemi_amb;
                                                        let _e5448 = up_fac;
                                                        let _e5452 = refl_mask;
                                                        satin_sheen = ((_e5445 * (0.07f + (0.08f * _e5448))) * _e5452);
                                                        let _e5455 = colour_4;
                                                        let _e5456 = env_refl;
                                                        let _e5457 = fres_refl;
                                                        let _e5461 = shade;
                                                        let _e5464 = satin_sheen;
                                                        let _e5466 = ao;
                                                        let _e5468 = draw;
                                                        colour_4 = (_e5455 + (((((_e5456 * _e5457) * mix(0.62f, 1f, _e5461)) + _e5464) * _e5466) * _e5468.up.w));
                                                    }
                                                }
                                                let _e5473 = ndl;
                                                let _e5476 = flags;
                                                if ((_e5473 > 0f) && ((_e5476 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e5481 = n_16;
                                                        n_hp = _e5481;
                                                        let _e5483 = view;
                                                        v_hp = _e5483;
                                                        let _e5485 = sun_8;
                                                        s_hp = _e5485;
                                                        let _e5487 = v_hp;
                                                        let _e5488 = s_hp;
                                                        let _e5489 = safe_half_vec(_e5487, _e5488);
                                                        h_v = _e5489;
                                                        let _e5491 = n_hp;
                                                        let _e5492 = v_hp;
                                                        nv_s = clamp(dot(_e5491, _e5492), 0f, 1f);
                                                        let _e5499 = nv_s;
                                                        omv_s = (1f - _e5499);
                                                        let _e5502 = omv_s;
                                                        let _e5503 = omv_s;
                                                        omv_s2_ = (_e5502 * _e5503);
                                                        let _e5506 = is_road_pix;
                                                        if _e5506 {
                                                            {
                                                                let _e5511 = flags;
                                                                if ((_e5511 & 16400u) == 0u) {
                                                                    {
                                                                        let _e5518 = draw;
                                                                        rp = unpack2x16float(bitcast<u32>(_e5518.params.w));
                                                                        let _e5524 = rp;
                                                                        let _e5528 = rp;
                                                                        let _e5533 = rp;
                                                                        let _e5538 = rp;
                                                                        if ((((_e5524.x > 0.01f) && (_e5528.x <= 4f)) && (_e5533.y >= 4f)) && (_e5538.y <= 256f)) {
                                                                            {
                                                                                let _e5543 = rp;
                                                                                road_spec_scale = _e5543.x;
                                                                                let _e5545 = rp;
                                                                                road_gloss = _e5545.y;
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                                if kMobileFast {
                                                                    local_80 = 48f;
                                                                } else {
                                                                    local_80 = 96f;
                                                                }
                                                                let _e5550 = local_80;
                                                                let _e5552 = eye_dist;
                                                                aa_gloss_cap = mix(_e5550, 18f, clamp((_e5552 / 90f), 0f, 1f));
                                                                let _e5560 = road_gloss;
                                                                let _e5561 = road_layer_gloss;
                                                                let _e5565 = aa_gloss_cap;
                                                                eff_gloss = min(max((_e5560 * _e5561), 6f), _e5565);
                                                                if kMobileFast {
                                                                    let _e5570 = omv_s2_;
                                                                    let _e5571 = omv_s2_;
                                                                    local_81 = (_e5570 * _e5571);
                                                                } else {
                                                                    let _e5573 = omv_s;
                                                                    local_81 = pow(_e5573, 3.5f);
                                                                }
                                                                let _e5577 = local_81;
                                                                fres_r = (0.05f + (0.42f * _e5577));
                                                                let _e5581 = n_hp;
                                                                let _e5582 = h_v;
                                                                nh_r = clamp(dot(_e5581, _e5582), 0f, 1f);
                                                                let _e5588 = nh_r;
                                                                let _e5589 = nh_r;
                                                                nh_r2_ = (_e5588 * _e5589);
                                                                let _e5594 = ndl;
                                                                let _e5598 = ndl;
                                                                road_sun_vis = (smoothstep(0f, 0.14f, _e5594) * mix(0.55f, 1f, _e5598));
                                                                if kMobileFast {
                                                                    let _e5602 = nh_r2_;
                                                                    let _e5603 = nh_r2_;
                                                                    local_82 = (_e5602 * _e5603);
                                                                } else {
                                                                    let _e5605 = nh_r;
                                                                    let _e5606 = eff_gloss;
                                                                    let _e5611 = safe_spec_pow(_e5605, max((_e5606 * 0.18f), 3.5f));
                                                                    local_82 = _e5611;
                                                                }
                                                                let _e5613 = local_82;
                                                                broad_spec = _e5613;
                                                                let _e5615 = nh_r;
                                                                let _e5616 = eff_gloss;
                                                                let _e5617 = safe_spec_pow(_e5615, _e5616);
                                                                let _e5620 = broad_spec;
                                                                let _e5624 = road_spec_scale;
                                                                let _e5628 = road_layer_spec;
                                                                let _e5630 = fres_r;
                                                                let _e5632 = spec_mask;
                                                                let _e5634 = road_spec_mod;
                                                                let _e5636 = road_sun_vis;
                                                                let _e5638 = shade;
                                                                spec_r = (((((((((_e5617 * 0.68f) + (_e5620 * 0.26f)) * (_e5624 / 0.72f)) * _e5628) * _e5630) * _e5632) * _e5634) * _e5636) * _e5638);
                                                                let _e5641 = spec_r;
                                                                if kMobileFast {
                                                                    local_83 = 1.15f;
                                                                } else {
                                                                    local_83 = 2.2f;
                                                                }
                                                                let _e5645 = local_83;
                                                                spec_r = min(_e5641, _e5645);
                                                                let _e5647 = colour_4;
                                                                let _e5648 = sun_col;
                                                                let _e5649 = spec_r;
                                                                let _e5652 = draw;
                                                                colour_4 = (_e5647 + ((_e5648 * f32(_e5649)) * _e5652.up.w));
                                                            }
                                                        } else {
                                                            let _e5659 = refl_strength;
                                                            if ((kWorldPassMode != 2i) && (_e5659 > 0.01f)) {
                                                                {
                                                                    let _e5663 = n_hp;
                                                                    let _e5664 = h_v;
                                                                    nh_g = clamp(dot(_e5663, _e5664), 0f, 1f);
                                                                    let _e5672 = omv_s2_;
                                                                    let _e5673 = omv_s;
                                                                    fres_g = (0.14f + (0.48f * (_e5672 * _e5673)));
                                                                    let _e5678 = nh_g;
                                                                    let _e5680 = safe_spec_pow(_e5678, 6.5f);
                                                                    let _e5683 = nh_g;
                                                                    let _e5685 = safe_spec_pow(_e5683, 36f);
                                                                    let _e5689 = fres_g;
                                                                    let _e5691 = refl_mask;
                                                                    let _e5693 = ndl;
                                                                    let _e5695 = shade;
                                                                    spec_g = ((((((_e5680 * 0.42f) + (_e5685 * 0.48f)) * _e5689) * _e5691) * _e5693) * _e5695);
                                                                    let _e5698 = colour_4;
                                                                    let _e5699 = sun_col;
                                                                    let _e5700 = spec_g;
                                                                    let _e5703 = draw;
                                                                    colour_4 = (_e5698 + ((_e5699 * f32(_e5700)) * _e5703.up.w));
                                                                }
                                                            } else {
                                                                let _e5708 = has_real_spec;
                                                                if _e5708 {
                                                                    {
                                                                        let _e5711 = layer_b_w;
                                                                        let _e5715 = layer_c_w;
                                                                        terrain_layer_spec = (mix(1f, 0.5f, _e5711) * mix(1f, 0.36f, _e5715));
                                                                        let _e5721 = layer_b_w;
                                                                        let _e5724 = layer_c_w;
                                                                        terrain_layer_gloss = mix(14f, 8f, clamp(((_e5721 * 0.72f) + (_e5724 * 0.88f)), 0f, 1f));
                                                                        if kEnableSsr {
                                                                            let _e5735 = spec_mask;
                                                                            let _e5738 = terrain_layer_spec;
                                                                            surf_gloss = clamp(((0.05f + (0.08f * _e5735)) * _e5738), 0f, 0.13f);
                                                                        }
                                                                        let _e5745 = omv_s2_;
                                                                        let _e5746 = omv_s2_;
                                                                        fres = (0.03f + (0.12f * (_e5745 * _e5746)));
                                                                        let _e5751 = n_hp;
                                                                        let _e5752 = h_v;
                                                                        let _e5754 = terrain_layer_gloss;
                                                                        let _e5755 = safe_spec_pow(dot(_e5751, _e5752), _e5754);
                                                                        let _e5756 = fres;
                                                                        let _e5758 = spec_mask;
                                                                        let _e5760 = terrain_layer_spec;
                                                                        let _e5762 = ndl;
                                                                        let _e5764 = shade;
                                                                        spec = ((((((_e5755 * _e5756) * _e5758) * _e5760) * _e5762) * _e5764) * 0.22f);
                                                                        let _e5769 = colour_4;
                                                                        let _e5770 = sun_col;
                                                                        let _e5771 = spec;
                                                                        let _e5774 = draw;
                                                                        colour_4 = (_e5769 + ((_e5770 * f32(_e5771)) * _e5774.up.w));
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                if kMobileFast {
                                                    if (kWorldPassMode == 2i) {
                                                        local_84 = 2i;
                                                    } else {
                                                        local_84 = 4i;
                                                    }
                                                    let _e5784 = local_84;
                                                    local_85 = _e5784;
                                                } else {
                                                    local_85 = 24i;
                                                }
                                                let _e5787 = local_85;
                                                hl_cap = _e5787;
                                                let _e5789 = headlights;
                                                let _e5795 = hl_cap;
                                                hl_count = min(i32((_e5789.count_night.x + 0.5f)), _e5795);
                                                let _e5798 = headlights;
                                                hl_night = _e5798.count_night.y;
                                                if (kWorldPassMode == 2i) {
                                                    local_86 = 42f;
                                                } else {
                                                    local_86 = 75f;
                                                }
                                                let _e5807 = local_86;
                                                hl_max_dist = _e5807;
                                                let _e5812 = hl_count;
                                                let _e5816 = hl_night;
                                                if kMobileFast {
                                                    local_87 = 0.02f;
                                                } else {
                                                    local_87 = 0.004f;
                                                }
                                                let _e5820 = local_87;
                                                let _e5824 = eye_dist;
                                                let _e5825 = hl_max_dist;
                                                let _e5827 = flags;
                                                if ((((!(kEnvProbe) && !(kWorldDayOnly)) && (_e5812 > 0i)) && (_e5816 > _e5820)) && (!(kMobileFast) || ((_e5824 < _e5825) && ((_e5827 & kFlagBillboard) == 0u)))) {
                                                    {
                                                        loop {
                                                            let _e5839 = i_6;
                                                            let _e5840 = hl_count;
                                                            if !((_e5839 < _e5840)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e5846 = i_6;
                                                                let _e5849 = headlights.beams[_e5846];
                                                                origin_2 = _e5849.origin_range.xyz;
                                                                let _e5853 = i_6;
                                                                let _e5856 = headlights.beams[_e5853];
                                                                range_2 = _e5856.origin_range.w;
                                                                let _e5860 = v_position_1;
                                                                let _e5861 = origin_2;
                                                                to_p_2 = (_e5860 - _e5861);
                                                                let _e5864 = to_p_2;
                                                                let _e5865 = to_p_2;
                                                                d2_2 = dot(_e5864, _e5865);
                                                                let _e5868 = d2_2;
                                                                let _e5869 = range_2;
                                                                let _e5870 = range_2;
                                                                let _e5873 = d2_2;
                                                                if ((_e5868 >= (_e5869 * _e5870)) || (_e5873 < 0.04f)) {
                                                                    continue;
                                                                }
                                                                let _e5877 = i_6;
                                                                let _e5880 = headlights.beams[_e5877];
                                                                bdir_1 = _e5880.dir_power.xyz;
                                                                let _e5884 = to_p_2;
                                                                let _e5885 = bdir_1;
                                                                fwd_dot = dot(_e5884, _e5885);
                                                                let _e5888 = fwd_dot;
                                                                if (_e5888 <= 0.15f) {
                                                                    continue;
                                                                }
                                                                let _e5891 = i_6;
                                                                let _e5894 = headlights.beams[_e5891];
                                                                let _e5896 = v_position_1;
                                                                c_16 = (_e5894.proj * vec4<f32>(_e5896.x, _e5896.y, _e5896.z, 1f));
                                                                let _e5904 = c_16;
                                                                if (_e5904.w <= 0.05f) {
                                                                    continue;
                                                                }
                                                                let _e5908 = c_16;
                                                                let _e5910 = c_16;
                                                                buv_2 = (((_e5908.xy / vec2(_e5910.w)) * 0.5f) + vec2(0.5f));
                                                                let _e5920 = buv_2;
                                                                let _e5924 = buv_2;
                                                                let _e5929 = buv_2;
                                                                let _e5934 = buv_2;
                                                                if ((((_e5920.x <= 0f) || (_e5924.x >= 1f)) || (_e5929.y <= 0f)) || (_e5934.y >= 1f)) {
                                                                    continue;
                                                                }
                                                                let _e5939 = buv_2;
                                                                let _e5940 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e5939);
                                                                ck_2 = _e5940;
                                                                let _e5942 = ck_2;
                                                                let _e5944 = ck_2;
                                                                let _e5947 = ck_2;
                                                                let _e5950 = ck_2;
                                                                pattern_1 = (max(max(_e5942.x, _e5944.y), _e5947.z) * max(_e5950.w, 0.25f));
                                                                let _e5956 = d2_2;
                                                                dist_2 = sqrt(_e5956);
                                                                let _e5960 = dist_2;
                                                                let _e5961 = range_2;
                                                                att_2 = pow(clamp((1f - (_e5960 / _e5961)), 0f, 1f), 1.35f);
                                                                let _e5972 = buv_2;
                                                                let _e5978 = buv_2;
                                                                let _e5985 = buv_2;
                                                                let _e5992 = buv_2;
                                                                edge_1 = (((smoothstep(0f, 0.08f, _e5972.x) * (1f - smoothstep(0.92f, 1f, _e5978.x))) * smoothstep(0f, 0.08f, _e5985.y)) * (1f - smoothstep(0.92f, 1f, _e5992.y)));
                                                                let _e5998 = n_16;
                                                                let _e5999 = to_p_2;
                                                                let _e6001 = dist_2;
                                                                nl_hl_2 = dot(_e5998, vec3<f32>((-(_e5999) / vec3(_e6001))));
                                                                let _e6010 = nl_hl_2;
                                                                let _e6014 = nl_hl_2;
                                                                facing_2 = (smoothstep(-0.05f, 0.02f, _e6010) * mix(0.35f, 1f, clamp(_e6014, 0f, 1f)));
                                                                let _e6021 = hl_sum;
                                                                let _e6022 = i_6;
                                                                let _e6025 = headlights.beams[_e6022];
                                                                let _e6028 = pattern_1;
                                                                let _e6030 = att_2;
                                                                let _e6032 = edge_1;
                                                                let _e6034 = facing_2;
                                                                let _e6036 = i_6;
                                                                let _e6039 = headlights.beams[_e6036];
                                                                hl_sum = (_e6021 + (((((_e6025.color.xyz * _e6028) * _e6030) * _e6032) * _e6034) * _e6039.dir_power.w));
                                                            }
                                                            continuing {
                                                                let _e5843 = i_6;
                                                                i_6 = (_e5843 + 1i);
                                                            }
                                                        }
                                                        let _e6044 = colour_4;
                                                        let _e6045 = albedo_shaded;
                                                        let _e6046 = hl_sum;
                                                        let _e6048 = hl_night;
                                                        let _e6050 = draw;
                                                        colour_4 = (_e6044 + (((_e6045 * _e6046) * _e6048) * _e6050.up.w));
                                                    }
                                                }
                                                if kMobileFast {
                                                    local_88 = 2i;
                                                } else {
                                                    local_88 = 6i;
                                                }
                                                let _e6058 = local_88;
                                                dyn_cap = _e6058;
                                                let _e6060 = frame;
                                                let _e6067 = dyn_cap;
                                                dyn_count = clamp(i32((_e6060.dyn_light_meta.x + 0.5f)), 0i, _e6067);
                                                let _e6073 = dyn_count;
                                                let _e6077 = flags;
                                                if (((!(kEnvProbe) && !(kWorldDayOnly)) && (_e6073 > 0i)) && ((_e6077 & kFlagBillboard) == 0u)) {
                                                    {
                                                        let _e6088 = is_road_pix;
                                                        if _e6088 {
                                                            local_89 = 24f;
                                                        } else {
                                                            local_89 = 14f;
                                                        }
                                                        let _e6092 = local_89;
                                                        w_spec_pow = _e6092;
                                                        let _e6094 = is_road_pix;
                                                        if _e6094 {
                                                            let _e6096 = road_layer_spec;
                                                            let _e6098 = road_spec_mod;
                                                            let _e6100 = spec_mask;
                                                            local_92 = (((0.28f * _e6096) * _e6098) * _e6100);
                                                        } else {
                                                            let _e6102 = refl_strength;
                                                            if (_e6102 > 0.01f) {
                                                                let _e6106 = refl_mask;
                                                                local_91 = (0.35f * _e6106);
                                                            } else {
                                                                let _e6108 = has_real_spec;
                                                                if _e6108 {
                                                                    let _e6110 = spec_mask;
                                                                    local_90 = (0.12f * _e6110);
                                                                } else {
                                                                    local_90 = 0f;
                                                                }
                                                                let _e6114 = local_90;
                                                                local_91 = _e6114;
                                                            }
                                                            let _e6116 = local_91;
                                                            local_92 = _e6116;
                                                        }
                                                        let _e6118 = local_92;
                                                        w_spec_gain = _e6118;
                                                        loop {
                                                            let _e6122 = i_7;
                                                            let _e6123 = dyn_count;
                                                            if !((_e6122 < _e6123)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e6129 = i_7;
                                                                let _e6132 = frame.dyn_light_pos[_e6129];
                                                                lpos = _e6132.xyz;
                                                                let _e6135 = i_7;
                                                                let _e6138 = frame.dyn_light_pos[_e6135];
                                                                radius = max(_e6138.w, 0.5f);
                                                                let _e6143 = lpos;
                                                                let _e6144 = v_position_1;
                                                                to_l = (_e6143 - _e6144);
                                                                let _e6147 = to_l;
                                                                let _e6148 = to_l;
                                                                d2_3 = dot(_e6147, _e6148);
                                                                let _e6151 = radius;
                                                                let _e6152 = radius;
                                                                r2_ = (_e6151 * _e6152);
                                                                let _e6155 = d2_3;
                                                                let _e6156 = r2_;
                                                                let _e6158 = d2_3;
                                                                if ((_e6155 >= _e6156) || (_e6158 < 0.0001f)) {
                                                                    continue;
                                                                }
                                                                let _e6162 = d2_3;
                                                                dist_3 = sqrt(_e6162);
                                                                let _e6165 = to_l;
                                                                let _e6166 = dist_3;
                                                                L = vec3<f32>((_e6165 / vec3(_e6166)));
                                                                let _e6171 = n_16;
                                                                let _e6172 = L;
                                                                ndl_l = max(dot(_e6171, _e6172), 0f);
                                                                let _e6177 = ndl_l;
                                                                if (_e6177 <= 0.001f) {
                                                                    continue;
                                                                }
                                                                let _e6180 = d2_3;
                                                                let _e6181 = r2_;
                                                                ratio = f32((_e6180 / _e6181));
                                                                let _e6186 = ratio;
                                                                let _e6187 = ratio;
                                                                win = clamp((1f - (_e6186 * _e6187)), 0f, 1f);
                                                                let _e6194 = win;
                                                                let _e6195 = win;
                                                                let _e6199 = d2_3;
                                                                att_3 = ((_e6194 * _e6195) / f32((1f + (0.28f * _e6199))));
                                                                let _e6205 = i_7;
                                                                let _e6208 = frame.dyn_light_col[_e6205];
                                                                let _e6210 = att_3;
                                                                lcol = (_e6208.xyz * _e6210);
                                                                let _e6213 = dyn_diff;
                                                                let _e6214 = lcol;
                                                                let _e6215 = ndl_l;
                                                                dyn_diff = (_e6213 + (_e6214 * _e6215));
                                                                let _e6219 = w_spec_gain;
                                                                if (!(kMobileFast) && (_e6219 > 0.005f)) {
                                                                    {
                                                                        let _e6223 = L;
                                                                        let _e6224 = view;
                                                                        let _e6225 = safe_half_vec(_e6223, _e6224);
                                                                        H_l = _e6225;
                                                                        let _e6227 = n_16;
                                                                        let _e6228 = H_l;
                                                                        nh_l = clamp(dot(_e6227, _e6228), 0f, 1f);
                                                                        let _e6234 = i_7;
                                                                        let _e6237 = frame.dyn_light_col[_e6234];
                                                                        spec_s = max(_e6237.w, 0f);
                                                                        let _e6242 = dyn_spec;
                                                                        let _e6243 = lcol;
                                                                        let _e6244 = nh_l;
                                                                        let _e6245 = w_spec_pow;
                                                                        let _e6246 = safe_spec_pow(_e6244, _e6245);
                                                                        let _e6249 = w_spec_gain;
                                                                        let _e6250 = ndl_l;
                                                                        let _e6252 = spec_s;
                                                                        dyn_spec = (_e6242 + ((_e6243 * f32(_e6246)) * ((_e6249 * _e6250) * _e6252)));
                                                                    }
                                                                }
                                                            }
                                                            continuing {
                                                                let _e6126 = i_7;
                                                                i_7 = (_e6126 + 1i);
                                                            }
                                                        }
                                                        let _e6256 = colour_4;
                                                        let _e6257 = albedo_shaded;
                                                        let _e6258 = dyn_diff;
                                                        let _e6260 = dyn_spec;
                                                        let _e6262 = ao;
                                                        let _e6264 = draw;
                                                        colour_4 = (_e6256 + ((((_e6257 * _e6258) + _e6260) * _e6262) * _e6264.up.w));
                                                    }
                                                }
                                                let _e6269 = has_em;
                                                if _e6269 {
                                                    {
                                                        let _e6270 = v_emissive_thresh_1;
                                                        let _e6271 = frame;
                                                        lit_flag = step(_e6270, _e6271.sky_color.w);
                                                        let _e6276 = lit_flag;
                                                        let _e6277 = emissive_force;
                                                        em_gain = max(_e6276, _e6277);
                                                        let _e6280 = em_gain;
                                                        if (_e6280 > 0.002f) {
                                                            {
                                                                let _e6283 = v_uv0_1;
                                                                let _e6284 = draw;
                                                                em_uv_1 = (_e6283 * _e6284.tint.xy);
                                                                let _e6289 = has_lm;
                                                                if _e6289 {
                                                                    let _e6290 = em_uv_1;
                                                                    let _e6291 = textureSample(layer_c_tex, layer_c_smp, _e6290);
                                                                    local_93 = _e6291.xyz;
                                                                } else {
                                                                    let _e6293 = em_uv_1;
                                                                    let _e6294 = textureSample(light_map_tex, light_map_smp, _e6293);
                                                                    local_93 = _e6294.xyz;
                                                                }
                                                                let _e6297 = local_93;
                                                                em_1 = _e6297;
                                                                let _e6299 = colour_4;
                                                                let _e6300 = em_1;
                                                                let _e6301 = em_gain;
                                                                let _e6305 = draw;
                                                                colour_4 = (_e6299 + (((_e6300 * _e6301) * 1.6f) * _e6305.up.w));
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e6314 = frame;
                                                let _e6321 = has_lm;
                                                let _e6322 = has_em;
                                                if (((!(kWorldDayOnly) && (kWorldPassMode != 2i)) && (_e6314.ground_color.w < -0.5f)) && (_e6321 || _e6322)) {
                                                    {
                                                        let _e6325 = draw;
                                                        ip = unpack2x16float(bitcast<u32>(_e6325.params.w));
                                                        let _e6331 = frame;
                                                        amb = _e6331.ambient_color.xyz;
                                                        let _e6335 = has_lm;
                                                        if _e6335 {
                                                            {
                                                                let _e6336 = flags;
                                                                if ((_e6336 & kFlagAoMap) != 0u) {
                                                                    let _e6340 = v_uv2_1;
                                                                    let _e6341 = textureSample(ao_map_tex, ao_map_smp, _e6340);
                                                                    local_94 = _e6341.y;
                                                                } else {
                                                                    local_94 = 1f;
                                                                }
                                                                let _e6345 = local_94;
                                                                ao_i = _e6345;
                                                                let _e6347 = t_1;
                                                                let _e6349 = ip;
                                                                let _e6352 = v_uv2_1;
                                                                let _e6353 = sample_light_map_clamp(_e6352);
                                                                let _e6355 = ao_i;
                                                                let _e6358 = amb;
                                                                colour_4 = ((_e6347.xyz * _e6349.x) * (_e6353.xyz + ((_e6355 + 0.05f) * _e6358)));
                                                                let _e6362 = has_em;
                                                                if _e6362 {
                                                                    let _e6363 = colour_4;
                                                                    let _e6364 = v_uv0_1;
                                                                    let _e6365 = draw;
                                                                    let _e6369 = textureSample(layer_c_tex, layer_c_smp, (_e6364 * _e6365.tint.xy));
                                                                    let _e6371 = ip;
                                                                    colour_4 = (_e6363 + (_e6369.xyz * _e6371.x));
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e6375 = t_1;
                                                                let _e6377 = ip;
                                                                let _e6380 = amb;
                                                                let _e6382 = v_uv0_1;
                                                                let _e6383 = draw;
                                                                let _e6387 = textureSample(light_map_tex, light_map_smp, (_e6382 * _e6383.tint.xy));
                                                                let _e6389 = ip;
                                                                colour_4 = (((_e6375.xyz * _e6377.x) * _e6380) + (_e6387.xyz * _e6389.x));
                                                            }
                                                        }
                                                        let _e6393 = colour_4;
                                                        let _e6394 = draw;
                                                        colour_4 = (_e6393 * _e6394.up.w);
                                                    }
                                                }
                                                let _e6398 = colour_4;
                                                let _e6399 = eye_dist;
                                                let _e6400 = view;
                                                let _e6402 = up_10;
                                                let _e6403 = sun_8;
                                                let _e6404 = apply_haze_dir(_e6398, _e6399, -(_e6400), _e6402, _e6403);
                                                colour_4 = _e6404;
                                                let _e6411 = blend_2;
                                                if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e6411 == kCoverage))) {
                                                    {
                                                        let _e6415 = a2c_alpha;
                                                        alpha = _e6415;
                                                    }
                                                } else {
                                                    let _e6421 = blend_2;
                                                    if (((kWorldPassMode == 3i) || (kWorldPassMode == 5i)) && (_e6421 == kAlpha)) {
                                                        {
                                                            let _e6424 = flags;
                                                            let _e6428 = flags;
                                                            if (((_e6424 & kFlagVertexFade) != 0u) && ((_e6428 & kFlagDecalNoise) != 0u)) {
                                                                {
                                                                    let _e6433 = draw;
                                                                    c4_ = unpack2x16float(bitcast<u32>(_e6433.params.w));
                                                                    let _e6439 = v_uv0_1;
                                                                    let _e6440 = draw;
                                                                    let _e6444 = textureSample(splat_map_tex, splat_map_smp, (_e6439 * _e6440.tint.zw));
                                                                    mask_s = _e6444;
                                                                    let _e6446 = c4_;
                                                                    if (_e6446.y < 0f) {
                                                                        {
                                                                            let _e6450 = mask_s;
                                                                            if (_e6450.w < 0.99f) {
                                                                                let _e6454 = mask_s;
                                                                                local_95 = _e6454.w;
                                                                            } else {
                                                                                let _e6456 = mask_s;
                                                                                local_95 = dot(_e6456.xyz, vec3(0.3333f));
                                                                            }
                                                                            let _e6462 = local_95;
                                                                            mask_val = _e6462;
                                                                            let _e6464 = t_1;
                                                                            let _e6466 = mask_val;
                                                                            let _e6470 = v_colour_1;
                                                                            alpha = ((_e6464.w * _e6466) * smoothstep(0.02f, 0.98f, clamp(_e6470.w, 0f, 1f)));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e6477 = mask_s;
                                                                            if (_e6477.w < 0.99f) {
                                                                                let _e6481 = mask_s;
                                                                                local_96 = _e6481.w;
                                                                            } else {
                                                                                let _e6483 = mask_s;
                                                                                local_96 = dot(_e6483.xyz, vec3(0.3333f));
                                                                            }
                                                                            let _e6489 = local_96;
                                                                            noise_v = _e6489;
                                                                            let _e6491 = c4_;
                                                                            gain = min(abs(_e6491.x), 3.5f);
                                                                            let _e6497 = c4_;
                                                                            namp = min(abs(_e6497.y), 2.5f);
                                                                            let _e6504 = gain;
                                                                            let _e6505 = v_colour_1;
                                                                            let _e6511 = namp;
                                                                            let _e6512 = noise_v;
                                                                            fade = clamp(((0.5f + (_e6504 * (_e6505.w - 0.5f))) - (_e6511 * (_e6512 - 0.5f))), 0f, 1f);
                                                                            let _e6521 = t_1;
                                                                            let _e6523 = fade;
                                                                            alpha = (_e6521.w * _e6523);
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                let _e6525 = flags;
                                                                if ((_e6525 & kFlagRoad) != 0u) {
                                                                    {
                                                                        let _e6530 = v_colour_1;
                                                                        let _e6539 = eye_dist;
                                                                        alpha = ((1f - clamp(_e6530.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e6539))));
                                                                    }
                                                                } else {
                                                                    let _e6544 = flags;
                                                                    if ((_e6544 & kFlagVertexLit) != 0u) {
                                                                        {
                                                                            let _e6548 = t_1;
                                                                            alpha = clamp(_e6548.w, 0f, 1f);
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e6553 = t_1;
                                                                            let _e6555 = flags;
                                                                            if ((_e6555 & kFlagVertexFade) != 0u) {
                                                                                let _e6559 = v_colour_1;
                                                                                local_97 = _e6559.x;
                                                                            } else {
                                                                                let _e6561 = v_colour_1;
                                                                                local_97 = _e6561.w;
                                                                            }
                                                                            let _e6564 = local_97;
                                                                            alpha = (_e6553.w * _e6564);
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e6566 = colour_4;
                                                let _e6567 = out_rgb(_e6566);
                                                encoded_2 = _e6567;
                                                let _e6569 = blend_2;
                                                if (_e6569 == kAlpha) {
                                                    {
                                                        let _e6571 = encoded_2;
                                                        let _e6572 = alpha;
                                                        let _e6573 = (_e6571 * _e6572);
                                                        let _e6574 = alpha;
                                                        out_color = vec4<f32>(_e6573.x, _e6573.y, _e6573.z, _e6574);
                                                        return;
                                                    }
                                                } else {
                                                    let _e6579 = blend_2;
                                                    if ((_e6579 == kOpaque) && kLinearOut) {
                                                        {
                                                            let _e6582 = encoded_2;
                                                            let _e6583 = surf_gloss;
                                                            out_color = vec4<f32>(_e6582.x, _e6582.y, _e6582.z, _e6583);
                                                            return;
                                                        }
                                                    } else {
                                                        {
                                                            let _e6588 = encoded_2;
                                                            let _e6589 = alpha;
                                                            out_color = vec4<f32>(_e6588.x, _e6588.y, _e6588.z, _e6589);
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
