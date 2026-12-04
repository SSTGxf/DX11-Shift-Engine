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
        let _e200 = c_3;
        local_4 = (_e200 / kPostGrade);
    } else {
        let _e202 = c_3;
        local_4 = _e202;
    }
    let _e204 = local_4;
    return _e204;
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
    let _e204 = dir_3;
    let _e205 = up_3;
    hc_1 = clamp(dot(_e204, _e205), 0f, 1f);
    let _e211 = hc_1;
    c_4 = mix(kSkyHorizon, kSkyZenith, vec3(pow(_e211, 0.55f)));
    let _e217 = dir_3;
    let _e218 = sun_3;
    toward_1 = max(dot(_e217, _e218), 0f);
    let _e223 = c_4;
    let _e228 = toward_1;
    let _e232 = hc_1;
    let _e239 = sky_grade(mix(_e223, vec3<f32>(0.8f, 0.7f, 0.55f), vec3(((pow(_e228, 6f) * (1f - _e232)) * 0.55f))));
    return _e239;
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
    let _e202 = position_1;
    let _e203 = frame;
    to = (_e202 - _e203.eye.xyz);
    let _e208 = to;
    d = length(_e208);
    let _e211 = frame;
    if (_e211.sun_color.w >= 0f) {
        {
            let _e216 = frame;
            fog_start = _e216.fog_color.w;
            let _e220 = frame;
            fog_dens = max(_e220.fog_params.x, 0f);
            let _e226 = d;
            let _e227 = fog_start;
            let _e232 = fog_dens;
            t_dist = exp2((-(max((_e226 - _e227), 0f)) * _e232));
            let _e237 = t_dist;
            fog_dist = (1f - _e237);
            let _e240 = to;
            let _e241 = up_5;
            let _e244 = frame;
            world_y = (dot(_e240, vec3<f32>(_e241)) + _e244.car_light_bot.w);
            let _e249 = frame;
            let _e252 = frame;
            h_span = max((_e249.fog_params.z - _e252.fog_params.y), 1f);
            let _e259 = world_y;
            let _e260 = frame;
            let _e264 = h_span;
            h_u = clamp(((_e259 - _e260.fog_params.y) / _e264), 0f, 1f);
            let _e270 = h_u;
            let _e271 = h_u;
            let _e275 = h_u;
            h_smooth = ((_e270 * _e271) * (3f - (2f * _e275)));
            let _e280 = fog_dist;
            let _e282 = h_smooth;
            let _e283 = frame;
            fog_amt = clamp((_e280 * (1f - (_e282 * _e283.fog_params.w))), 0f, 1f);
            let _e294 = fog_amt;
            return (1f - _e294);
        }
    }
    let _e297 = d;
    f_1 = (kFogMax * (1f - exp((-(max((_e297 - kFogNear), 0f)) / 1786f))));
    let _e313 = f_1;
    return (1f - _e313);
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
    let _e208 = frame;
    if (_e208.sun_color.w >= 0f) {
        {
            let _e213 = frame;
            fog_start_1 = _e213.fog_color.w;
            let _e217 = frame;
            fog_dens_1 = max(_e217.fog_params.x, 0f);
            let _e223 = d_2;
            let _e224 = fog_start_1;
            let _e229 = fog_dens_1;
            t_dist_1 = exp2((-(max((_e223 - _e224), 0f)) * _e229));
            let _e234 = t_dist_1;
            fog_dist_1 = (1f - _e234);
            let _e237 = d_2;
            let _e238 = view_dir_1;
            let _e239 = up_7;
            let _e242 = frame;
            world_y_1 = ((_e237 * dot(_e238, _e239)) + _e242.car_light_bot.w);
            let _e247 = frame;
            let _e250 = frame;
            h_span_1 = max((_e247.fog_params.z - _e250.fog_params.y), 1f);
            let _e257 = world_y_1;
            let _e258 = frame;
            let _e262 = h_span_1;
            h_u_1 = clamp(((_e257 - _e258.fog_params.y) / _e262), 0f, 1f);
            let _e268 = h_u_1;
            let _e269 = h_u_1;
            let _e273 = h_u_1;
            h_smooth_1 = ((_e268 * _e269) * (3f - (2f * _e273)));
            let _e278 = fog_dist_1;
            let _e280 = h_smooth_1;
            let _e281 = frame;
            fog_amt_1 = clamp((_e278 * (1f - (_e280 * _e281.fog_params.w))), 0f, 1f);
            let _e291 = d_2;
            sc_dist = clamp((_e291 / 10000f), 0f, 1f);
            let _e298 = view_dir_1;
            let _e299 = sun_5;
            let _e304 = frame;
            sc_ang = pow(clamp(dot(_e298, _e299), 0f, 1f), max(_e304.fog_scatter.w, 1f));
            let _e311 = frame;
            let _e314 = frame;
            let _e317 = sc_dist;
            let _e318 = sc_ang;
            fog_col = mix(_e311.fog_color.xyz, _e314.fog_scatter.xyz, vec3((_e317 * _e318)));
            let _e323 = colour_1;
            let _e325 = fog_amt_1;
            let _e328 = fog_amt_1;
            let _e329 = fog_col;
            return ((_e323 * (1f - _e325)) + (_e328 * _e329));
        }
    }
    let _e333 = d_2;
    f_2 = (kFogMax * (1f - exp((-(max((_e333 - kFogNear), 0f)) / 1786f))));
    let _e348 = colour_1;
    let _e349 = view_dir_1;
    let _e350 = up_7;
    let _e351 = sun_5;
    let _e352 = haze_colour(_e349, _e350, _e351);
    let _e353 = f_2;
    return mix(_e348, _e352, vec3(_e353));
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
    let _e206 = position_3;
    let _e207 = frame;
    to_1 = (_e206 - _e207.eye.xyz);
    let _e212 = to_1;
    d_3 = length(_e212);
    let _e215 = to_1;
    let _e216 = d_3;
    view_dir_2 = vec3<f32>((_e215 / vec3(max(_e216, 0.001f))));
    let _e223 = colour_3;
    let _e224 = d_3;
    let _e225 = view_dir_2;
    let _e226 = up_9;
    let _e227 = sun_7;
    let _e228 = apply_haze_dir(_e223, _e224, _e225, _e226, _e227);
    return _e228;
}

fn encode_srgb(c_5: vec3<f32>) -> vec3<f32> {
    var c_6: vec3<f32>;

    c_6 = c_5;
    let _e200 = c_6;
    c_6 = max(_e200, vec3(0f));
    let _e204 = c_6;
    let _e208 = c_6;
    let _e220 = c_6;
    return mix((_e204 * 12.92f), ((1.055f * pow(_e208, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e220));
}

fn sanitize_hdr(c_7: vec3<f32>, hi: f32) -> vec3<f32> {
    var c_8: vec3<f32>;
    var hi_1: f32;

    c_8 = c_7;
    hi_1 = hi;
    let _e204 = c_8;
    let _e205 = c_8;
    c_8 = select(vec3(0f), _e204, (_e205 >= vec3(0f)));
    let _e212 = c_8;
    let _e213 = hi_1;
    let _e216 = c_8;
    return select(vec3(0f), min(_e212, vec3(_e213)), (_e216 < vec3(32768f)));
}

fn safe_half_vec(a_1: vec3<f32>, b: vec3<f32>) -> vec3<f32> {
    var a_2: vec3<f32>;
    var b_1: vec3<f32>;
    var s: vec3<f32>;
    var l2_: f32;
    var local_5: vec3<f32>;

    a_2 = a_1;
    b_1 = b;
    let _e202 = a_2;
    let _e203 = b_1;
    s = (_e202 + _e203);
    let _e206 = s;
    let _e207 = s;
    l2_ = dot(_e206, _e207);
    let _e210 = l2_;
    if (_e210 > 0.00001f) {
        let _e213 = s;
        let _e214 = l2_;
        local_5 = (_e213 * inverseSqrt(_e214));
    } else {
        local_5 = vec3(0f);
    }
    let _e220 = local_5;
    return _e220;
}

fn safe_spec_pow(x: f32, e: f32) -> f32 {
    var x_1: f32;
    var e_1: f32;
    var xc: f32;
    var local_6: f32;

    x_1 = x;
    e_1 = e;
    let _e202 = x_1;
    xc = clamp(_e202, 0f, 1f);
    let _e207 = xc;
    if (_e207 > 0.0001f) {
        let _e210 = xc;
        let _e211 = e_1;
        local_6 = pow(_e210, _e211);
    } else {
        local_6 = 0f;
    }
    let _e215 = local_6;
    return _e215;
}

fn safe_spec_pow_hp(x_2: f32, e_2: f32) -> f32 {
    var x_3: f32;
    var e_3: f32;
    var xc_1: f32;
    var local_7: f32;

    x_3 = x_2;
    e_3 = e_2;
    let _e202 = x_3;
    xc_1 = clamp(_e202, 0f, 1f);
    let _e207 = xc_1;
    if (_e207 > 0.0001f) {
        let _e210 = xc_1;
        let _e211 = e_3;
        local_7 = pow(_e210, _e211);
    } else {
        local_7 = 0f;
    }
    let _e215 = local_7;
    return _e215;
}

fn out_rgb(c_9: vec3<f32>) -> vec3<f32> {
    var c_10: vec3<f32>;
    var local_8: vec3<f32>;

    c_10 = c_9;
    if kLinearOut {
        let _e200 = c_10;
        let _e202 = sanitize_hdr(_e200, 64f);
        local_8 = _e202;
    } else {
        let _e203 = c_10;
        let _e205 = sanitize_hdr(_e203, 64f);
        let _e206 = encode_srgb(_e205);
        local_8 = _e206;
    }
    let _e208 = local_8;
    return _e208;
}

fn sample_cascade_pcf(s_1: vec4<f32>, x_off: f32, inv_cascades: f32, is_far: bool) -> f32 {
    var s_2: vec4<f32>;
    var x_off_1: f32;
    var inv_cascades_1: f32;
    var is_far_1: bool;
    var uv_4: vec2<f32>;
    var u_lo: f32;
    var u_hi: f32;
    var local_9: f32;
    var pcf_r: f32;
    var tx: f32;
    var ty: f32;
    var uv0_: vec2<f32>;
    var uv1_: vec2<f32>;
    var uv2_: vec2<f32>;
    var uv3_: vec2<f32>;
    var acc: f32;
    var uvc: vec2<f32>;

    s_2 = s_1;
    x_off_1 = x_off;
    inv_cascades_1 = inv_cascades;
    is_far_1 = is_far;
    let _e206 = s_2;
    let _e212 = inv_cascades_1;
    let _e214 = x_off_1;
    let _e216 = s_2;
    uv_4 = vec2<f32>(((((_e206.x * 0.5f) + 0.5f) * _e212) + _e214), ((_e216.y * 0.5f) + 0.5f));
    let _e224 = x_off_1;
    let _e225 = frame;
    let _e228 = inv_cascades_1;
    u_lo = (_e224 + (_e225.shadow.y * _e228));
    let _e232 = x_off_1;
    let _e233 = inv_cascades_1;
    let _e235 = frame;
    let _e238 = inv_cascades_1;
    u_hi = ((_e232 + _e233) - (_e235.shadow.y * _e238));
    let _e242 = is_far_1;
    let _e244 = frame;
    if (!(_e242) && (_e244.shadow.w > 1.5f)) {
        {
            if kMobileFast {
                local_9 = 0.95f;
            } else {
                local_9 = 0.72f;
            }
            let _e253 = local_9;
            pcf_r = _e253;
            let _e255 = frame;
            let _e258 = inv_cascades_1;
            let _e260 = pcf_r;
            tx = ((_e255.shadow.y * _e258) * _e260);
            let _e263 = frame;
            let _e266 = pcf_r;
            ty = (_e263.shadow.y * _e266);
            let _e269 = uv_4;
            let _e271 = tx;
            let _e273 = u_lo;
            let _e274 = u_hi;
            let _e276 = uv_4;
            let _e279 = ty;
            uv0_ = vec2<f32>(clamp((_e269.x - _e271), _e273, _e274), clamp((_e276.y - (0.5f * _e279)), 0.0005f, 0.9995f));
            let _e287 = uv_4;
            let _e290 = tx;
            let _e293 = u_lo;
            let _e294 = u_hi;
            let _e296 = uv_4;
            let _e298 = ty;
            uv1_ = vec2<f32>(clamp((_e287.x + (0.5f * _e290)), _e293, _e294), clamp((_e296.y - _e298), 0.0005f, 0.9995f));
            let _e305 = uv_4;
            let _e307 = tx;
            let _e309 = u_lo;
            let _e310 = u_hi;
            let _e312 = uv_4;
            let _e315 = ty;
            uv2_ = vec2<f32>(clamp((_e305.x + _e307), _e309, _e310), clamp((_e312.y + (0.5f * _e315)), 0.0005f, 0.9995f));
            let _e323 = uv_4;
            let _e326 = tx;
            let _e329 = u_lo;
            let _e330 = u_hi;
            let _e332 = uv_4;
            let _e334 = ty;
            uv3_ = vec2<f32>(clamp((_e323.x - (0.5f * _e326)), _e329, _e330), clamp((_e332.y + _e334), 0.0005f, 0.9995f));
            let _e341 = uv0_;
            let _e342 = s_2;
            let _e346 = vec3<f32>(_e341.x, _e341.y, _e342.z);
            let _e349 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e346.xy, _e346.z);
            acc = _e349;
            let _e351 = acc;
            let _e352 = uv1_;
            let _e353 = s_2;
            let _e357 = vec3<f32>(_e352.x, _e352.y, _e353.z);
            let _e360 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e357.xy, _e357.z);
            acc = (_e351 + _e360);
            let _e362 = acc;
            let _e363 = uv2_;
            let _e364 = s_2;
            let _e368 = vec3<f32>(_e363.x, _e363.y, _e364.z);
            let _e371 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e368.xy, _e368.z);
            acc = (_e362 + _e371);
            let _e373 = acc;
            let _e374 = uv3_;
            let _e375 = s_2;
            let _e379 = vec3<f32>(_e374.x, _e374.y, _e375.z);
            let _e382 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e379.xy, _e379.z);
            acc = (_e373 + _e382);
            let _e384 = acc;
            return (_e384 * 0.25f);
        }
    }
    let _e387 = uv_4;
    let _e389 = u_lo;
    let _e390 = u_hi;
    let _e392 = uv_4;
    uvc = vec2<f32>(clamp(_e387.x, _e389, _e390), clamp(_e392.y, 0.0005f, 0.9995f));
    let _e399 = uvc;
    let _e400 = s_2;
    let _e404 = vec3<f32>(_e399.x, _e399.y, _e400.z);
    let _e407 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e404.xy, _e404.z);
    return _e407;
}

fn sample_cascade_pcss(s_3: vec4<f32>, x_off_2: f32, inv_cascades_2: f32, pcss_mode: f32, cascade_scale: f32, is_far_2: bool) -> f32 {
    var s_4: vec4<f32>;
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
    var local_10: f32;
    var ang: f32;
    var local_11: f32;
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
    var local_12: f32;
    var depth_span_m: f32;
    var blocker_dist_m: f32;
    var local_13: f32;
    var max_r: f32;
    var penumbra: f32;
    var filter_uv: vec2<f32>;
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
    x_off_3 = x_off_2;
    inv_cascades_3 = inv_cascades_2;
    pcss_mode_1 = pcss_mode;
    cascade_scale_1 = cascade_scale;
    is_far_3 = is_far_2;
    let _e212 = pcss_mode_1;
    if ((!(kEnablePcss) || kMobileFast) || (_e212 < 0.5f)) {
        let _e216 = s_4;
        let _e217 = x_off_3;
        let _e218 = inv_cascades_3;
        let _e219 = is_far_3;
        let _e220 = sample_cascade_pcf(_e216, _e217, _e218, _e219);
        return _e220;
    }
    let _e221 = s_4;
    let _e227 = inv_cascades_3;
    let _e229 = x_off_3;
    let _e231 = s_4;
    uv_5 = vec2<f32>(((((_e221.x * 0.5f) + 0.5f) * _e227) + _e229), ((_e231.y * 0.5f) + 0.5f));
    let _e239 = frame;
    let _e242 = inv_cascades_3;
    texel_x = (_e239.shadow.y * _e242);
    let _e245 = frame;
    texel_y = _e245.shadow.y;
    let _e249 = x_off_3;
    let _e250 = texel_x;
    u_lo_1 = (_e249 + _e250);
    let _e253 = x_off_3;
    let _e254 = inv_cascades_3;
    let _e256 = texel_x;
    u_hi_1 = ((_e253 + _e254) - _e256);
    let _e259 = frame;
    if (_e259.phase_b_params.z > 0.0001f) {
        let _e265 = dither_threshold();
        let _e266 = frame;
        local_10 = (6.2831855f * fract((_e265 + (_e266.phase_b_params.z * 0.618034f))));
    } else {
        local_10 = 0.7853982f;
    }
    let _e276 = local_10;
    ang = _e276;
    let _e278 = pcss_mode_1;
    if (_e278 > 1.5f) {
        local_11 = 6.5f;
    } else {
        local_11 = 5f;
    }
    let _e284 = local_11;
    let _e285 = cascade_scale_1;
    search_r = (_e284 * _e285);
    let _e288 = texel_x;
    let _e289 = texel_y;
    let _e291 = search_r;
    search_uv = (vec2<f32>(_e288, _e289) * _e291);
    let _e298 = uv_5;
    let _e300 = u_lo_1;
    let _e301 = u_hi_1;
    let _e303 = uv_5;
    let _e309 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, vec2<f32>(clamp(_e298.x, _e300, _e301), clamp(_e303.y, 0.0005f, 0.9995f)));
    d_center = _e309.x;
    let _e312 = d_center;
    let _e313 = s_4;
    if (_e312 < (_e313.z - 0.0002f)) {
        {
            let _e318 = blocker_sum;
            let _e319 = d_center;
            blocker_sum = (_e318 + _e319);
            let _e321 = blockers;
            blockers = (_e321 + 1i);
        }
    }
    loop {
        let _e326 = i_2;
        if !((_e326 < 8i)) {
            break;
        }
        {
            let _e333 = i_2;
            r = sqrt(((f32(_e333) + 0.5f) * 0.125f));
            let _e341 = i_2;
            let _e345 = ang;
            th = ((f32(_e341) * 2.3999631f) + _e345);
            let _e348 = th;
            let _e350 = th;
            let _e353 = r;
            let _e354 = search_uv;
            o = (vec2<f32>(cos(_e348), sin(_e350)) * (_e353 * _e354));
            let _e358 = uv_5;
            let _e360 = o;
            let _e363 = u_lo_1;
            let _e364 = u_hi_1;
            let _e366 = uv_5;
            let _e368 = o;
            suv = vec2<f32>(clamp((_e358.x + _e360.x), _e363, _e364), clamp((_e366.y + _e368.y), 0.0005f, 0.9995f));
            let _e376 = suv;
            let _e377 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, _e376);
            d_4 = _e377.x;
            let _e380 = d_4;
            let _e381 = s_4;
            if (_e380 < (_e381.z - 0.00025f)) {
                {
                    let _e386 = blocker_sum;
                    let _e387 = d_4;
                    blocker_sum = (_e386 + _e387);
                    let _e389 = blockers;
                    blockers = (_e389 + 1i);
                }
            }
        }
        continuing {
            let _e330 = i_2;
            i_2 = (_e330 + 1i);
        }
    }
    let _e392 = blockers;
    if (_e392 == 0i) {
        {
            let _e395 = uv_5;
            let _e397 = u_lo_1;
            let _e398 = u_hi_1;
            let _e400 = uv_5;
            let _e405 = vec2<f32>(clamp(_e395.x, _e397, _e398), clamp(_e400.y, 0.0005f, 0.9995f));
            let _e406 = s_4;
            let _e410 = vec3<f32>(_e405.x, _e405.y, _e406.z);
            let _e413 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e410.xy, _e410.z);
            return _e413;
        }
    }
    let _e414 = blocker_sum;
    let _e415 = blockers;
    avg_blocker = (_e414 / f32(_e415));
    let _e422 = frame.shadow_matrix[0];
    let _e427 = frame.shadow_matrix[1];
    let _e432 = frame.shadow_matrix[2];
    inv_depth_span = length(vec3<f32>(_e422.z, _e427.z, _e432.z));
    let _e437 = inv_depth_span;
    if (_e437 > 0.000001f) {
        let _e441 = inv_depth_span;
        local_12 = (1f / _e441);
    } else {
        local_12 = 720f;
    }
    let _e445 = local_12;
    depth_span_m = _e445;
    let _e447 = s_4;
    let _e449 = avg_blocker;
    let _e453 = depth_span_m;
    blocker_dist_m = (max((_e447.z - _e449), 0f) * _e453);
    let _e456 = pcss_mode_1;
    if (_e456 > 1.5f) {
        local_13 = 8.5f;
    } else {
        local_13 = 6f;
    }
    let _e462 = local_13;
    max_r = _e462;
    let _e464 = blocker_dist_m;
    let _e467 = cascade_scale_1;
    let _e470 = max_r;
    penumbra = clamp(((_e464 * 0.62f) * _e467), 0.85f, _e470);
    let _e473 = texel_x;
    let _e474 = texel_y;
    let _e476 = penumbra;
    filter_uv = (vec2<f32>(_e473, _e474) * _e476);
    let _e479 = pcss_mode_1;
    if (_e479 > 1.5f) {
        local_14 = 16i;
    } else {
        local_14 = 12i;
    }
    let _e485 = local_14;
    taps = _e485;
    let _e488 = taps;
    inv_taps = (1f / f32(_e488));
    loop {
        let _e496 = i_3;
        let _e497 = taps;
        if !((_e496 < _e497)) {
            break;
        }
        {
            let _e503 = i_3;
            let _e507 = inv_taps;
            r_1 = sqrt(((f32(_e503) + 0.5f) * _e507));
            let _e511 = i_3;
            let _e515 = ang;
            th_1 = ((f32(_e511) * 2.3999631f) + _e515);
            let _e518 = th_1;
            let _e520 = th_1;
            let _e523 = r_1;
            let _e524 = filter_uv;
            o_1 = (vec2<f32>(cos(_e518), sin(_e520)) * (_e523 * _e524));
            let _e528 = uv_5;
            let _e530 = o_1;
            let _e533 = u_lo_1;
            let _e534 = u_hi_1;
            let _e536 = uv_5;
            let _e538 = o_1;
            suv_1 = vec2<f32>(clamp((_e528.x + _e530.x), _e533, _e534), clamp((_e536.y + _e538.y), 0.0005f, 0.9995f));
            let _e546 = lit;
            let _e547 = suv_1;
            let _e548 = s_4;
            let _e552 = vec3<f32>(_e547.x, _e547.y, _e548.z);
            let _e555 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e552.xy, _e552.z);
            lit = (_e546 + _e555);
        }
        continuing {
            let _e500 = i_3;
            i_3 = (_e500 + 1i);
        }
    }
    let _e557 = lit;
    let _e558 = inv_taps;
    return (_e557 * _e558);
}

fn decode_shadow_color() -> vec3<f32> {
    var bits: u32;

    let _e198 = frame;
    bits = bitcast<u32>(_e198.shadow_bias.w);
    let _e203 = bits;
    if ((_e203 >> 24u) != 63u) {
        return vec3(1f);
    }
    let _e210 = bits;
    let _e214 = bits;
    let _e220 = bits;
    return (vec3<f32>(f32((_e210 & 255u)), f32(((_e214 >> 8u) & 255u)), f32(((_e220 >> 16u) & 255u))) * 0.003921569f);
}

fn shadow_ambient_tint(occluded: f32) -> vec3<f32> {
    var occluded_1: f32;
    var sc: vec3<f32>;
    var luma: f32;
    var local_15: vec3<f32>;
    var chroma: vec3<f32>;
    var depth: f32;

    occluded_1 = occluded;
    let _e200 = occluded_1;
    if (_e200 <= 0.001f) {
        return vec3(1f);
    }
    let _e205 = decode_shadow_color();
    sc = _e205;
    let _e207 = sc;
    luma = dot(_e207, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e214 = luma;
    if (_e214 > 0.01f) {
        let _e217 = sc;
        let _e218 = luma;
        local_15 = clamp((_e217 / vec3(_e218)), vec3(0.65f), vec3(1.35f));
    } else {
        local_15 = vec3(1f);
    }
    let _e229 = local_15;
    chroma = _e229;
    let _e233 = luma;
    depth = mix(0.76f, 1f, clamp(_e233, 0f, 1f));
    let _e241 = chroma;
    let _e242 = depth;
    let _e244 = occluded_1;
    return mix(vec3(1f), (_e241 * _e242), vec3(clamp(_e244, 0f, 1f)));
}

fn select_sun_cascade(p_6: vec3<f32>, n: vec3<f32>, out_sc: ptr<function, vec4<f32>>, out_x_off: ptr<function, f32>, out_inv_c: ptr<function, f32>, out_c_scale: ptr<function, f32>, out_fade: ptr<function, f32>, out_use_pcss: ptr<function, bool>, out_sc2_: ptr<function, vec4<f32>>, out_x_off2_: ptr<function, f32>, out_blend: ptr<function, f32>) -> bool {
    var p_7: vec3<f32>;
    var n_1: vec3<f32>;
    var three_c: bool;
    var local_16: f32;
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
    let _e222 = frame;
    if (_e222.shadow.x < 0.5f) {
        return false;
    }
    let _e228 = frame;
    three_c = (kThreeCascades && (_e228.shadow_mid_bias.y > 0.5f));
    let _e235 = three_c;
    if _e235 {
        local_16 = 0.33333334f;
    } else {
        local_16 = 0.5f;
    }
    let _e241 = local_16;
    inv_c = _e241;
    let _e243 = inv_c;
    (*out_inv_c) = _e243;
    let _e244 = n_1;
    nh = vec3<f32>(_e244);
    let _e247 = frame;
    let _e249 = p_7;
    let _e250 = nh;
    let _e251 = frame;
    let _e255 = (_e249 + (_e250 * _e251.shadow_bias.x));
    sn = (_e247.shadow_matrix * vec4<f32>(_e255.x, _e255.y, _e255.z, 1f));
    let _e263 = sn;
    let _e266 = sn;
    edge_n = max(abs(_e263.x), abs(_e266.y));
    let _e271 = edge_n;
    let _e274 = sn;
    let _e279 = sn;
    near_ok = (((_e271 < 1f) && (_e274.z > 0f)) && (_e279.z < 1f));
    let _e285 = three_c;
    if _e285 {
        {
            let _e286 = near_ok;
            if _e286 {
                {
                    let _e287 = sn;
                    (*out_sc) = _e287;
                    let _e288 = edge_n;
                    if (_e288 >= 0.8f) {
                        {
                            let _e291 = frame;
                            let _e293 = p_7;
                            let _e294 = nh;
                            let _e295 = frame;
                            let _e299 = (_e293 + (_e294 * _e295.shadow_mid_bias.x));
                            sm = (_e291.shadow_matrix_mid * vec4<f32>(_e299.x, _e299.y, _e299.z, 1f));
                            let _e307 = sm;
                            let _e310 = sm;
                            edge_m = max(abs(_e307.x), abs(_e310.y));
                            let _e315 = edge_m;
                            let _e318 = sm;
                            let _e323 = sm;
                            if (((_e315 < 1f) && (_e318.z > 0f)) && (_e323.z < 1f)) {
                                {
                                    let _e328 = sm;
                                    (*out_sc2_) = _e328;
                                    let _e329 = inv_c;
                                    (*out_x_off2_) = _e329;
                                    let _e332 = edge_n;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e332);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e335 = frame;
            let _e337 = p_7;
            let _e338 = nh;
            let _e339 = frame;
            let _e343 = (_e337 + (_e338 * _e339.shadow_mid_bias.x));
            sm_1 = (_e335.shadow_matrix_mid * vec4<f32>(_e343.x, _e343.y, _e343.z, 1f));
            let _e351 = sm_1;
            let _e354 = sm_1;
            edge_m_1 = max(abs(_e351.x), abs(_e354.y));
            let _e359 = edge_m_1;
            let _e362 = sm_1;
            let _e367 = sm_1;
            mid_ok = (((_e359 < 1f) && (_e362.z > 0f)) && (_e367.z < 1f));
            let _e373 = mid_ok;
            if _e373 {
                {
                    let _e374 = sm_1;
                    (*out_sc) = _e374;
                    let _e375 = inv_c;
                    (*out_x_off) = _e375;
                    (*out_c_scale) = 0.35f;
                    let _e377 = edge_m_1;
                    if (_e377 >= 0.8f) {
                        {
                            let _e380 = frame;
                            let _e382 = p_7;
                            let _e383 = nh;
                            let _e384 = frame;
                            let _e388 = (_e382 + (_e383 * _e384.shadow_far_bias.x));
                            sf = (_e380.shadow_matrix_far * vec4<f32>(_e388.x, _e388.y, _e388.z, 1f));
                            let _e396 = sf;
                            let _e399 = sf;
                            edge_f = max(abs(_e396.x), abs(_e399.y));
                            let _e404 = edge_f;
                            let _e407 = sf;
                            let _e412 = sf;
                            if (((_e404 < 1f) && (_e407.z > 0f)) && (_e412.z < 1f)) {
                                {
                                    let _e417 = sf;
                                    (*out_sc2_) = _e417;
                                    let _e419 = inv_c;
                                    (*out_x_off2_) = (2f * _e419);
                                    let _e423 = edge_m_1;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e423);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e426 = frame;
            let _e428 = p_7;
            let _e429 = nh;
            let _e430 = frame;
            let _e434 = (_e428 + (_e429 * _e430.shadow_far_bias.x));
            sf_1 = (_e426.shadow_matrix_far * vec4<f32>(_e434.x, _e434.y, _e434.z, 1f));
            let _e442 = sf_1;
            let _e445 = sf_1;
            edge_f_1 = max(abs(_e442.x), abs(_e445.y));
            let _e450 = edge_f_1;
            let _e453 = sf_1;
            let _e458 = sf_1;
            if (((_e450 < 1f) && (_e453.z > 0f)) && (_e458.z < 1f)) {
                {
                    let _e463 = sf_1;
                    (*out_sc) = _e463;
                    let _e465 = inv_c;
                    (*out_x_off) = (2f * _e465);
                    let _e469 = edge_f_1;
                    (*out_fade) = smoothstep(0.88f, 1f, _e469);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e474 = frame;
    if (_e474.shadow_far_bias.y > 0.5f) {
        {
            let _e479 = near_ok;
            if _e479 {
                {
                    let _e480 = sn;
                    (*out_sc) = _e480;
                    let _e481 = edge_n;
                    if (_e481 >= 0.78f) {
                        {
                            let _e484 = frame;
                            let _e486 = p_7;
                            let _e487 = nh;
                            let _e488 = frame;
                            let _e492 = (_e486 + (_e487 * _e488.shadow_far_bias.x));
                            sf_2 = (_e484.shadow_matrix_far * vec4<f32>(_e492.x, _e492.y, _e492.z, 1f));
                            let _e500 = sf_2;
                            let _e503 = sf_2;
                            edge_f_2 = max(abs(_e500.x), abs(_e503.y));
                            let _e508 = edge_f_2;
                            let _e511 = sf_2;
                            let _e516 = sf_2;
                            if (((_e508 < 1f) && (_e511.z > 0f)) && (_e516.z < 1f)) {
                                {
                                    let _e521 = sf_2;
                                    (*out_sc2_) = _e521;
                                    (*out_x_off2_) = 0.5f;
                                    let _e525 = edge_n;
                                    (*out_blend) = smoothstep(0.78f, 0.98f, _e525);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e528 = frame;
            let _e530 = p_7;
            let _e531 = nh;
            let _e532 = frame;
            let _e536 = (_e530 + (_e531 * _e532.shadow_far_bias.x));
            sf_3 = (_e528.shadow_matrix_far * vec4<f32>(_e536.x, _e536.y, _e536.z, 1f));
            let _e544 = sf_3;
            let _e547 = sf_3;
            edge_f_3 = max(abs(_e544.x), abs(_e547.y));
            let _e552 = edge_f_3;
            let _e555 = sf_3;
            let _e560 = sf_3;
            if (((_e552 < 1f) && (_e555.z > 0f)) && (_e560.z < 1f)) {
                {
                    let _e565 = sf_3;
                    (*out_sc) = _e565;
                    (*out_x_off) = 0.5f;
                    (*out_inv_c) = 0.5f;
                    let _e570 = edge_f_3;
                    (*out_fade) = smoothstep(0.88f, 1f, _e570);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e575 = near_ok;
    if !(_e575) {
        return false;
    }
    let _e578 = sn;
    (*out_sc) = _e578;
    let _e581 = edge_n;
    (*out_fade) = smoothstep(0.8f, 1f, _e581);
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
    var local_17: f32;
    var pcss_mode_2: f32;
    var lit_1: f32;

    p_9 = p_8;
    n_3 = n_2;
    allow_pcss_1 = allow_pcss;
    fast_1tap_1 = fast_1tap;
    let _e215 = p_9;
    let _e216 = n_3;
    let _e235 = select_sun_cascade(_e215, _e216, (&sc_1), (&x_off_4), (&inv_c_1), (&c_scale), (&fade_out), (&use_pcss), (&sc2_), (&x_off2_), (&blend));
    if !(_e235) {
        return 1f;
    }
    let _e238 = allow_pcss_1;
    let _e239 = use_pcss;
    if (_e238 && _e239) {
        let _e241 = frame;
        local_17 = _e241.shadow_mid_bias.z;
    } else {
        local_17 = 0f;
    }
    let _e246 = local_17;
    pcss_mode_2 = _e246;
    let _e248 = sc_1;
    let _e249 = x_off_4;
    let _e250 = inv_c_1;
    let _e251 = pcss_mode_2;
    let _e252 = c_scale;
    let _e253 = fast_1tap_1;
    let _e254 = use_pcss;
    let _e257 = sample_cascade_pcss(_e248, _e249, _e250, _e251, _e252, (_e253 || !(_e254)));
    lit_1 = _e257;
    let _e259 = fast_1tap_1;
    let _e261 = blend;
    if (!(_e259) && (_e261 > 0.001f)) {
        {
            let _e265 = lit_1;
            let _e266 = sc2_;
            let _e267 = x_off2_;
            let _e268 = inv_c_1;
            let _e270 = sample_cascade_pcf(_e266, _e267, _e268, true);
            let _e271 = blend;
            lit_1 = mix(_e265, _e270, _e271);
        }
    }
    let _e273 = lit_1;
    let _e275 = fade_out;
    return clamp(mix(_e273, 1f, _e275), 0f, 1f);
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
    let _e211 = p_11;
    let _e212 = n_5;
    let _e231 = select_sun_cascade(_e211, _e212, (&sc_2), (&x_off_5), (&inv_c_2), (&c_scale_1), (&fade_out_1), (&use_pcss_1), (&sc2_1), (&x_off2_1), (&blend_1));
    if !(_e231) {
        return 1f;
    }
    let _e234 = sc_2;
    let _e235 = x_off_5;
    let _e236 = inv_c_2;
    let _e237 = use_pcss_1;
    let _e239 = sample_cascade_pcf(_e234, _e235, _e236, !(_e237));
    lit_2 = _e239;
    let _e241 = blend_1;
    if (_e241 > 0.001f) {
        {
            let _e244 = lit_2;
            let _e245 = sc2_1;
            let _e246 = x_off2_1;
            let _e247 = inv_c_2;
            let _e249 = sample_cascade_pcf(_e245, _e246, _e247, true);
            let _e250 = blend_1;
            lit_2 = mix(_e244, _e249, _e250);
        }
    }
    let _e252 = lit_2;
    let _e254 = fade_out_1;
    return clamp(mix(_e252, 1f, _e254), 0f, 1f);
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
    var nh_1: vec3<f32>;
    var dp2perp: vec3<f32>;
    var dp1perp: vec3<f32>;
    var T: vec3<f32>;
    var B: vec3<f32>;
    var invmax: f32;
    var sx: f32;
    var sy: f32;
    var r_2: vec3<f32>;
    var rl2_: f32;
    var local_18: vec3<f32>;

    n_7 = n_6;
    dp1_1 = dp1_;
    dp2_1 = dp2_;
    duv1_1 = duv1_;
    duv2_1 = duv2_;
    dxy_1 = dxy;
    let _e210 = dxy_1;
    dxy_h = vec2<f32>(_e210);
    let _e214 = dxy_h;
    let _e215 = dxy_h;
    nz = sqrt(max((1f - dot(_e214, _e215)), 0.01f));
    let _e222 = n_7;
    nh_1 = vec3<f32>(_e222);
    let _e225 = dp2_1;
    let _e226 = nh_1;
    dp2perp = cross(_e225, _e226);
    let _e229 = nh_1;
    let _e230 = dp1_1;
    dp1perp = cross(_e229, _e230);
    let _e233 = dp2perp;
    let _e234 = duv1_1;
    let _e237 = dp1perp;
    let _e238 = duv2_1;
    T = ((_e233 * _e234.x) + (_e237 * _e238.x));
    let _e243 = dp2perp;
    let _e244 = duv1_1;
    let _e247 = dp1perp;
    let _e248 = duv2_1;
    B = ((_e243 * _e244.y) + (_e247 * _e248.y));
    let _e253 = T;
    let _e254 = T;
    let _e256 = B;
    let _e257 = B;
    invmax = inverseSqrt((max(dot(_e253, _e254), dot(_e256, _e257)) + 0.00000001f));
    let _e264 = invmax;
    if (_e264 > 1000f) {
        let _e267 = n_7;
        return _e267;
    }
    let _e268 = dxy_h;
    let _e270 = invmax;
    sx = (_e268.x * _e270);
    let _e273 = dxy_h;
    let _e275 = invmax;
    sy = (_e273.y * _e275);
    let _e278 = T;
    let _e279 = sx;
    let _e281 = B;
    let _e282 = sy;
    let _e285 = nh_1;
    let _e286 = nz;
    r_2 = (((_e278 * _e279) + (_e281 * _e282)) + (_e285 * _e286));
    let _e290 = r_2;
    let _e291 = r_2;
    rl2_ = dot(_e290, _e291);
    let _e294 = rl2_;
    let _e297 = rl2_;
    if ((_e294 > 0.000001f) && (_e297 < 1000000000000f)) {
        let _e301 = r_2;
        let _e302 = rl2_;
        local_18 = vec3<f32>((_e301 * inverseSqrt(_e302)));
    } else {
        let _e306 = n_7;
        local_18 = _e306;
    }
    let _e308 = local_18;
    return _e308;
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
    let _e208 = n_9;
    let _e209 = dp1_3;
    let _e210 = dp2_3;
    let _e211 = uv_7;
    let _e212 = dpdx(_e211);
    let _e213 = uv_7;
    let _e214 = dpdy(_e213);
    let _e215 = dxy_3;
    let _e216 = perturb_normal_dxy_dp_duv(_e208, _e209, _e210, _e212, _e214, _e215);
    return _e216;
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
    let _e206 = n_11;
    let _e207 = pos_1;
    let _e208 = dpdx(_e207);
    let _e209 = pos_1;
    let _e210 = dpdy(_e209);
    let _e211 = uv_9;
    let _e212 = dxy_5;
    let _e213 = perturb_normal_dxy_dp(_e206, _e208, _e210, _e211, _e212);
    return _e213;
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
    let _e206 = n_13;
    let _e207 = pos_3;
    let _e208 = uv_11;
    let _e209 = nm_xy_1;
    let _e215 = perturb_normal_dxy(_e206, _e207, _e208, ((_e209 * 2f) - vec2(1f)));
    return _e215;
}

fn render_to_game_dir(d_5: vec3<f32>) -> vec3<f32> {
    var d_6: vec3<f32>;

    d_6 = d_5;
    let _e200 = d_6;
    let _e201 = frame;
    let _e205 = d_6;
    let _e206 = frame;
    let _e210 = d_6;
    let _e211 = frame;
    return normalize(vec3<f32>(dot(_e200, _e201.env_basis_x.xyz), dot(_e205, _e206.env_basis_y.xyz), dot(_e210, _e211.env_basis_z.xyz)));
}

fn hex_hash22_(p_12: vec2<f32>) -> vec2<f32> {
    var p_13: vec2<f32>;
    var p3_: vec3<f32>;

    p_13 = p_12;
    let _e200 = p_13;
    p3_ = fract((vec3<f32>(_e200.xyx) * vec3<f32>(0.1031f, 0.103f, 0.0973f)));
    let _e210 = p3_;
    let _e211 = p3_;
    let _e212 = p3_;
    p3_ = (_e210 + vec3(dot(_e211, (_e212.yzx + vec3(33.33f)))));
    let _e220 = p3_;
    let _e222 = p3_;
    let _e225 = p3_;
    return fract(((_e220.xx + _e222.yz) * _e225.zy));
}

fn hex_rot_v(cs: vec2<f32>, v_1: vec2<f32>) -> vec2<f32> {
    var cs_1: vec2<f32>;
    var v_2: vec2<f32>;

    cs_1 = cs;
    v_2 = v_1;
    let _e202 = cs_1;
    let _e204 = v_2;
    let _e207 = cs_1;
    let _e209 = v_2;
    let _e213 = cs_1;
    let _e216 = v_2;
    let _e219 = cs_1;
    let _e221 = v_2;
    return vec2<f32>(((_e202.x * _e204.x) + (_e207.y * _e209.y)), ((-(_e213.y) * _e216.x) + (_e219.x * _e221.y)));
}

fn hex_rot_t(cs_2: vec2<f32>, v_3: vec2<f32>) -> vec2<f32> {
    var cs_3: vec2<f32>;
    var v_4: vec2<f32>;

    cs_3 = cs_2;
    v_4 = v_3;
    let _e202 = cs_3;
    let _e204 = v_4;
    let _e207 = cs_3;
    let _e209 = v_4;
    let _e213 = cs_3;
    let _e215 = v_4;
    let _e218 = cs_3;
    let _e220 = v_4;
    return vec2<f32>(((_e202.x * _e204.x) - (_e207.y * _e209.y)), ((_e213.y * _e215.x) + (_e218.x * _e220.y)));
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
    let _e203 = uv_13;
    let _e204 = kScale;
    st = (_e203 * _e204);
    let _e216 = to_grid;
    let _e217 = st;
    g = (_e216 * _e217);
    let _e220 = g;
    gi = floor(_e220);
    let _e223 = g;
    gf = fract(_e223);
    let _e232 = gf;
    let _e234 = gf;
    if (_e232.x > _e234.y) {
        {
            let _e237 = gi;
            v1_ = _e237;
            let _e238 = gi;
            v2_ = (_e238 + vec2<f32>(1f, 0f));
            let _e243 = gi;
            v3_ = (_e243 + vec2<f32>(1f, 1f));
            let _e249 = gf;
            w1_ = f32((1f - _e249.x));
            let _e253 = gf;
            let _e255 = gf;
            w2_ = f32((_e253.x - _e255.y));
            let _e259 = gf;
            w3_ = f32(_e259.y);
        }
    } else {
        {
            let _e262 = gi;
            v1_ = _e262;
            let _e263 = gi;
            v2_ = (_e263 + vec2<f32>(0f, 1f));
            let _e268 = gi;
            v3_ = (_e268 + vec2<f32>(1f, 1f));
            let _e274 = gf;
            w1_ = f32((1f - _e274.y));
            let _e278 = gf;
            let _e280 = gf;
            w2_ = f32((_e278.y - _e280.x));
            let _e284 = gf;
            w3_ = f32(_e284.x);
        }
    }
    let _e287 = v1_;
    let _e288 = hex_hash22_(_e287);
    h1_ = _e288;
    let _e290 = v2_;
    let _e291 = hex_hash22_(_e290);
    h2_ = _e291;
    let _e293 = v3_;
    let _e294 = hex_hash22_(_e293);
    h3_ = _e294;
    let _e296 = h1_;
    a1_ = (_e296.x * 6.2831855f);
    let _e301 = h2_;
    a2_ = (_e301.x * 6.2831855f);
    let _e306 = h3_;
    a3_ = (_e306.x * 6.2831855f);
    let _e313 = a1_;
    let _e315 = a1_;
    s_5.cs1_ = vec2<f32>(cos(_e313), sin(_e315));
    let _e319 = a2_;
    let _e321 = a2_;
    s_5.cs2_ = vec2<f32>(cos(_e319), sin(_e321));
    let _e325 = a3_;
    let _e327 = a3_;
    s_5.cs3_ = vec2<f32>(cos(_e325), sin(_e327));
    let _e331 = s_5;
    let _e333 = uv_13;
    let _e334 = hex_rot_v(_e331.cs1_, _e333);
    let _e335 = h1_;
    s_5.uv1_ = (_e334 + _e335);
    let _e338 = s_5;
    let _e340 = uv_13;
    let _e341 = hex_rot_v(_e338.cs2_, _e340);
    let _e342 = h2_;
    s_5.uv2_ = (_e341 + _e342);
    let _e345 = s_5;
    let _e347 = uv_13;
    let _e348 = hex_rot_v(_e345.cs3_, _e347);
    let _e349 = h3_;
    s_5.uv3_ = (_e348 + _e349);
    let _e351 = w1_;
    let _e352 = w2_;
    let _e353 = w3_;
    (*base_w) = pow(max(vec3<f32>(_e351, _e352, _e353), vec3(0f)), vec3(5f));
    let _e361 = s_5;
    return _e361;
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
    let _e206 = c1_1;
    let _e213 = c2_1;
    let _e220 = c3_1;
    lum = vec3<f32>(dot(_e206.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e213.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e220.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)));
    let _e229 = base_w_2;
    let _e230 = lum;
    w = (_e229 * exp2((_e230 * 0.5f)));
    let _e236 = w;
    let _e237 = w;
    let _e239 = w;
    let _e242 = w;
    return (_e236 / vec3(max(((_e237.x + _e239.y) + _e242.z), 0.00001f)));
}

fn water_overlay(base_v: vec2<f32>, blend_v: vec2<f32>) -> vec2<f32> {
    var base_v_1: vec2<f32>;
    var blend_v_1: vec2<f32>;

    base_v_1 = base_v;
    blend_v_1 = blend_v;
    let _e203 = base_v_1;
    let _e205 = blend_v_1;
    let _e212 = base_v_1;
    let _e217 = blend_v_1;
    let _e223 = base_v_1;
    return mix(((2f * _e203) * _e205), (vec2(1f) - ((2f * (vec2(1f) - _e212)) * (vec2(1f) - _e217))), step(vec2(0.5f), _e223));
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
    var local_19: bool;
    var s_6: f32;
    var e_4: f32;
    var local_20: bool;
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
    var local_21: f32;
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
    var local_22: vec3<f32>;
    var encoded: vec3<f32>;
    var c_11: vec3<f32>;
    var encoded_1: vec3<f32>;
    var a_4: f32;
    var up_10: vec3<f32>;
    var sun_8: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var fn_: vec3<f32>;
    var local_23: vec3<f32>;
    var local_24: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_25: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_26: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_27: f32;
    var shadow_scale: f32;
    var t_sec: f32;
    var wp: vec2<f32>;
    var t_x: vec3<f32>;
    var t_z: vec3<f32>;
    var t_proj: vec3<f32>;
    var local_28: vec3<f32>;
    var t_hat: vec3<f32>;
    var b_hat: vec3<f32>;
    var has_authored_flow_uv: bool;
    var nw: vec3<f32>;
    var wuv_a: vec2<f32>;
    var wuv_b: vec2<f32>;
    var na: vec2<f32>;
    var local_29: vec2<f32>;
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
    var local_30: vec3<f32>;
    var refl: vec3<f32>;
    var amb_w: vec3<f32>;
    var e_lit: vec3<f32>;
    var c_body: vec3<f32>;
    var c_base: vec3<f32>;
    var sun_above: f32;
    var h_w: vec3<f32>;
    var nh_2: f32;
    var local_31: f32;
    var shade_w: f32;
    var spec_col: vec3<f32>;
    var w_col: vec3<f32>;
    var local_32: i32;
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
    var c_12: vec4<f32>;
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
    var local_33: f32;
    var base_opac: f32;
    var wa: f32;
    var local_34: vec4<f32>;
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
    var c_13: vec4<f32>;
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
    var c_14: vec4<f32>;
    var raw_c: f32;
    var edge_mask_c: f32;
    var local_35: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var add_col: vec4<f32>;
    var t_sec_1: f32;
    var base_uv: vec2<f32>;
    var f1_: vec4<f32>;
    var f2_: vec4<f32>;
    var op: vec4<f32>;
    var local_36: f32;
    var sun_above_a: f32;
    var foam_lit: vec3<f32>;
    var add_lin: vec3<f32>;
    var a_fw: f32;
    var local_37: f32;
    var n_14: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_38: f32;
    var local_39: f32;
    var local_40: f32;
    var nm_near: f32;
    var local_41: f32;
    var local_42: f32;
    var local_43: f32;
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
    var np_h0_: vec3<f32>;
    var np_h1_: vec3<f32>;
    var np_m: vec3<f32>;
    var np_l2_: f32;
    var local_44: vec3<f32>;
    var n_h0_: vec3<f32>;
    var n_h1_: vec3<f32>;
    var n_m: vec3<f32>;
    var n_l2_: f32;
    var local_45: vec3<f32>;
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
    var local_46: vec3<f32>;
    var s_val: f32;
    var local_47: f32;
    var shade: f32;
    var local_48: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_49: vec3<f32>;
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
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var is_tree_foliage: bool;
    var is_foliage_sss: bool;
    var sun_elev_fol: f32;
    var sss_vis: f32;
    var bs_d: f32;
    var back_scatter: f32;
    var rim_wrap: f32;
    var local_51: f32;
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
    var r_dir_1: vec3<f32>;
    var r_up_1: f32;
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
    var road_sun_vis: f32;
    var spec_r: f32;
    var local_57: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_58: i32;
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
    var c_15: vec4<f32>;
    var buv_1: vec2<f32>;
    var ck_1: vec4<f32>;
    var pattern_1: f32;
    var dist_1: f32;
    var att_1: f32;
    var edge_1: f32;
    var nl_hl_1: f32;
    var facing_1: f32;
    var local_59: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_60: f32;
    var w_spec_pow: f32;
    var local_61: f32;
    var local_62: f32;
    var local_63: f32;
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
    var local_64: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_65: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_66: f32;
    var mask_val: f32;
    var local_67: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var local_68: f32;
    var encoded_2: vec3<f32>;

    let _e198 = draw;
    blend_2 = u32((_e198.params.x + 0.5f));
    let _e205 = draw;
    flags = u32(round(_e205.params.y));
    let _e211 = v_position_1;
    let _e212 = dpdx(_e211);
    dp1_quad = _e212;
    let _e214 = v_position_1;
    let _e215 = dpdy(_e214);
    dp2_quad = _e215;
    let _e217 = v_uv0_1;
    let _e218 = dpdx(_e217);
    uv0_dx_quad = _e218;
    let _e220 = v_uv0_1;
    let _e221 = dpdy(_e220);
    uv0_dy_quad = _e221;
    let _e225 = flags;
    if ((kWorldPassMode != 2i) && ((_e225 & kFlagSky) != 0u)) {
        {
            let _e230 = v_position_1;
            let _e232 = draw;
            let _e236 = draw;
            let _e240 = sky_colour(normalize(_e230), normalize(_e232.up.xyz), normalize(_e236.sun.xyz));
            let _e241 = sky_grade(_e240);
            let _e242 = out_rgb(_e241);
            out_color = vec4<f32>(_e242.x, _e242.y, _e242.z, 1f);
            return;
        }
    } else {
        {
            let _e248 = dither_threshold();
            door = _e248;
            let _e250 = draw;
            swap = _e250.sun.w;
            let _e254 = swap;
            if (_e254 < 1.5f) {
                let _e257 = door;
                let _e258 = swap;
                local_19 = (_e257 >= _e258);
            } else {
                let _e260 = swap;
                let _e263 = door;
                let _e264 = swap;
                local_19 = ((_e260 > 2.5f) && (_e263 < (_e264 - 3f)));
            }
            let _e270 = local_19;
            if _e270 {
                discard;
            }
            let _e271 = flags;
            let _e275 = frame;
            if (((_e271 & kFlagBillboard) != 0u) && (_e275.world_fade.y > 0f)) {
                {
                    let _e281 = door;
                    let _e282 = v_fade_1;
                    let _e285 = door;
                    let _e286 = v_fade_1;
                    if ((_e281 >= _e282.x) || (_e285 < _e286.y)) {
                        discard;
                    }
                }
            } else {
                let _e290 = flags;
                let _e299 = frame;
                if (((_e290 & 896u) != 0u) && (_e299.world_fade.y > 0f)) {
                    {
                        let _e305 = v_fade_1;
                        s_6 = _e305.x;
                        let _e308 = v_fade_1;
                        e_4 = _e308.y;
                        let _e311 = flags;
                        if ((_e311 & kFlagLodNear) != 0u) {
                            let _e315 = door;
                            let _e316 = s_6;
                            local_20 = (_e315 < _e316);
                        } else {
                            let _e318 = door;
                            let _e319 = e_4;
                            let _e321 = flags;
                            let _e325 = door;
                            let _e326 = s_6;
                            local_20 = ((_e318 < _e319) || (((_e321 & kFlagLodFar) != 0u) && (_e325 >= _e326)));
                        }
                        let _e331 = local_20;
                        if _e331 {
                            discard;
                        }
                    }
                }
            }
            let _e334 = flags;
            if ((kWorldPassMode != 2i) && ((_e334 & kFlagUnlitVertexColor) != 0u)) {
                {
                    let _e339 = flags;
                    if ((_e339 & kFlagTextured) != 0u) {
                        {
                            let _e343 = draw;
                            up_led = normalize(_e343.up.xyz);
                            let _e348 = draw;
                            sun_led = normalize(_e348.sun.xyz);
                            let _e353 = frame;
                            t_led = max(_e353.env_basis_x.w, 0f);
                            let _e359 = draw;
                            mask_rep = clamp(_e359.tint.z, 4f, 128f);
                            let _e366 = v_uv0_1;
                            anim_uv = _e366;
                            let _e370 = draw;
                            if (_e370.tint.w < 1.5f) {
                                {
                                    let _e379 = t_led;
                                    if (_e379 < 1.5f) {
                                        {
                                            row_idx = 0i;
                                            let _e385 = t_led;
                                            beat = (1f + (0.3f * exp((-(fract((_e385 / 1.5f))) * 4f))));
                                        }
                                    } else {
                                        let _e395 = t_led;
                                        if (_e395 < 3f) {
                                            {
                                                row_idx = 1i;
                                                let _e401 = t_led;
                                                beat = (1f + (0.3f * exp((-(fract(((_e401 - 1.5f) / 1.5f))) * 4f))));
                                            }
                                        } else {
                                            let _e413 = t_led;
                                            if (_e413 < 4f) {
                                                {
                                                    row_idx = 2i;
                                                    let _e419 = t_led;
                                                    beat = (1.05f + (0.38f * exp((-(fract(_e419)) * 4.5f))));
                                                }
                                            } else {
                                                let _e427 = t_led;
                                                if (_e427 < 5f) {
                                                    {
                                                        row_idx = 3i;
                                                        let _e433 = t_led;
                                                        beat = (1.1f + (0.42f * exp((-(fract(_e433)) * 4.5f))));
                                                    }
                                                } else {
                                                    let _e441 = t_led;
                                                    if (_e441 < 6f) {
                                                        {
                                                            row_idx = 4i;
                                                            let _e447 = t_led;
                                                            beat = (1.15f + (0.48f * exp((-(fract(_e447)) * 4.5f))));
                                                        }
                                                    } else {
                                                        let _e455 = t_led;
                                                        if (_e455 < 10.5f) {
                                                            {
                                                                let _e459 = t_led;
                                                                row_idx = (5i + i32(floor((fract((_e459 * 2.5f)) * 2f))));
                                                                let _e470 = t_led;
                                                                beat = (1.25f + (0.3f * sin((_e470 * 15.707963f))));
                                                            }
                                                        } else {
                                                            {
                                                                row_idx = 7i;
                                                                let _e479 = t_led;
                                                                beat = (0.95f + (0.08f * sin((_e479 * 2.2f))));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e485 = v_uv0_1;
                                    let _e487 = v_uv0_1;
                                    let _e489 = row_idx;
                                    anim_uv = vec2<f32>(_e485.x, fract((_e487.y + (f32(_e489) * 0.125f))));
                                    let _e497 = beat;
                                    emissive_boost = (1.55f * _e497);
                                }
                            } else {
                                {
                                    let _e499 = t_led;
                                    let _e502 = floor((_e499 * 0.75f));
                                    frame_idx = i32((_e502 - (floor((_e502 / 16f)) * 16f)));
                                    let _e510 = frame_idx;
                                    col_i = (_e510 % 8i);
                                    let _e514 = frame_idx;
                                    row_i = (_e514 / 8i);
                                    let _e518 = v_uv0_1;
                                    let _e520 = col_i;
                                    let _e526 = v_uv0_1;
                                    let _e528 = row_i;
                                    anim_uv = vec2<f32>(fract((_e518.x + (f32(_e520) * 0.125f))), fract((_e526.y + (f32(_e528) * 0.5f))));
                                    emissive_boost = 1.3f;
                                }
                            }
                            let _e536 = anim_uv;
                            let _e537 = textureSample(albedo_tex, albedo_smp, _e536);
                            led_rgb = _e537.xyz;
                            let _e540 = flags;
                            if ((_e540 & kFlagVertexBlend) != 0u) {
                                {
                                    let _e544 = v_uv0_1;
                                    let _e545 = mask_rep;
                                    let _e547 = textureSample(layer_b_tex, layer_b_smp, (_e544 * _e545));
                                    mask_rgb = _e547.xyz;
                                    let _e550 = mask_rgb;
                                    mask_luma = clamp(dot(_e550, vec3(0.3333f)), 0f, 1f);
                                    let _e558 = led_rgb;
                                    let _e561 = mask_luma;
                                    led_rgb = (_e558 * mix(0.62f, 1.18f, _e561));
                                }
                            }
                            let _e564 = led_rgb;
                            let _e565 = emissive_boost;
                            let _e567 = draw;
                            led_col = ((_e564 * _e565) * _e567.up.w);
                            let _e572 = led_col;
                            let _e573 = v_position_1;
                            let _e574 = up_led;
                            let _e575 = sun_led;
                            let _e576 = apply_haze(_e572, _e573, _e574, _e575);
                            led_col = _e576;
                            let _e577 = led_col;
                            let _e578 = out_rgb(_e577);
                            if kLinearOut {
                                local_21 = 0f;
                            } else {
                                local_21 = 1f;
                            }
                            let _e582 = local_21;
                            out_color = vec4<f32>(_e578.x, _e578.y, _e578.z, _e582);
                            return;
                        }
                    } else {
                        let _e587 = draw;
                        if (_e587.params.w > 1.5f) {
                            {
                                let _e592 = v_colour_1;
                                t_lo = clamp(((_e592.x - 0.17255f) / 0.58039f), 0f, 1f);
                                let _e606 = t_lo;
                                g_expected = (0.57647f + (0.06667f * _e606));
                                let _e610 = g_expected;
                                let _e611 = v_colour_1;
                                t_hi = clamp(((_e610 - _e611.y) / 0.4902f), 0f, 1f);
                                let _e623 = t_lo;
                                let _e624 = t_hi;
                                u_heat = (0.5f * (_e623 + _e624));
                                let _e648 = srgb_green;
                                let _e649 = srgb_yellow;
                                let _e652 = u_heat;
                                srgb_col = mix(_e648, _e649, vec3(smoothstep(0f, 0.48f, _e652)));
                                let _e657 = srgb_col;
                                let _e658 = srgb_orange;
                                let _e661 = u_heat;
                                srgb_col = mix(_e657, _e658, vec3(smoothstep(0.46f, 0.76f, _e661)));
                                let _e665 = srgb_col;
                                let _e666 = srgb_red;
                                let _e669 = u_heat;
                                srgb_col = mix(_e665, _e666, vec3(smoothstep(0.72f, 1f, _e669)));
                                let _e677 = v_uv0_1;
                                au = abs(_e677.x);
                                let _e681 = v_uv0_1;
                                let _e683 = au;
                                let _e684 = kChevronSweep;
                                chev_s = (_e681.y + (_e683 * _e684));
                                let _e688 = chev_s;
                                let _e689 = kChevronPitch;
                                cell_u = (_e688 / _e689);
                                let _e692 = cell_u;
                                phase = f32(fract(_e692));
                                let _e696 = cell_u;
                                let _e697 = fwidth(_e696);
                                aa_s = max(_e697, 0.012f);
                                let _e701 = v_uv0_1;
                                let _e703 = fwidth(_e701.x);
                                aa_u = f32(max(_e703, 0.014f));
                                let _e710 = aa_u;
                                let _e713 = aa_u;
                                let _e715 = au;
                                lat_ribbon = (1f - smoothstep((0.6f - _e710), (0.96f + _e713), _e715));
                                let _e722 = au;
                                spine_soft = (1f - smoothstep(0f, 0.72f, _e722));
                                let _e727 = aa_u;
                                let _e730 = au;
                                let _e735 = aa_u;
                                let _e737 = au;
                                edge_frame = (smoothstep((0.76f - _e727), 0.88f, _e730) * (1f - smoothstep(0.9f, (0.98f + _e735), _e737)));
                                let _e742 = au;
                                wing_taper = (_e742 * 0.055f);
                                let _e747 = wing_taper;
                                let _e749 = aa_s;
                                let _e754 = wing_taper;
                                let _e756 = aa_s;
                                let _e760 = phase;
                                back_edge = smoothstep(((0.46f + _e747) - (_e749 * 0.85f)), ((0.51f + _e754) + (_e756 * 0.85f)), _e760);
                                let _e765 = aa_s;
                                let _e770 = aa_s;
                                let _e774 = phase;
                                front_edge = (1f - smoothstep((0.84f - (_e765 * 0.85f)), (0.89f + (_e770 * 0.85f)), _e774));
                                let _e778 = back_edge;
                                let _e779 = front_edge;
                                chev_raw = (_e778 * _e779);
                                let _e784 = aa_s;
                                far_filter = smoothstep(0.18f, 0.48f, _e784);
                                let _e787 = chev_raw;
                                let _e789 = far_filter;
                                chev_mask = mix(_e787, 0.38f, _e789);
                                let _e794 = aa_u;
                                let _e797 = aa_u;
                                let _e799 = au;
                                chev_lat = (1f - smoothstep((0.74f - _e794), (0.94f + _e797), _e799));
                                let _e803 = chev_mask;
                                let _e804 = chev_lat;
                                chev = (_e803 * _e804);
                                let _e809 = phase;
                                let _e811 = front_edge;
                                let _e814 = far_filter;
                                let _e817 = chev_lat;
                                lead_rim = (((smoothstep(0.68f, 0.85f, _e809) * _e811) * (1f - _e814)) * _e817);
                                let _e820 = lead_rim;
                                let _e823 = chev;
                                let _e827 = spine_soft;
                                highlight = clamp((((_e820 * 0.42f) + (_e823 * 0.18f)) + (_e827 * 0.1f)), 0f, 0.55f);
                                let _e835 = srgb_col;
                                let _e836 = srgb_col;
                                let _e845 = highlight;
                                srgb_lit = mix(_e835, min((_e836 + vec3<f32>(0.18f, 0.18f, 0.16f)), vec3(1f)), vec3(_e845));
                                let _e849 = srgb_lit;
                                let _e852 = edge_frame;
                                srgb_lit = (_e849 * (1f - (0.35f * _e852)));
                                let _e856 = srgb_lit;
                                lin_col = pow(max(_e856, vec3(0f)), vec3(2.2f));
                                let _e864 = frame;
                                night_k = clamp(_e864.sky_color.w, 0f, 1f);
                                let _e873 = night_k;
                                tod_gain = mix(2.15f, 0.92f, _e873);
                                let _e880 = u_heat;
                                brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e880));
                                let _e884 = lat_ribbon;
                                let _e887 = spine_soft;
                                let _e891 = edge_frame;
                                ribbon_a = ((_e884 * (0.34f + (0.12f * _e887))) + (_e891 * 0.22f));
                                let _e896 = chev;
                                chev_a = (_e896 * 0.56f);
                                let _e900 = ribbon_a;
                                let _e901 = chev_a;
                                let _e903 = brake_presence;
                                shape_a = clamp(((_e900 + _e901) * _e903), 0f, 0.9f);
                                let _e909 = shape_a;
                                let _e910 = v_colour_1;
                                a_3 = (_e909 * _e910.w);
                                let _e914 = a_3;
                                if (_e914 > 0.004f) {
                                    let _e917 = lin_col;
                                    let _e918 = draw;
                                    let _e922 = tod_gain;
                                    let _e924 = out_rgb(((_e917 * _e918.up.w) * _e922));
                                    local_22 = _e924;
                                } else {
                                    local_22 = vec3(0f);
                                }
                                let _e928 = local_22;
                                encoded = _e928;
                                let _e930 = encoded;
                                let _e931 = a_3;
                                let _e932 = (_e930 * _e931);
                                let _e933 = a_3;
                                out_color = vec4<f32>(_e932.x, _e932.y, _e932.z, _e933);
                                return;
                            }
                        } else {
                            {
                                let _e938 = v_colour_1;
                                c_11 = pow(_e938.xyz, vec3(2.2f));
                                let _e944 = c_11;
                                let _e945 = draw;
                                let _e949 = out_rgb((_e944 * _e945.up.w));
                                encoded_1 = _e949;
                                let _e951 = v_colour_1;
                                a_4 = _e951.w;
                                let _e954 = encoded_1;
                                let _e955 = a_4;
                                let _e956 = (_e954 * _e955);
                                let _e957 = a_4;
                                out_color = vec4<f32>(_e956.x, _e956.y, _e956.z, _e957);
                                return;
                            }
                        }
                    }
                }
            } else {
                {
                    let _e962 = draw;
                    up_10 = normalize(_e962.up.xyz);
                    let _e967 = draw;
                    sun_8 = normalize(_e967.sun.xyz);
                    let _e972 = frame;
                    let _e975 = v_position_1;
                    to_eye = (_e972.eye.xyz - _e975);
                    let _e978 = to_eye;
                    eye_dist = length(_e978);
                    let _e981 = to_eye;
                    let _e982 = eye_dist;
                    view = vec3<f32>((_e981 / vec3(max(_e982, 0.0001f))));
                    let _e990 = v_normal_1;
                    let _e991 = v_normal_1;
                    if (dot(_e990, _e991) > 0.00000001f) {
                        {
                            let _e995 = v_normal_1;
                            n_geom = normalize(_e995);
                        }
                    } else {
                        {
                            let _e997 = dp1_quad;
                            let _e998 = dp2_quad;
                            fn_ = cross(_e997, _e998);
                            let _e1001 = fn_;
                            let _e1002 = fn_;
                            if (dot(_e1001, _e1002) > 0.0000000001f) {
                                let _e1006 = fn_;
                                local_23 = vec3<f32>(normalize(_e1006));
                            } else {
                                let _e1009 = up_10;
                                local_23 = _e1009;
                            }
                            let _e1011 = local_23;
                            n_geom = _e1011;
                        }
                    }
                    let _e1012 = blend_2;
                    let _e1014 = flags;
                    let _e1019 = flags;
                    let _e1024 = n_geom;
                    let _e1025 = view;
                    if ((((_e1012 == kCoverage) || ((_e1014 & kFlagAnimFlag) != 0u)) && ((_e1019 & kFlagBillboard) == 0u)) && (dot(_e1024, _e1025) < 0f)) {
                        {
                            let _e1030 = n_geom;
                            n_geom = -(_e1030);
                        }
                    }
                    let _e1032 = frame;
                    if (_e1032.sun_color.w >= 0f) {
                        let _e1037 = frame;
                        local_24 = _e1037.sun_color.xyz;
                    } else {
                        local_24 = kSunColour;
                    }
                    let _e1041 = local_24;
                    sun_col = _e1041;
                    let _e1043 = frame;
                    if (_e1043.sun_color.w >= 0f) {
                        let _e1048 = frame;
                        local_25 = _e1048.sky_color.xyz;
                    } else {
                        local_25 = kSkyColour;
                    }
                    let _e1052 = local_25;
                    sky_col = _e1052;
                    let _e1054 = frame;
                    if (_e1054.sun_color.w >= 0f) {
                        let _e1059 = frame;
                        local_26 = _e1059.ground_color.xyz;
                    } else {
                        local_26 = kGroundColour;
                    }
                    let _e1063 = local_26;
                    gnd_col = _e1063;
                    let _e1065 = frame;
                    if (_e1065.sun_color.w >= 0f) {
                        let _e1070 = frame;
                        local_27 = clamp(_e1070.sun_color.w, 0f, 1f);
                    } else {
                        let _e1076 = frame;
                        local_27 = clamp(_e1076.shadow.z, 0f, 1f);
                    }
                    let _e1083 = local_27;
                    shadow_scale = _e1083;
                    let _e1087 = flags;
                    if ((kWorldPassMode == 3i) && ((_e1087 & kFlagWater) != 0u)) {
                        {
                            let _e1092 = frame;
                            t_sec = _e1092.env_basis_x.w;
                            let _e1096 = v_uv2_1;
                            wp = _e1096;
                            let _e1098 = frame;
                            t_x = normalize(_e1098.env_basis_x.xyz);
                            let _e1103 = frame;
                            t_z = normalize(_e1103.env_basis_z.xyz);
                            let _e1108 = t_x;
                            let _e1109 = n_geom;
                            let _e1110 = t_x;
                            let _e1111 = n_geom;
                            t_proj = (_e1108 - (_e1109 * dot(_e1110, _e1111)));
                            let _e1116 = t_proj;
                            let _e1117 = t_proj;
                            if (dot(_e1116, _e1117) > 0.0001f) {
                                let _e1121 = t_proj;
                                local_28 = normalize(_e1121);
                            } else {
                                let _e1123 = t_z;
                                local_28 = _e1123;
                            }
                            let _e1125 = local_28;
                            t_hat = _e1125;
                            let _e1127 = n_geom;
                            let _e1128 = t_hat;
                            b_hat = normalize(cross(_e1127, _e1128));
                            let _e1132 = uv0_dx_quad;
                            let _e1134 = uv0_dy_quad;
                            has_authored_flow_uv = ((length(_e1132) + length(_e1134)) > 0.00001f);
                            let _e1140 = n_geom;
                            nw = _e1140;
                            let _e1142 = flags;
                            if ((_e1142 & kFlagNormalMap) != 0u) {
                                {
                                    let _e1148 = has_authored_flow_uv;
                                    if _e1148 {
                                        {
                                            let _e1149 = v_uv0_1;
                                            let _e1152 = t_sec;
                                            wuv_a = ((_e1149 * 50f) + (_e1152 * vec2<f32>(0.1f, 0.01f)));
                                            let _e1158 = v_uv0_1;
                                            let _e1161 = t_sec;
                                            wuv_b = ((_e1158 * 30f) + (_e1161 * vec2<f32>(0.1f, 0.015f)));
                                        }
                                    } else {
                                        {
                                            let _e1167 = wp;
                                            let _e1170 = t_sec;
                                            wuv_a = ((_e1167 * 0.145f) + (_e1170 * vec2<f32>(0.1f, 0.01f)));
                                            let _e1176 = wp;
                                            let _e1179 = t_sec;
                                            wuv_b = ((_e1176 * 0.09f) + (_e1179 * vec2<f32>(0.1f, 0.015f)));
                                        }
                                    }
                                    let _e1185 = wuv_a;
                                    let _e1186 = textureSample(normal_map_tex, normal_map_smp, _e1185);
                                    na = _e1186.xy;
                                    let _e1189 = flags;
                                    if ((_e1189 & kFlagWaterNormalB) != 0u) {
                                        let _e1193 = wuv_b;
                                        let _e1194 = textureSample(layer_b_tex, layer_b_smp, _e1193);
                                        local_29 = _e1194.xy;
                                    } else {
                                        let _e1196 = wuv_b;
                                        let _e1197 = textureSample(normal_map_tex, normal_map_smp, _e1196);
                                        local_29 = _e1197.xy;
                                    }
                                    let _e1200 = local_29;
                                    nb = _e1200;
                                    let _e1202 = nb;
                                    let _e1203 = na;
                                    let _e1204 = water_overlay(_e1202, _e1203);
                                    nm = _e1204;
                                    let _e1207 = nm;
                                    t_xy = ((2f * _e1207) - vec2(1f));
                                    let _e1214 = t_xy;
                                    let _e1215 = t_xy;
                                    t_zn = sqrt(max((1f - dot(_e1214, _e1215)), 0f));
                                    let _e1222 = t_hat;
                                    let _e1224 = t_xy;
                                    let _e1227 = b_hat;
                                    let _e1228 = t_xy;
                                    let _e1232 = n_geom;
                                    let _e1233 = t_zn;
                                    n_ts = normalize((((-(_e1222) * _e1224.x) + (_e1227 * _e1228.y)) + (_e1232 * _e1233)));
                                    let _e1238 = n_geom;
                                    let _e1239 = n_ts;
                                    nw = normalize(mix(_e1238, _e1239, vec3(0.1f)));
                                }
                            } else {
                                {
                                    let _e1244 = wp;
                                    let _e1249 = t_sec;
                                    s0_ = (dot(_e1244, vec2<f32>(0.82f, 0.28f)) - (_e1249 * 1.25f));
                                    let _e1254 = wp;
                                    let _e1260 = t_sec;
                                    s1_ = (dot(_e1254, vec2<f32>(-0.44f, 1.18f)) - (_e1260 * 1.65f));
                                    let _e1266 = s0_;
                                    let _e1272 = s1_;
                                    let _e1279 = s0_;
                                    let _e1285 = s1_;
                                    grad = vec2<f32>((((0.82f * cos(_e1266)) * 0.08f) - ((0.44f * cos(_e1272)) * 0.06f)), (((0.28f * cos(_e1279)) * 0.08f) + ((1.18f * cos(_e1285)) * 0.06f)));
                                    let _e1293 = n_geom;
                                    let _e1294 = t_hat;
                                    let _e1295 = grad;
                                    let _e1298 = b_hat;
                                    let _e1299 = grad;
                                    nw = normalize((_e1293 + ((_e1294 * _e1295.x) + (_e1298 * _e1299.y))));
                                }
                            }
                            let _e1307 = view;
                            let _e1308 = nw;
                            fresnel = clamp((0.6f * (1f - abs(dot(_e1307, _e1308)))), 0f, 1f);
                            let _e1317 = view;
                            let _e1319 = nw;
                            r_dir = reflect(-(_e1317), _e1319);
                            let _e1322 = r_dir;
                            let _e1323 = up_10;
                            r_up = dot(_e1322, _e1323);
                            let _e1326 = r_up;
                            if (_e1326 < 0.02f) {
                                {
                                    let _e1329 = r_dir;
                                    let _e1330 = up_10;
                                    let _e1332 = r_up;
                                    r_dir = normalize((_e1329 + (_e1330 * (0.02f - _e1332))));
                                }
                            }
                            let _e1337 = frame;
                            if (_e1337.shadow_far_bias.z > 0.5f) {
                                let _e1342 = r_dir;
                                let _e1343 = render_to_game_dir(_e1342);
                                let _e1345 = textureSampleLevel(environment_tex, environment_smp, _e1343, 0.25f);
                                let _e1348 = sanitize_hdr(_e1345.xyz, 32f);
                                local_30 = _e1348;
                            } else {
                                let _e1349 = r_dir;
                                let _e1350 = up_10;
                                let _e1351 = sun_8;
                                let _e1352 = sky_colour(_e1349, _e1350, _e1351);
                                let _e1354 = sanitize_hdr(_e1352, 32f);
                                local_30 = _e1354;
                            }
                            let _e1356 = local_30;
                            refl = _e1356;
                            let _e1359 = sky_col;
                            let _e1362 = gnd_col;
                            amb_w = ((0.7f * _e1359) + (0.3f * _e1362));
                            let _e1366 = amb_w;
                            let _e1367 = sun_col;
                            e_lit = clamp((_e1366 + _e1367), vec3(0f), vec3(1f));
                            let _e1383 = fresnel;
                            c_body = mix(vec3<f32>(0.00121f, 0.00121f, 0.00182f), vec3<f32>(0.04971f, 0.05448f, 0.0648f), vec3(_e1383));
                            let _e1387 = e_lit;
                            let _e1388 = c_body;
                            let _e1389 = refl;
                            let _e1390 = fresnel;
                            c_base = (_e1387 * (_e1388 + ((_e1389 * _e1390) * 0.9f)));
                            let _e1400 = up_10;
                            let _e1401 = sun_8;
                            sun_above = smoothstep(-0.04f, 0.14f, dot(_e1400, _e1401));
                            let _e1405 = view;
                            let _e1406 = sun_8;
                            let _e1407 = safe_half_vec(_e1405, _e1406);
                            h_w = _e1407;
                            let _e1409 = nw;
                            let _e1410 = h_w;
                            nh_2 = clamp(dot(_e1409, _e1410), 0f, 1f);
                            let _e1416 = shadow_scale;
                            if (_e1416 > 0.001f) {
                                let _e1420 = v_position_1;
                                let _e1421 = n_geom;
                                let _e1422 = sun_shadow_pcf(_e1420, _e1421);
                                let _e1423 = shadow_scale;
                                local_31 = mix(1f, _e1422, _e1423);
                            } else {
                                local_31 = 1f;
                            }
                            let _e1427 = local_31;
                            shade_w = _e1427;
                            let _e1429 = sun_col;
                            let _e1430 = nh_2;
                            let _e1432 = safe_spec_pow_hp(_e1430, 1300f);
                            let _e1436 = fresnel;
                            let _e1441 = shade_w;
                            let _e1443 = sun_above;
                            spec_col = ((((_e1429 * f32(_e1432)) * ((0.2f * _e1436) * 8f)) * _e1441) * _e1443);
                            let _e1446 = c_base;
                            let _e1447 = spec_col;
                            w_col = (_e1446 + _e1447);
                            if kMobileFast {
                                local_32 = 6i;
                            } else {
                                local_32 = 24i;
                            }
                            let _e1453 = local_32;
                            hl_cap_w = _e1453;
                            let _e1455 = headlights;
                            let _e1461 = hl_cap_w;
                            hl_count_w = min(i32((_e1455.count_night.x + 0.5f)), _e1461);
                            let _e1464 = headlights;
                            hl_night_w = _e1464.count_night.y;
                            let _e1469 = hl_count_w;
                            let _e1473 = hl_night_w;
                            if ((!(kEnvProbe) && (_e1469 > 0i)) && (_e1473 > 0.004f)) {
                                {
                                    loop {
                                        let _e1482 = i_4;
                                        let _e1483 = hl_count_w;
                                        if !((_e1482 < _e1483)) {
                                            break;
                                        }
                                        {
                                            let _e1489 = i_4;
                                            let _e1492 = headlights.beams[_e1489];
                                            origin = _e1492.origin_range.xyz;
                                            let _e1496 = i_4;
                                            let _e1499 = headlights.beams[_e1496];
                                            range = _e1499.origin_range.w;
                                            let _e1503 = v_position_1;
                                            let _e1504 = origin;
                                            to_p = (_e1503 - _e1504);
                                            let _e1507 = to_p;
                                            let _e1508 = to_p;
                                            d2_ = dot(_e1507, _e1508);
                                            let _e1511 = d2_;
                                            let _e1512 = range;
                                            let _e1513 = range;
                                            let _e1516 = d2_;
                                            if ((_e1511 >= (_e1512 * _e1513)) || (_e1516 < 0.04f)) {
                                                continue;
                                            }
                                            let _e1520 = i_4;
                                            let _e1523 = headlights.beams[_e1520];
                                            bdir = _e1523.dir_power.xyz;
                                            let _e1527 = to_p;
                                            let _e1528 = bdir;
                                            if (dot(_e1527, _e1528) <= 0.15f) {
                                                continue;
                                            }
                                            let _e1532 = i_4;
                                            let _e1535 = headlights.beams[_e1532];
                                            let _e1537 = v_position_1;
                                            c_12 = (_e1535.proj * vec4<f32>(_e1537.x, _e1537.y, _e1537.z, 1f));
                                            let _e1545 = c_12;
                                            if (_e1545.w <= 0.05f) {
                                                continue;
                                            }
                                            let _e1549 = c_12;
                                            let _e1551 = c_12;
                                            buv = (((_e1549.xy / vec2(_e1551.w)) * 0.5f) + vec2(0.5f));
                                            let _e1561 = buv;
                                            let _e1565 = buv;
                                            let _e1570 = buv;
                                            let _e1575 = buv;
                                            if ((((_e1561.x <= 0f) || (_e1565.x >= 1f)) || (_e1570.y <= 0f)) || (_e1575.y >= 1f)) {
                                                continue;
                                            }
                                            let _e1580 = buv;
                                            let _e1581 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e1580);
                                            ck = _e1581;
                                            let _e1583 = ck;
                                            let _e1585 = ck;
                                            let _e1588 = ck;
                                            let _e1591 = ck;
                                            pattern = (max(max(_e1583.x, _e1585.y), _e1588.z) * max(_e1591.w, 0.25f));
                                            let _e1597 = d2_;
                                            dist = sqrt(_e1597);
                                            let _e1601 = dist;
                                            let _e1602 = range;
                                            att = pow(clamp((1f - (_e1601 / _e1602)), 0f, 1f), 1.35f);
                                            let _e1613 = buv;
                                            let _e1619 = buv;
                                            let _e1626 = buv;
                                            let _e1633 = buv;
                                            edge = (((smoothstep(0f, 0.08f, _e1613.x) * (1f - smoothstep(0.92f, 1f, _e1619.x))) * smoothstep(0f, 0.08f, _e1626.y)) * (1f - smoothstep(0.92f, 1f, _e1633.y)));
                                            let _e1639 = to_p;
                                            let _e1641 = dist;
                                            l_w = vec3<f32>((-(_e1639) / vec3(_e1641)));
                                            let _e1646 = nw;
                                            let _e1647 = l_w;
                                            nl_hl = max(dot(_e1646, _e1647), 0f);
                                            let _e1655 = n_geom;
                                            let _e1656 = l_w;
                                            let _e1661 = nl_hl;
                                            facing = (smoothstep(-0.05f, 0.02f, dot(_e1655, _e1656)) * mix(0.28f, 1f, _e1661));
                                            let _e1665 = view;
                                            let _e1666 = l_w;
                                            let _e1667 = safe_half_vec(_e1665, _e1666);
                                            h_hl = _e1667;
                                            let _e1669 = nw;
                                            let _e1670 = h_hl;
                                            let _e1673 = safe_spec_pow(dot(_e1669, _e1670), 48f);
                                            spec_hl = (f32(_e1673) * 0.65f);
                                            let _e1678 = i_4;
                                            let _e1681 = headlights.beams[_e1678];
                                            let _e1684 = pattern;
                                            let _e1685 = att;
                                            let _e1687 = edge;
                                            let _e1689 = i_4;
                                            let _e1692 = headlights.beams[_e1689];
                                            beam_c = (_e1681.color.xyz * (((_e1684 * _e1685) * _e1687) * _e1692.dir_power.w));
                                            let _e1698 = hl_w_sum;
                                            let _e1699 = beam_c;
                                            let _e1704 = facing;
                                            let _e1706 = spec_hl;
                                            let _e1710 = fresnel;
                                            hl_w_sum = (_e1698 + (_e1699 * ((vec3<f32>(0.08f, 0.14f, 0.15f) * _e1704) + (vec3(_e1706) * (0.35f + (0.65f * _e1710))))));
                                        }
                                        continuing {
                                            let _e1486 = i_4;
                                            i_4 = (_e1486 + 1i);
                                        }
                                    }
                                    let _e1717 = w_col;
                                    let _e1718 = hl_w_sum;
                                    let _e1719 = hl_night_w;
                                    w_col = (_e1717 + (_e1718 * _e1719));
                                }
                            }
                            let _e1722 = w_col;
                            let _e1723 = draw;
                            w_col = (_e1722 * _e1723.up.w);
                            let _e1727 = w_col;
                            let _e1728 = v_position_1;
                            let _e1729 = up_10;
                            let _e1730 = sun_8;
                            let _e1731 = apply_haze(_e1727, _e1728, _e1729, _e1730);
                            w_col = _e1731;
                            let _e1732 = w_col;
                            let _e1733 = out_rgb(_e1732);
                            w_enc = _e1733;
                            let _e1735 = has_authored_flow_uv;
                            let _e1737 = v_colour_1;
                            let _e1742 = v_colour_1;
                            let _e1747 = v_colour_1;
                            let _e1752 = v_colour_1;
                            is_fallback_water = ((((!(_e1735) && (_e1737.x > 0.995f)) && (_e1742.y > 0.995f)) && (_e1747.z > 0.995f)) && (_e1752.w > 0.995f));
                            let _e1758 = is_fallback_water;
                            if _e1758 {
                                local_33 = 0.72f;
                            } else {
                                let _e1760 = v_colour_1;
                                local_33 = clamp(_e1760.y, 0f, 1f);
                            }
                            let _e1766 = local_33;
                            base_opac = _e1766;
                            let _e1768 = base_opac;
                            let _e1770 = fresnel;
                            wa = clamp(mix(_e1768, 1f, _e1770), 0f, 1f);
                            let _e1776 = blend_2;
                            let _e1778 = wa;
                            if ((_e1776 == kAlpha) && (_e1778 < 0.004f)) {
                                discard;
                            }
                            let _e1782 = blend_2;
                            if (_e1782 == kAlpha) {
                                let _e1784 = w_enc;
                                let _e1785 = wa;
                                let _e1786 = (_e1784 * _e1785);
                                let _e1787 = wa;
                                local_34 = vec4<f32>(_e1786.x, _e1786.y, _e1786.z, _e1787);
                            } else {
                                let _e1792 = w_enc;
                                local_34 = vec4<f32>(_e1792.x, _e1792.y, _e1792.z, 1f);
                            }
                            let _e1799 = local_34;
                            out_color = _e1799;
                            return;
                        }
                    } else {
                        {
                            let _e1817 = v_uv0_1;
                            let _e1818 = draw;
                            uv_b_saved = (_e1817 * _e1818.tint.zw);
                            let _e1834 = flags;
                            if ((_e1834 & kFlagTextured) != 0u) {
                                {
                                    let _e1845 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e1845.shadow_bias.z > 0.5f));
                                    let _e1852 = hex_global;
                                    let _e1853 = flags;
                                    let _e1861 = flags;
                                    if ((_e1852 && ((_e1853 & 12u) != 0u)) && ((_e1861 & 1048608u) == 0u)) {
                                        {
                                            let _e1871 = n_geom;
                                            let _e1872 = up_10;
                                            ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e1871, _e1872)));
                                            let _e1880 = eye_dist;
                                            dist_w = (1f - smoothstep(180f, 220f, f32(_e1880)));
                                            let _e1885 = ny_w;
                                            let _e1886 = dist_w;
                                            hex_blend = (_e1885 * _e1886);
                                        }
                                    }
                                    let _e1888 = hex_blend;
                                    use_hex = (_e1888 > 0.001f);
                                    let _e1891 = v_uv0_1;
                                    let _e1892 = draw;
                                    uv_a = (_e1891 * _e1892.tint.xy);
                                    let _e1897 = hex_global;
                                    if _e1897 {
                                        {
                                            let _e1898 = uv0_dx_quad;
                                            let _e1899 = draw;
                                            uv_a_dx = (_e1898 * _e1899.tint.xy);
                                            let _e1904 = uv0_dy_quad;
                                            let _e1905 = draw;
                                            uv_a_dy = (_e1904 * _e1905.tint.xy);
                                            let _e1910 = use_hex;
                                            if _e1910 {
                                                {
                                                    loop {
                                                        {
                                                            let _e1912 = uv_a;
                                                            let _e1915 = hex_tile_setup(_e1912, (&_bw));
                                                            hex_a = _e1915;
                                                            let _e1916 = hex_a;
                                                            let _e1918 = hex_a;
                                                            let _e1920 = uv_a_dx;
                                                            let _e1921 = hex_rot_v(_e1918.cs1_, _e1920);
                                                            let _e1922 = hex_a;
                                                            let _e1924 = uv_a_dy;
                                                            let _e1925 = hex_rot_v(_e1922.cs1_, _e1924);
                                                            let _e1926 = textureSampleGrad(albedo_tex, albedo_smp, _e1916.uv1_, _e1921, _e1925);
                                                            _c1_ = _e1926;
                                                            let _e1928 = hex_a;
                                                            let _e1930 = hex_a;
                                                            let _e1932 = uv_a_dx;
                                                            let _e1933 = hex_rot_v(_e1930.cs2_, _e1932);
                                                            let _e1934 = hex_a;
                                                            let _e1936 = uv_a_dy;
                                                            let _e1937 = hex_rot_v(_e1934.cs2_, _e1936);
                                                            let _e1938 = textureSampleGrad(albedo_tex, albedo_smp, _e1928.uv2_, _e1933, _e1937);
                                                            _c2_ = _e1938;
                                                            let _e1940 = hex_a;
                                                            let _e1942 = hex_a;
                                                            let _e1944 = uv_a_dx;
                                                            let _e1945 = hex_rot_v(_e1942.cs3_, _e1944);
                                                            let _e1946 = hex_a;
                                                            let _e1948 = uv_a_dy;
                                                            let _e1949 = hex_rot_v(_e1946.cs3_, _e1948);
                                                            let _e1950 = textureSampleGrad(albedo_tex, albedo_smp, _e1940.uv3_, _e1945, _e1949);
                                                            _c3_ = _e1950;
                                                            let _e1952 = _c1_;
                                                            let _e1953 = _c2_;
                                                            let _e1954 = _c3_;
                                                            let _e1955 = _bw;
                                                            let _e1956 = hex_tile_weights(_e1952, _e1953, _e1954, _e1955);
                                                            hex_w_a = _e1956;
                                                            let _e1957 = _c1_;
                                                            let _e1958 = hex_w_a;
                                                            let _e1961 = _c2_;
                                                            let _e1962 = hex_w_a;
                                                            let _e1966 = _c3_;
                                                            let _e1967 = hex_w_a;
                                                            t = (((_e1957 * _e1958.x) + (_e1961 * _e1962.y)) + (_e1966 * _e1967.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e1973 = hex_blend;
                                                    if (_e1973 < 0.999f) {
                                                        {
                                                            let _e1976 = uv_a;
                                                            let _e1977 = uv_a_dx;
                                                            let _e1978 = uv_a_dy;
                                                            let _e1979 = textureSampleGrad(albedo_tex, albedo_smp, _e1976, _e1977, _e1978);
                                                            let _e1980 = t;
                                                            let _e1981 = hex_blend;
                                                            t = mix(_e1979, _e1980, vec4(_e1981));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e1984 = uv_a;
                                                    let _e1985 = uv_a_dx;
                                                    let _e1986 = uv_a_dy;
                                                    let _e1987 = textureSampleGrad(albedo_tex, albedo_smp, _e1984, _e1985, _e1986);
                                                    t = _e1987;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e1988 = uv_a;
                                            let _e1989 = textureSample(albedo_tex, albedo_smp, _e1988);
                                            t = _e1989;
                                        }
                                    }
                                    let _e1992 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e1992 & 12u) != 0u)) {
                                        {
                                            let _e2000 = v_uv0_1;
                                            let _e2001 = draw;
                                            uv_b = (_e2000 * _e2001.tint.zw);
                                            let _e2006 = uv_b;
                                            uv_b_saved = _e2006;
                                            let _e2008 = hex_global;
                                            if _e2008 {
                                                {
                                                    let _e2009 = uv0_dx_quad;
                                                    let _e2010 = draw;
                                                    uv_b_dx = (_e2009 * _e2010.tint.zw);
                                                    let _e2015 = uv0_dy_quad;
                                                    let _e2016 = draw;
                                                    uv_b_dy = (_e2015 * _e2016.tint.zw);
                                                    let _e2021 = use_hex;
                                                    if _e2021 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2023 = uv_b;
                                                                    let _e2026 = hex_tile_setup(_e2023, (&_bw_1));
                                                                    hex_b = _e2026;
                                                                    let _e2027 = hex_b;
                                                                    let _e2029 = hex_b;
                                                                    let _e2031 = uv_b_dx;
                                                                    let _e2032 = hex_rot_v(_e2029.cs1_, _e2031);
                                                                    let _e2033 = hex_b;
                                                                    let _e2035 = uv_b_dy;
                                                                    let _e2036 = hex_rot_v(_e2033.cs1_, _e2035);
                                                                    let _e2037 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2027.uv1_, _e2032, _e2036);
                                                                    _c1_1 = _e2037;
                                                                    let _e2039 = hex_b;
                                                                    let _e2041 = hex_b;
                                                                    let _e2043 = uv_b_dx;
                                                                    let _e2044 = hex_rot_v(_e2041.cs2_, _e2043);
                                                                    let _e2045 = hex_b;
                                                                    let _e2047 = uv_b_dy;
                                                                    let _e2048 = hex_rot_v(_e2045.cs2_, _e2047);
                                                                    let _e2049 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2039.uv2_, _e2044, _e2048);
                                                                    _c2_1 = _e2049;
                                                                    let _e2051 = hex_b;
                                                                    let _e2053 = hex_b;
                                                                    let _e2055 = uv_b_dx;
                                                                    let _e2056 = hex_rot_v(_e2053.cs3_, _e2055);
                                                                    let _e2057 = hex_b;
                                                                    let _e2059 = uv_b_dy;
                                                                    let _e2060 = hex_rot_v(_e2057.cs3_, _e2059);
                                                                    let _e2061 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2051.uv3_, _e2056, _e2060);
                                                                    _c3_1 = _e2061;
                                                                    let _e2063 = _c1_1;
                                                                    let _e2064 = _c2_1;
                                                                    let _e2065 = _c3_1;
                                                                    let _e2066 = _bw_1;
                                                                    let _e2067 = hex_tile_weights(_e2063, _e2064, _e2065, _e2066);
                                                                    hex_w_b = _e2067;
                                                                    let _e2068 = _c1_1;
                                                                    let _e2069 = hex_w_b;
                                                                    let _e2072 = _c2_1;
                                                                    let _e2073 = hex_w_b;
                                                                    let _e2077 = _c3_1;
                                                                    let _e2078 = hex_w_b;
                                                                    b_2 = (((_e2068 * _e2069.x) + (_e2072 * _e2073.y)) + (_e2077 * _e2078.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                            let _e2084 = hex_blend;
                                                            if (_e2084 < 0.999f) {
                                                                {
                                                                    let _e2087 = uv_b;
                                                                    let _e2088 = uv_b_dx;
                                                                    let _e2089 = uv_b_dy;
                                                                    let _e2090 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2087, _e2088, _e2089);
                                                                    let _e2091 = b_2;
                                                                    let _e2092 = hex_blend;
                                                                    b_2 = mix(_e2090, _e2091, vec4(_e2092));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2095 = uv_b;
                                                            let _e2096 = uv_b_dx;
                                                            let _e2097 = uv_b_dy;
                                                            let _e2098 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2095, _e2096, _e2097);
                                                            b_2 = _e2098;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2099 = uv_b;
                                                    let _e2100 = textureSample(layer_b_tex, layer_b_smp, _e2099);
                                                    b_2 = _e2100;
                                                }
                                            }
                                            let _e2101 = flags;
                                            if ((_e2101 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2105 = v_uv1_1;
                                                    let _e2106 = textureSample(splat_map_tex, splat_map_smp, _e2105);
                                                    sp = _e2106;
                                                    let _e2108 = sp;
                                                    layer_b_w = clamp(_e2108.x, 0f, 1f);
                                                    let _e2113 = t;
                                                    let _e2114 = b_2;
                                                    let _e2115 = layer_b_w;
                                                    t = mix(_e2113, _e2114, vec4(_e2115));
                                                    let _e2118 = flags;
                                                    if ((_e2118 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2122 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2122.params.w));
                                                            let _e2128 = tc;
                                                            if (abs(_e2128.x) < 0.0001f) {
                                                                let _e2134 = draw;
                                                                tc.x = _e2134.tint.z;
                                                            }
                                                            let _e2137 = tc;
                                                            if (abs(_e2137.y) < 0.0001f) {
                                                                let _e2143 = draw;
                                                                tc.y = _e2143.tint.w;
                                                            }
                                                            let _e2146 = v_uv0_1;
                                                            let _e2147 = tc;
                                                            uv_c = (_e2146 * _e2147);
                                                            let _e2151 = hex_global;
                                                            if _e2151 {
                                                                {
                                                                    let _e2152 = uv0_dx_quad;
                                                                    let _e2153 = tc;
                                                                    uv_c_dx = (_e2152 * _e2153);
                                                                    let _e2156 = uv0_dy_quad;
                                                                    let _e2157 = tc;
                                                                    uv_c_dy = (_e2156 * _e2157);
                                                                    let _e2160 = use_hex;
                                                                    if _e2160 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2164 = uv_c;
                                                                                            let _e2167 = hex_tile_setup(_e2164, (&_bw_2));
                                                                                            _hs = _e2167;
                                                                                            let _e2168 = _hs;
                                                                                            let _e2170 = _hs;
                                                                                            let _e2172 = uv_c_dx;
                                                                                            let _e2173 = hex_rot_v(_e2170.cs1_, _e2172);
                                                                                            let _e2174 = _hs;
                                                                                            let _e2176 = uv_c_dy;
                                                                                            let _e2177 = hex_rot_v(_e2174.cs1_, _e2176);
                                                                                            let _e2178 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2168.uv1_, _e2173, _e2177);
                                                                                            _c1_2 = _e2178;
                                                                                            let _e2180 = _hs;
                                                                                            let _e2182 = _hs;
                                                                                            let _e2184 = uv_c_dx;
                                                                                            let _e2185 = hex_rot_v(_e2182.cs2_, _e2184);
                                                                                            let _e2186 = _hs;
                                                                                            let _e2188 = uv_c_dy;
                                                                                            let _e2189 = hex_rot_v(_e2186.cs2_, _e2188);
                                                                                            let _e2190 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2180.uv2_, _e2185, _e2189);
                                                                                            _c2_2 = _e2190;
                                                                                            let _e2192 = _hs;
                                                                                            let _e2194 = _hs;
                                                                                            let _e2196 = uv_c_dx;
                                                                                            let _e2197 = hex_rot_v(_e2194.cs3_, _e2196);
                                                                                            let _e2198 = _hs;
                                                                                            let _e2200 = uv_c_dy;
                                                                                            let _e2201 = hex_rot_v(_e2198.cs3_, _e2200);
                                                                                            let _e2202 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2192.uv3_, _e2197, _e2201);
                                                                                            _c3_2 = _e2202;
                                                                                            let _e2204 = _c1_2;
                                                                                            let _e2205 = _c2_2;
                                                                                            let _e2206 = _c3_2;
                                                                                            let _e2207 = _bw_2;
                                                                                            let _e2208 = hex_tile_weights(_e2204, _e2205, _e2206, _e2207);
                                                                                            _hw = _e2208;
                                                                                            let _e2209 = _c1_2;
                                                                                            let _e2210 = _hw;
                                                                                            let _e2213 = _c2_2;
                                                                                            let _e2214 = _hw;
                                                                                            let _e2218 = _c3_2;
                                                                                            let _e2219 = _hw;
                                                                                            c_13 = (((_e2209 * _e2210.x) + (_e2213 * _e2214.y)) + (_e2218 * _e2219.z));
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
                                                                            let _e2227 = hex_blend;
                                                                            if (_e2227 < 0.999f) {
                                                                                {
                                                                                    let _e2230 = uv_c;
                                                                                    let _e2231 = uv_c_dx;
                                                                                    let _e2232 = uv_c_dy;
                                                                                    let _e2233 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2230, _e2231, _e2232);
                                                                                    let _e2234 = c_13;
                                                                                    let _e2235 = hex_blend;
                                                                                    c_13 = mix(_e2233, _e2234, vec4(_e2235));
                                                                                }
                                                                            }
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2238 = uv_c;
                                                                            let _e2239 = uv_c_dx;
                                                                            let _e2240 = uv_c_dy;
                                                                            let _e2241 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2238, _e2239, _e2240);
                                                                            c_13 = _e2241;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2242 = uv_c;
                                                                    let _e2243 = textureSample(layer_c_tex, layer_c_smp, _e2242);
                                                                    c_13 = _e2243;
                                                                }
                                                            }
                                                            let _e2244 = sp;
                                                            let _e2246 = c_13;
                                                            wc = clamp((_e2244.y * _e2246.w), 0f, 1f);
                                                            let _e2253 = wc;
                                                            layer_c_w = _e2253;
                                                            let _e2254 = t;
                                                            let _e2255 = c_13;
                                                            let _e2256 = wc;
                                                            t = mix(_e2254, _e2255, vec4(_e2256));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2263 = eye_dist;
                                                    let _e2268 = flags;
                                                    let _e2273 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2263 < 50f))) && ((_e2268 & kFlagRoad) != 0u)) && ((_e2273 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2278 = v_uv0_1;
                                                            let _e2281 = textureSample(splat_map_tex, splat_map_smp, (_e2278 * 0.5f));
                                                            road_noise_luma = dot(_e2281.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2288 = road_noise_luma;
                                                            noise_edge = ((_e2288 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2293 = v_colour_1;
                                                    raw_b = clamp(_e2293.x, 0f, 1f);
                                                    let _e2301 = raw_b;
                                                    let _e2306 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2301) * (1f - smoothstep(0.88f, 1f, _e2306)));
                                                    let _e2311 = raw_b;
                                                    let _e2312 = noise_edge;
                                                    let _e2313 = edge_mask_b;
                                                    layer_b_w = clamp((_e2311 + (_e2312 * _e2313)), 0f, 1f);
                                                    let _e2319 = t;
                                                    let _e2320 = b_2;
                                                    let _e2321 = layer_b_w;
                                                    t = mix(_e2319, _e2320, vec4(_e2321));
                                                    let _e2324 = flags;
                                                    let _e2328 = flags;
                                                    if (((_e2324 & kFlagRoad) != 0u) && ((_e2328 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2333 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2333.params.w));
                                                            let _e2339 = tc_1;
                                                            if (abs(_e2339.x) < 0.0001f) {
                                                                let _e2345 = draw;
                                                                tc_1.x = _e2345.tint.z;
                                                            }
                                                            let _e2348 = tc_1;
                                                            if (abs(_e2348.y) < 0.0001f) {
                                                                let _e2354 = draw;
                                                                tc_1.y = _e2354.tint.w;
                                                            }
                                                            let _e2357 = v_uv0_1;
                                                            let _e2358 = tc_1;
                                                            let _e2360 = textureSample(layer_c_tex, layer_c_smp, (_e2357 * _e2358));
                                                            c_14 = _e2360;
                                                            let _e2362 = v_colour_1;
                                                            raw_c = clamp(_e2362.y, 0f, 1f);
                                                            let _e2370 = raw_c;
                                                            let _e2375 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2370) * (1f - smoothstep(0.88f, 1f, _e2375)));
                                                            let _e2380 = raw_c;
                                                            let _e2381 = noise_edge;
                                                            let _e2382 = edge_mask_c;
                                                            layer_c_w = clamp((_e2380 + (_e2381 * _e2382)), 0f, 1f);
                                                            let _e2388 = t;
                                                            let _e2389 = c_14;
                                                            let _e2390 = layer_c_w;
                                                            t = mix(_e2388, _e2389, vec4(_e2390));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2397 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2397 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2402 = flags;
                                            let _e2407 = eye_dist;
                                            if (((_e2402 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2407 < 50f))) {
                                                {
                                                    let _e2412 = road_noise_luma;
                                                    if (_e2412 >= 0f) {
                                                        let _e2415 = road_noise_luma;
                                                        local_35 = _e2415;
                                                    } else {
                                                        let _e2416 = v_uv0_1;
                                                        let _e2419 = textureSample(splat_map_tex, splat_map_smp, (_e2416 * 0.5f));
                                                        local_35 = dot(_e2419.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2427 = local_35;
                                                    rn_spec = _e2427;
                                                    let _e2429 = road_spec_mod;
                                                    let _e2432 = rn_spec;
                                                    road_spec_mod = (_e2429 * mix(0.88f, 1.12f, _e2432));
                                                }
                                            }
                                            let _e2435 = flags;
                                            let _e2440 = eye_dist;
                                            if (((_e2435 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2440 < 85f))) {
                                                {
                                                    let _e2445 = v_uv1_1;
                                                    let _e2446 = textureSample(spec_map_tex, spec_map_smp, _e2445);
                                                    r_mod = _e2446.xyz;
                                                    let _e2449 = t;
                                                    let _e2451 = t;
                                                    let _e2457 = r_mod;
                                                    let _e2464 = (_e2451.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2457), vec3(0.75f), vec3(1.22f)));
                                                    t.x = _e2464.x;
                                                    t.y = _e2464.y;
                                                    t.z = _e2464.z;
                                                    let _e2471 = road_spec_mod;
                                                    let _e2474 = r_mod;
                                                    road_spec_mod = (_e2471 * mix(0.86f, 1.14f, dot(_e2474, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                    let _e2480 = flags;
                                    if ((_e2480 & kFlagVertexLit) != 0u) {
                                        {
                                            let _e2484 = t;
                                            let _e2486 = t;
                                            let _e2488 = v_colour_1;
                                            let _e2496 = (_e2486.xyz * pow(max(_e2488.xyz, vec3(0f)), vec3(2.2f)));
                                            t.x = _e2496.x;
                                            t.y = _e2496.y;
                                            t.z = _e2496.z;
                                        }
                                    }
                                }
                            } else {
                                let _e2503 = flags;
                                if ((_e2503 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2507 = v_colour_1;
                                        let _e2512 = draw;
                                        let _e2515 = (pow(_e2507.xyz, vec3(2.2f)) * _e2512.tint.xyz);
                                        let _e2516 = v_colour_1;
                                        t = vec4<f32>(_e2515.x, _e2515.y, _e2515.z, _e2516.w);
                                    }
                                } else {
                                    {
                                        let _e2522 = draw;
                                        let _e2524 = _e2522.tint.xyz;
                                        t = vec4<f32>(_e2524.x, _e2524.y, _e2524.z, 1f);
                                    }
                                }
                            }
                            let _e2532 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2532 == kAdditive)) {
                                {
                                    let _e2535 = t;
                                    add_col = _e2535;
                                    let _e2537 = flags;
                                    let _e2541 = flags;
                                    let _e2546 = flags;
                                    if ((((_e2537 & kFlagTextured) != 0u) && ((_e2541 & kFlagVertexBlend) != 0u)) && ((_e2546 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2551 = frame;
                                            t_sec_1 = _e2551.env_basis_x.w;
                                            let _e2555 = v_uv0_1;
                                            let _e2556 = draw;
                                            base_uv = (_e2555 * _e2556.tint.xy);
                                            let _e2561 = base_uv;
                                            let _e2563 = t_sec_1;
                                            let _e2569 = textureSample(albedo_tex, albedo_smp, (_e2561 + vec2<f32>(0f, (-(_e2563) * 0.78f))));
                                            f1_ = _e2569;
                                            let _e2571 = base_uv;
                                            let _e2577 = t_sec_1;
                                            let _e2583 = textureSample(albedo_tex, albedo_smp, ((_e2571 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2577) * 1.24f))));
                                            f2_ = _e2583;
                                            let _e2585 = f1_;
                                            let _e2587 = f2_;
                                            let _e2591 = mix(_e2585.xyz, _e2587.xyz, vec3(0.42f));
                                            let _e2592 = f1_;
                                            let _e2594 = f2_;
                                            add_col = vec4<f32>(_e2591.x, _e2591.y, _e2591.z, clamp(max(_e2592.w, (_e2594.w * 0.85f)), 0f, 1f));
                                            let _e2606 = v_uv0_1;
                                            let _e2607 = draw;
                                            let _e2612 = t_sec_1;
                                            let _e2618 = textureSample(layer_b_tex, layer_b_smp, ((_e2606 * _e2607.tint.zw) + vec2<f32>(0f, (-(_e2612) * 0.45f))));
                                            op = _e2618;
                                            let _e2621 = add_col;
                                            let _e2623 = op;
                                            if (_e2623.w < 0.99f) {
                                                let _e2627 = op;
                                                local_36 = _e2627.w;
                                            } else {
                                                let _e2629 = op;
                                                local_36 = dot(_e2629.xyz, vec3(0.3333f));
                                            }
                                            let _e2635 = local_36;
                                            add_col.w = (_e2621.w * clamp(_e2635, 0f, 1f));
                                            let _e2643 = up_10;
                                            let _e2644 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2643, _e2644));
                                            let _e2648 = sky_col;
                                            let _e2651 = sun_col;
                                            let _e2653 = sun_above_a;
                                            foam_lit = ((_e2648 * 0.78f) + (_e2651 * (0.48f * _e2653)));
                                            let _e2658 = add_col;
                                            let _e2660 = add_col;
                                            let _e2662 = foam_lit;
                                            let _e2668 = (_e2660.xyz * clamp(_e2662, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2668.x;
                                            add_col.y = _e2668.y;
                                            add_col.z = _e2668.z;
                                        }
                                    }
                                    let _e2675 = add_col;
                                    let _e2677 = add_col;
                                    let _e2680 = v_colour_1;
                                    let _e2683 = draw;
                                    let _e2687 = v_position_1;
                                    let _e2688 = up_10;
                                    let _e2689 = haze_transmittance(_e2687, _e2688);
                                    add_lin = ((((_e2675.xyz * _e2677.w) * _e2680.w) * _e2683.up.w) * _e2689);
                                    let _e2692 = add_lin;
                                    let _e2693 = out_rgb(_e2692);
                                    out_color = vec4<f32>(_e2693.x, _e2693.y, _e2693.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2704 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2704 == kCoverage)) {
                                        {
                                            let _e2707 = t;
                                            let _e2709 = fwidth(_e2707.w);
                                            a_fw = clamp(max(_e2709, 0.0001f), 0.015f, 0.16f);
                                            let _e2716 = t;
                                            if (_e2716.w >= 0.85f) {
                                                local_37 = 1f;
                                            } else {
                                                let _e2721 = t;
                                                let _e2725 = a_fw;
                                                local_37 = clamp((((_e2721.w - 0.42f) / _e2725) + 0.5f), 0f, 1f);
                                            }
                                            let _e2733 = local_37;
                                            a2c_alpha = _e2733;
                                            let _e2734 = flags;
                                            let _e2738 = t;
                                            let _e2743 = a2c_alpha;
                                            if ((((_e2734 & kFlagAlphaTest) != 0u) && (_e2738.w < 0.42f)) || (_e2743 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e2747 = flags;
                                    if ((_e2747 & kFlagBillboard) != 0u) {
                                        let _e2751 = t;
                                        let _e2753 = t;
                                        let _e2756 = v_colour_1;
                                        let _e2765 = (_e2753.xyz * (1.85f * pow(max(_e2756.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e2765.x;
                                        t.y = _e2765.y;
                                        t.z = _e2765.z;
                                    }
                                    let _e2772 = n_geom;
                                    n_14 = _e2772;
                                    let _e2779 = flags;
                                    let _e2784 = flags;
                                    let _e2789 = flags;
                                    let _e2797 = flags;
                                    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e2779 & kFlagNormalMap) != 0u)) && ((_e2784 & kFlagBillboard) == 0u)) && ((_e2789 & 12u) != 0u)) && ((_e2797 & kFlagRoadModulate) == 0u)) {
                                        {
                                            let _e2802 = flags;
                                            let _e2809 = flags;
                                            explicit_norm_b = (((_e2802 & 1081344u) == 0u) && ((_e2809 & kFlagWaterNormalB) != 0u));
                                            let _e2815 = explicit_norm_b;
                                            if _e2815 {
                                                {
                                                    spec_slot_is_norm_b = true;
                                                }
                                            } else {
                                                let _e2817 = flags;
                                                if ((_e2817 & kFlagSpecMap) != 0u) {
                                                    {
                                                        let _e2824 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                        sp_avg = _e2824;
                                                        let _e2826 = sp_avg;
                                                        let _e2830 = sp_avg;
                                                        let _e2835 = sp_avg;
                                                        let _e2843 = sp_avg;
                                                        if ((((_e2826.z < 0.001f) && (_e2830.w > 0.995f)) && (abs((_e2835.x - 0.5f)) < 0.2f)) && (abs((_e2843.y - 0.5f)) < 0.2f)) {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2853 = flags;
                                    let _e2858 = flags;
                                    let _e2863 = draw;
                                    if (((!(kEnvProbe) && ((_e2853 & kFlagNormalMap) != 0u)) && ((_e2858 & kFlagBillboard) == 0u)) && (_e2863.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e2869 = flags;
                                                if ((_e2869 & kFlagRoad) != 0u) {
                                                    local_38 = 36f;
                                                } else {
                                                    local_38 = 32f;
                                                }
                                                let _e2876 = local_38;
                                                local_40 = _e2876;
                                            } else {
                                                let _e2877 = flags;
                                                if ((_e2877 & kFlagRoad) != 0u) {
                                                    local_39 = 95f;
                                                } else {
                                                    local_39 = 75f;
                                                }
                                                let _e2884 = local_39;
                                                local_40 = _e2884;
                                            }
                                            let _e2886 = local_40;
                                            nm_near = _e2886;
                                            if kMobileFast {
                                                let _e2888 = flags;
                                                if ((_e2888 & kFlagRoad) != 0u) {
                                                    local_41 = 64f;
                                                } else {
                                                    local_41 = 56f;
                                                }
                                                let _e2895 = local_41;
                                                local_43 = _e2895;
                                            } else {
                                                let _e2896 = flags;
                                                if ((_e2896 & kFlagRoad) != 0u) {
                                                    local_42 = 165f;
                                                } else {
                                                    local_42 = 130f;
                                                }
                                                let _e2903 = local_42;
                                                local_43 = _e2903;
                                            }
                                            let _e2905 = local_43;
                                            nm_far = _e2905;
                                            let _e2908 = nm_near;
                                            let _e2909 = nm_far;
                                            let _e2910 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e2908, _e2909, _e2910));
                                            let _e2914 = fade_nm;
                                            if (_e2914 > 0.001f) {
                                                {
                                                    let _e2922 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e2922.shadow_bias.z > 0.5f));
                                                    let _e2929 = v_uv0_1;
                                                    let _e2930 = draw;
                                                    nm_uv = (_e2929 * _e2930.tint.xy);
                                                    let _e2935 = uv0_dx_quad;
                                                    let _e2936 = draw;
                                                    nm_dx = (_e2935 * _e2936.tint.xy);
                                                    let _e2941 = uv0_dy_quad;
                                                    let _e2942 = draw;
                                                    nm_dy = (_e2941 * _e2942.tint.xy);
                                                    let _e2948 = hex_global_nm;
                                                    if _e2948 {
                                                        {
                                                            let _e2949 = use_hex;
                                                            if _e2949 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e2950 = hex_a;
                                                                            let _e2952 = hex_a;
                                                                            let _e2954 = hex_a;
                                                                            let _e2956 = nm_dx;
                                                                            let _e2957 = hex_rot_v(_e2954.cs1_, _e2956);
                                                                            let _e2958 = hex_a;
                                                                            let _e2960 = nm_dy;
                                                                            let _e2961 = hex_rot_v(_e2958.cs1_, _e2960);
                                                                            let _e2962 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2952.uv1_, _e2957, _e2961);
                                                                            let _e2969 = hex_rot_t(_e2950.cs1_, ((_e2962.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e2969;
                                                                            let _e2971 = hex_a;
                                                                            let _e2973 = hex_a;
                                                                            let _e2975 = hex_a;
                                                                            let _e2977 = nm_dx;
                                                                            let _e2978 = hex_rot_v(_e2975.cs2_, _e2977);
                                                                            let _e2979 = hex_a;
                                                                            let _e2981 = nm_dy;
                                                                            let _e2982 = hex_rot_v(_e2979.cs2_, _e2981);
                                                                            let _e2983 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2973.uv2_, _e2978, _e2982);
                                                                            let _e2990 = hex_rot_t(_e2971.cs2_, ((_e2983.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e2990;
                                                                            let _e2992 = hex_a;
                                                                            let _e2994 = hex_a;
                                                                            let _e2996 = hex_a;
                                                                            let _e2998 = nm_dx;
                                                                            let _e2999 = hex_rot_v(_e2996.cs3_, _e2998);
                                                                            let _e3000 = hex_a;
                                                                            let _e3002 = nm_dy;
                                                                            let _e3003 = hex_rot_v(_e3000.cs3_, _e3002);
                                                                            let _e3004 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2994.uv3_, _e2999, _e3003);
                                                                            let _e3011 = hex_rot_t(_e2992.cs3_, ((_e3004.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e3011;
                                                                            let _e3013 = _n1_;
                                                                            let _e3014 = hex_w_a;
                                                                            let _e3017 = _n2_;
                                                                            let _e3018 = hex_w_a;
                                                                            let _e3022 = _n3_;
                                                                            let _e3023 = hex_w_a;
                                                                            nm_dxy = (((_e3013 * _e3014.x) + (_e3017 * _e3018.y)) + (_e3022 * _e3023.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3029 = hex_blend;
                                                                    if (_e3029 < 0.999f) {
                                                                        {
                                                                            let _e3032 = nm_uv;
                                                                            let _e3033 = nm_dx;
                                                                            let _e3034 = nm_dy;
                                                                            let _e3035 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3032, _e3033, _e3034);
                                                                            let _e3042 = nm_dxy;
                                                                            let _e3043 = hex_blend;
                                                                            nm_dxy = mix(((_e3035.xy * 2f) - vec2(1f)), _e3042, vec2(_e3043));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3046 = nm_uv;
                                                                    let _e3047 = nm_dx;
                                                                    let _e3048 = nm_dy;
                                                                    let _e3049 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3046, _e3047, _e3048);
                                                                    nm_dxy = ((_e3049.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3056 = nm_uv;
                                                            let _e3057 = nm_dx;
                                                            let _e3058 = nm_dy;
                                                            let _e3059 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3056, _e3057, _e3058);
                                                            nm_dxy = ((_e3059.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3066 = n_geom;
                                                    let _e3067 = dp1_quad;
                                                    let _e3068 = dp2_quad;
                                                    let _e3069 = nm_dx;
                                                    let _e3070 = nm_dy;
                                                    let _e3071 = nm_dxy;
                                                    let _e3072 = perturb_normal_dxy_dp_duv(_e3066, _e3067, _e3068, _e3069, _e3070, _e3071);
                                                    np = _e3072;
                                                    let _e3076 = spec_slot_is_norm_b;
                                                    let _e3077 = layer_b_w;
                                                    if (_e3076 && (_e3077 > 0.01f)) {
                                                        {
                                                            let _e3081 = uv0_dx_quad;
                                                            let _e3082 = draw;
                                                            sb_dx = (_e3081 * _e3082.tint.zw);
                                                            let _e3087 = uv0_dy_quad;
                                                            let _e3088 = draw;
                                                            sb_dy = (_e3087 * _e3088.tint.zw);
                                                            let _e3094 = hex_global_nm;
                                                            let _e3095 = use_hex;
                                                            if (_e3094 && _e3095) {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3097 = hex_b;
                                                                            let _e3099 = hex_b;
                                                                            let _e3101 = hex_b;
                                                                            let _e3103 = sb_dx;
                                                                            let _e3104 = hex_rot_v(_e3101.cs1_, _e3103);
                                                                            let _e3105 = hex_b;
                                                                            let _e3107 = sb_dy;
                                                                            let _e3108 = hex_rot_v(_e3105.cs1_, _e3107);
                                                                            let _e3109 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3099.uv1_, _e3104, _e3108);
                                                                            let _e3116 = hex_rot_t(_e3097.cs1_, ((_e3109.xy * 2f) - vec2(1f)));
                                                                            _n1_1 = _e3116;
                                                                            let _e3118 = hex_b;
                                                                            let _e3120 = hex_b;
                                                                            let _e3122 = hex_b;
                                                                            let _e3124 = sb_dx;
                                                                            let _e3125 = hex_rot_v(_e3122.cs2_, _e3124);
                                                                            let _e3126 = hex_b;
                                                                            let _e3128 = sb_dy;
                                                                            let _e3129 = hex_rot_v(_e3126.cs2_, _e3128);
                                                                            let _e3130 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3120.uv2_, _e3125, _e3129);
                                                                            let _e3137 = hex_rot_t(_e3118.cs2_, ((_e3130.xy * 2f) - vec2(1f)));
                                                                            _n2_1 = _e3137;
                                                                            let _e3139 = hex_b;
                                                                            let _e3141 = hex_b;
                                                                            let _e3143 = hex_b;
                                                                            let _e3145 = sb_dx;
                                                                            let _e3146 = hex_rot_v(_e3143.cs3_, _e3145);
                                                                            let _e3147 = hex_b;
                                                                            let _e3149 = sb_dy;
                                                                            let _e3150 = hex_rot_v(_e3147.cs3_, _e3149);
                                                                            let _e3151 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3141.uv3_, _e3146, _e3150);
                                                                            let _e3158 = hex_rot_t(_e3139.cs3_, ((_e3151.xy * 2f) - vec2(1f)));
                                                                            _n3_1 = _e3158;
                                                                            let _e3160 = _n1_1;
                                                                            let _e3161 = hex_w_b;
                                                                            let _e3164 = _n2_1;
                                                                            let _e3165 = hex_w_b;
                                                                            let _e3169 = _n3_1;
                                                                            let _e3170 = hex_w_b;
                                                                            nm_b_dxy = (((_e3160 * _e3161.x) + (_e3164 * _e3165.y)) + (_e3169 * _e3170.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3176 = hex_blend;
                                                                    if (_e3176 < 0.999f) {
                                                                        {
                                                                            let _e3179 = uv_b_saved;
                                                                            let _e3180 = sb_dx;
                                                                            let _e3181 = sb_dy;
                                                                            let _e3182 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3179, _e3180, _e3181);
                                                                            let _e3189 = nm_b_dxy;
                                                                            let _e3190 = hex_blend;
                                                                            nm_b_dxy = mix(((_e3182.xy * 2f) - vec2(1f)), _e3189, vec2(_e3190));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3193 = uv_b_saved;
                                                                    let _e3194 = sb_dx;
                                                                    let _e3195 = sb_dy;
                                                                    let _e3196 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3193, _e3194, _e3195);
                                                                    nm_b_dxy = ((_e3196.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                            let _e3203 = n_geom;
                                                            let _e3204 = dp1_quad;
                                                            let _e3205 = dp2_quad;
                                                            let _e3206 = sb_dx;
                                                            let _e3207 = sb_dy;
                                                            let _e3208 = nm_b_dxy;
                                                            let _e3209 = perturb_normal_dxy_dp_duv(_e3203, _e3204, _e3205, _e3206, _e3207, _e3208);
                                                            np_b = _e3209;
                                                            let _e3211 = np;
                                                            np_h0_ = _e3211;
                                                            let _e3213 = np_b;
                                                            np_h1_ = _e3213;
                                                            let _e3215 = np_h0_;
                                                            let _e3216 = np_h1_;
                                                            let _e3217 = layer_b_w;
                                                            np_m = mix(_e3215, _e3216, vec3(_e3217));
                                                            let _e3221 = np_m;
                                                            let _e3222 = np_m;
                                                            np_l2_ = dot(_e3221, _e3222);
                                                            let _e3225 = np_l2_;
                                                            if (_e3225 > 0.000001f) {
                                                                let _e3228 = np_m;
                                                                let _e3229 = np_l2_;
                                                                local_44 = vec3<f32>((_e3228 * inverseSqrt(_e3229)));
                                                            } else {
                                                                let _e3233 = n_geom;
                                                                local_44 = _e3233;
                                                            }
                                                            let _e3235 = local_44;
                                                            np = _e3235;
                                                        }
                                                    }
                                                    let _e3236 = spec_slot_is_norm_b;
                                                    let _e3238 = flags;
                                                    let _e3243 = layer_b_w;
                                                    let _e3246 = layer_c_w;
                                                    if ((!(_e3236) && ((_e3238 & kFlagRoad) != 0u)) && ((_e3243 > 0.01f) || (_e3246 > 0.01f))) {
                                                        {
                                                            let _e3251 = nm_strength;
                                                            let _e3254 = layer_b_w;
                                                            let _e3258 = layer_c_w;
                                                            nm_strength = (_e3251 * (mix(1f, 0.58f, _e3254) * mix(1f, 0.45f, _e3258)));
                                                        }
                                                    }
                                                    let _e3262 = n_geom;
                                                    n_h0_ = _e3262;
                                                    let _e3264 = np;
                                                    n_h1_ = _e3264;
                                                    let _e3266 = n_h0_;
                                                    let _e3267 = n_h1_;
                                                    let _e3268 = fade_nm;
                                                    let _e3269 = nm_strength;
                                                    n_m = mix(_e3266, _e3267, vec3((_e3268 * _e3269)));
                                                    let _e3274 = n_m;
                                                    let _e3275 = n_m;
                                                    n_l2_ = dot(_e3274, _e3275);
                                                    let _e3278 = n_l2_;
                                                    if (_e3278 > 0.000001f) {
                                                        let _e3281 = n_m;
                                                        let _e3282 = n_l2_;
                                                        local_45 = vec3<f32>((_e3281 * inverseSqrt(_e3282)));
                                                    } else {
                                                        let _e3286 = n_geom;
                                                        local_45 = _e3286;
                                                    }
                                                    let _e3288 = local_45;
                                                    n_14 = _e3288;
                                                }
                                            }
                                        }
                                    }
                                    let _e3292 = flags;
                                    let _e3297 = spec_slot_is_norm_b;
                                    let _e3300 = flags;
                                    let _e3305 = flags;
                                    let _e3313 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3292 & kFlagSpecMap) != 0u)) && !(_e3297)) && ((_e3300 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3305 & 12u) != 0u)) && ((_e3313 & kFlagNormalMap) != 0u))));
                                    let _e3321 = has_real_spec;
                                    if _e3321 {
                                        {
                                            let _e3322 = v_uv0_1;
                                            let _e3323 = draw;
                                            sp_uv = (_e3322 * _e3323.tint.xy);
                                            let _e3328 = uv0_dx_quad;
                                            let _e3329 = draw;
                                            sp_dx = (_e3328 * _e3329.tint.xy);
                                            let _e3334 = uv0_dy_quad;
                                            let _e3335 = draw;
                                            sp_dy = (_e3334 * _e3335.tint.xy);
                                            let _e3343 = frame;
                                            let _e3349 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3343.shadow_bias.z > 0.5f)) && _e3349) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3351 = hex_a;
                                                            let _e3353 = hex_a;
                                                            let _e3355 = sp_dx;
                                                            let _e3356 = hex_rot_v(_e3353.cs1_, _e3355);
                                                            let _e3357 = hex_a;
                                                            let _e3359 = sp_dy;
                                                            let _e3360 = hex_rot_v(_e3357.cs1_, _e3359);
                                                            let _e3361 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3351.uv1_, _e3356, _e3360);
                                                            _s1_ = _e3361;
                                                            let _e3363 = hex_a;
                                                            let _e3365 = hex_a;
                                                            let _e3367 = sp_dx;
                                                            let _e3368 = hex_rot_v(_e3365.cs2_, _e3367);
                                                            let _e3369 = hex_a;
                                                            let _e3371 = sp_dy;
                                                            let _e3372 = hex_rot_v(_e3369.cs2_, _e3371);
                                                            let _e3373 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3363.uv2_, _e3368, _e3372);
                                                            _s2_ = _e3373;
                                                            let _e3375 = hex_a;
                                                            let _e3377 = hex_a;
                                                            let _e3379 = sp_dx;
                                                            let _e3380 = hex_rot_v(_e3377.cs3_, _e3379);
                                                            let _e3381 = hex_a;
                                                            let _e3383 = sp_dy;
                                                            let _e3384 = hex_rot_v(_e3381.cs3_, _e3383);
                                                            let _e3385 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3375.uv3_, _e3380, _e3384);
                                                            _s3_ = _e3385;
                                                            let _e3387 = _s1_;
                                                            let _e3388 = hex_w_a;
                                                            let _e3391 = _s2_;
                                                            let _e3392 = hex_w_a;
                                                            let _e3396 = _s3_;
                                                            let _e3397 = hex_w_a;
                                                            sp_sample = (((_e3387 * _e3388.x) + (_e3391 * _e3392.y)) + (_e3396 * _e3397.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e3403 = hex_blend;
                                                    if (_e3403 < 0.999f) {
                                                        {
                                                            let _e3406 = sp_uv;
                                                            let _e3407 = sp_dx;
                                                            let _e3408 = sp_dy;
                                                            let _e3409 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3406, _e3407, _e3408);
                                                            let _e3410 = sp_sample;
                                                            let _e3411 = hex_blend;
                                                            sp_sample = mix(_e3409, _e3410, vec4(_e3411));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3414 = sp_uv;
                                                    let _e3415 = sp_dx;
                                                    let _e3416 = sp_dy;
                                                    let _e3417 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3414, _e3415, _e3416);
                                                    sp_sample = _e3417;
                                                }
                                            }
                                            let _e3418 = sp_sample;
                                            spec_mask = dot(_e3418.xyz, vec3(0.3333f));
                                        }
                                    }
                                    let _e3429 = flags;
                                    if ((_e3429 & 1097776u) == 0u) {
                                        {
                                            let _e3442 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3442.params.w));
                                            let _e3448 = lmp;
                                            let _e3453 = lmp;
                                            if ((_e3448.y < -0.01f) && (_e3453.y >= -4.5f)) {
                                                {
                                                    let _e3459 = lmp;
                                                    refl_strength = -(_e3459.y);
                                                    let _e3462 = flags;
                                                    let _e3466 = lmp;
                                                    let _e3471 = lmp;
                                                    if ((((_e3462 & kFlagLightMap) != 0u) && (_e3466.x > 0.01f)) && (_e3471.x <= 6f)) {
                                                        let _e3476 = lmp;
                                                        lm_scale = _e3476.x;
                                                    }
                                                }
                                            } else {
                                                let _e3478 = flags;
                                                let _e3482 = lmp;
                                                let _e3487 = lmp;
                                                if ((((_e3478 & kFlagLightMap) != 0u) && (_e3482.x > 0.01f)) && (_e3487.x <= 6f)) {
                                                    {
                                                        let _e3492 = lmp;
                                                        lm_scale = _e3492.x;
                                                        let _e3494 = lmp;
                                                        let _e3498 = lmp;
                                                        if ((_e3494.y >= 0f) && (_e3498.y <= 0.5f)) {
                                                            let _e3503 = lmp;
                                                            ao_floor = _e3503.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3507 = flags;
                                    let _e3511 = flags;
                                    if (((_e3507 & kFlagAoMap) != 0u) && ((_e3511 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3516 = ao_floor;
                                            let _e3518 = ao_floor;
                                            let _e3520 = v_uv2_1;
                                            let _e3521 = textureSample(ao_map_tex, ao_map_smp, _e3520);
                                            ao = (_e3516 + ((1f - _e3518) * _e3521.y));
                                        }
                                    }
                                    let _e3525 = n_14;
                                    let _e3526 = sun_8;
                                    ndl = max(dot(_e3525, _e3526), 0f);
                                    let _e3533 = flags;
                                    is_bb_shadow = ((_e3533 & kFlagBillboard) != 0u);
                                    let _e3538 = shadow_scale;
                                    let _e3541 = is_bb_shadow;
                                    let _e3542 = ndl;
                                    if ((_e3538 > 0.001f) && (_e3541 || (_e3542 > 0f))) {
                                        {
                                            let _e3547 = v_position_1;
                                            let _e3548 = is_bb_shadow;
                                            if _e3548 {
                                                let _e3549 = up_10;
                                                local_46 = _e3549;
                                            } else {
                                                let _e3550 = n_geom;
                                                local_46 = _e3550;
                                            }
                                            let _e3552 = local_46;
                                            let _e3553 = is_bb_shadow;
                                            let _e3555 = blend_2;
                                            let _e3560 = blend_2;
                                            let _e3563 = is_bb_shadow;
                                            let _e3565 = eye_dist;
                                            let _e3570 = sun_shadow(_e3547, _e3552, (!(_e3553) && (_e3555 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3560 == kCoverage)) || _e3563) || (kMobileFast && (_e3565 > 32f))));
                                            s_val = _e3570;
                                            let _e3572 = is_bb_shadow;
                                            if _e3572 {
                                                let _e3575 = s_val;
                                                local_47 = mix(0.32f, 1f, _e3575);
                                            } else {
                                                let _e3577 = s_val;
                                                local_47 = _e3577;
                                            }
                                            let _e3579 = local_47;
                                            raw_shade = _e3579;
                                        }
                                    }
                                    let _e3581 = raw_shade;
                                    let _e3582 = shadow_scale;
                                    shade = mix(1f, _e3581, _e3582);
                                    let _e3585 = frame;
                                    if (_e3585.sun_color.w >= 0f) {
                                        let _e3590 = frame;
                                        local_48 = max(_e3590.car_light_top.w, 0.01f);
                                    } else {
                                        local_48 = 1f;
                                    }
                                    let _e3597 = local_48;
                                    ibl_amb = _e3597;
                                    let _e3599 = flags;
                                    let _e3608 = flags;
                                    is_prop_pix = (((_e3599 & 896u) != 0u) && ((_e3608 & kFlagBillboard) == 0u));
                                    let _e3614 = is_prop_pix;
                                    if _e3614 {
                                        let _e3616 = sky_col;
                                        let _e3619 = gnd_col;
                                        local_49 = ((0.7f * _e3616) + (0.3f * _e3619));
                                    } else {
                                        let _e3622 = gnd_col;
                                        let _e3623 = sky_col;
                                        let _e3626 = n_14;
                                        let _e3627 = up_10;
                                        local_49 = mix(_e3622, _e3623, vec3((0.5f + (0.5f * dot(_e3626, _e3627)))));
                                    }
                                    let _e3634 = local_49;
                                    hemi_amb = _e3634;
                                    let _e3636 = draw;
                                    let _e3639 = draw;
                                    emissive_force = clamp(((_e3636.params.z - floor((_e3639.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e3652 = flags;
                                    has_lm = ((_e3652 & kFlagLightMap) != 0u);
                                    let _e3657 = flags;
                                    has_em = ((_e3657 & kFlagEmissiveMap) != 0u);
                                    let _e3665 = has_lm;
                                    if _e3665 {
                                        {
                                            let _e3666 = frame;
                                            let _e3669 = emissive_force;
                                            lm_gain = max(_e3666.sky_color.w, _e3669);
                                            let _e3672 = lm_gain;
                                            if (_e3672 > 0.002f) {
                                                {
                                                    let _e3675 = v_uv2_1;
                                                    let _e3676 = sample_light_map_clamp(_e3675);
                                                    let _e3678 = lm_gain;
                                                    let _e3679 = lm_scale;
                                                    lm_irrad = (_e3676.xyz * (_e3678 * _e3679));
                                                }
                                            }
                                        }
                                    }
                                    let _e3682 = blend_2;
                                    let _e3684 = flags;
                                    let _e3694 = flags;
                                    is_terrain_or_road = (((_e3682 == kOpaque) && ((_e3684 & 1048588u) != 0u)) && ((_e3694 & 229424u) == 0u));
                                    let _e3709 = is_terrain_or_road;
                                    let _e3710 = v_colour_1;
                                    if (_e3709 && (_e3710.w < 0.995f)) {
                                        let _e3715 = v_colour_1;
                                        let _e3717 = v_colour_1;
                                        local_50 = (_e3715.w * _e3717.w);
                                    } else {
                                        local_50 = 1f;
                                    }
                                    let _e3722 = local_50;
                                    vcol_a_dark = _e3722;
                                    let _e3724 = t;
                                    let _e3726 = vcol_a_dark;
                                    albedo_shaded = (_e3724.xyz * _e3726);
                                    let _e3729 = sun_col;
                                    let _e3730 = ndl;
                                    let _e3732 = shade;
                                    let _e3734 = hemi_amb;
                                    let _e3736 = ao;
                                    let _e3738 = lm_irrad;
                                    light = (((((_e3729 * _e3730) * _e3732) + _e3734) * _e3736) + _e3738);
                                    let _e3741 = albedo_shaded;
                                    let _e3742 = light;
                                    let _e3744 = draw;
                                    colour_4 = ((_e3741 * _e3742) * _e3744.up.w);
                                    let _e3749 = flags;
                                    is_tree_foliage = ((_e3749 & 393216u) == 393216u);
                                    let _e3759 = flags;
                                    let _e3763 = is_tree_foliage;
                                    is_foliage_sss = (((_e3759 & kFlagBillboard) != 0u) || _e3763);
                                    let _e3766 = is_foliage_sss;
                                    if _e3766 {
                                        {
                                            let _e3767 = up_10;
                                            let _e3768 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3767, _e3768), 0f, 1f);
                                            let _e3776 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3776);
                                            let _e3779 = sss_vis;
                                            if (_e3779 > 0.001f) {
                                                {
                                                    let _e3782 = view;
                                                    let _e3783 = sun_8;
                                                    bs_d = clamp(dot(_e3782, -(_e3783)), 0f, 1f);
                                                    let _e3790 = bs_d;
                                                    let _e3791 = bs_d;
                                                    let _e3793 = bs_d;
                                                    back_scatter = ((_e3790 * _e3791) * _e3793);
                                                    let _e3796 = n_14;
                                                    let _e3798 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3796), _e3798) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3808 = flags;
                                                    if ((_e3808 & kFlagBillboard) != 0u) {
                                                        local_51 = 0.42f;
                                                    } else {
                                                        local_51 = 0.3f;
                                                    }
                                                    let _e3815 = local_51;
                                                    let _e3816 = sss_vis;
                                                    sss_gain = (_e3815 * _e3816);
                                                    let _e3819 = t;
                                                    let _e3826 = sun_col;
                                                    let _e3828 = back_scatter;
                                                    let _e3831 = rim_wrap;
                                                    let _e3838 = shade;
                                                    let _e3841 = sss_gain;
                                                    let _e3843 = ao;
                                                    fol_sss = ((((((_e3819.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3826) * ((_e3828 * 0.72f) + (_e3831 * 0.28f))) * mix(0.25f, 1f, _e3838)) * _e3841) * _e3843);
                                                    let _e3846 = colour_4;
                                                    let _e3847 = fol_sss;
                                                    let _e3848 = draw;
                                                    colour_4 = (_e3846 + (_e3847 * _e3848.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3861 = flags;
                                    let _e3866 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e3861 & kFlagRoad) != 0u)) && ((_e3866 & kFlagBillboard) == 0u));
                                    let _e3872 = is_road_pix;
                                    if _e3872 {
                                        {
                                            let _e3873 = t;
                                            let _e3875 = t;
                                            rb_ratio = (_e3873.x / max(_e3875.z, 0.02f));
                                            let _e3881 = t;
                                            let _e3883 = t;
                                            gb_ratio = (_e3881.y / max(_e3883.z, 0.02f));
                                            let _e3889 = t;
                                            let _e3891 = t;
                                            rg_ratio = (_e3889.x / max(_e3891.y, 0.02f));
                                            let _e3899 = rb_ratio;
                                            let _e3903 = gb_ratio;
                                            let _e3909 = rg_ratio;
                                            ochre_mask = ((smoothstep(1.35f, 1.9f, _e3899) * smoothstep(1.12f, 1.45f, _e3903)) * (1f - smoothstep(1.75f, 2.35f, _e3909)));
                                            let _e3914 = has_real_spec;
                                            if _e3914 {
                                                let _e3915 = ochre_mask;
                                                local_52 = (_e3915 * 0.35f);
                                            } else {
                                                let _e3918 = ochre_mask;
                                                local_52 = _e3918;
                                            }
                                            let _e3920 = local_52;
                                            dirt_road = _e3920;
                                            let _e3924 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e3924));
                                            let _e3930 = layer_b_w;
                                            let _e3934 = layer_c_w;
                                            let _e3937 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e3930) * mix(1f, 0.26f, _e3934)) * _e3937);
                                            let _e3941 = layer_b_w;
                                            let _e3945 = layer_c_w;
                                            let _e3950 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e3941) * mix(1f, 0.22f, _e3945)) * mix(1f, 0.35f, _e3950));
                                            if kEnableSsr {
                                                let _e3955 = spec_mask;
                                                let _e3958 = road_spec_mod;
                                                let _e3960 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e3955)) * _e3958) * _e3960), 0.02f, 0.44f);
                                            }
                                            let _e3968 = up_10;
                                            let _e3969 = sun_8;
                                            let _e3973 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e3968, _e3969)) * (1f - clamp(_e3973.sky_color.w, 0f, 1f)));
                                            let _e3982 = road_day;
                                            if (_e3982 > 0.001f) {
                                                {
                                                    let _e3985 = n_14;
                                                    let _e3986 = view;
                                                    nv_road = clamp(dot(_e3985, _e3986), 0f, 1f);
                                                    let _e3992 = view;
                                                    let _e3994 = n_14;
                                                    road_refl_dir = reflect(-(_e3992), _e3994);
                                                    let _e3997 = road_refl_dir;
                                                    let _e3998 = sun_8;
                                                    rs_dot = max(dot(_e3997, _e3998), 0f);
                                                    let _e4003 = rs_dot;
                                                    let _e4004 = rs_dot;
                                                    rs2_ = (_e4003 * _e4004);
                                                    if kMobileFast {
                                                        let _e4007 = rs2_;
                                                        let _e4008 = rs2_;
                                                        local_53 = (_e4007 * _e4008);
                                                    } else {
                                                        let _e4010 = rs_dot;
                                                        local_53 = pow(_e4010, 4.5f);
                                                    }
                                                    let _e4014 = local_53;
                                                    road_sun_align = _e4014;
                                                    let _e4016 = sky_col;
                                                    let _e4017 = ibl_amb;
                                                    let _e4021 = frame;
                                                    let _e4027 = frame;
                                                    let _e4032 = sun_col;
                                                    let _e4036 = road_sun_align;
                                                    road_env_col = mix((((_e4016 * _e4017) * 1.15f) + (_e4021.fog_color.xyz * 0.35f)), max((_e4027.fog_scatter.xyz * 1.45f), (_e4032 * 0.85f)), vec3(_e4036));
                                                    let _e4041 = nv_road;
                                                    omv_rd = (1f - _e4041);
                                                    let _e4044 = omv_rd;
                                                    let _e4045 = omv_rd;
                                                    omv_rd2_ = (_e4044 * _e4045);
                                                    let _e4050 = omv_rd2_;
                                                    let _e4051 = omv_rd2_;
                                                    let _e4055 = road_layer_spec;
                                                    let _e4057 = road_spec_mod;
                                                    let _e4061 = shade;
                                                    let _e4064 = ao;
                                                    let _e4066 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e4050 * _e4051))) * _e4055) * _e4057) * mix(0.45f, 1f, _e4061)) * _e4064) * _e4066);
                                                    let _e4069 = colour_4;
                                                    let _e4070 = road_env_col;
                                                    let _e4071 = road_env_fres;
                                                    let _e4073 = draw;
                                                    colour_4 = (_e4069 + ((_e4070 * _e4071) * _e4073.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4082 = refl_strength;
                                    let _e4086 = flags;
                                    if (((kWorldPassMode != 2i) && (_e4082 > 0.01f)) && ((_e4086 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4093 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e4093, 0f, 1f)));
                                            let _e4099 = is_road_pix;
                                            if (kEnableSsr && !(_e4099)) {
                                                let _e4104 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e4104)), 0.3f, 0.68f);
                                            }
                                            let _e4110 = n_14;
                                            let _e4111 = view;
                                            nv_r = clamp(dot(_e4110, _e4111), 0f, 1f);
                                            let _e4117 = view;
                                            let _e4119 = n_14;
                                            r_dir_1 = reflect(-(_e4117), _e4119);
                                            let _e4122 = r_dir_1;
                                            let _e4123 = up_10;
                                            r_up_1 = dot(_e4122, _e4123);
                                            let _e4126 = r_up_1;
                                            if (_e4126 < 0.04f) {
                                                let _e4129 = r_dir_1;
                                                let _e4130 = up_10;
                                                let _e4132 = r_up_1;
                                                r_dir_1 = normalize((_e4129 + (_e4130 * (0.04f - _e4132))));
                                            }
                                            let _e4139 = refl_strength;
                                            refl_mip = mix(2.5f, 1.2f, clamp((_e4139 * 0.45f), 0f, 1f));
                                            let _e4147 = frame;
                                            if (_e4147.shadow_far_bias.z > 0.5f) {
                                                let _e4152 = r_dir_1;
                                                let _e4153 = render_to_game_dir(_e4152);
                                                let _e4154 = refl_mip;
                                                let _e4155 = textureSampleLevel(environment_tex, environment_smp, _e4153, _e4154);
                                                let _e4158 = sanitize_hdr(_e4155.xyz, 32f);
                                                local_54 = _e4158;
                                            } else {
                                                let _e4159 = gnd_col;
                                                let _e4160 = sky_col;
                                                let _e4164 = r_dir_1;
                                                let _e4165 = up_10;
                                                let _e4170 = ibl_amb;
                                                local_54 = (mix(_e4159, _e4160, vec3(smoothstep(-0.08f, 0.35f, dot(_e4164, _e4165)))) * _e4170);
                                            }
                                            let _e4173 = local_54;
                                            env_refl = _e4173;
                                            let _e4175 = n_14;
                                            let _e4176 = up_10;
                                            up_fac = clamp(((dot(_e4175, _e4176) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4186 = gnd_col;
                                            let _e4187 = sky_col;
                                            let _e4190 = up_fac;
                                            let _e4195 = ibl_amb;
                                            bounce_floor = ((mix(_e4186, _e4187, vec3((0.25f + (0.55f * _e4190)))) * _e4195) * 0.72f);
                                            let _e4200 = env_refl;
                                            let _e4201 = bounce_floor;
                                            env_refl = max(_e4200, _e4201);
                                            let _e4204 = nv_r;
                                            omv_r = (1f - _e4204);
                                            let _e4209 = omv_r;
                                            let _e4210 = omv_r;
                                            let _e4212 = omv_r;
                                            let _e4216 = refl_mask;
                                            let _e4218 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4209 * _e4210) * _e4212))) * _e4216) * clamp((_e4218 * 0.42f), 0.18f, 0.88f));
                                            let _e4226 = hemi_amb;
                                            let _e4229 = up_fac;
                                            let _e4233 = refl_mask;
                                            satin_sheen = ((_e4226 * (0.07f + (0.08f * _e4229))) * _e4233);
                                            let _e4236 = colour_4;
                                            let _e4237 = env_refl;
                                            let _e4238 = fres_refl;
                                            let _e4242 = shade;
                                            let _e4245 = satin_sheen;
                                            let _e4247 = ao;
                                            let _e4249 = draw;
                                            colour_4 = (_e4236 + (((((_e4237 * _e4238) * mix(0.62f, 1f, _e4242)) + _e4245) * _e4247) * _e4249.up.w));
                                        }
                                    }
                                    let _e4254 = ndl;
                                    let _e4257 = flags;
                                    if ((_e4254 > 0f) && ((_e4257 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4262 = n_14;
                                            n_hp = _e4262;
                                            let _e4264 = view;
                                            v_hp = _e4264;
                                            let _e4266 = sun_8;
                                            s_hp = _e4266;
                                            let _e4268 = v_hp;
                                            let _e4269 = s_hp;
                                            let _e4270 = safe_half_vec(_e4268, _e4269);
                                            h_v = _e4270;
                                            let _e4272 = n_hp;
                                            let _e4273 = v_hp;
                                            nv_s = clamp(dot(_e4272, _e4273), 0f, 1f);
                                            let _e4280 = nv_s;
                                            omv_s = (1f - _e4280);
                                            let _e4283 = omv_s;
                                            let _e4284 = omv_s;
                                            omv_s2_ = (_e4283 * _e4284);
                                            let _e4287 = is_road_pix;
                                            if _e4287 {
                                                {
                                                    let _e4292 = flags;
                                                    if ((_e4292 & 16400u) == 0u) {
                                                        {
                                                            let _e4299 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4299.params.w));
                                                            let _e4305 = rp;
                                                            let _e4309 = rp;
                                                            let _e4314 = rp;
                                                            let _e4319 = rp;
                                                            if ((((_e4305.x > 0.01f) && (_e4309.x <= 4f)) && (_e4314.y >= 4f)) && (_e4319.y <= 256f)) {
                                                                {
                                                                    let _e4324 = rp;
                                                                    road_spec_scale = _e4324.x;
                                                                    let _e4326 = rp;
                                                                    road_gloss = _e4326.y;
                                                                }
                                                            }
                                                        }
                                                    }
                                                    if kMobileFast {
                                                        local_55 = 48f;
                                                    } else {
                                                        local_55 = 96f;
                                                    }
                                                    let _e4331 = local_55;
                                                    let _e4333 = eye_dist;
                                                    aa_gloss_cap = mix(_e4331, 18f, clamp((_e4333 / 90f), 0f, 1f));
                                                    let _e4341 = road_gloss;
                                                    let _e4342 = road_layer_gloss;
                                                    let _e4346 = aa_gloss_cap;
                                                    eff_gloss = min(max((_e4341 * _e4342), 6f), _e4346);
                                                    if kMobileFast {
                                                        let _e4351 = omv_s2_;
                                                        let _e4352 = omv_s2_;
                                                        local_56 = (_e4351 * _e4352);
                                                    } else {
                                                        let _e4354 = omv_s;
                                                        local_56 = pow(_e4354, 3.5f);
                                                    }
                                                    let _e4358 = local_56;
                                                    fres_r = (0.05f + (0.42f * _e4358));
                                                    let _e4362 = n_hp;
                                                    let _e4363 = h_v;
                                                    nh_r = clamp(dot(_e4362, _e4363), 0f, 1f);
                                                    let _e4371 = ndl;
                                                    let _e4375 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4371) * mix(0.55f, 1f, _e4375));
                                                    let _e4379 = nh_r;
                                                    let _e4380 = eff_gloss;
                                                    let _e4381 = safe_spec_pow(_e4379, _e4380);
                                                    let _e4384 = nh_r;
                                                    let _e4385 = eff_gloss;
                                                    let _e4390 = safe_spec_pow(_e4384, max((_e4385 * 0.18f), 3.5f));
                                                    let _e4394 = road_spec_scale;
                                                    let _e4398 = road_layer_spec;
                                                    let _e4400 = fres_r;
                                                    let _e4402 = spec_mask;
                                                    let _e4404 = road_spec_mod;
                                                    let _e4406 = road_sun_vis;
                                                    let _e4408 = shade;
                                                    spec_r = (((((((((_e4381 * 0.68f) + (_e4390 * 0.26f)) * (_e4394 / 0.72f)) * _e4398) * _e4400) * _e4402) * _e4404) * _e4406) * _e4408);
                                                    let _e4411 = spec_r;
                                                    if kMobileFast {
                                                        local_57 = 1.15f;
                                                    } else {
                                                        local_57 = 2.2f;
                                                    }
                                                    let _e4415 = local_57;
                                                    spec_r = min(_e4411, _e4415);
                                                    let _e4417 = colour_4;
                                                    let _e4418 = sun_col;
                                                    let _e4419 = spec_r;
                                                    let _e4422 = draw;
                                                    colour_4 = (_e4417 + ((_e4418 * f32(_e4419)) * _e4422.up.w));
                                                }
                                            } else {
                                                let _e4429 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4429 > 0.01f)) {
                                                    {
                                                        let _e4433 = n_hp;
                                                        let _e4434 = h_v;
                                                        nh_g = clamp(dot(_e4433, _e4434), 0f, 1f);
                                                        let _e4442 = omv_s2_;
                                                        let _e4443 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4442 * _e4443)));
                                                        let _e4448 = nh_g;
                                                        let _e4450 = safe_spec_pow(_e4448, 6.5f);
                                                        let _e4453 = nh_g;
                                                        let _e4455 = safe_spec_pow(_e4453, 36f);
                                                        let _e4459 = fres_g;
                                                        let _e4461 = refl_mask;
                                                        let _e4463 = ndl;
                                                        let _e4465 = shade;
                                                        spec_g = ((((((_e4450 * 0.42f) + (_e4455 * 0.48f)) * _e4459) * _e4461) * _e4463) * _e4465);
                                                        let _e4468 = colour_4;
                                                        let _e4469 = sun_col;
                                                        let _e4470 = spec_g;
                                                        let _e4473 = draw;
                                                        colour_4 = (_e4468 + ((_e4469 * f32(_e4470)) * _e4473.up.w));
                                                    }
                                                } else {
                                                    let _e4478 = has_real_spec;
                                                    if _e4478 {
                                                        {
                                                            let _e4481 = layer_b_w;
                                                            let _e4485 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4481) * mix(1f, 0.36f, _e4485));
                                                            let _e4491 = layer_b_w;
                                                            let _e4494 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4491 * 0.72f) + (_e4494 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4505 = spec_mask;
                                                                let _e4508 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4505)) * _e4508), 0f, 0.13f);
                                                            }
                                                            let _e4515 = omv_s2_;
                                                            let _e4516 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4515 * _e4516)));
                                                            let _e4521 = n_hp;
                                                            let _e4522 = h_v;
                                                            let _e4524 = terrain_layer_gloss;
                                                            let _e4525 = safe_spec_pow(dot(_e4521, _e4522), _e4524);
                                                            let _e4526 = fres;
                                                            let _e4528 = spec_mask;
                                                            let _e4530 = terrain_layer_spec;
                                                            let _e4532 = ndl;
                                                            let _e4534 = shade;
                                                            spec = ((((((_e4525 * _e4526) * _e4528) * _e4530) * _e4532) * _e4534) * 0.22f);
                                                            let _e4539 = colour_4;
                                                            let _e4540 = sun_col;
                                                            let _e4541 = spec;
                                                            let _e4544 = draw;
                                                            colour_4 = (_e4539 + ((_e4540 * f32(_e4541)) * _e4544.up.w));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if kMobileFast {
                                        local_58 = 6i;
                                    } else {
                                        local_58 = 24i;
                                    }
                                    let _e4552 = local_58;
                                    hl_cap = _e4552;
                                    let _e4554 = headlights;
                                    let _e4560 = hl_cap;
                                    hl_count = min(i32((_e4554.count_night.x + 0.5f)), _e4560);
                                    let _e4563 = headlights;
                                    hl_night = _e4563.count_night.y;
                                    let _e4568 = hl_count;
                                    let _e4572 = hl_night;
                                    if ((!(kEnvProbe) && (_e4568 > 0i)) && (_e4572 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4581 = i_5;
                                                let _e4582 = hl_count;
                                                if !((_e4581 < _e4582)) {
                                                    break;
                                                }
                                                {
                                                    let _e4588 = i_5;
                                                    let _e4591 = headlights.beams[_e4588];
                                                    origin_1 = _e4591.origin_range.xyz;
                                                    let _e4595 = i_5;
                                                    let _e4598 = headlights.beams[_e4595];
                                                    range_1 = _e4598.origin_range.w;
                                                    let _e4602 = v_position_1;
                                                    let _e4603 = origin_1;
                                                    to_p_1 = (_e4602 - _e4603);
                                                    let _e4606 = to_p_1;
                                                    let _e4607 = to_p_1;
                                                    d2_1 = dot(_e4606, _e4607);
                                                    let _e4610 = d2_1;
                                                    let _e4611 = range_1;
                                                    let _e4612 = range_1;
                                                    let _e4615 = d2_1;
                                                    if ((_e4610 >= (_e4611 * _e4612)) || (_e4615 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4619 = i_5;
                                                    let _e4622 = headlights.beams[_e4619];
                                                    bdir_1 = _e4622.dir_power.xyz;
                                                    let _e4626 = to_p_1;
                                                    let _e4627 = bdir_1;
                                                    fwd_dot = dot(_e4626, _e4627);
                                                    let _e4630 = fwd_dot;
                                                    if (_e4630 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4633 = i_5;
                                                    let _e4636 = headlights.beams[_e4633];
                                                    let _e4638 = v_position_1;
                                                    c_15 = (_e4636.proj * vec4<f32>(_e4638.x, _e4638.y, _e4638.z, 1f));
                                                    let _e4646 = c_15;
                                                    if (_e4646.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4650 = c_15;
                                                    let _e4652 = c_15;
                                                    buv_1 = (((_e4650.xy / vec2(_e4652.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4662 = buv_1;
                                                    let _e4666 = buv_1;
                                                    let _e4671 = buv_1;
                                                    let _e4676 = buv_1;
                                                    if ((((_e4662.x <= 0f) || (_e4666.x >= 1f)) || (_e4671.y <= 0f)) || (_e4676.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4681 = buv_1;
                                                    let _e4682 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4681);
                                                    ck_1 = _e4682;
                                                    let _e4684 = ck_1;
                                                    let _e4686 = ck_1;
                                                    let _e4689 = ck_1;
                                                    let _e4692 = ck_1;
                                                    pattern_1 = (max(max(_e4684.x, _e4686.y), _e4689.z) * max(_e4692.w, 0.25f));
                                                    let _e4698 = d2_1;
                                                    dist_1 = sqrt(_e4698);
                                                    let _e4702 = dist_1;
                                                    let _e4703 = range_1;
                                                    att_1 = pow(clamp((1f - (_e4702 / _e4703)), 0f, 1f), 1.35f);
                                                    let _e4714 = buv_1;
                                                    let _e4720 = buv_1;
                                                    let _e4727 = buv_1;
                                                    let _e4734 = buv_1;
                                                    edge_1 = (((smoothstep(0f, 0.08f, _e4714.x) * (1f - smoothstep(0.92f, 1f, _e4720.x))) * smoothstep(0f, 0.08f, _e4727.y)) * (1f - smoothstep(0.92f, 1f, _e4734.y)));
                                                    let _e4740 = n_14;
                                                    let _e4741 = to_p_1;
                                                    let _e4743 = dist_1;
                                                    nl_hl_1 = dot(_e4740, vec3<f32>((-(_e4741) / vec3(_e4743))));
                                                    let _e4752 = nl_hl_1;
                                                    let _e4756 = nl_hl_1;
                                                    facing_1 = (smoothstep(-0.05f, 0.02f, _e4752) * mix(0.35f, 1f, clamp(_e4756, 0f, 1f)));
                                                    let _e4763 = hl_sum;
                                                    let _e4764 = i_5;
                                                    let _e4767 = headlights.beams[_e4764];
                                                    let _e4770 = pattern_1;
                                                    let _e4772 = att_1;
                                                    let _e4774 = edge_1;
                                                    let _e4776 = facing_1;
                                                    let _e4778 = i_5;
                                                    let _e4781 = headlights.beams[_e4778];
                                                    hl_sum = (_e4763 + (((((_e4767.color.xyz * _e4770) * _e4772) * _e4774) * _e4776) * _e4781.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4585 = i_5;
                                                    i_5 = (_e4585 + 1i);
                                                }
                                            }
                                            let _e4786 = colour_4;
                                            let _e4787 = albedo_shaded;
                                            let _e4788 = hl_sum;
                                            let _e4790 = hl_night;
                                            let _e4792 = draw;
                                            colour_4 = (_e4786 + (((_e4787 * _e4788) * _e4790) * _e4792.up.w));
                                        }
                                    }
                                    if kMobileFast {
                                        local_59 = 2i;
                                    } else {
                                        local_59 = 6i;
                                    }
                                    let _e4800 = local_59;
                                    dyn_cap = _e4800;
                                    let _e4802 = frame;
                                    let _e4809 = dyn_cap;
                                    dyn_count = clamp(i32((_e4802.dyn_light_meta.x + 0.5f)), 0i, _e4809);
                                    let _e4813 = dyn_count;
                                    let _e4817 = flags;
                                    if ((!(kEnvProbe) && (_e4813 > 0i)) && ((_e4817 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4828 = is_road_pix;
                                            if _e4828 {
                                                local_60 = 24f;
                                            } else {
                                                local_60 = 14f;
                                            }
                                            let _e4832 = local_60;
                                            w_spec_pow = _e4832;
                                            let _e4834 = is_road_pix;
                                            if _e4834 {
                                                let _e4836 = road_layer_spec;
                                                let _e4838 = road_spec_mod;
                                                let _e4840 = spec_mask;
                                                local_63 = (((0.28f * _e4836) * _e4838) * _e4840);
                                            } else {
                                                let _e4842 = refl_strength;
                                                if (_e4842 > 0.01f) {
                                                    let _e4846 = refl_mask;
                                                    local_62 = (0.35f * _e4846);
                                                } else {
                                                    let _e4848 = has_real_spec;
                                                    if _e4848 {
                                                        let _e4850 = spec_mask;
                                                        local_61 = (0.12f * _e4850);
                                                    } else {
                                                        local_61 = 0f;
                                                    }
                                                    let _e4854 = local_61;
                                                    local_62 = _e4854;
                                                }
                                                let _e4856 = local_62;
                                                local_63 = _e4856;
                                            }
                                            let _e4858 = local_63;
                                            w_spec_gain = _e4858;
                                            loop {
                                                let _e4862 = i_6;
                                                let _e4863 = dyn_count;
                                                if !((_e4862 < _e4863)) {
                                                    break;
                                                }
                                                {
                                                    let _e4869 = i_6;
                                                    let _e4872 = frame.dyn_light_pos[_e4869];
                                                    lpos = _e4872.xyz;
                                                    let _e4875 = i_6;
                                                    let _e4878 = frame.dyn_light_pos[_e4875];
                                                    radius = max(_e4878.w, 0.5f);
                                                    let _e4883 = lpos;
                                                    let _e4884 = v_position_1;
                                                    to_l = (_e4883 - _e4884);
                                                    let _e4887 = to_l;
                                                    let _e4888 = to_l;
                                                    d2_2 = dot(_e4887, _e4888);
                                                    let _e4891 = radius;
                                                    let _e4892 = radius;
                                                    r2_ = (_e4891 * _e4892);
                                                    let _e4895 = d2_2;
                                                    let _e4896 = r2_;
                                                    let _e4898 = d2_2;
                                                    if ((_e4895 >= _e4896) || (_e4898 < 0.0001f)) {
                                                        continue;
                                                    }
                                                    let _e4902 = d2_2;
                                                    dist_2 = sqrt(_e4902);
                                                    let _e4905 = to_l;
                                                    let _e4906 = dist_2;
                                                    L = vec3<f32>((_e4905 / vec3(_e4906)));
                                                    let _e4911 = n_14;
                                                    let _e4912 = L;
                                                    ndl_l = max(dot(_e4911, _e4912), 0f);
                                                    let _e4917 = ndl_l;
                                                    if (_e4917 <= 0.001f) {
                                                        continue;
                                                    }
                                                    let _e4920 = d2_2;
                                                    let _e4921 = r2_;
                                                    ratio = f32((_e4920 / _e4921));
                                                    let _e4926 = ratio;
                                                    let _e4927 = ratio;
                                                    win = clamp((1f - (_e4926 * _e4927)), 0f, 1f);
                                                    let _e4934 = win;
                                                    let _e4935 = win;
                                                    let _e4939 = d2_2;
                                                    att_2 = ((_e4934 * _e4935) / f32((1f + (0.28f * _e4939))));
                                                    let _e4945 = i_6;
                                                    let _e4948 = frame.dyn_light_col[_e4945];
                                                    let _e4950 = att_2;
                                                    lcol = (_e4948.xyz * _e4950);
                                                    let _e4953 = dyn_diff;
                                                    let _e4954 = lcol;
                                                    let _e4955 = ndl_l;
                                                    dyn_diff = (_e4953 + (_e4954 * _e4955));
                                                    let _e4959 = w_spec_gain;
                                                    if (!(kMobileFast) && (_e4959 > 0.005f)) {
                                                        {
                                                            let _e4963 = L;
                                                            let _e4964 = view;
                                                            let _e4965 = safe_half_vec(_e4963, _e4964);
                                                            H_l = _e4965;
                                                            let _e4967 = n_14;
                                                            let _e4968 = H_l;
                                                            nh_l = clamp(dot(_e4967, _e4968), 0f, 1f);
                                                            let _e4974 = i_6;
                                                            let _e4977 = frame.dyn_light_col[_e4974];
                                                            spec_s = max(_e4977.w, 0f);
                                                            let _e4982 = dyn_spec;
                                                            let _e4983 = lcol;
                                                            let _e4984 = nh_l;
                                                            let _e4985 = w_spec_pow;
                                                            let _e4986 = safe_spec_pow(_e4984, _e4985);
                                                            let _e4989 = w_spec_gain;
                                                            let _e4990 = ndl_l;
                                                            let _e4992 = spec_s;
                                                            dyn_spec = (_e4982 + ((_e4983 * f32(_e4986)) * ((_e4989 * _e4990) * _e4992)));
                                                        }
                                                    }
                                                }
                                                continuing {
                                                    let _e4866 = i_6;
                                                    i_6 = (_e4866 + 1i);
                                                }
                                            }
                                            let _e4996 = colour_4;
                                            let _e4997 = albedo_shaded;
                                            let _e4998 = dyn_diff;
                                            let _e5000 = dyn_spec;
                                            let _e5002 = ao;
                                            let _e5004 = draw;
                                            colour_4 = (_e4996 + ((((_e4997 * _e4998) + _e5000) * _e5002) * _e5004.up.w));
                                        }
                                    }
                                    let _e5009 = has_em;
                                    if _e5009 {
                                        {
                                            let _e5010 = v_emissive_thresh_1;
                                            let _e5011 = frame;
                                            lit_flag = step(_e5010, _e5011.sky_color.w);
                                            let _e5016 = lit_flag;
                                            let _e5017 = emissive_force;
                                            em_gain = max(_e5016, _e5017);
                                            let _e5020 = em_gain;
                                            if (_e5020 > 0.002f) {
                                                {
                                                    let _e5023 = v_uv0_1;
                                                    let _e5024 = draw;
                                                    em_uv = (_e5023 * _e5024.tint.xy);
                                                    let _e5029 = has_lm;
                                                    if _e5029 {
                                                        let _e5030 = em_uv;
                                                        let _e5031 = textureSample(layer_c_tex, layer_c_smp, _e5030);
                                                        local_64 = _e5031.xyz;
                                                    } else {
                                                        let _e5033 = em_uv;
                                                        let _e5034 = textureSample(light_map_tex, light_map_smp, _e5033);
                                                        local_64 = _e5034.xyz;
                                                    }
                                                    let _e5037 = local_64;
                                                    em = _e5037;
                                                    let _e5039 = colour_4;
                                                    let _e5040 = em;
                                                    let _e5041 = em_gain;
                                                    let _e5045 = draw;
                                                    colour_4 = (_e5039 + (((_e5040 * _e5041) * 1.6f) * _e5045.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e5052 = frame;
                                    let _e5059 = has_lm;
                                    let _e5060 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e5052.ground_color.w < -0.5f)) && (_e5059 || _e5060)) {
                                        {
                                            let _e5063 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e5063.params.w));
                                            let _e5069 = frame;
                                            amb = _e5069.ambient_color.xyz;
                                            let _e5073 = has_lm;
                                            if _e5073 {
                                                {
                                                    let _e5074 = flags;
                                                    if ((_e5074 & kFlagAoMap) != 0u) {
                                                        let _e5078 = v_uv2_1;
                                                        let _e5079 = textureSample(ao_map_tex, ao_map_smp, _e5078);
                                                        local_65 = _e5079.y;
                                                    } else {
                                                        local_65 = 1f;
                                                    }
                                                    let _e5083 = local_65;
                                                    ao_i = _e5083;
                                                    let _e5085 = t;
                                                    let _e5087 = ip;
                                                    let _e5090 = v_uv2_1;
                                                    let _e5091 = sample_light_map_clamp(_e5090);
                                                    let _e5093 = ao_i;
                                                    let _e5096 = amb;
                                                    colour_4 = ((_e5085.xyz * _e5087.x) * (_e5091.xyz + ((_e5093 + 0.05f) * _e5096)));
                                                    let _e5100 = has_em;
                                                    if _e5100 {
                                                        let _e5101 = colour_4;
                                                        let _e5102 = v_uv0_1;
                                                        let _e5103 = draw;
                                                        let _e5107 = textureSample(layer_c_tex, layer_c_smp, (_e5102 * _e5103.tint.xy));
                                                        let _e5109 = ip;
                                                        colour_4 = (_e5101 + (_e5107.xyz * _e5109.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e5113 = t;
                                                    let _e5115 = ip;
                                                    let _e5118 = amb;
                                                    let _e5120 = v_uv0_1;
                                                    let _e5121 = draw;
                                                    let _e5125 = textureSample(light_map_tex, light_map_smp, (_e5120 * _e5121.tint.xy));
                                                    let _e5127 = ip;
                                                    colour_4 = (((_e5113.xyz * _e5115.x) * _e5118) + (_e5125.xyz * _e5127.x));
                                                }
                                            }
                                            let _e5131 = colour_4;
                                            let _e5132 = draw;
                                            colour_4 = (_e5131 * _e5132.up.w);
                                        }
                                    }
                                    let _e5136 = colour_4;
                                    let _e5137 = eye_dist;
                                    let _e5138 = view;
                                    let _e5140 = up_10;
                                    let _e5141 = sun_8;
                                    let _e5142 = apply_haze_dir(_e5136, _e5137, -(_e5138), _e5140, _e5141);
                                    colour_4 = _e5142;
                                    let _e5149 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e5149 == kCoverage))) {
                                        {
                                            let _e5153 = a2c_alpha;
                                            alpha = _e5153;
                                        }
                                    } else {
                                        let _e5156 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e5156 == kAlpha)) {
                                            {
                                                let _e5159 = flags;
                                                let _e5163 = flags;
                                                if (((_e5159 & kFlagVertexFade) != 0u) && ((_e5163 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e5168 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e5168.params.w));
                                                        let _e5174 = v_uv0_1;
                                                        let _e5175 = draw;
                                                        let _e5179 = textureSample(splat_map_tex, splat_map_smp, (_e5174 * _e5175.tint.zw));
                                                        mask_s = _e5179;
                                                        let _e5181 = c4_;
                                                        if (_e5181.y < 0f) {
                                                            {
                                                                let _e5185 = mask_s;
                                                                if (_e5185.w < 0.99f) {
                                                                    let _e5189 = mask_s;
                                                                    local_66 = _e5189.w;
                                                                } else {
                                                                    let _e5191 = mask_s;
                                                                    local_66 = dot(_e5191.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5197 = local_66;
                                                                mask_val = _e5197;
                                                                let _e5199 = t;
                                                                let _e5201 = mask_val;
                                                                let _e5205 = v_colour_1;
                                                                alpha = ((_e5199.w * _e5201) * smoothstep(0.02f, 0.98f, clamp(_e5205.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e5212 = mask_s;
                                                                if (_e5212.w < 0.99f) {
                                                                    let _e5216 = mask_s;
                                                                    local_67 = _e5216.w;
                                                                } else {
                                                                    let _e5218 = mask_s;
                                                                    local_67 = dot(_e5218.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5224 = local_67;
                                                                noise_v = _e5224;
                                                                let _e5226 = c4_;
                                                                gain = min(abs(_e5226.x), 3.5f);
                                                                let _e5232 = c4_;
                                                                namp = min(abs(_e5232.y), 2.5f);
                                                                let _e5239 = gain;
                                                                let _e5240 = v_colour_1;
                                                                let _e5246 = namp;
                                                                let _e5247 = noise_v;
                                                                fade = clamp(((0.5f + (_e5239 * (_e5240.w - 0.5f))) - (_e5246 * (_e5247 - 0.5f))), 0f, 1f);
                                                                let _e5256 = t;
                                                                let _e5258 = fade;
                                                                alpha = (_e5256.w * _e5258);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e5260 = flags;
                                                    if ((_e5260 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e5265 = v_colour_1;
                                                            let _e5274 = eye_dist;
                                                            alpha = ((1f - clamp(_e5265.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e5274))));
                                                        }
                                                    } else {
                                                        let _e5279 = flags;
                                                        if ((_e5279 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e5283 = t;
                                                                alpha = clamp(_e5283.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e5288 = t;
                                                                let _e5290 = flags;
                                                                if ((_e5290 & kFlagVertexFade) != 0u) {
                                                                    let _e5294 = v_colour_1;
                                                                    local_68 = _e5294.x;
                                                                } else {
                                                                    let _e5296 = v_colour_1;
                                                                    local_68 = _e5296.w;
                                                                }
                                                                let _e5299 = local_68;
                                                                alpha = (_e5288.w * _e5299);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5301 = colour_4;
                                    let _e5302 = out_rgb(_e5301);
                                    encoded_2 = _e5302;
                                    let _e5304 = blend_2;
                                    if (_e5304 == kAlpha) {
                                        {
                                            let _e5306 = encoded_2;
                                            let _e5307 = alpha;
                                            let _e5308 = (_e5306 * _e5307);
                                            let _e5309 = alpha;
                                            out_color = vec4<f32>(_e5308.x, _e5308.y, _e5308.z, _e5309);
                                            return;
                                        }
                                    } else {
                                        let _e5314 = blend_2;
                                        if ((_e5314 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5317 = encoded_2;
                                                let _e5318 = surf_gloss;
                                                out_color = vec4<f32>(_e5317.x, _e5317.y, _e5317.z, _e5318);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5323 = encoded_2;
                                                let _e5324 = alpha;
                                                out_color = vec4<f32>(_e5323.x, _e5323.y, _e5323.z, _e5324);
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
    let _e296 = out_color;
    return FragmentOutput(_e296);
}
