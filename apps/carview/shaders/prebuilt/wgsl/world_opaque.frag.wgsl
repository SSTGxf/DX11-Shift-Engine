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

fn perturb_normal_dxy_dp_duv(n_6: vec3<f32>, dp1_: vec3<f32>, dp2_: vec3<f32>, duv1_: vec2<f32>, duv2_: vec2<f32>, dxy: vec2<f32>) -> vec3<f32> {
    var n_7: vec3<f32>;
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

    n_7 = n_6;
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
    let _e223 = n_7;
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
        let _e268 = n_7;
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
        let _e307 = n_7;
        local_17 = _e307;
    }
    let _e309 = local_17;
    return _e309;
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
    let _e209 = n_9;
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

fn perturb_normal_dxy(n_10: vec3<f32>, pos: vec3<f32>, uv_8: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_9: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_11 = n_10;
    pos_1 = pos;
    uv_9 = uv_8;
    dxy_5 = dxy_4;
    let _e207 = n_11;
    let _e208 = pos_1;
    let _e209 = dpdx(_e208);
    let _e210 = pos_1;
    let _e211 = dpdy(_e210);
    let _e212 = uv_9;
    let _e213 = dxy_5;
    let _e214 = perturb_normal_dxy_dp(_e207, _e209, _e211, _e212, _e213);
    return _e214;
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
    let _e207 = n_13;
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

fn hex_hash22_(p_12: vec2<f32>) -> vec2<f32> {
    var p_13: vec2<f32>;
    var p3_: vec3<f32>;

    p_13 = p_12;
    let _e201 = p_13;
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
    var blend_1: u32;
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
    var up_10: vec3<f32>;
    var sun_8: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var fn_: vec3<f32>;
    var local_22: vec3<f32>;
    var local_23: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_24: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_25: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_26: f32;
    var shadow_scale: f32;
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
    var local_27: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var vc: vec3<f32>;
    var local_28: vec3<f32>;
    var vc_1: vec3<f32>;
    var local_29: vec3<f32>;
    var n_14: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_30: f32;
    var local_31: f32;
    var local_32: f32;
    var nm_near: f32;
    var local_33: f32;
    var local_34: f32;
    var local_35: f32;
    var nm_far: f32;
    var fade_nm: f32;
    var hex_global_nm: bool;
    var nm_uv: vec2<f32>;
    var local_36: vec3<f32>;
    var nm_dp1_: vec3<f32>;
    var local_37: vec3<f32>;
    var nm_dp2_: vec3<f32>;
    var local_38: vec2<f32>;
    var nm_dx: vec2<f32>;
    var local_39: vec2<f32>;
    var nm_dy: vec2<f32>;
    var nm_dxy: vec2<f32>;
    var _n1_: vec2<f32>;
    var _n2_: vec2<f32>;
    var _n3_: vec2<f32>;
    var local_40: vec2<f32>;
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
    var local_41: vec3<f32>;
    var n_h0_: vec3<f32>;
    var n_h1_: vec3<f32>;
    var n_m: vec3<f32>;
    var n_l2_: f32;
    var local_42: vec3<f32>;
    var spec_mask: f32 = 1f;
    var has_real_spec: bool;
    var sp_uv: vec2<f32>;
    var sp_dx: vec2<f32>;
    var sp_dy: vec2<f32>;
    var sp_sample: vec4<f32>;
    var _s1_: vec4<f32>;
    var _s2_: vec4<f32>;
    var _s3_: vec4<f32>;
    var local_43: vec4<f32>;
    var lm_scale: f32 = 1.4f;
    var ao_floor: f32 = 0.05f;
    var refl_strength: f32 = 0f;
    var lmp: vec2<f32>;
    var ao: f32 = 1f;
    var ndl: f32;
    var raw_shade: f32 = 1f;
    var is_bb_shadow: bool;
    var is_fol_soft: bool;
    var local_44: vec3<f32>;
    var s_val: f32;
    var local_45: f32;
    var shade: f32;
    var local_46: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_47: f32;
    var day_bounce: f32;
    var local_48: vec3<f32>;
    var local_49: f32;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_50: f32;
    var vcol_a_dark: f32;
    var albedo_shaded: vec3<f32>;
    var local_51: vec3<f32>;
    var sh_amb_mod: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var surf_gloss: f32 = 0f;
    var road_layer_spec: f32 = 0f;
    var road_layer_gloss: f32 = 1f;
    var is_road_pix: bool;
    var inv_b: f32;
    var rb_ratio: f32;
    var gb_ratio: f32;
    var rg_ratio: f32;
    var ochre_mask: f32;
    var local_52: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_53: f32;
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
    var local_54: vec3<f32>;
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
    var local_55: f32;
    var aa_gloss_cap: f32;
    var eff_gloss: f32;
    var local_56: f32;
    var fres_r: f32;
    var nh_r: f32;
    var nh_r2_: f32;
    var road_sun_vis: f32;
    var local_57: f32;
    var broad_spec: f32;
    var spec_r: f32;
    var local_58: f32;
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
    var local_59: i32;
    var local_60: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_61: f32;
    var hl_max_dist: f32;
    var local_62: f32;
    var hl_sum: vec3<f32> = vec3(0f);
    var i_4: i32 = 0i;
    var origin: vec3<f32>;
    var range: f32;
    var to_p: vec3<f32>;
    var d2_: f32;
    var bdir: vec3<f32>;
    var fwd_dot: f32;
    var c_13: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pattern: f32;
    var dist: f32;
    var att: f32;
    var edge: f32;
    var nl_hl: f32;
    var facing: f32;
    var local_63: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_64: f32;
    var w_spec_pow: f32;
    var local_65: f32;
    var local_66: f32;
    var local_67: f32;
    var w_spec_gain: f32;
    var local_68: f32;
    var day_sun_w: f32;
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
    var raw_lc: vec3<f32>;
    var is_red_brake: bool;
    var local_69: f32;
    var dyn_day_atten: f32;
    var lcol: vec3<f32>;
    var H_l: vec3<f32>;
    var nh_l: f32;
    var spec_s: f32;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv: vec2<f32>;
    var local_70: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_71: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var encoded: vec3<f32>;

    let _e199 = draw;
    blend_1 = u32((_e199.params.x + 0.5f));
    let _e206 = draw;
    flags = u32(round(_e206.params.y));
    need_quad_uv_deriv = (!(kMobileFast) && (kWorldPassMode != 4i));
    need_quad_pos_deriv = (!(kMobileFast) && (kWorldPassMode != 4i));
    let _e222 = need_quad_pos_deriv;
    if _e222 {
        let _e223 = v_position_1;
        let _e224 = dpdx(_e223);
        local_18 = _e224;
    } else {
        local_18 = vec3(0f);
    }
    let _e228 = local_18;
    dp1_quad = _e228;
    let _e230 = need_quad_pos_deriv;
    if _e230 {
        let _e231 = v_position_1;
        let _e232 = dpdy(_e231);
        local_19 = _e232;
    } else {
        local_19 = vec3(0f);
    }
    let _e236 = local_19;
    dp2_quad = _e236;
    let _e238 = need_quad_uv_deriv;
    if _e238 {
        let _e239 = v_uv0_1;
        let _e240 = dpdx(_e239);
        local_20 = _e240;
    } else {
        local_20 = vec2(0f);
    }
    let _e244 = local_20;
    uv0_dx_quad = _e244;
    let _e246 = need_quad_uv_deriv;
    if _e246 {
        let _e247 = v_uv0_1;
        let _e248 = dpdy(_e247);
        local_21 = _e248;
    } else {
        local_21 = vec2(0f);
    }
    let _e252 = local_21;
    uv0_dy_quad = _e252;
    let _e254 = draw;
    up_10 = normalize(_e254.up.xyz);
    let _e259 = draw;
    sun_8 = normalize(_e259.sun.xyz);
    let _e264 = frame;
    let _e267 = v_position_1;
    to_eye = (_e264.eye.xyz - _e267);
    let _e270 = to_eye;
    eye_dist = length(_e270);
    let _e273 = to_eye;
    let _e274 = eye_dist;
    view = vec3<f32>((_e273 / vec3(max(_e274, 0.0001f))));
    let _e282 = v_normal_1;
    let _e283 = v_normal_1;
    if (dot(_e282, _e283) > 0.00000001f) {
        {
            let _e287 = v_normal_1;
            n_geom = normalize(_e287);
        }
    } else {
        {
            let _e289 = dp1_quad;
            let _e290 = dp2_quad;
            fn_ = cross(_e289, _e290);
            let _e293 = fn_;
            let _e294 = fn_;
            if (dot(_e293, _e294) > 0.0000000001f) {
                let _e298 = fn_;
                local_22 = vec3<f32>(normalize(_e298));
            } else {
                let _e301 = up_10;
                local_22 = _e301;
            }
            let _e303 = local_22;
            n_geom = _e303;
        }
    }
    let _e304 = blend_1;
    let _e306 = flags;
    let _e311 = flags;
    let _e316 = n_geom;
    let _e317 = view;
    if ((((_e304 == kCoverage) || ((_e306 & kFlagAnimFlag) != 0u)) && ((_e311 & kFlagBillboard) == 0u)) && (dot(_e316, _e317) < 0f)) {
        {
            let _e322 = n_geom;
            n_geom = -(_e322);
        }
    }
    let _e324 = frame;
    if (_e324.sun_color.w >= 0f) {
        let _e329 = frame;
        local_23 = _e329.sun_color.xyz;
    } else {
        local_23 = kSunColour;
    }
    let _e333 = local_23;
    sun_col = _e333;
    let _e335 = frame;
    if (_e335.sun_color.w >= 0f) {
        let _e340 = frame;
        local_24 = _e340.sky_color.xyz;
    } else {
        local_24 = kSkyColour;
    }
    let _e344 = local_24;
    sky_col = _e344;
    let _e346 = frame;
    if (_e346.sun_color.w >= 0f) {
        let _e351 = frame;
        local_25 = _e351.ground_color.xyz;
    } else {
        local_25 = kGroundColour;
    }
    let _e355 = local_25;
    gnd_col = _e355;
    let _e357 = frame;
    if (_e357.sun_color.w >= 0f) {
        let _e362 = frame;
        local_26 = clamp(_e362.sun_color.w, 0f, 1f);
    } else {
        let _e368 = frame;
        local_26 = clamp(_e368.shadow.z, 0f, 1f);
    }
    let _e375 = local_26;
    shadow_scale = _e375;
    let _e394 = v_uv0_1;
    let _e395 = draw;
    uv_b_saved = (_e394 * _e395.tint.zw);
    let _e411 = flags;
    if ((_e411 & kFlagTextured) != 0u) {
        {
            let _e422 = frame;
            hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e422.shadow_bias.z > 0.5f));
            let _e429 = hex_global;
            let _e430 = flags;
            let _e438 = flags;
            if ((_e429 && ((_e430 & 12u) != 0u)) && ((_e438 & 1048608u) == 0u)) {
                {
                    let _e448 = n_geom;
                    let _e449 = up_10;
                    ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e448, _e449)));
                    let _e457 = eye_dist;
                    dist_w = (1f - smoothstep(180f, 220f, f32(_e457)));
                    let _e462 = ny_w;
                    let _e463 = dist_w;
                    hex_blend = (_e462 * _e463);
                }
            }
            let _e465 = hex_blend;
            use_hex = (_e465 > 0.001f);
            let _e468 = v_uv0_1;
            let _e469 = draw;
            uv_a = (_e468 * _e469.tint.xy);
            let _e474 = hex_global;
            if _e474 {
                {
                    let _e475 = uv0_dx_quad;
                    let _e476 = draw;
                    uv_a_dx = (_e475 * _e476.tint.xy);
                    let _e481 = uv0_dy_quad;
                    let _e482 = draw;
                    uv_a_dy = (_e481 * _e482.tint.xy);
                    let _e487 = use_hex;
                    if _e487 {
                        {
                            loop {
                                {
                                    let _e489 = uv_a;
                                    let _e492 = hex_tile_setup(_e489, (&_bw));
                                    hex_a = _e492;
                                    let _e493 = hex_a;
                                    let _e495 = hex_a;
                                    let _e497 = uv_a_dx;
                                    let _e498 = hex_rot_v(_e495.cs1_, _e497);
                                    let _e499 = hex_a;
                                    let _e501 = uv_a_dy;
                                    let _e502 = hex_rot_v(_e499.cs1_, _e501);
                                    let _e503 = textureSampleGrad(albedo_tex, albedo_smp, _e493.uv1_, _e498, _e502);
                                    _c1_ = _e503;
                                    let _e505 = hex_a;
                                    let _e507 = hex_a;
                                    let _e509 = uv_a_dx;
                                    let _e510 = hex_rot_v(_e507.cs2_, _e509);
                                    let _e511 = hex_a;
                                    let _e513 = uv_a_dy;
                                    let _e514 = hex_rot_v(_e511.cs2_, _e513);
                                    let _e515 = textureSampleGrad(albedo_tex, albedo_smp, _e505.uv2_, _e510, _e514);
                                    _c2_ = _e515;
                                    let _e517 = hex_a;
                                    let _e519 = hex_a;
                                    let _e521 = uv_a_dx;
                                    let _e522 = hex_rot_v(_e519.cs3_, _e521);
                                    let _e523 = hex_a;
                                    let _e525 = uv_a_dy;
                                    let _e526 = hex_rot_v(_e523.cs3_, _e525);
                                    let _e527 = textureSampleGrad(albedo_tex, albedo_smp, _e517.uv3_, _e522, _e526);
                                    _c3_ = _e527;
                                    let _e529 = _c1_;
                                    let _e530 = _c2_;
                                    let _e531 = _c3_;
                                    let _e532 = _bw;
                                    let _e533 = hex_tile_weights(_e529, _e530, _e531, _e532);
                                    hex_w_a = _e533;
                                    let _e534 = _c1_;
                                    let _e535 = hex_w_a;
                                    let _e538 = _c2_;
                                    let _e539 = hex_w_a;
                                    let _e543 = _c3_;
                                    let _e544 = hex_w_a;
                                    t_1 = (((_e534 * _e535.x) + (_e538 * _e539.y)) + (_e543 * _e544.z));
                                }
                                if true {
                                    break;
                                }
                            }
                            let _e550 = hex_blend;
                            if (_e550 < 0.999f) {
                                {
                                    let _e553 = uv_a;
                                    let _e554 = uv_a_dx;
                                    let _e555 = uv_a_dy;
                                    let _e556 = textureSampleGrad(albedo_tex, albedo_smp, _e553, _e554, _e555);
                                    let _e557 = t_1;
                                    let _e558 = hex_blend;
                                    t_1 = mix(_e556, _e557, vec4(_e558));
                                }
                            }
                        }
                    } else {
                        {
                            let _e561 = uv_a;
                            let _e562 = uv_a_dx;
                            let _e563 = uv_a_dy;
                            let _e564 = textureSampleGrad(albedo_tex, albedo_smp, _e561, _e562, _e563);
                            t_1 = _e564;
                        }
                    }
                }
            } else {
                {
                    let _e565 = uv_a;
                    let _e566 = textureSample(albedo_tex, albedo_smp, _e565);
                    t_1 = _e566;
                }
            }
            let _e569 = flags;
            if ((kWorldPassMode != 2i) && ((_e569 & 12u) != 0u)) {
                {
                    let _e577 = v_uv0_1;
                    let _e578 = draw;
                    uv_b = (_e577 * _e578.tint.zw);
                    let _e583 = uv_b;
                    uv_b_saved = _e583;
                    let _e585 = hex_global;
                    if _e585 {
                        {
                            let _e586 = uv0_dx_quad;
                            let _e587 = draw;
                            uv_b_dx = (_e586 * _e587.tint.zw);
                            let _e592 = uv0_dy_quad;
                            let _e593 = draw;
                            uv_b_dy = (_e592 * _e593.tint.zw);
                            let _e598 = use_hex;
                            if _e598 {
                                {
                                    loop {
                                        {
                                            let _e600 = uv_b;
                                            let _e603 = hex_tile_setup(_e600, (&_bw_1));
                                            hex_b = _e603;
                                            let _e604 = hex_b;
                                            let _e606 = hex_b;
                                            let _e608 = uv_b_dx;
                                            let _e609 = hex_rot_v(_e606.cs1_, _e608);
                                            let _e610 = hex_b;
                                            let _e612 = uv_b_dy;
                                            let _e613 = hex_rot_v(_e610.cs1_, _e612);
                                            let _e614 = textureSampleGrad(layer_b_tex, layer_b_smp, _e604.uv1_, _e609, _e613);
                                            _c1_1 = _e614;
                                            let _e616 = hex_b;
                                            let _e618 = hex_b;
                                            let _e620 = uv_b_dx;
                                            let _e621 = hex_rot_v(_e618.cs2_, _e620);
                                            let _e622 = hex_b;
                                            let _e624 = uv_b_dy;
                                            let _e625 = hex_rot_v(_e622.cs2_, _e624);
                                            let _e626 = textureSampleGrad(layer_b_tex, layer_b_smp, _e616.uv2_, _e621, _e625);
                                            _c2_1 = _e626;
                                            let _e628 = hex_b;
                                            let _e630 = hex_b;
                                            let _e632 = uv_b_dx;
                                            let _e633 = hex_rot_v(_e630.cs3_, _e632);
                                            let _e634 = hex_b;
                                            let _e636 = uv_b_dy;
                                            let _e637 = hex_rot_v(_e634.cs3_, _e636);
                                            let _e638 = textureSampleGrad(layer_b_tex, layer_b_smp, _e628.uv3_, _e633, _e637);
                                            _c3_1 = _e638;
                                            let _e640 = _c1_1;
                                            let _e641 = _c2_1;
                                            let _e642 = _c3_1;
                                            let _e643 = _bw_1;
                                            let _e644 = hex_tile_weights(_e640, _e641, _e642, _e643);
                                            hex_w_b = _e644;
                                            let _e645 = _c1_1;
                                            let _e646 = hex_w_b;
                                            let _e649 = _c2_1;
                                            let _e650 = hex_w_b;
                                            let _e654 = _c3_1;
                                            let _e655 = hex_w_b;
                                            b_2 = (((_e645 * _e646.x) + (_e649 * _e650.y)) + (_e654 * _e655.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e661 = hex_blend;
                                    if (_e661 < 0.999f) {
                                        {
                                            let _e664 = uv_b;
                                            let _e665 = uv_b_dx;
                                            let _e666 = uv_b_dy;
                                            let _e667 = textureSampleGrad(layer_b_tex, layer_b_smp, _e664, _e665, _e666);
                                            let _e668 = b_2;
                                            let _e669 = hex_blend;
                                            b_2 = mix(_e667, _e668, vec4(_e669));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e672 = uv_b;
                                    let _e673 = uv_b_dx;
                                    let _e674 = uv_b_dy;
                                    let _e675 = textureSampleGrad(layer_b_tex, layer_b_smp, _e672, _e673, _e674);
                                    b_2 = _e675;
                                }
                            }
                        }
                    } else {
                        {
                            let _e676 = uv_b;
                            let _e677 = textureSample(layer_b_tex, layer_b_smp, _e676);
                            b_2 = _e677;
                        }
                    }
                    let _e678 = flags;
                    if ((_e678 & kFlagSplat) != 0u) {
                        {
                            let _e682 = v_uv1_1;
                            let _e683 = textureSample(splat_map_tex, splat_map_smp, _e682);
                            sp = _e683;
                            let _e685 = sp;
                            layer_b_w = clamp(_e685.x, 0f, 1f);
                            let _e690 = t_1;
                            let _e691 = b_2;
                            let _e692 = layer_b_w;
                            t_1 = mix(_e690, _e691, vec4(_e692));
                            let _e695 = flags;
                            if ((_e695 & kFlagLayerC) != 0u) {
                                {
                                    let _e699 = draw;
                                    tc = unpack2x16float(bitcast<u32>(_e699.params.w));
                                    let _e705 = tc;
                                    if (abs(_e705.x) < 0.0001f) {
                                        let _e711 = draw;
                                        tc.x = _e711.tint.z;
                                    }
                                    let _e714 = tc;
                                    if (abs(_e714.y) < 0.0001f) {
                                        let _e720 = draw;
                                        tc.y = _e720.tint.w;
                                    }
                                    let _e723 = v_uv0_1;
                                    let _e724 = tc;
                                    uv_c = (_e723 * _e724);
                                    let _e728 = hex_global;
                                    if _e728 {
                                        {
                                            let _e729 = uv0_dx_quad;
                                            let _e730 = tc;
                                            uv_c_dx = (_e729 * _e730);
                                            let _e733 = uv0_dy_quad;
                                            let _e734 = tc;
                                            uv_c_dy = (_e733 * _e734);
                                            let _e737 = use_hex;
                                            if _e737 {
                                                {
                                                    loop {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e741 = uv_c;
                                                                    let _e744 = hex_tile_setup(_e741, (&_bw_2));
                                                                    _hs = _e744;
                                                                    let _e745 = _hs;
                                                                    let _e747 = _hs;
                                                                    let _e749 = uv_c_dx;
                                                                    let _e750 = hex_rot_v(_e747.cs1_, _e749);
                                                                    let _e751 = _hs;
                                                                    let _e753 = uv_c_dy;
                                                                    let _e754 = hex_rot_v(_e751.cs1_, _e753);
                                                                    let _e755 = textureSampleGrad(layer_c_tex, layer_c_smp, _e745.uv1_, _e750, _e754);
                                                                    _c1_2 = _e755;
                                                                    let _e757 = _hs;
                                                                    let _e759 = _hs;
                                                                    let _e761 = uv_c_dx;
                                                                    let _e762 = hex_rot_v(_e759.cs2_, _e761);
                                                                    let _e763 = _hs;
                                                                    let _e765 = uv_c_dy;
                                                                    let _e766 = hex_rot_v(_e763.cs2_, _e765);
                                                                    let _e767 = textureSampleGrad(layer_c_tex, layer_c_smp, _e757.uv2_, _e762, _e766);
                                                                    _c2_2 = _e767;
                                                                    let _e769 = _hs;
                                                                    let _e771 = _hs;
                                                                    let _e773 = uv_c_dx;
                                                                    let _e774 = hex_rot_v(_e771.cs3_, _e773);
                                                                    let _e775 = _hs;
                                                                    let _e777 = uv_c_dy;
                                                                    let _e778 = hex_rot_v(_e775.cs3_, _e777);
                                                                    let _e779 = textureSampleGrad(layer_c_tex, layer_c_smp, _e769.uv3_, _e774, _e778);
                                                                    _c3_2 = _e779;
                                                                    let _e781 = _c1_2;
                                                                    let _e782 = _c2_2;
                                                                    let _e783 = _c3_2;
                                                                    let _e784 = _bw_2;
                                                                    let _e785 = hex_tile_weights(_e781, _e782, _e783, _e784);
                                                                    _hw = _e785;
                                                                    let _e786 = _c1_2;
                                                                    let _e787 = _hw;
                                                                    let _e790 = _c2_2;
                                                                    let _e791 = _hw;
                                                                    let _e795 = _c3_2;
                                                                    let _e796 = _hw;
                                                                    c_11 = (((_e786 * _e787.x) + (_e790 * _e791.y)) + (_e795 * _e796.z));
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
                                                    let _e804 = hex_blend;
                                                    if (_e804 < 0.999f) {
                                                        {
                                                            let _e807 = uv_c;
                                                            let _e808 = uv_c_dx;
                                                            let _e809 = uv_c_dy;
                                                            let _e810 = textureSampleGrad(layer_c_tex, layer_c_smp, _e807, _e808, _e809);
                                                            let _e811 = c_11;
                                                            let _e812 = hex_blend;
                                                            c_11 = mix(_e810, _e811, vec4(_e812));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e815 = uv_c;
                                                    let _e816 = uv_c_dx;
                                                    let _e817 = uv_c_dy;
                                                    let _e818 = textureSampleGrad(layer_c_tex, layer_c_smp, _e815, _e816, _e817);
                                                    c_11 = _e818;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e819 = uv_c;
                                            let _e820 = textureSample(layer_c_tex, layer_c_smp, _e819);
                                            c_11 = _e820;
                                        }
                                    }
                                    let _e821 = sp;
                                    let _e823 = c_11;
                                    wc = clamp((_e821.y * _e823.w), 0f, 1f);
                                    let _e830 = wc;
                                    layer_c_w = _e830;
                                    let _e831 = t_1;
                                    let _e832 = c_11;
                                    let _e833 = wc;
                                    t_1 = mix(_e831, _e832, vec4(_e833));
                                }
                            }
                        }
                    } else {
                        {
                            let _e840 = eye_dist;
                            let _e845 = flags;
                            let _e850 = flags;
                            if (((!(kEnvProbe) && (!(kMobileFast) || (_e840 < 50f))) && ((_e845 & kFlagRoad) != 0u)) && ((_e850 & kFlagRoadNoise) != 0u)) {
                                {
                                    let _e855 = v_uv0_1;
                                    let _e858 = textureSample(splat_map_tex, splat_map_smp, (_e855 * 0.5f));
                                    road_noise_luma = dot(_e858.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                    let _e865 = road_noise_luma;
                                    noise_edge = ((_e865 - 0.5f) * 0.3f);
                                }
                            }
                            let _e870 = v_colour_1;
                            raw_b = clamp(_e870.x, 0f, 1f);
                            let _e878 = raw_b;
                            let _e883 = raw_b;
                            edge_mask_b = (smoothstep(0f, 0.12f, _e878) * (1f - smoothstep(0.88f, 1f, _e883)));
                            let _e888 = raw_b;
                            let _e889 = noise_edge;
                            let _e890 = edge_mask_b;
                            layer_b_w = clamp((_e888 + (_e889 * _e890)), 0f, 1f);
                            let _e896 = t_1;
                            let _e897 = b_2;
                            let _e898 = layer_b_w;
                            t_1 = mix(_e896, _e897, vec4(_e898));
                            let _e901 = flags;
                            let _e905 = flags;
                            if (((_e901 & kFlagRoad) != 0u) && ((_e905 & kFlagLayerC) != 0u)) {
                                {
                                    let _e910 = draw;
                                    tc_1 = unpack2x16float(bitcast<u32>(_e910.params.w));
                                    let _e916 = tc_1;
                                    if (abs(_e916.x) < 0.0001f) {
                                        let _e922 = draw;
                                        tc_1.x = _e922.tint.z;
                                    }
                                    let _e925 = tc_1;
                                    if (abs(_e925.y) < 0.0001f) {
                                        let _e931 = draw;
                                        tc_1.y = _e931.tint.w;
                                    }
                                    let _e934 = v_uv0_1;
                                    let _e935 = tc_1;
                                    let _e937 = textureSample(layer_c_tex, layer_c_smp, (_e934 * _e935));
                                    c_12 = _e937;
                                    let _e939 = v_colour_1;
                                    raw_c = clamp(_e939.y, 0f, 1f);
                                    let _e947 = raw_c;
                                    let _e952 = raw_c;
                                    edge_mask_c = (smoothstep(0f, 0.12f, _e947) * (1f - smoothstep(0.88f, 1f, _e952)));
                                    let _e957 = raw_c;
                                    let _e958 = noise_edge;
                                    let _e959 = edge_mask_c;
                                    layer_c_w = clamp((_e957 + (_e958 * _e959)), 0f, 1f);
                                    let _e965 = t_1;
                                    let _e966 = c_12;
                                    let _e967 = layer_c_w;
                                    t_1 = mix(_e965, _e966, vec4(_e967));
                                }
                            }
                        }
                    }
                }
            }
            let _e974 = flags;
            if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e974 & kFlagRoad) != 0u)) {
                {
                    let _e979 = flags;
                    let _e984 = eye_dist;
                    if (((_e979 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e984 < 50f))) {
                        {
                            let _e989 = road_noise_luma;
                            if (_e989 >= 0f) {
                                let _e992 = road_noise_luma;
                                local_27 = _e992;
                            } else {
                                let _e993 = v_uv0_1;
                                let _e996 = textureSample(splat_map_tex, splat_map_smp, (_e993 * 0.5f));
                                local_27 = dot(_e996.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                            }
                            let _e1004 = local_27;
                            rn_spec = _e1004;
                            let _e1006 = road_spec_mod;
                            let _e1009 = rn_spec;
                            road_spec_mod = (_e1006 * mix(0.88f, 1.12f, _e1009));
                        }
                    }
                    let _e1012 = flags;
                    let _e1017 = eye_dist;
                    if (((_e1012 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e1017 < 85f))) {
                        {
                            let _e1022 = v_uv1_1;
                            let _e1023 = textureSample(spec_map_tex, spec_map_smp, _e1022);
                            r_mod = _e1023.xyz;
                            let _e1026 = t_1;
                            let _e1028 = t_1;
                            let _e1034 = r_mod;
                            let _e1041 = (_e1028.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e1034), vec3(0.75f), vec3(1.22f)));
                            t_1.x = _e1041.x;
                            t_1.y = _e1041.y;
                            t_1.z = _e1041.z;
                            let _e1048 = road_spec_mod;
                            let _e1051 = r_mod;
                            road_spec_mod = (_e1048 * mix(0.86f, 1.14f, dot(_e1051, vec3(0.3333f))));
                        }
                    }
                }
            }
            let _e1057 = flags;
            if ((_e1057 & kFlagVertexLit) != 0u) {
                {
                    let _e1061 = v_colour_1;
                    vc = max(_e1061.xyz, vec3(0f));
                    let _e1067 = t_1;
                    let _e1069 = t_1;
                    if kMobileFast {
                        let _e1071 = vc;
                        let _e1072 = vc;
                        local_28 = (_e1071 * _e1072);
                    } else {
                        let _e1074 = vc;
                        local_28 = pow(_e1074, vec3(2.2f));
                    }
                    let _e1079 = local_28;
                    let _e1080 = (_e1069.xyz * _e1079);
                    t_1.x = _e1080.x;
                    t_1.y = _e1080.y;
                    t_1.z = _e1080.z;
                }
            }
        }
    } else {
        let _e1087 = flags;
        if ((_e1087 & kFlagVertexLit) != 0u) {
            {
                let _e1091 = v_colour_1;
                vc_1 = max(_e1091.xyz, vec3(0f));
                if kMobileFast {
                    let _e1097 = vc_1;
                    let _e1098 = vc_1;
                    local_29 = (_e1097 * _e1098);
                } else {
                    let _e1100 = vc_1;
                    local_29 = pow(_e1100, vec3(2.2f));
                }
                let _e1105 = local_29;
                let _e1106 = draw;
                let _e1109 = (_e1105 * _e1106.tint.xyz);
                let _e1110 = v_colour_1;
                t_1 = vec4<f32>(_e1109.x, _e1109.y, _e1109.z, _e1110.w);
            }
        } else {
            {
                let _e1116 = draw;
                let _e1118 = _e1116.tint.xyz;
                t_1 = vec4<f32>(_e1118.x, _e1118.y, _e1118.z, 1f);
            }
        }
    }
    let _e1124 = n_geom;
    n_14 = _e1124;
    let _e1131 = flags;
    let _e1136 = flags;
    let _e1141 = flags;
    let _e1149 = flags;
    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e1131 & kFlagNormalMap) != 0u)) && ((_e1136 & kFlagBillboard) == 0u)) && ((_e1141 & 12u) != 0u)) && ((_e1149 & kFlagRoadModulate) == 0u)) {
        {
            let _e1154 = flags;
            let _e1161 = flags;
            explicit_norm_b = (((_e1154 & 1081344u) == 0u) && ((_e1161 & kFlagWaterNormalB) != 0u));
            let _e1167 = explicit_norm_b;
            if _e1167 {
                {
                    spec_slot_is_norm_b = true;
                }
            } else {
                let _e1169 = flags;
                if ((_e1169 & kFlagSpecMap) != 0u) {
                    {
                        let _e1176 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                        sp_avg = _e1176;
                        let _e1178 = sp_avg;
                        let _e1182 = sp_avg;
                        let _e1187 = sp_avg;
                        let _e1195 = sp_avg;
                        if ((((_e1178.z < 0.001f) && (_e1182.w > 0.995f)) && (abs((_e1187.x - 0.5f)) < 0.2f)) && (abs((_e1195.y - 0.5f)) < 0.2f)) {
                            {
                                spec_slot_is_norm_b = true;
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1205 = flags;
    let _e1210 = flags;
    let _e1215 = draw;
    if (((!(kEnvProbe) && ((_e1205 & kFlagNormalMap) != 0u)) && ((_e1210 & kFlagBillboard) == 0u)) && (_e1215.params.z < 0.5f)) {
        {
            if kMobileFast {
                let _e1221 = flags;
                if ((_e1221 & kFlagRoad) != 0u) {
                    local_30 = 24f;
                } else {
                    local_30 = 22f;
                }
                let _e1228 = local_30;
                local_32 = _e1228;
            } else {
                let _e1229 = flags;
                if ((_e1229 & kFlagRoad) != 0u) {
                    local_31 = 95f;
                } else {
                    local_31 = 75f;
                }
                let _e1236 = local_31;
                local_32 = _e1236;
            }
            let _e1238 = local_32;
            nm_near = _e1238;
            if kMobileFast {
                let _e1240 = flags;
                if ((_e1240 & kFlagRoad) != 0u) {
                    local_33 = 44f;
                } else {
                    local_33 = 40f;
                }
                let _e1247 = local_33;
                local_35 = _e1247;
            } else {
                let _e1248 = flags;
                if ((_e1248 & kFlagRoad) != 0u) {
                    local_34 = 165f;
                } else {
                    local_34 = 130f;
                }
                let _e1255 = local_34;
                local_35 = _e1255;
            }
            let _e1257 = local_35;
            nm_far = _e1257;
            let _e1260 = nm_near;
            let _e1261 = nm_far;
            let _e1262 = eye_dist;
            fade_nm = (1f - smoothstep(_e1260, _e1261, _e1262));
            let _e1266 = fade_nm;
            if (_e1266 > 0.001f) {
                {
                    let _e1274 = frame;
                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e1274.shadow_bias.z > 0.5f));
                    let _e1281 = v_uv0_1;
                    let _e1282 = draw;
                    nm_uv = (_e1281 * _e1282.tint.xy);
                    if kMobileFast {
                        let _e1287 = v_position_1;
                        let _e1288 = dpdx(_e1287);
                        local_36 = _e1288;
                    } else {
                        let _e1289 = dp1_quad;
                        local_36 = _e1289;
                    }
                    let _e1291 = local_36;
                    nm_dp1_ = _e1291;
                    if kMobileFast {
                        let _e1293 = v_position_1;
                        let _e1294 = dpdy(_e1293);
                        local_37 = _e1294;
                    } else {
                        let _e1295 = dp2_quad;
                        local_37 = _e1295;
                    }
                    let _e1297 = local_37;
                    nm_dp2_ = _e1297;
                    if kMobileFast {
                        let _e1299 = v_uv0_1;
                        let _e1300 = dpdx(_e1299);
                        local_38 = _e1300;
                    } else {
                        let _e1301 = uv0_dx_quad;
                        local_38 = _e1301;
                    }
                    let _e1303 = local_38;
                    let _e1304 = draw;
                    nm_dx = (_e1303 * _e1304.tint.xy);
                    if kMobileFast {
                        let _e1309 = v_uv0_1;
                        let _e1310 = dpdy(_e1309);
                        local_39 = _e1310;
                    } else {
                        let _e1311 = uv0_dy_quad;
                        local_39 = _e1311;
                    }
                    let _e1313 = local_39;
                    let _e1314 = draw;
                    nm_dy = (_e1313 * _e1314.tint.xy);
                    let _e1320 = hex_global_nm;
                    if _e1320 {
                        {
                            let _e1321 = use_hex;
                            if _e1321 {
                                {
                                    loop {
                                        {
                                            let _e1322 = hex_a;
                                            let _e1324 = hex_a;
                                            let _e1326 = hex_a;
                                            let _e1328 = nm_dx;
                                            let _e1329 = hex_rot_v(_e1326.cs1_, _e1328);
                                            let _e1330 = hex_a;
                                            let _e1332 = nm_dy;
                                            let _e1333 = hex_rot_v(_e1330.cs1_, _e1332);
                                            let _e1334 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1324.uv1_, _e1329, _e1333);
                                            let _e1341 = hex_rot_t(_e1322.cs1_, ((_e1334.xy * 2f) - vec2(1f)));
                                            _n1_ = _e1341;
                                            let _e1343 = hex_a;
                                            let _e1345 = hex_a;
                                            let _e1347 = hex_a;
                                            let _e1349 = nm_dx;
                                            let _e1350 = hex_rot_v(_e1347.cs2_, _e1349);
                                            let _e1351 = hex_a;
                                            let _e1353 = nm_dy;
                                            let _e1354 = hex_rot_v(_e1351.cs2_, _e1353);
                                            let _e1355 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1345.uv2_, _e1350, _e1354);
                                            let _e1362 = hex_rot_t(_e1343.cs2_, ((_e1355.xy * 2f) - vec2(1f)));
                                            _n2_ = _e1362;
                                            let _e1364 = hex_a;
                                            let _e1366 = hex_a;
                                            let _e1368 = hex_a;
                                            let _e1370 = nm_dx;
                                            let _e1371 = hex_rot_v(_e1368.cs3_, _e1370);
                                            let _e1372 = hex_a;
                                            let _e1374 = nm_dy;
                                            let _e1375 = hex_rot_v(_e1372.cs3_, _e1374);
                                            let _e1376 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1366.uv3_, _e1371, _e1375);
                                            let _e1383 = hex_rot_t(_e1364.cs3_, ((_e1376.xy * 2f) - vec2(1f)));
                                            _n3_ = _e1383;
                                            let _e1385 = _n1_;
                                            let _e1386 = hex_w_a;
                                            let _e1389 = _n2_;
                                            let _e1390 = hex_w_a;
                                            let _e1394 = _n3_;
                                            let _e1395 = hex_w_a;
                                            nm_dxy = (((_e1385 * _e1386.x) + (_e1389 * _e1390.y)) + (_e1394 * _e1395.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1401 = hex_blend;
                                    if (_e1401 < 0.999f) {
                                        {
                                            let _e1404 = nm_uv;
                                            let _e1405 = nm_dx;
                                            let _e1406 = nm_dy;
                                            let _e1407 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1404, _e1405, _e1406);
                                            let _e1414 = nm_dxy;
                                            let _e1415 = hex_blend;
                                            nm_dxy = mix(((_e1407.xy * 2f) - vec2(1f)), _e1414, vec2(_e1415));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1418 = nm_uv;
                                    let _e1419 = nm_dx;
                                    let _e1420 = nm_dy;
                                    let _e1421 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1418, _e1419, _e1420);
                                    nm_dxy = ((_e1421.xy * 2f) - vec2(1f));
                                }
                            }
                        }
                    } else {
                        {
                            if kMobileFast {
                                let _e1428 = nm_uv;
                                let _e1429 = textureSample(normal_map_tex, normal_map_smp, _e1428);
                                local_40 = _e1429.xy;
                            } else {
                                let _e1431 = nm_uv;
                                let _e1432 = nm_dx;
                                let _e1433 = nm_dy;
                                let _e1434 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1431, _e1432, _e1433);
                                local_40 = _e1434.xy;
                            }
                            let _e1437 = local_40;
                            nm_dxy = ((_e1437 * 2f) - vec2(1f));
                        }
                    }
                    let _e1443 = n_geom;
                    let _e1444 = nm_dp1_;
                    let _e1445 = nm_dp2_;
                    let _e1446 = nm_dx;
                    let _e1447 = nm_dy;
                    let _e1448 = nm_dxy;
                    let _e1449 = perturb_normal_dxy_dp_duv(_e1443, _e1444, _e1445, _e1446, _e1447, _e1448);
                    np = _e1449;
                    let _e1453 = spec_slot_is_norm_b;
                    let _e1454 = layer_b_w;
                    if (_e1453 && (_e1454 > 0.01f)) {
                        {
                            let _e1458 = uv0_dx_quad;
                            let _e1459 = draw;
                            sb_dx = (_e1458 * _e1459.tint.zw);
                            let _e1464 = uv0_dy_quad;
                            let _e1465 = draw;
                            sb_dy = (_e1464 * _e1465.tint.zw);
                            let _e1471 = hex_global_nm;
                            let _e1472 = use_hex;
                            if (_e1471 && _e1472) {
                                {
                                    loop {
                                        {
                                            let _e1474 = hex_b;
                                            let _e1476 = hex_b;
                                            let _e1478 = hex_b;
                                            let _e1480 = sb_dx;
                                            let _e1481 = hex_rot_v(_e1478.cs1_, _e1480);
                                            let _e1482 = hex_b;
                                            let _e1484 = sb_dy;
                                            let _e1485 = hex_rot_v(_e1482.cs1_, _e1484);
                                            let _e1486 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1476.uv1_, _e1481, _e1485);
                                            let _e1493 = hex_rot_t(_e1474.cs1_, ((_e1486.xy * 2f) - vec2(1f)));
                                            _n1_1 = _e1493;
                                            let _e1495 = hex_b;
                                            let _e1497 = hex_b;
                                            let _e1499 = hex_b;
                                            let _e1501 = sb_dx;
                                            let _e1502 = hex_rot_v(_e1499.cs2_, _e1501);
                                            let _e1503 = hex_b;
                                            let _e1505 = sb_dy;
                                            let _e1506 = hex_rot_v(_e1503.cs2_, _e1505);
                                            let _e1507 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1497.uv2_, _e1502, _e1506);
                                            let _e1514 = hex_rot_t(_e1495.cs2_, ((_e1507.xy * 2f) - vec2(1f)));
                                            _n2_1 = _e1514;
                                            let _e1516 = hex_b;
                                            let _e1518 = hex_b;
                                            let _e1520 = hex_b;
                                            let _e1522 = sb_dx;
                                            let _e1523 = hex_rot_v(_e1520.cs3_, _e1522);
                                            let _e1524 = hex_b;
                                            let _e1526 = sb_dy;
                                            let _e1527 = hex_rot_v(_e1524.cs3_, _e1526);
                                            let _e1528 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1518.uv3_, _e1523, _e1527);
                                            let _e1535 = hex_rot_t(_e1516.cs3_, ((_e1528.xy * 2f) - vec2(1f)));
                                            _n3_1 = _e1535;
                                            let _e1537 = _n1_1;
                                            let _e1538 = hex_w_b;
                                            let _e1541 = _n2_1;
                                            let _e1542 = hex_w_b;
                                            let _e1546 = _n3_1;
                                            let _e1547 = hex_w_b;
                                            nm_b_dxy = (((_e1537 * _e1538.x) + (_e1541 * _e1542.y)) + (_e1546 * _e1547.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1553 = hex_blend;
                                    if (_e1553 < 0.999f) {
                                        {
                                            let _e1556 = uv_b_saved;
                                            let _e1557 = sb_dx;
                                            let _e1558 = sb_dy;
                                            let _e1559 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1556, _e1557, _e1558);
                                            let _e1566 = nm_b_dxy;
                                            let _e1567 = hex_blend;
                                            nm_b_dxy = mix(((_e1559.xy * 2f) - vec2(1f)), _e1566, vec2(_e1567));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1570 = uv_b_saved;
                                    let _e1571 = sb_dx;
                                    let _e1572 = sb_dy;
                                    let _e1573 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1570, _e1571, _e1572);
                                    nm_b_dxy = ((_e1573.xy * 2f) - vec2(1f));
                                }
                            }
                            let _e1580 = n_geom;
                            let _e1581 = dp1_quad;
                            let _e1582 = dp2_quad;
                            let _e1583 = sb_dx;
                            let _e1584 = sb_dy;
                            let _e1585 = nm_b_dxy;
                            let _e1586 = perturb_normal_dxy_dp_duv(_e1580, _e1581, _e1582, _e1583, _e1584, _e1585);
                            np_b = _e1586;
                            let _e1588 = np;
                            np_h0_ = _e1588;
                            let _e1590 = np_b;
                            np_h1_ = _e1590;
                            let _e1592 = np_h0_;
                            let _e1593 = np_h1_;
                            let _e1594 = layer_b_w;
                            np_m = mix(_e1592, _e1593, vec3(_e1594));
                            let _e1598 = np_m;
                            let _e1599 = np_m;
                            np_l2_ = dot(_e1598, _e1599);
                            let _e1602 = np_l2_;
                            if (_e1602 > 0.000001f) {
                                let _e1605 = np_m;
                                let _e1606 = np_l2_;
                                local_41 = vec3<f32>((_e1605 * inverseSqrt(_e1606)));
                            } else {
                                let _e1610 = n_geom;
                                local_41 = _e1610;
                            }
                            let _e1612 = local_41;
                            np = _e1612;
                        }
                    }
                    let _e1613 = spec_slot_is_norm_b;
                    let _e1615 = flags;
                    let _e1620 = layer_b_w;
                    let _e1623 = layer_c_w;
                    if ((!(_e1613) && ((_e1615 & kFlagRoad) != 0u)) && ((_e1620 > 0.01f) || (_e1623 > 0.01f))) {
                        {
                            let _e1628 = nm_strength;
                            let _e1631 = layer_b_w;
                            let _e1635 = layer_c_w;
                            nm_strength = (_e1628 * (mix(1f, 0.58f, _e1631) * mix(1f, 0.45f, _e1635)));
                        }
                    }
                    let _e1639 = n_geom;
                    n_h0_ = _e1639;
                    let _e1641 = np;
                    n_h1_ = _e1641;
                    let _e1643 = n_h0_;
                    let _e1644 = n_h1_;
                    let _e1645 = fade_nm;
                    let _e1646 = nm_strength;
                    n_m = mix(_e1643, _e1644, vec3((_e1645 * _e1646)));
                    let _e1651 = n_m;
                    let _e1652 = n_m;
                    n_l2_ = dot(_e1651, _e1652);
                    let _e1655 = n_l2_;
                    if (_e1655 > 0.000001f) {
                        let _e1658 = n_m;
                        let _e1659 = n_l2_;
                        local_42 = vec3<f32>((_e1658 * inverseSqrt(_e1659)));
                    } else {
                        let _e1663 = n_geom;
                        local_42 = _e1663;
                    }
                    let _e1665 = local_42;
                    n_14 = _e1665;
                }
            }
        }
    }
    let _e1669 = flags;
    let _e1674 = spec_slot_is_norm_b;
    let _e1677 = flags;
    let _e1682 = flags;
    let _e1690 = flags;
    has_real_spec = ((((!(kEnvProbe) && ((_e1669 & kFlagSpecMap) != 0u)) && !(_e1674)) && ((_e1677 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e1682 & 12u) != 0u)) && ((_e1690 & kFlagNormalMap) != 0u))));
    let _e1698 = has_real_spec;
    if _e1698 {
        {
            let _e1699 = v_uv0_1;
            let _e1700 = draw;
            sp_uv = (_e1699 * _e1700.tint.xy);
            let _e1705 = uv0_dx_quad;
            let _e1706 = draw;
            sp_dx = (_e1705 * _e1706.tint.xy);
            let _e1711 = uv0_dy_quad;
            let _e1712 = draw;
            sp_dy = (_e1711 * _e1712.tint.xy);
            let _e1720 = frame;
            let _e1726 = use_hex;
            if (((kEnableHexTiling && !(kMobileFast)) && (_e1720.shadow_bias.z > 0.5f)) && _e1726) {
                {
                    loop {
                        {
                            let _e1728 = hex_a;
                            let _e1730 = hex_a;
                            let _e1732 = sp_dx;
                            let _e1733 = hex_rot_v(_e1730.cs1_, _e1732);
                            let _e1734 = hex_a;
                            let _e1736 = sp_dy;
                            let _e1737 = hex_rot_v(_e1734.cs1_, _e1736);
                            let _e1738 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1728.uv1_, _e1733, _e1737);
                            _s1_ = _e1738;
                            let _e1740 = hex_a;
                            let _e1742 = hex_a;
                            let _e1744 = sp_dx;
                            let _e1745 = hex_rot_v(_e1742.cs2_, _e1744);
                            let _e1746 = hex_a;
                            let _e1748 = sp_dy;
                            let _e1749 = hex_rot_v(_e1746.cs2_, _e1748);
                            let _e1750 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1740.uv2_, _e1745, _e1749);
                            _s2_ = _e1750;
                            let _e1752 = hex_a;
                            let _e1754 = hex_a;
                            let _e1756 = sp_dx;
                            let _e1757 = hex_rot_v(_e1754.cs3_, _e1756);
                            let _e1758 = hex_a;
                            let _e1760 = sp_dy;
                            let _e1761 = hex_rot_v(_e1758.cs3_, _e1760);
                            let _e1762 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1752.uv3_, _e1757, _e1761);
                            _s3_ = _e1762;
                            let _e1764 = _s1_;
                            let _e1765 = hex_w_a;
                            let _e1768 = _s2_;
                            let _e1769 = hex_w_a;
                            let _e1773 = _s3_;
                            let _e1774 = hex_w_a;
                            sp_sample = (((_e1764 * _e1765.x) + (_e1768 * _e1769.y)) + (_e1773 * _e1774.z));
                        }
                        if true {
                            break;
                        }
                    }
                    let _e1780 = hex_blend;
                    if (_e1780 < 0.999f) {
                        {
                            let _e1783 = sp_uv;
                            let _e1784 = sp_dx;
                            let _e1785 = sp_dy;
                            let _e1786 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1783, _e1784, _e1785);
                            let _e1787 = sp_sample;
                            let _e1788 = hex_blend;
                            sp_sample = mix(_e1786, _e1787, vec4(_e1788));
                        }
                    }
                }
            } else {
                {
                    if kMobileFast {
                        let _e1791 = sp_uv;
                        let _e1792 = textureSample(spec_map_tex, spec_map_smp, _e1791);
                        local_43 = _e1792;
                    } else {
                        let _e1793 = sp_uv;
                        let _e1794 = sp_dx;
                        let _e1795 = sp_dy;
                        let _e1796 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1793, _e1794, _e1795);
                        local_43 = _e1796;
                    }
                    let _e1798 = local_43;
                    sp_sample = _e1798;
                }
            }
            let _e1799 = sp_sample;
            spec_mask = dot(_e1799.xyz, vec3(0.3333f));
        }
    }
    let _e1810 = flags;
    if ((_e1810 & 1097776u) == 0u) {
        {
            let _e1823 = draw;
            lmp = unpack2x16float(bitcast<u32>(_e1823.params.w));
            let _e1829 = lmp;
            let _e1834 = lmp;
            if ((_e1829.y < -0.01f) && (_e1834.y >= -4.5f)) {
                {
                    let _e1840 = lmp;
                    refl_strength = -(_e1840.y);
                    let _e1843 = flags;
                    let _e1847 = lmp;
                    let _e1852 = lmp;
                    if ((((_e1843 & kFlagLightMap) != 0u) && (_e1847.x > 0.01f)) && (_e1852.x <= 6f)) {
                        let _e1857 = lmp;
                        lm_scale = _e1857.x;
                    }
                }
            } else {
                let _e1859 = flags;
                let _e1863 = lmp;
                let _e1868 = lmp;
                if ((((_e1859 & kFlagLightMap) != 0u) && (_e1863.x > 0.01f)) && (_e1868.x <= 6f)) {
                    {
                        let _e1873 = lmp;
                        lm_scale = _e1873.x;
                        let _e1875 = lmp;
                        let _e1879 = lmp;
                        if ((_e1875.y >= 0f) && (_e1879.y <= 0.5f)) {
                            let _e1884 = lmp;
                            ao_floor = _e1884.y;
                        }
                    }
                }
            }
        }
    }
    let _e1888 = flags;
    let _e1892 = flags;
    if (((_e1888 & kFlagAoMap) != 0u) && ((_e1892 & kFlagBillboard) == 0u)) {
        {
            let _e1897 = ao_floor;
            let _e1899 = ao_floor;
            let _e1901 = v_uv2_1;
            let _e1902 = textureSample(ao_map_tex, ao_map_smp, _e1901);
            ao = (_e1897 + ((1f - _e1899) * _e1902.y));
        }
    }
    let _e1906 = n_14;
    let _e1907 = sun_8;
    ndl = max(dot(_e1906, _e1907), 0f);
    let _e1914 = flags;
    is_bb_shadow = ((_e1914 & kFlagBillboard) != 0u);
    let _e1919 = is_bb_shadow;
    let _e1920 = flags;
    is_fol_soft = (_e1919 || ((_e1920 & 393216u) == 393216u));
    let _e1931 = shadow_scale;
    let _e1934 = is_bb_shadow;
    let _e1935 = ndl;
    let _e1942 = eye_dist;
    if (((_e1931 > 0.001f) && (_e1934 || (_e1935 > 0f))) && ((!(kMobileFast) || kThreeCascades) || (_e1942 < 420f))) {
        {
            let _e1947 = v_position_1;
            let _e1948 = is_bb_shadow;
            if _e1948 {
                let _e1949 = up_10;
                local_44 = _e1949;
            } else {
                let _e1950 = n_geom;
                local_44 = _e1950;
            }
            let _e1952 = local_44;
            let _e1953 = is_bb_shadow;
            let _e1955 = blend_1;
            let _e1960 = blend_1;
            let _e1963 = is_bb_shadow;
            let _e1965 = eye_dist;
            let _e1970 = sun_shadow(_e1947, _e1952, (!(_e1953) && (_e1955 != kCoverage)), ((((kWorldPassMode == 2i) || (_e1960 == kCoverage)) || _e1963) || (kMobileFast && (_e1965 > 24f))));
            s_val = _e1970;
            let _e1972 = is_fol_soft;
            if _e1972 {
                let _e1975 = s_val;
                local_45 = mix(0.38f, 1f, _e1975);
            } else {
                let _e1977 = s_val;
                local_45 = _e1977;
            }
            let _e1979 = local_45;
            raw_shade = _e1979;
        }
    }
    let _e1981 = raw_shade;
    let _e1982 = shadow_scale;
    shade = mix(1f, _e1981, _e1982);
    let _e1985 = frame;
    if (_e1985.sun_color.w >= 0f) {
        let _e1990 = frame;
        local_46 = max(_e1990.car_light_top.w, 0.01f);
    } else {
        local_46 = 1f;
    }
    let _e1997 = local_46;
    ibl_amb = _e1997;
    let _e1999 = flags;
    let _e2008 = flags;
    is_prop_pix = (((_e1999 & 896u) != 0u) && ((_e2008 & kFlagBillboard) == 0u));
    let _e2014 = frame;
    if (_e2014.ground_color.w >= -0.5f) {
        local_47 = 1f;
    } else {
        local_47 = 0f;
    }
    let _e2023 = local_47;
    let _e2027 = up_10;
    let _e2028 = sun_8;
    let _e2033 = frame;
    day_bounce = ((_e2023 * smoothstep(-0.02f, 0.18f, dot(_e2027, _e2028))) * (1f - clamp(_e2033.sky_color.w, 0f, 1f)));
    let _e2042 = is_prop_pix;
    if _e2042 {
        let _e2044 = sky_col;
        let _e2047 = gnd_col;
        local_48 = ((0.7f * _e2044) + (0.3f * _e2047));
    } else {
        let _e2050 = gnd_col;
        let _e2051 = sky_col;
        let _e2054 = n_14;
        let _e2055 = up_10;
        local_48 = mix(_e2050, _e2051, vec3((0.5f + (0.5f * dot(_e2054, _e2055)))));
    }
    let _e2062 = local_48;
    let _e2064 = is_prop_pix;
    if _e2064 {
        local_49 = 1.24f;
    } else {
        local_49 = 1.14f;
    }
    let _e2068 = local_49;
    let _e2069 = day_bounce;
    hemi_amb = (_e2062 * mix(1f, _e2068, _e2069));
    let _e2073 = draw;
    let _e2076 = draw;
    emissive_force = clamp(((_e2073.params.z - floor((_e2076.params.z + 0.01f))) / 0.45f), 0f, 1f);
    let _e2089 = flags;
    has_lm = ((_e2089 & kFlagLightMap) != 0u);
    let _e2094 = flags;
    has_em = ((_e2094 & kFlagEmissiveMap) != 0u);
    let _e2102 = has_lm;
    if _e2102 {
        {
            let _e2103 = frame;
            let _e2106 = emissive_force;
            lm_gain = max(_e2103.sky_color.w, _e2106);
            let _e2109 = lm_gain;
            if (_e2109 > 0.002f) {
                {
                    let _e2112 = v_uv2_1;
                    let _e2113 = sample_light_map_clamp(_e2112);
                    let _e2115 = lm_gain;
                    let _e2116 = lm_scale;
                    lm_irrad = (_e2113.xyz * (_e2115 * _e2116));
                }
            }
        }
    }
    let _e2119 = blend_1;
    let _e2121 = flags;
    let _e2131 = flags;
    is_terrain_or_road = (((_e2119 == kOpaque) && ((_e2121 & 1048588u) != 0u)) && ((_e2131 & 229424u) == 0u));
    let _e2146 = is_terrain_or_road;
    let _e2147 = v_colour_1;
    if (_e2146 && (_e2147.w < 0.995f)) {
        let _e2152 = v_colour_1;
        let _e2154 = v_colour_1;
        local_50 = (_e2152.w * _e2154.w);
    } else {
        local_50 = 1f;
    }
    let _e2159 = local_50;
    vcol_a_dark = _e2159;
    let _e2161 = t_1;
    let _e2163 = vcol_a_dark;
    albedo_shaded = (_e2161.xyz * _e2163);
    let _e2166 = is_prop_pix;
    let _e2168 = is_fol_soft;
    let _e2171 = shadow_scale;
    if ((!(_e2166) && !(_e2168)) && (_e2171 > 0.001f)) {
        let _e2176 = shade;
        let _e2178 = shadow_scale;
        let _e2180 = shadow_ambient_tint(((1f - _e2176) * _e2178));
        let _e2183 = shade;
        local_51 = (_e2180 * mix(0.86f, 1f, _e2183));
    } else {
        local_51 = vec3(1f);
    }
    let _e2189 = local_51;
    sh_amb_mod = _e2189;
    let _e2191 = sun_col;
    let _e2194 = day_bounce;
    let _e2197 = ndl;
    let _e2199 = shade;
    let _e2201 = hemi_amb;
    let _e2202 = sh_amb_mod;
    let _e2205 = ao;
    let _e2207 = lm_irrad;
    light = ((((((_e2191 * mix(1f, 1.36f, _e2194)) * _e2197) * _e2199) + (_e2201 * _e2202)) * _e2205) + _e2207);
    let _e2210 = albedo_shaded;
    let _e2211 = light;
    let _e2213 = draw;
    colour_4 = ((_e2210 * _e2211) * _e2213.up.w);
    let _e2226 = flags;
    let _e2231 = flags;
    is_road_pix = (((kWorldPassMode != 2i) && ((_e2226 & kFlagRoad) != 0u)) && ((_e2231 & kFlagBillboard) == 0u));
    let _e2237 = is_road_pix;
    if _e2237 {
        {
            let _e2239 = t_1;
            inv_b = (1f / max(_e2239.z, 0.02f));
            let _e2245 = t_1;
            let _e2247 = inv_b;
            rb_ratio = (_e2245.x * _e2247);
            let _e2250 = t_1;
            let _e2252 = inv_b;
            gb_ratio = (_e2250.y * _e2252);
            let _e2255 = t_1;
            let _e2257 = t_1;
            rg_ratio = (_e2255.x / max(_e2257.y, 0.02f));
            let _e2265 = rb_ratio;
            let _e2269 = gb_ratio;
            let _e2275 = rg_ratio;
            ochre_mask = ((smoothstep(1.3f, 1.85f, _e2265) * smoothstep(1.1f, 1.42f, _e2269)) * (1f - smoothstep(1.75f, 2.35f, _e2275)));
            let _e2280 = has_real_spec;
            if _e2280 {
                let _e2281 = ochre_mask;
                local_52 = (_e2281 * 0.78f);
            } else {
                let _e2284 = ochre_mask;
                local_52 = _e2284;
            }
            let _e2286 = local_52;
            dirt_road = _e2286;
            let _e2290 = dirt_road;
            road_asphalt_w = (1f - (0.86f * _e2290));
            let _e2296 = layer_b_w;
            let _e2300 = layer_c_w;
            let _e2303 = road_asphalt_w;
            road_layer_spec = ((mix(1f, 0.4f, _e2296) * mix(1f, 0.26f, _e2300)) * _e2303);
            let _e2307 = layer_b_w;
            let _e2311 = layer_c_w;
            let _e2316 = dirt_road;
            road_layer_gloss = ((mix(1f, 0.34f, _e2307) * mix(1f, 0.22f, _e2311)) * mix(1f, 0.25f, _e2316));
            if kEnableSsr {
                let _e2321 = spec_mask;
                let _e2324 = road_spec_mod;
                let _e2326 = road_layer_spec;
                surf_gloss = clamp((((0.18f + (0.24f * _e2321)) * _e2324) * _e2326), 0.02f, 0.44f);
            }
            let _e2334 = up_10;
            let _e2335 = sun_8;
            let _e2339 = frame;
            road_day = (smoothstep(-0.04f, 0.16f, dot(_e2334, _e2335)) * (1f - clamp(_e2339.sky_color.w, 0f, 1f)));
            let _e2348 = road_day;
            if (_e2348 > 0.001f) {
                {
                    let _e2351 = n_14;
                    let _e2352 = view;
                    nv_road = clamp(dot(_e2351, _e2352), 0f, 1f);
                    let _e2358 = view;
                    let _e2360 = n_14;
                    road_refl_dir = reflect(-(_e2358), _e2360);
                    let _e2363 = road_refl_dir;
                    let _e2364 = sun_8;
                    rs_dot = max(dot(_e2363, _e2364), 0f);
                    let _e2369 = rs_dot;
                    let _e2370 = rs_dot;
                    rs2_ = (_e2369 * _e2370);
                    if kMobileFast {
                        let _e2373 = rs2_;
                        let _e2374 = rs2_;
                        local_53 = (_e2373 * _e2374);
                    } else {
                        let _e2376 = rs_dot;
                        local_53 = pow(_e2376, 4.5f);
                    }
                    let _e2380 = local_53;
                    road_sun_align = _e2380;
                    let _e2382 = gnd_col;
                    let _e2383 = sky_col;
                    let _e2387 = ibl_amb;
                    let _e2391 = frame;
                    let _e2397 = frame;
                    let _e2402 = sun_col;
                    let _e2406 = road_sun_align;
                    road_env_col = mix((((mix(_e2382, _e2383, vec3(0.58f)) * _e2387) * 1.05f) + (_e2391.fog_color.xyz * 0.2f)), max((_e2397.fog_scatter.xyz * 1.35f), (_e2402 * 0.85f)), vec3(_e2406));
                    let _e2411 = nv_road;
                    omv_rd = (1f - _e2411);
                    let _e2414 = omv_rd;
                    let _e2415 = omv_rd;
                    omv_rd2_ = (_e2414 * _e2415);
                    let _e2420 = omv_rd2_;
                    let _e2421 = omv_rd2_;
                    let _e2425 = road_layer_spec;
                    let _e2427 = road_spec_mod;
                    let _e2431 = shade;
                    let _e2434 = ao;
                    let _e2436 = road_day;
                    road_env_fres = ((((((0.02f + (0.13f * (_e2420 * _e2421))) * _e2425) * _e2427) * mix(0.2f, 1f, _e2431)) * _e2434) * _e2436);
                    let _e2439 = colour_4;
                    let _e2440 = road_env_col;
                    let _e2441 = road_env_fres;
                    let _e2443 = draw;
                    colour_4 = (_e2439 + ((_e2440 * _e2441) * _e2443.up.w));
                }
            }
        }
    }
    let _e2452 = refl_strength;
    let _e2456 = flags;
    if (((kWorldPassMode != 2i) && (_e2452 > 0.01f)) && ((_e2456 & kFlagBillboard) == 0u)) {
        {
            let _e2463 = spec_mask;
            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e2463, 0f, 1f)));
            let _e2469 = is_road_pix;
            if (kEnableSsr && !(_e2469)) {
                let _e2474 = refl_mask;
                surf_gloss = clamp((0.32f + (0.36f * _e2474)), 0.3f, 0.68f);
            }
            let _e2480 = n_14;
            let _e2481 = view;
            nv_r = clamp(dot(_e2480, _e2481), 0f, 1f);
            let _e2487 = view;
            let _e2489 = n_14;
            r_dir = reflect(-(_e2487), _e2489);
            let _e2492 = r_dir;
            let _e2493 = up_10;
            r_up = dot(_e2492, _e2493);
            let _e2496 = r_up;
            if (_e2496 < 0.04f) {
                let _e2499 = r_dir;
                let _e2500 = up_10;
                let _e2502 = r_up;
                r_dir = normalize((_e2499 + (_e2500 * (0.04f - _e2502))));
            }
            let _e2509 = refl_strength;
            refl_mip = mix(2.5f, 1.2f, clamp((_e2509 * 0.45f), 0f, 1f));
            let _e2517 = frame;
            if (_e2517.shadow_far_bias.z > 0.5f) {
                let _e2522 = r_dir;
                let _e2523 = render_to_game_dir(_e2522);
                let _e2524 = refl_mip;
                let _e2525 = textureSampleLevel(environment_tex, environment_smp, _e2523, _e2524);
                let _e2528 = sanitize_hdr(_e2525.xyz, 32f);
                local_54 = _e2528;
            } else {
                let _e2529 = gnd_col;
                let _e2530 = sky_col;
                let _e2534 = r_dir;
                let _e2535 = up_10;
                let _e2540 = ibl_amb;
                local_54 = (mix(_e2529, _e2530, vec3(smoothstep(-0.08f, 0.35f, dot(_e2534, _e2535)))) * _e2540);
            }
            let _e2543 = local_54;
            env_refl = _e2543;
            let _e2545 = n_14;
            let _e2546 = up_10;
            up_fac = clamp(((dot(_e2545, _e2546) * 0.5f) + 0.5f), 0f, 1f);
            let _e2556 = gnd_col;
            let _e2557 = sky_col;
            let _e2560 = up_fac;
            let _e2565 = ibl_amb;
            bounce_floor = ((mix(_e2556, _e2557, vec3((0.25f + (0.55f * _e2560)))) * _e2565) * 0.72f);
            let _e2570 = env_refl;
            let _e2571 = bounce_floor;
            env_refl = max(_e2570, _e2571);
            let _e2574 = nv_r;
            omv_r = (1f - _e2574);
            let _e2579 = omv_r;
            let _e2580 = omv_r;
            let _e2582 = omv_r;
            let _e2586 = refl_mask;
            let _e2588 = refl_strength;
            fres_refl = (((0.15f + (0.65f * ((_e2579 * _e2580) * _e2582))) * _e2586) * clamp((_e2588 * 0.42f), 0.18f, 0.88f));
            let _e2596 = hemi_amb;
            let _e2599 = up_fac;
            let _e2603 = refl_mask;
            satin_sheen = ((_e2596 * (0.07f + (0.08f * _e2599))) * _e2603);
            let _e2606 = colour_4;
            let _e2607 = env_refl;
            let _e2608 = fres_refl;
            let _e2612 = shade;
            let _e2615 = satin_sheen;
            let _e2617 = ao;
            let _e2619 = draw;
            colour_4 = (_e2606 + (((((_e2607 * _e2608) * mix(0.62f, 1f, _e2612)) + _e2615) * _e2617) * _e2619.up.w));
        }
    }
    let _e2624 = ndl;
    let _e2627 = flags;
    if ((_e2624 > 0f) && ((_e2627 & kFlagBillboard) == 0u)) {
        {
            let _e2632 = n_14;
            n_hp = _e2632;
            let _e2634 = view;
            v_hp = _e2634;
            let _e2636 = sun_8;
            s_hp = _e2636;
            let _e2638 = v_hp;
            let _e2639 = s_hp;
            let _e2640 = safe_half_vec(_e2638, _e2639);
            h_v = _e2640;
            let _e2642 = n_hp;
            let _e2643 = v_hp;
            nv_s = clamp(dot(_e2642, _e2643), 0f, 1f);
            let _e2650 = nv_s;
            omv_s = (1f - _e2650);
            let _e2653 = omv_s;
            let _e2654 = omv_s;
            omv_s2_ = (_e2653 * _e2654);
            let _e2657 = is_road_pix;
            if _e2657 {
                {
                    let _e2662 = flags;
                    if ((_e2662 & 16400u) == 0u) {
                        {
                            let _e2669 = draw;
                            rp = unpack2x16float(bitcast<u32>(_e2669.params.w));
                            let _e2675 = rp;
                            let _e2679 = rp;
                            let _e2684 = rp;
                            let _e2689 = rp;
                            if ((((_e2675.x > 0.01f) && (_e2679.x <= 4f)) && (_e2684.y >= 4f)) && (_e2689.y <= 256f)) {
                                {
                                    let _e2694 = rp;
                                    road_spec_scale = _e2694.x;
                                    let _e2696 = rp;
                                    road_gloss = _e2696.y;
                                }
                            }
                        }
                    }
                    if kMobileFast {
                        local_55 = 48f;
                    } else {
                        local_55 = 96f;
                    }
                    let _e2701 = local_55;
                    let _e2703 = eye_dist;
                    aa_gloss_cap = mix(_e2701, 18f, clamp((_e2703 / 90f), 0f, 1f));
                    let _e2711 = road_gloss;
                    let _e2712 = road_layer_gloss;
                    let _e2716 = aa_gloss_cap;
                    eff_gloss = min(max((_e2711 * _e2712), 6f), _e2716);
                    if kMobileFast {
                        let _e2721 = omv_s2_;
                        let _e2722 = omv_s2_;
                        local_56 = (_e2721 * _e2722);
                    } else {
                        let _e2724 = omv_s;
                        local_56 = pow(_e2724, 3.5f);
                    }
                    let _e2728 = local_56;
                    fres_r = (0.05f + (0.42f * _e2728));
                    let _e2732 = n_hp;
                    let _e2733 = h_v;
                    nh_r = clamp(dot(_e2732, _e2733), 0f, 1f);
                    let _e2739 = nh_r;
                    let _e2740 = nh_r;
                    nh_r2_ = (_e2739 * _e2740);
                    let _e2745 = ndl;
                    let _e2749 = ndl;
                    road_sun_vis = (smoothstep(0f, 0.14f, _e2745) * mix(0.55f, 1f, _e2749));
                    if kMobileFast {
                        let _e2753 = nh_r2_;
                        let _e2754 = nh_r2_;
                        local_57 = (_e2753 * _e2754);
                    } else {
                        let _e2756 = nh_r;
                        let _e2757 = eff_gloss;
                        let _e2762 = safe_spec_pow(_e2756, max((_e2757 * 0.18f), 3.5f));
                        local_57 = _e2762;
                    }
                    let _e2764 = local_57;
                    broad_spec = _e2764;
                    let _e2766 = nh_r;
                    let _e2767 = eff_gloss;
                    let _e2768 = safe_spec_pow(_e2766, _e2767);
                    let _e2771 = broad_spec;
                    let _e2775 = road_spec_scale;
                    let _e2779 = road_layer_spec;
                    let _e2781 = fres_r;
                    let _e2783 = spec_mask;
                    let _e2785 = road_spec_mod;
                    let _e2787 = road_sun_vis;
                    let _e2789 = shade;
                    spec_r = (((((((((_e2768 * 0.68f) + (_e2771 * 0.26f)) * (_e2775 / 0.72f)) * _e2779) * _e2781) * _e2783) * _e2785) * _e2787) * _e2789);
                    let _e2792 = spec_r;
                    if kMobileFast {
                        local_58 = 1.15f;
                    } else {
                        local_58 = 2.2f;
                    }
                    let _e2796 = local_58;
                    spec_r = min(_e2792, _e2796);
                    let _e2798 = colour_4;
                    let _e2799 = sun_col;
                    let _e2800 = spec_r;
                    let _e2803 = draw;
                    colour_4 = (_e2798 + ((_e2799 * f32(_e2800)) * _e2803.up.w));
                }
            } else {
                let _e2810 = refl_strength;
                if ((kWorldPassMode != 2i) && (_e2810 > 0.01f)) {
                    {
                        let _e2814 = n_hp;
                        let _e2815 = h_v;
                        nh_g = clamp(dot(_e2814, _e2815), 0f, 1f);
                        let _e2823 = omv_s2_;
                        let _e2824 = omv_s;
                        fres_g = (0.14f + (0.48f * (_e2823 * _e2824)));
                        let _e2829 = nh_g;
                        let _e2831 = safe_spec_pow(_e2829, 6.5f);
                        let _e2834 = nh_g;
                        let _e2836 = safe_spec_pow(_e2834, 36f);
                        let _e2840 = fres_g;
                        let _e2842 = refl_mask;
                        let _e2844 = ndl;
                        let _e2846 = shade;
                        spec_g = ((((((_e2831 * 0.42f) + (_e2836 * 0.48f)) * _e2840) * _e2842) * _e2844) * _e2846);
                        let _e2849 = colour_4;
                        let _e2850 = sun_col;
                        let _e2851 = spec_g;
                        let _e2854 = draw;
                        colour_4 = (_e2849 + ((_e2850 * f32(_e2851)) * _e2854.up.w));
                    }
                } else {
                    let _e2859 = has_real_spec;
                    if _e2859 {
                        {
                            let _e2861 = t_1;
                            inv_bt = (1f / max(_e2861.z, 0.02f));
                            let _e2869 = t_1;
                            let _e2871 = inv_bt;
                            let _e2876 = t_1;
                            let _e2878 = inv_bt;
                            let _e2885 = t_1;
                            let _e2887 = t_1;
                            ochre_t = ((smoothstep(1.3f, 1.85f, (_e2869.x * _e2871)) * smoothstep(1.1f, 1.42f, (_e2876.y * _e2878))) * (1f - smoothstep(1.75f, 2.35f, (_e2885.x / max(_e2887.y, 0.02f)))));
                            let _e2898 = ochre_t;
                            matte_soil = mix(1f, 0.52f, _e2898);
                            let _e2903 = layer_b_w;
                            let _e2907 = layer_c_w;
                            let _e2910 = matte_soil;
                            terrain_layer_spec = ((mix(1f, 0.5f, _e2903) * mix(1f, 0.36f, _e2907)) * _e2910);
                            let _e2915 = layer_b_w;
                            let _e2918 = layer_c_w;
                            let _e2928 = ochre_t;
                            terrain_layer_gloss = (mix(14f, 8f, clamp(((_e2915 * 0.72f) + (_e2918 * 0.88f)), 0f, 1f)) * mix(1f, 0.45f, _e2928));
                            if kEnableSsr {
                                let _e2934 = spec_mask;
                                let _e2937 = terrain_layer_spec;
                                surf_gloss = clamp(((0.05f + (0.08f * _e2934)) * _e2937), 0f, 0.13f);
                            }
                            let _e2944 = omv_s2_;
                            let _e2945 = omv_s2_;
                            fres = (0.03f + (0.12f * (_e2944 * _e2945)));
                            let _e2950 = n_hp;
                            let _e2951 = h_v;
                            let _e2953 = terrain_layer_gloss;
                            let _e2954 = safe_spec_pow(dot(_e2950, _e2951), _e2953);
                            let _e2955 = fres;
                            let _e2957 = spec_mask;
                            let _e2959 = terrain_layer_spec;
                            let _e2961 = ndl;
                            let _e2963 = shade;
                            spec = ((((((_e2954 * _e2955) * _e2957) * _e2959) * _e2961) * _e2963) * 0.22f);
                            let _e2968 = colour_4;
                            let _e2969 = sun_col;
                            let _e2970 = spec;
                            let _e2973 = draw;
                            colour_4 = (_e2968 + ((_e2969 * f32(_e2970)) * _e2973.up.w));
                        }
                    }
                }
            }
        }
    }
    if kMobileFast {
        if (kWorldPassMode == 2i) {
            local_59 = 2i;
        } else {
            local_59 = 4i;
        }
        let _e2983 = local_59;
        local_60 = _e2983;
    } else {
        local_60 = 24i;
    }
    let _e2986 = local_60;
    hl_cap = _e2986;
    let _e2988 = headlights;
    let _e2994 = hl_cap;
    hl_count = min(i32((_e2988.count_night.x + 0.5f)), _e2994);
    let _e2997 = headlights;
    hl_night = _e2997.count_night.y;
    if (kWorldPassMode == 2i) {
        local_61 = 42f;
    } else {
        local_61 = 75f;
    }
    let _e3006 = local_61;
    hl_max_dist = _e3006;
    let _e3011 = hl_count;
    let _e3015 = hl_night;
    if kMobileFast {
        local_62 = 0.02f;
    } else {
        local_62 = 0.004f;
    }
    let _e3019 = local_62;
    let _e3023 = eye_dist;
    let _e3024 = hl_max_dist;
    let _e3026 = flags;
    if ((((!(kEnvProbe) && !(kWorldDayOnly)) && (_e3011 > 0i)) && (_e3015 > _e3019)) && (!(kMobileFast) || ((_e3023 < _e3024) && ((_e3026 & kFlagBillboard) == 0u)))) {
        {
            loop {
                let _e3038 = i_4;
                let _e3039 = hl_count;
                if !((_e3038 < _e3039)) {
                    break;
                }
                {
                    let _e3045 = i_4;
                    let _e3048 = headlights.beams[_e3045];
                    origin = _e3048.origin_range.xyz;
                    let _e3052 = i_4;
                    let _e3055 = headlights.beams[_e3052];
                    range = _e3055.origin_range.w;
                    let _e3059 = v_position_1;
                    let _e3060 = origin;
                    to_p = (_e3059 - _e3060);
                    let _e3063 = to_p;
                    let _e3064 = to_p;
                    d2_ = dot(_e3063, _e3064);
                    let _e3067 = d2_;
                    let _e3068 = range;
                    let _e3069 = range;
                    let _e3072 = d2_;
                    if ((_e3067 >= (_e3068 * _e3069)) || (_e3072 < 0.04f)) {
                        continue;
                    }
                    let _e3076 = i_4;
                    let _e3079 = headlights.beams[_e3076];
                    bdir = _e3079.dir_power.xyz;
                    let _e3083 = to_p;
                    let _e3084 = bdir;
                    fwd_dot = dot(_e3083, _e3084);
                    let _e3087 = fwd_dot;
                    if (_e3087 <= 0.15f) {
                        continue;
                    }
                    let _e3090 = i_4;
                    let _e3093 = headlights.beams[_e3090];
                    let _e3095 = v_position_1;
                    c_13 = (_e3093.proj * vec4<f32>(_e3095.x, _e3095.y, _e3095.z, 1f));
                    let _e3103 = c_13;
                    if (_e3103.w <= 0.05f) {
                        continue;
                    }
                    let _e3107 = c_13;
                    let _e3109 = c_13;
                    buv = (((_e3107.xy / vec2(_e3109.w)) * 0.5f) + vec2(0.5f));
                    let _e3119 = buv;
                    let _e3123 = buv;
                    let _e3128 = buv;
                    let _e3133 = buv;
                    if ((((_e3119.x <= 0f) || (_e3123.x >= 1f)) || (_e3128.y <= 0f)) || (_e3133.y >= 1f)) {
                        continue;
                    }
                    let _e3138 = buv;
                    let _e3139 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3138);
                    ck = _e3139;
                    let _e3141 = ck;
                    let _e3143 = ck;
                    let _e3146 = ck;
                    let _e3149 = ck;
                    pattern = (max(max(_e3141.x, _e3143.y), _e3146.z) * max(_e3149.w, 0.25f));
                    let _e3155 = d2_;
                    dist = sqrt(_e3155);
                    let _e3159 = dist;
                    let _e3160 = range;
                    att = pow(clamp((1f - (_e3159 / _e3160)), 0f, 1f), 1.35f);
                    let _e3171 = buv;
                    let _e3177 = buv;
                    let _e3184 = buv;
                    let _e3191 = buv;
                    edge = (((smoothstep(0f, 0.08f, _e3171.x) * (1f - smoothstep(0.92f, 1f, _e3177.x))) * smoothstep(0f, 0.08f, _e3184.y)) * (1f - smoothstep(0.92f, 1f, _e3191.y)));
                    let _e3197 = n_14;
                    let _e3198 = to_p;
                    let _e3200 = dist;
                    nl_hl = dot(_e3197, vec3<f32>((-(_e3198) / vec3(_e3200))));
                    let _e3209 = nl_hl;
                    let _e3213 = nl_hl;
                    facing = (smoothstep(-0.05f, 0.02f, _e3209) * mix(0.35f, 1f, clamp(_e3213, 0f, 1f)));
                    let _e3220 = hl_sum;
                    let _e3221 = i_4;
                    let _e3224 = headlights.beams[_e3221];
                    let _e3227 = pattern;
                    let _e3229 = att;
                    let _e3231 = edge;
                    let _e3233 = facing;
                    let _e3235 = i_4;
                    let _e3238 = headlights.beams[_e3235];
                    hl_sum = (_e3220 + (((((_e3224.color.xyz * _e3227) * _e3229) * _e3231) * _e3233) * _e3238.dir_power.w));
                }
                continuing {
                    let _e3042 = i_4;
                    i_4 = (_e3042 + 1i);
                }
            }
            let _e3243 = colour_4;
            let _e3244 = albedo_shaded;
            let _e3245 = hl_sum;
            let _e3247 = hl_night;
            let _e3249 = draw;
            colour_4 = (_e3243 + (((_e3244 * _e3245) * _e3247) * _e3249.up.w));
        }
    }
    if kMobileFast {
        local_63 = 2i;
    } else {
        local_63 = 6i;
    }
    let _e3257 = local_63;
    dyn_cap = _e3257;
    let _e3259 = frame;
    let _e3266 = dyn_cap;
    dyn_count = clamp(i32((_e3259.dyn_light_meta.x + 0.5f)), 0i, _e3266);
    let _e3272 = dyn_count;
    let _e3276 = flags;
    if (((!(kEnvProbe) && !(kWorldDayOnly)) && (_e3272 > 0i)) && ((_e3276 & kFlagBillboard) == 0u)) {
        {
            let _e3287 = is_road_pix;
            if _e3287 {
                local_64 = 24f;
            } else {
                local_64 = 14f;
            }
            let _e3291 = local_64;
            w_spec_pow = _e3291;
            let _e3293 = is_road_pix;
            if _e3293 {
                let _e3295 = road_layer_spec;
                let _e3297 = road_spec_mod;
                let _e3299 = spec_mask;
                local_67 = (((0.28f * _e3295) * _e3297) * _e3299);
            } else {
                let _e3301 = refl_strength;
                if (_e3301 > 0.01f) {
                    let _e3305 = refl_mask;
                    local_66 = (0.35f * _e3305);
                } else {
                    let _e3307 = has_real_spec;
                    if _e3307 {
                        let _e3309 = spec_mask;
                        local_65 = (0.12f * _e3309);
                    } else {
                        local_65 = 0f;
                    }
                    let _e3313 = local_65;
                    local_66 = _e3313;
                }
                let _e3315 = local_66;
                local_67 = _e3315;
            }
            let _e3317 = local_67;
            w_spec_gain = _e3317;
            let _e3319 = frame;
            if (_e3319.ground_color.w >= -0.5f) {
                local_68 = 1f;
            } else {
                local_68 = 0f;
            }
            let _e3328 = local_68;
            let _e3331 = up_10;
            let _e3332 = sun_8;
            let _e3337 = frame;
            day_sun_w = ((_e3328 * smoothstep(0.06f, 0.3f, dot(_e3331, _e3332))) * (1f - clamp(_e3337.sky_color.w, 0f, 1f)));
            loop {
                let _e3348 = i_5;
                let _e3349 = dyn_count;
                if !((_e3348 < _e3349)) {
                    break;
                }
                {
                    let _e3355 = i_5;
                    let _e3358 = frame.dyn_light_pos[_e3355];
                    lpos = _e3358.xyz;
                    let _e3361 = i_5;
                    let _e3364 = frame.dyn_light_pos[_e3361];
                    radius = max(_e3364.w, 0.5f);
                    let _e3369 = lpos;
                    let _e3370 = v_position_1;
                    to_l = (_e3369 - _e3370);
                    let _e3373 = to_l;
                    let _e3374 = to_l;
                    d2_1 = dot(_e3373, _e3374);
                    let _e3377 = radius;
                    let _e3378 = radius;
                    r2_ = (_e3377 * _e3378);
                    let _e3381 = d2_1;
                    let _e3382 = r2_;
                    let _e3384 = d2_1;
                    if ((_e3381 >= _e3382) || (_e3384 < 0.0001f)) {
                        continue;
                    }
                    let _e3388 = d2_1;
                    dist_1 = sqrt(_e3388);
                    let _e3391 = to_l;
                    let _e3392 = dist_1;
                    L = vec3<f32>((_e3391 / vec3(_e3392)));
                    let _e3397 = n_14;
                    let _e3398 = L;
                    ndl_l = max(dot(_e3397, _e3398), 0f);
                    let _e3403 = ndl_l;
                    if (_e3403 <= 0.001f) {
                        continue;
                    }
                    let _e3406 = d2_1;
                    let _e3407 = r2_;
                    ratio = f32((_e3406 / _e3407));
                    let _e3412 = ratio;
                    let _e3413 = ratio;
                    win = clamp((1f - (_e3412 * _e3413)), 0f, 1f);
                    let _e3420 = win;
                    let _e3421 = win;
                    let _e3425 = d2_1;
                    att_1 = ((_e3420 * _e3421) / f32((1f + (0.28f * _e3425))));
                    let _e3431 = i_5;
                    let _e3434 = frame.dyn_light_col[_e3431];
                    raw_lc = _e3434.xyz;
                    let _e3437 = raw_lc;
                    let _e3439 = raw_lc;
                    let _e3444 = raw_lc;
                    let _e3446 = raw_lc;
                    is_red_brake = ((_e3437.x > (_e3439.y * 4.5f)) && (_e3444.x > (_e3446.z * 6f)));
                    let _e3453 = is_red_brake;
                    if _e3453 {
                        let _e3456 = day_sun_w;
                        local_69 = mix(1f, 0.05f, _e3456);
                    } else {
                        let _e3460 = day_sun_w;
                        local_69 = mix(1f, 0.65f, _e3460);
                    }
                    let _e3463 = local_69;
                    dyn_day_atten = _e3463;
                    let _e3465 = raw_lc;
                    let _e3466 = att_1;
                    let _e3467 = dyn_day_atten;
                    lcol = (_e3465 * (_e3466 * _e3467));
                    let _e3471 = dyn_diff;
                    let _e3472 = lcol;
                    let _e3473 = ndl_l;
                    dyn_diff = (_e3471 + (_e3472 * _e3473));
                    let _e3477 = w_spec_gain;
                    if (!(kMobileFast) && (_e3477 > 0.005f)) {
                        {
                            let _e3481 = L;
                            let _e3482 = view;
                            let _e3483 = safe_half_vec(_e3481, _e3482);
                            H_l = _e3483;
                            let _e3485 = n_14;
                            let _e3486 = H_l;
                            nh_l = clamp(dot(_e3485, _e3486), 0f, 1f);
                            let _e3492 = i_5;
                            let _e3495 = frame.dyn_light_col[_e3492];
                            spec_s = max(_e3495.w, 0f);
                            let _e3500 = dyn_spec;
                            let _e3501 = lcol;
                            let _e3502 = nh_l;
                            let _e3503 = w_spec_pow;
                            let _e3504 = safe_spec_pow(_e3502, _e3503);
                            let _e3507 = w_spec_gain;
                            let _e3508 = ndl_l;
                            let _e3510 = spec_s;
                            dyn_spec = (_e3500 + ((_e3501 * f32(_e3504)) * ((_e3507 * _e3508) * _e3510)));
                        }
                    }
                }
                continuing {
                    let _e3352 = i_5;
                    i_5 = (_e3352 + 1i);
                }
            }
            let _e3514 = colour_4;
            let _e3515 = albedo_shaded;
            let _e3516 = dyn_diff;
            let _e3518 = dyn_spec;
            let _e3520 = ao;
            let _e3522 = draw;
            colour_4 = (_e3514 + ((((_e3515 * _e3516) + _e3518) * _e3520) * _e3522.up.w));
        }
    }
    let _e3527 = has_em;
    if _e3527 {
        {
            let _e3528 = v_emissive_thresh_1;
            let _e3529 = frame;
            lit_flag = step(_e3528, _e3529.sky_color.w);
            let _e3534 = lit_flag;
            let _e3535 = emissive_force;
            em_gain = max(_e3534, _e3535);
            let _e3538 = em_gain;
            if (_e3538 > 0.002f) {
                {
                    let _e3541 = v_uv0_1;
                    let _e3542 = draw;
                    em_uv = (_e3541 * _e3542.tint.xy);
                    let _e3547 = has_lm;
                    if _e3547 {
                        let _e3548 = em_uv;
                        let _e3549 = textureSample(layer_c_tex, layer_c_smp, _e3548);
                        local_70 = _e3549.xyz;
                    } else {
                        let _e3551 = em_uv;
                        let _e3552 = textureSample(light_map_tex, light_map_smp, _e3551);
                        local_70 = _e3552.xyz;
                    }
                    let _e3555 = local_70;
                    em = _e3555;
                    let _e3557 = colour_4;
                    let _e3558 = em;
                    let _e3559 = em_gain;
                    let _e3563 = draw;
                    colour_4 = (_e3557 + (((_e3558 * _e3559) * 1.6f) * _e3563.up.w));
                }
            }
        }
    }
    let _e3572 = frame;
    let _e3579 = has_lm;
    let _e3580 = has_em;
    if (((!(kWorldDayOnly) && (kWorldPassMode != 2i)) && (_e3572.ground_color.w < -0.5f)) && (_e3579 || _e3580)) {
        {
            let _e3583 = draw;
            ip = unpack2x16float(bitcast<u32>(_e3583.params.w));
            let _e3589 = frame;
            amb = _e3589.ambient_color.xyz;
            let _e3593 = has_lm;
            if _e3593 {
                {
                    let _e3594 = flags;
                    if ((_e3594 & kFlagAoMap) != 0u) {
                        let _e3598 = v_uv2_1;
                        let _e3599 = textureSample(ao_map_tex, ao_map_smp, _e3598);
                        local_71 = _e3599.y;
                    } else {
                        local_71 = 1f;
                    }
                    let _e3603 = local_71;
                    ao_i = _e3603;
                    let _e3605 = t_1;
                    let _e3607 = ip;
                    let _e3610 = v_uv2_1;
                    let _e3611 = sample_light_map_clamp(_e3610);
                    let _e3613 = ao_i;
                    let _e3616 = amb;
                    colour_4 = ((_e3605.xyz * _e3607.x) * (_e3611.xyz + ((_e3613 + 0.05f) * _e3616)));
                    let _e3620 = has_em;
                    if _e3620 {
                        let _e3621 = colour_4;
                        let _e3622 = v_uv0_1;
                        let _e3623 = draw;
                        let _e3627 = textureSample(layer_c_tex, layer_c_smp, (_e3622 * _e3623.tint.xy));
                        let _e3629 = ip;
                        colour_4 = (_e3621 + (_e3627.xyz * _e3629.x));
                    }
                }
            } else {
                {
                    let _e3633 = t_1;
                    let _e3635 = ip;
                    let _e3638 = amb;
                    let _e3640 = v_uv0_1;
                    let _e3641 = draw;
                    let _e3645 = textureSample(light_map_tex, light_map_smp, (_e3640 * _e3641.tint.xy));
                    let _e3647 = ip;
                    colour_4 = (((_e3633.xyz * _e3635.x) * _e3638) + (_e3645.xyz * _e3647.x));
                }
            }
            let _e3651 = colour_4;
            let _e3652 = draw;
            colour_4 = (_e3651 * _e3652.up.w);
        }
    }
    let _e3656 = colour_4;
    let _e3657 = eye_dist;
    let _e3658 = view;
    let _e3660 = up_10;
    let _e3661 = sun_8;
    let _e3662 = apply_haze_dir(_e3656, _e3657, -(_e3658), _e3660, _e3661);
    colour_4 = _e3662;
    let _e3665 = colour_4;
    let _e3666 = out_rgb(_e3665);
    encoded = _e3666;
    let _e3668 = blend_1;
    if (_e3668 == kAlpha) {
        {
            let _e3670 = encoded;
            let _e3671 = alpha;
            let _e3672 = (_e3670 * _e3671);
            let _e3673 = alpha;
            out_color = vec4<f32>(_e3672.x, _e3672.y, _e3672.z, _e3673);
            return;
        }
    } else {
        let _e3678 = blend_1;
        if ((_e3678 == kOpaque) && kLinearOut) {
            {
                let _e3681 = encoded;
                let _e3682 = surf_gloss;
                out_color = vec4<f32>(_e3681.x, _e3681.y, _e3681.z, _e3682);
                return;
            }
        } else {
            {
                let _e3687 = encoded;
                let _e3688 = alpha;
                out_color = vec4<f32>(_e3687.x, _e3687.y, _e3687.z, _e3688);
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
    let _e298 = out_color;
    return FragmentOutput(_e298);
}
