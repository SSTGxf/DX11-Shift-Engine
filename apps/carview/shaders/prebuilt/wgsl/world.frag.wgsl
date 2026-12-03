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
    if (_e210 > 0.001f) {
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
    if (_e207 > 0.001f) {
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
    let _e211 = dxy_1;
    let _e212 = dxy_1;
    nz = sqrt(max((1f - dot(_e211, _e212)), 0.01f));
    let _e219 = n_7;
    nh_1 = vec3<f32>(_e219);
    let _e222 = dp2_1;
    let _e223 = nh_1;
    dp2perp = cross(_e222, _e223);
    let _e226 = nh_1;
    let _e227 = dp1_1;
    dp1perp = cross(_e226, _e227);
    let _e230 = dp2perp;
    let _e231 = duv1_1;
    let _e234 = dp1perp;
    let _e235 = duv2_1;
    T = ((_e230 * _e231.x) + (_e234 * _e235.x));
    let _e240 = dp2perp;
    let _e241 = duv1_1;
    let _e244 = dp1perp;
    let _e245 = duv2_1;
    B = ((_e240 * _e241.y) + (_e244 * _e245.y));
    let _e250 = T;
    let _e251 = T;
    let _e253 = B;
    let _e254 = B;
    invmax = inverseSqrt((max(dot(_e250, _e251), dot(_e253, _e254)) + 0.00000001f));
    let _e261 = invmax;
    if (_e261 > 1000f) {
        let _e264 = n_7;
        return _e264;
    }
    let _e265 = dxy_1;
    let _e267 = invmax;
    sx = (_e265.x * _e267);
    let _e270 = dxy_1;
    let _e272 = invmax;
    sy = (_e270.y * _e272);
    let _e275 = T;
    let _e276 = sx;
    let _e278 = B;
    let _e279 = sy;
    let _e283 = n_7;
    let _e284 = nz;
    return normalize((vec3<f32>(((_e275 * _e276) + (_e278 * _e279))) + (_e283 * _e284)));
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
    var local_18: bool;
    var s_6: f32;
    var e_4: f32;
    var local_19: bool;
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
    var local_20: f32;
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
    var local_21: vec3<f32>;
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
    var local_22: vec3<f32>;
    var local_23: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_24: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_25: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_26: f32;
    var shadow_scale: f32;
    var t_sec: f32;
    var wp: vec2<f32>;
    var t_x: vec3<f32>;
    var t_z: vec3<f32>;
    var t_proj: vec3<f32>;
    var local_27: vec3<f32>;
    var t_hat: vec3<f32>;
    var b_hat: vec3<f32>;
    var has_authored_flow_uv: bool;
    var nw: vec3<f32>;
    var wuv_a: vec2<f32>;
    var wuv_b: vec2<f32>;
    var na: vec2<f32>;
    var local_28: vec2<f32>;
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
    var local_29: vec3<f32>;
    var refl: vec3<f32>;
    var amb_w: vec3<f32>;
    var e_lit: vec3<f32>;
    var c_body: vec3<f32>;
    var c_base: vec3<f32>;
    var sun_above: f32;
    var h_w: vec3<f32>;
    var nh_2: f32;
    var local_30: f32;
    var shade_w: f32;
    var spec_col: vec3<f32>;
    var w_col: vec3<f32>;
    var local_31: i32;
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
    var local_32: f32;
    var base_opac: f32;
    var wa: f32;
    var local_33: vec4<f32>;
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
    var local_34: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var add_col: vec4<f32>;
    var t_sec_1: f32;
    var base_uv: vec2<f32>;
    var f1_: vec4<f32>;
    var f2_: vec4<f32>;
    var op: vec4<f32>;
    var local_35: f32;
    var sun_above_a: f32;
    var foam_lit: vec3<f32>;
    var add_lin: vec3<f32>;
    var a_fw: f32;
    var local_36: f32;
    var n_14: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_37: f32;
    var local_38: f32;
    var local_39: f32;
    var nm_near: f32;
    var local_40: f32;
    var local_41: f32;
    var local_42: f32;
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
    var local_43: vec3<f32>;
    var s_val: f32;
    var local_44: f32;
    var shade: f32;
    var local_45: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_46: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_47: f32;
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
    var local_48: f32;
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
    var local_49: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_50: f32;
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
    var local_51: vec3<f32>;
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
    var local_52: f32;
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
    var local_53: i32;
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
    var local_54: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_55: f32;
    var w_spec_pow: f32;
    var local_56: f32;
    var local_57: f32;
    var local_58: f32;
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
    var local_59: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_60: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_61: f32;
    var mask_val: f32;
    var local_62: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var local_63: f32;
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
                local_18 = (_e257 >= _e258);
            } else {
                let _e260 = swap;
                let _e263 = door;
                let _e264 = swap;
                local_18 = ((_e260 > 2.5f) && (_e263 < (_e264 - 3f)));
            }
            let _e270 = local_18;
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
                            local_19 = (_e315 < _e316);
                        } else {
                            let _e318 = door;
                            let _e319 = e_4;
                            let _e321 = flags;
                            let _e325 = door;
                            let _e326 = s_6;
                            local_19 = ((_e318 < _e319) || (((_e321 & kFlagLodFar) != 0u) && (_e325 >= _e326)));
                        }
                        let _e331 = local_19;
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
                                local_20 = 0f;
                            } else {
                                local_20 = 1f;
                            }
                            let _e582 = local_20;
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
                                    local_21 = _e924;
                                } else {
                                    local_21 = vec3(0f);
                                }
                                let _e928 = local_21;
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
                                local_22 = vec3<f32>(normalize(_e1006));
                            } else {
                                let _e1009 = up_10;
                                local_22 = _e1009;
                            }
                            let _e1011 = local_22;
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
                        local_23 = _e1037.sun_color.xyz;
                    } else {
                        local_23 = kSunColour;
                    }
                    let _e1041 = local_23;
                    sun_col = _e1041;
                    let _e1043 = frame;
                    if (_e1043.sun_color.w >= 0f) {
                        let _e1048 = frame;
                        local_24 = _e1048.sky_color.xyz;
                    } else {
                        local_24 = kSkyColour;
                    }
                    let _e1052 = local_24;
                    sky_col = _e1052;
                    let _e1054 = frame;
                    if (_e1054.sun_color.w >= 0f) {
                        let _e1059 = frame;
                        local_25 = _e1059.ground_color.xyz;
                    } else {
                        local_25 = kGroundColour;
                    }
                    let _e1063 = local_25;
                    gnd_col = _e1063;
                    let _e1065 = frame;
                    if (_e1065.sun_color.w >= 0f) {
                        let _e1070 = frame;
                        local_26 = clamp(_e1070.sun_color.w, 0f, 1f);
                    } else {
                        let _e1076 = frame;
                        local_26 = clamp(_e1076.shadow.z, 0f, 1f);
                    }
                    let _e1083 = local_26;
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
                                local_27 = normalize(_e1121);
                            } else {
                                let _e1123 = t_z;
                                local_27 = _e1123;
                            }
                            let _e1125 = local_27;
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
                                        local_28 = _e1194.xy;
                                    } else {
                                        let _e1196 = wuv_b;
                                        let _e1197 = textureSample(normal_map_tex, normal_map_smp, _e1196);
                                        local_28 = _e1197.xy;
                                    }
                                    let _e1200 = local_28;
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
                                local_29 = _e1348;
                            } else {
                                let _e1349 = r_dir;
                                let _e1350 = up_10;
                                let _e1351 = sun_8;
                                let _e1352 = sky_colour(_e1349, _e1350, _e1351);
                                let _e1354 = sanitize_hdr(_e1352, 32f);
                                local_29 = _e1354;
                            }
                            let _e1356 = local_29;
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
                                local_30 = mix(1f, _e1422, _e1423);
                            } else {
                                local_30 = 1f;
                            }
                            let _e1427 = local_30;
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
                                local_31 = 6i;
                            } else {
                                local_31 = 24i;
                            }
                            let _e1453 = local_31;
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
                                local_32 = 0.72f;
                            } else {
                                let _e1760 = v_colour_1;
                                local_32 = clamp(_e1760.y, 0f, 1f);
                            }
                            let _e1766 = local_32;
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
                                local_33 = vec4<f32>(_e1786.x, _e1786.y, _e1786.z, _e1787);
                            } else {
                                let _e1792 = w_enc;
                                local_33 = vec4<f32>(_e1792.x, _e1792.y, _e1792.z, 1f);
                            }
                            let _e1799 = local_33;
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
                                                        local_34 = _e2415;
                                                    } else {
                                                        let _e2416 = v_uv0_1;
                                                        let _e2419 = textureSample(splat_map_tex, splat_map_smp, (_e2416 * 0.5f));
                                                        local_34 = dot(_e2419.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2427 = local_34;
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
                                }
                            } else {
                                let _e2480 = flags;
                                if ((_e2480 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2484 = v_colour_1;
                                        let _e2489 = draw;
                                        let _e2492 = (pow(_e2484.xyz, vec3(2.2f)) * _e2489.tint.xyz);
                                        let _e2493 = v_colour_1;
                                        t = vec4<f32>(_e2492.x, _e2492.y, _e2492.z, _e2493.w);
                                    }
                                } else {
                                    {
                                        let _e2499 = draw;
                                        let _e2501 = _e2499.tint.xyz;
                                        t = vec4<f32>(_e2501.x, _e2501.y, _e2501.z, 1f);
                                    }
                                }
                            }
                            let _e2509 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2509 == kAdditive)) {
                                {
                                    let _e2512 = t;
                                    add_col = _e2512;
                                    let _e2514 = flags;
                                    let _e2518 = flags;
                                    let _e2523 = flags;
                                    if ((((_e2514 & kFlagTextured) != 0u) && ((_e2518 & kFlagVertexBlend) != 0u)) && ((_e2523 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2528 = frame;
                                            t_sec_1 = _e2528.env_basis_x.w;
                                            let _e2532 = v_uv0_1;
                                            let _e2533 = draw;
                                            base_uv = (_e2532 * _e2533.tint.xy);
                                            let _e2538 = base_uv;
                                            let _e2540 = t_sec_1;
                                            let _e2546 = textureSample(albedo_tex, albedo_smp, (_e2538 + vec2<f32>(0f, (-(_e2540) * 0.78f))));
                                            f1_ = _e2546;
                                            let _e2548 = base_uv;
                                            let _e2554 = t_sec_1;
                                            let _e2560 = textureSample(albedo_tex, albedo_smp, ((_e2548 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2554) * 1.24f))));
                                            f2_ = _e2560;
                                            let _e2562 = f1_;
                                            let _e2564 = f2_;
                                            let _e2568 = mix(_e2562.xyz, _e2564.xyz, vec3(0.42f));
                                            let _e2569 = f1_;
                                            let _e2571 = f2_;
                                            add_col = vec4<f32>(_e2568.x, _e2568.y, _e2568.z, clamp(max(_e2569.w, (_e2571.w * 0.85f)), 0f, 1f));
                                            let _e2583 = v_uv0_1;
                                            let _e2584 = draw;
                                            let _e2589 = t_sec_1;
                                            let _e2595 = textureSample(layer_b_tex, layer_b_smp, ((_e2583 * _e2584.tint.zw) + vec2<f32>(0f, (-(_e2589) * 0.45f))));
                                            op = _e2595;
                                            let _e2598 = add_col;
                                            let _e2600 = op;
                                            if (_e2600.w < 0.99f) {
                                                let _e2604 = op;
                                                local_35 = _e2604.w;
                                            } else {
                                                let _e2606 = op;
                                                local_35 = dot(_e2606.xyz, vec3(0.3333f));
                                            }
                                            let _e2612 = local_35;
                                            add_col.w = (_e2598.w * clamp(_e2612, 0f, 1f));
                                            let _e2620 = up_10;
                                            let _e2621 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2620, _e2621));
                                            let _e2625 = sky_col;
                                            let _e2628 = sun_col;
                                            let _e2630 = sun_above_a;
                                            foam_lit = ((_e2625 * 0.78f) + (_e2628 * (0.48f * _e2630)));
                                            let _e2635 = add_col;
                                            let _e2637 = add_col;
                                            let _e2639 = foam_lit;
                                            let _e2645 = (_e2637.xyz * clamp(_e2639, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2645.x;
                                            add_col.y = _e2645.y;
                                            add_col.z = _e2645.z;
                                        }
                                    }
                                    let _e2652 = add_col;
                                    let _e2654 = add_col;
                                    let _e2657 = v_colour_1;
                                    let _e2660 = draw;
                                    let _e2664 = v_position_1;
                                    let _e2665 = up_10;
                                    let _e2666 = haze_transmittance(_e2664, _e2665);
                                    add_lin = ((((_e2652.xyz * _e2654.w) * _e2657.w) * _e2660.up.w) * _e2666);
                                    let _e2669 = add_lin;
                                    let _e2670 = out_rgb(_e2669);
                                    out_color = vec4<f32>(_e2670.x, _e2670.y, _e2670.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2681 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2681 == kCoverage)) {
                                        {
                                            let _e2684 = t;
                                            let _e2686 = fwidth(_e2684.w);
                                            a_fw = clamp(max(_e2686, 0.0001f), 0.015f, 0.16f);
                                            let _e2693 = t;
                                            if (_e2693.w >= 0.85f) {
                                                local_36 = 1f;
                                            } else {
                                                let _e2698 = t;
                                                let _e2702 = a_fw;
                                                local_36 = clamp((((_e2698.w - 0.42f) / _e2702) + 0.5f), 0f, 1f);
                                            }
                                            let _e2710 = local_36;
                                            a2c_alpha = _e2710;
                                            let _e2711 = flags;
                                            let _e2715 = t;
                                            let _e2720 = a2c_alpha;
                                            if ((((_e2711 & kFlagAlphaTest) != 0u) && (_e2715.w < 0.42f)) || (_e2720 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e2724 = flags;
                                    if ((_e2724 & kFlagBillboard) != 0u) {
                                        let _e2728 = t;
                                        let _e2730 = t;
                                        let _e2733 = v_colour_1;
                                        let _e2742 = (_e2730.xyz * (1.85f * pow(max(_e2733.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e2742.x;
                                        t.y = _e2742.y;
                                        t.z = _e2742.z;
                                    }
                                    let _e2749 = n_geom;
                                    n_14 = _e2749;
                                    let _e2756 = flags;
                                    let _e2761 = flags;
                                    let _e2766 = flags;
                                    let _e2774 = flags;
                                    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e2756 & kFlagNormalMap) != 0u)) && ((_e2761 & kFlagBillboard) == 0u)) && ((_e2766 & 12u) != 0u)) && ((_e2774 & kFlagRoadModulate) == 0u)) {
                                        {
                                            let _e2779 = flags;
                                            let _e2786 = flags;
                                            explicit_norm_b = (((_e2779 & 1081344u) == 0u) && ((_e2786 & kFlagWaterNormalB) != 0u));
                                            let _e2792 = explicit_norm_b;
                                            if _e2792 {
                                                {
                                                    spec_slot_is_norm_b = true;
                                                }
                                            } else {
                                                let _e2794 = flags;
                                                if ((_e2794 & kFlagSpecMap) != 0u) {
                                                    {
                                                        let _e2801 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                        sp_avg = _e2801;
                                                        let _e2803 = sp_avg;
                                                        let _e2807 = sp_avg;
                                                        let _e2812 = sp_avg;
                                                        let _e2820 = sp_avg;
                                                        if ((((_e2803.z < 0.001f) && (_e2807.w > 0.995f)) && (abs((_e2812.x - 0.5f)) < 0.2f)) && (abs((_e2820.y - 0.5f)) < 0.2f)) {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2830 = flags;
                                    let _e2835 = flags;
                                    let _e2840 = draw;
                                    if (((!(kEnvProbe) && ((_e2830 & kFlagNormalMap) != 0u)) && ((_e2835 & kFlagBillboard) == 0u)) && (_e2840.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e2846 = flags;
                                                if ((_e2846 & kFlagRoad) != 0u) {
                                                    local_37 = 36f;
                                                } else {
                                                    local_37 = 32f;
                                                }
                                                let _e2853 = local_37;
                                                local_39 = _e2853;
                                            } else {
                                                let _e2854 = flags;
                                                if ((_e2854 & kFlagRoad) != 0u) {
                                                    local_38 = 95f;
                                                } else {
                                                    local_38 = 75f;
                                                }
                                                let _e2861 = local_38;
                                                local_39 = _e2861;
                                            }
                                            let _e2863 = local_39;
                                            nm_near = _e2863;
                                            if kMobileFast {
                                                let _e2865 = flags;
                                                if ((_e2865 & kFlagRoad) != 0u) {
                                                    local_40 = 64f;
                                                } else {
                                                    local_40 = 56f;
                                                }
                                                let _e2872 = local_40;
                                                local_42 = _e2872;
                                            } else {
                                                let _e2873 = flags;
                                                if ((_e2873 & kFlagRoad) != 0u) {
                                                    local_41 = 165f;
                                                } else {
                                                    local_41 = 130f;
                                                }
                                                let _e2880 = local_41;
                                                local_42 = _e2880;
                                            }
                                            let _e2882 = local_42;
                                            nm_far = _e2882;
                                            let _e2885 = nm_near;
                                            let _e2886 = nm_far;
                                            let _e2887 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e2885, _e2886, _e2887));
                                            let _e2891 = fade_nm;
                                            if (_e2891 > 0.001f) {
                                                {
                                                    let _e2899 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e2899.shadow_bias.z > 0.5f));
                                                    let _e2906 = v_uv0_1;
                                                    let _e2907 = draw;
                                                    nm_uv = (_e2906 * _e2907.tint.xy);
                                                    let _e2912 = uv0_dx_quad;
                                                    let _e2913 = draw;
                                                    nm_dx = (_e2912 * _e2913.tint.xy);
                                                    let _e2918 = uv0_dy_quad;
                                                    let _e2919 = draw;
                                                    nm_dy = (_e2918 * _e2919.tint.xy);
                                                    let _e2925 = hex_global_nm;
                                                    if _e2925 {
                                                        {
                                                            let _e2926 = use_hex;
                                                            if _e2926 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e2927 = hex_a;
                                                                            let _e2929 = hex_a;
                                                                            let _e2931 = hex_a;
                                                                            let _e2933 = nm_dx;
                                                                            let _e2934 = hex_rot_v(_e2931.cs1_, _e2933);
                                                                            let _e2935 = hex_a;
                                                                            let _e2937 = nm_dy;
                                                                            let _e2938 = hex_rot_v(_e2935.cs1_, _e2937);
                                                                            let _e2939 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2929.uv1_, _e2934, _e2938);
                                                                            let _e2946 = hex_rot_t(_e2927.cs1_, ((_e2939.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e2946;
                                                                            let _e2948 = hex_a;
                                                                            let _e2950 = hex_a;
                                                                            let _e2952 = hex_a;
                                                                            let _e2954 = nm_dx;
                                                                            let _e2955 = hex_rot_v(_e2952.cs2_, _e2954);
                                                                            let _e2956 = hex_a;
                                                                            let _e2958 = nm_dy;
                                                                            let _e2959 = hex_rot_v(_e2956.cs2_, _e2958);
                                                                            let _e2960 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2950.uv2_, _e2955, _e2959);
                                                                            let _e2967 = hex_rot_t(_e2948.cs2_, ((_e2960.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e2967;
                                                                            let _e2969 = hex_a;
                                                                            let _e2971 = hex_a;
                                                                            let _e2973 = hex_a;
                                                                            let _e2975 = nm_dx;
                                                                            let _e2976 = hex_rot_v(_e2973.cs3_, _e2975);
                                                                            let _e2977 = hex_a;
                                                                            let _e2979 = nm_dy;
                                                                            let _e2980 = hex_rot_v(_e2977.cs3_, _e2979);
                                                                            let _e2981 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2971.uv3_, _e2976, _e2980);
                                                                            let _e2988 = hex_rot_t(_e2969.cs3_, ((_e2981.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e2988;
                                                                            let _e2990 = _n1_;
                                                                            let _e2991 = hex_w_a;
                                                                            let _e2994 = _n2_;
                                                                            let _e2995 = hex_w_a;
                                                                            let _e2999 = _n3_;
                                                                            let _e3000 = hex_w_a;
                                                                            nm_dxy = (((_e2990 * _e2991.x) + (_e2994 * _e2995.y)) + (_e2999 * _e3000.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3006 = hex_blend;
                                                                    if (_e3006 < 0.999f) {
                                                                        {
                                                                            let _e3009 = nm_uv;
                                                                            let _e3010 = nm_dx;
                                                                            let _e3011 = nm_dy;
                                                                            let _e3012 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3009, _e3010, _e3011);
                                                                            let _e3019 = nm_dxy;
                                                                            let _e3020 = hex_blend;
                                                                            nm_dxy = mix(((_e3012.xy * 2f) - vec2(1f)), _e3019, vec2(_e3020));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3023 = nm_uv;
                                                                    let _e3024 = nm_dx;
                                                                    let _e3025 = nm_dy;
                                                                    let _e3026 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3023, _e3024, _e3025);
                                                                    nm_dxy = ((_e3026.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3033 = nm_uv;
                                                            let _e3034 = nm_dx;
                                                            let _e3035 = nm_dy;
                                                            let _e3036 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3033, _e3034, _e3035);
                                                            nm_dxy = ((_e3036.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3043 = n_geom;
                                                    let _e3044 = dp1_quad;
                                                    let _e3045 = dp2_quad;
                                                    let _e3046 = nm_dx;
                                                    let _e3047 = nm_dy;
                                                    let _e3048 = nm_dxy;
                                                    let _e3049 = perturb_normal_dxy_dp_duv(_e3043, _e3044, _e3045, _e3046, _e3047, _e3048);
                                                    np = _e3049;
                                                    let _e3053 = spec_slot_is_norm_b;
                                                    let _e3054 = layer_b_w;
                                                    if (_e3053 && (_e3054 > 0.01f)) {
                                                        {
                                                            let _e3058 = uv0_dx_quad;
                                                            let _e3059 = draw;
                                                            sb_dx = (_e3058 * _e3059.tint.zw);
                                                            let _e3064 = uv0_dy_quad;
                                                            let _e3065 = draw;
                                                            sb_dy = (_e3064 * _e3065.tint.zw);
                                                            let _e3071 = hex_global_nm;
                                                            let _e3072 = use_hex;
                                                            if (_e3071 && _e3072) {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3074 = hex_b;
                                                                            let _e3076 = hex_b;
                                                                            let _e3078 = hex_b;
                                                                            let _e3080 = sb_dx;
                                                                            let _e3081 = hex_rot_v(_e3078.cs1_, _e3080);
                                                                            let _e3082 = hex_b;
                                                                            let _e3084 = sb_dy;
                                                                            let _e3085 = hex_rot_v(_e3082.cs1_, _e3084);
                                                                            let _e3086 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3076.uv1_, _e3081, _e3085);
                                                                            let _e3093 = hex_rot_t(_e3074.cs1_, ((_e3086.xy * 2f) - vec2(1f)));
                                                                            _n1_1 = _e3093;
                                                                            let _e3095 = hex_b;
                                                                            let _e3097 = hex_b;
                                                                            let _e3099 = hex_b;
                                                                            let _e3101 = sb_dx;
                                                                            let _e3102 = hex_rot_v(_e3099.cs2_, _e3101);
                                                                            let _e3103 = hex_b;
                                                                            let _e3105 = sb_dy;
                                                                            let _e3106 = hex_rot_v(_e3103.cs2_, _e3105);
                                                                            let _e3107 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3097.uv2_, _e3102, _e3106);
                                                                            let _e3114 = hex_rot_t(_e3095.cs2_, ((_e3107.xy * 2f) - vec2(1f)));
                                                                            _n2_1 = _e3114;
                                                                            let _e3116 = hex_b;
                                                                            let _e3118 = hex_b;
                                                                            let _e3120 = hex_b;
                                                                            let _e3122 = sb_dx;
                                                                            let _e3123 = hex_rot_v(_e3120.cs3_, _e3122);
                                                                            let _e3124 = hex_b;
                                                                            let _e3126 = sb_dy;
                                                                            let _e3127 = hex_rot_v(_e3124.cs3_, _e3126);
                                                                            let _e3128 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3118.uv3_, _e3123, _e3127);
                                                                            let _e3135 = hex_rot_t(_e3116.cs3_, ((_e3128.xy * 2f) - vec2(1f)));
                                                                            _n3_1 = _e3135;
                                                                            let _e3137 = _n1_1;
                                                                            let _e3138 = hex_w_b;
                                                                            let _e3141 = _n2_1;
                                                                            let _e3142 = hex_w_b;
                                                                            let _e3146 = _n3_1;
                                                                            let _e3147 = hex_w_b;
                                                                            nm_b_dxy = (((_e3137 * _e3138.x) + (_e3141 * _e3142.y)) + (_e3146 * _e3147.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3153 = hex_blend;
                                                                    if (_e3153 < 0.999f) {
                                                                        {
                                                                            let _e3156 = uv_b_saved;
                                                                            let _e3157 = sb_dx;
                                                                            let _e3158 = sb_dy;
                                                                            let _e3159 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3156, _e3157, _e3158);
                                                                            let _e3166 = nm_b_dxy;
                                                                            let _e3167 = hex_blend;
                                                                            nm_b_dxy = mix(((_e3159.xy * 2f) - vec2(1f)), _e3166, vec2(_e3167));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3170 = uv_b_saved;
                                                                    let _e3171 = sb_dx;
                                                                    let _e3172 = sb_dy;
                                                                    let _e3173 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3170, _e3171, _e3172);
                                                                    nm_b_dxy = ((_e3173.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                            let _e3180 = n_geom;
                                                            let _e3181 = dp1_quad;
                                                            let _e3182 = dp2_quad;
                                                            let _e3183 = sb_dx;
                                                            let _e3184 = sb_dy;
                                                            let _e3185 = nm_b_dxy;
                                                            let _e3186 = perturb_normal_dxy_dp_duv(_e3180, _e3181, _e3182, _e3183, _e3184, _e3185);
                                                            np_b = _e3186;
                                                            let _e3188 = np;
                                                            let _e3189 = np_b;
                                                            let _e3190 = layer_b_w;
                                                            np = normalize(mix(_e3188, _e3189, vec3(_e3190)));
                                                        }
                                                    }
                                                    let _e3194 = spec_slot_is_norm_b;
                                                    let _e3196 = flags;
                                                    let _e3201 = layer_b_w;
                                                    let _e3204 = layer_c_w;
                                                    if ((!(_e3194) && ((_e3196 & kFlagRoad) != 0u)) && ((_e3201 > 0.01f) || (_e3204 > 0.01f))) {
                                                        {
                                                            let _e3209 = nm_strength;
                                                            let _e3212 = layer_b_w;
                                                            let _e3216 = layer_c_w;
                                                            nm_strength = (_e3209 * (mix(1f, 0.58f, _e3212) * mix(1f, 0.45f, _e3216)));
                                                        }
                                                    }
                                                    let _e3220 = n_geom;
                                                    let _e3221 = np;
                                                    let _e3222 = fade_nm;
                                                    let _e3223 = nm_strength;
                                                    n_14 = normalize(mix(_e3220, _e3221, vec3((_e3222 * _e3223))));
                                                }
                                            }
                                        }
                                    }
                                    let _e3231 = flags;
                                    let _e3236 = spec_slot_is_norm_b;
                                    let _e3239 = flags;
                                    let _e3244 = flags;
                                    let _e3252 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3231 & kFlagSpecMap) != 0u)) && !(_e3236)) && ((_e3239 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3244 & 12u) != 0u)) && ((_e3252 & kFlagNormalMap) != 0u))));
                                    let _e3260 = has_real_spec;
                                    if _e3260 {
                                        {
                                            let _e3261 = v_uv0_1;
                                            let _e3262 = draw;
                                            sp_uv = (_e3261 * _e3262.tint.xy);
                                            let _e3267 = uv0_dx_quad;
                                            let _e3268 = draw;
                                            sp_dx = (_e3267 * _e3268.tint.xy);
                                            let _e3273 = uv0_dy_quad;
                                            let _e3274 = draw;
                                            sp_dy = (_e3273 * _e3274.tint.xy);
                                            let _e3282 = frame;
                                            let _e3288 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3282.shadow_bias.z > 0.5f)) && _e3288) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3290 = hex_a;
                                                            let _e3292 = hex_a;
                                                            let _e3294 = sp_dx;
                                                            let _e3295 = hex_rot_v(_e3292.cs1_, _e3294);
                                                            let _e3296 = hex_a;
                                                            let _e3298 = sp_dy;
                                                            let _e3299 = hex_rot_v(_e3296.cs1_, _e3298);
                                                            let _e3300 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3290.uv1_, _e3295, _e3299);
                                                            _s1_ = _e3300;
                                                            let _e3302 = hex_a;
                                                            let _e3304 = hex_a;
                                                            let _e3306 = sp_dx;
                                                            let _e3307 = hex_rot_v(_e3304.cs2_, _e3306);
                                                            let _e3308 = hex_a;
                                                            let _e3310 = sp_dy;
                                                            let _e3311 = hex_rot_v(_e3308.cs2_, _e3310);
                                                            let _e3312 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3302.uv2_, _e3307, _e3311);
                                                            _s2_ = _e3312;
                                                            let _e3314 = hex_a;
                                                            let _e3316 = hex_a;
                                                            let _e3318 = sp_dx;
                                                            let _e3319 = hex_rot_v(_e3316.cs3_, _e3318);
                                                            let _e3320 = hex_a;
                                                            let _e3322 = sp_dy;
                                                            let _e3323 = hex_rot_v(_e3320.cs3_, _e3322);
                                                            let _e3324 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3314.uv3_, _e3319, _e3323);
                                                            _s3_ = _e3324;
                                                            let _e3326 = _s1_;
                                                            let _e3327 = hex_w_a;
                                                            let _e3330 = _s2_;
                                                            let _e3331 = hex_w_a;
                                                            let _e3335 = _s3_;
                                                            let _e3336 = hex_w_a;
                                                            sp_sample = (((_e3326 * _e3327.x) + (_e3330 * _e3331.y)) + (_e3335 * _e3336.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e3342 = hex_blend;
                                                    if (_e3342 < 0.999f) {
                                                        {
                                                            let _e3345 = sp_uv;
                                                            let _e3346 = sp_dx;
                                                            let _e3347 = sp_dy;
                                                            let _e3348 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3345, _e3346, _e3347);
                                                            let _e3349 = sp_sample;
                                                            let _e3350 = hex_blend;
                                                            sp_sample = mix(_e3348, _e3349, vec4(_e3350));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3353 = sp_uv;
                                                    let _e3354 = sp_dx;
                                                    let _e3355 = sp_dy;
                                                    let _e3356 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3353, _e3354, _e3355);
                                                    sp_sample = _e3356;
                                                }
                                            }
                                            let _e3357 = sp_sample;
                                            spec_mask = dot(_e3357.xyz, vec3(0.3333f));
                                        }
                                    }
                                    let _e3368 = flags;
                                    if ((_e3368 & 1097776u) == 0u) {
                                        {
                                            let _e3381 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3381.params.w));
                                            let _e3387 = lmp;
                                            let _e3392 = lmp;
                                            if ((_e3387.y < -0.01f) && (_e3392.y >= -4.5f)) {
                                                {
                                                    let _e3398 = lmp;
                                                    refl_strength = -(_e3398.y);
                                                    let _e3401 = flags;
                                                    let _e3405 = lmp;
                                                    let _e3410 = lmp;
                                                    if ((((_e3401 & kFlagLightMap) != 0u) && (_e3405.x > 0.01f)) && (_e3410.x <= 6f)) {
                                                        let _e3415 = lmp;
                                                        lm_scale = _e3415.x;
                                                    }
                                                }
                                            } else {
                                                let _e3417 = flags;
                                                let _e3421 = lmp;
                                                let _e3426 = lmp;
                                                if ((((_e3417 & kFlagLightMap) != 0u) && (_e3421.x > 0.01f)) && (_e3426.x <= 6f)) {
                                                    {
                                                        let _e3431 = lmp;
                                                        lm_scale = _e3431.x;
                                                        let _e3433 = lmp;
                                                        let _e3437 = lmp;
                                                        if ((_e3433.y >= 0f) && (_e3437.y <= 0.5f)) {
                                                            let _e3442 = lmp;
                                                            ao_floor = _e3442.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3446 = flags;
                                    let _e3450 = flags;
                                    if (((_e3446 & kFlagAoMap) != 0u) && ((_e3450 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3455 = ao_floor;
                                            let _e3457 = ao_floor;
                                            let _e3459 = v_uv2_1;
                                            let _e3460 = textureSample(ao_map_tex, ao_map_smp, _e3459);
                                            ao = (_e3455 + ((1f - _e3457) * _e3460.y));
                                        }
                                    }
                                    let _e3464 = n_14;
                                    let _e3465 = sun_8;
                                    ndl = max(dot(_e3464, _e3465), 0f);
                                    let _e3472 = flags;
                                    is_bb_shadow = ((_e3472 & kFlagBillboard) != 0u);
                                    let _e3477 = shadow_scale;
                                    let _e3480 = is_bb_shadow;
                                    let _e3481 = ndl;
                                    if ((_e3477 > 0.001f) && (_e3480 || (_e3481 > 0f))) {
                                        {
                                            let _e3486 = v_position_1;
                                            let _e3487 = is_bb_shadow;
                                            if _e3487 {
                                                let _e3488 = up_10;
                                                local_43 = _e3488;
                                            } else {
                                                let _e3489 = n_geom;
                                                local_43 = _e3489;
                                            }
                                            let _e3491 = local_43;
                                            let _e3492 = is_bb_shadow;
                                            let _e3494 = blend_2;
                                            let _e3499 = blend_2;
                                            let _e3502 = is_bb_shadow;
                                            let _e3504 = eye_dist;
                                            let _e3509 = sun_shadow(_e3486, _e3491, (!(_e3492) && (_e3494 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3499 == kCoverage)) || _e3502) || (kMobileFast && (_e3504 > 32f))));
                                            s_val = _e3509;
                                            let _e3511 = is_bb_shadow;
                                            if _e3511 {
                                                let _e3514 = s_val;
                                                local_44 = mix(0.32f, 1f, _e3514);
                                            } else {
                                                let _e3516 = s_val;
                                                local_44 = _e3516;
                                            }
                                            let _e3518 = local_44;
                                            raw_shade = _e3518;
                                        }
                                    }
                                    let _e3520 = raw_shade;
                                    let _e3521 = shadow_scale;
                                    shade = mix(1f, _e3520, _e3521);
                                    let _e3524 = frame;
                                    if (_e3524.sun_color.w >= 0f) {
                                        let _e3529 = frame;
                                        local_45 = max(_e3529.car_light_top.w, 0.01f);
                                    } else {
                                        local_45 = 1f;
                                    }
                                    let _e3536 = local_45;
                                    ibl_amb = _e3536;
                                    let _e3538 = flags;
                                    let _e3547 = flags;
                                    is_prop_pix = (((_e3538 & 896u) != 0u) && ((_e3547 & kFlagBillboard) == 0u));
                                    let _e3553 = is_prop_pix;
                                    if _e3553 {
                                        let _e3555 = sky_col;
                                        let _e3558 = gnd_col;
                                        local_46 = ((0.7f * _e3555) + (0.3f * _e3558));
                                    } else {
                                        let _e3561 = gnd_col;
                                        let _e3562 = sky_col;
                                        let _e3565 = n_14;
                                        let _e3566 = up_10;
                                        local_46 = mix(_e3561, _e3562, vec3((0.5f + (0.5f * dot(_e3565, _e3566)))));
                                    }
                                    let _e3573 = local_46;
                                    hemi_amb = _e3573;
                                    let _e3575 = draw;
                                    let _e3578 = draw;
                                    emissive_force = clamp(((_e3575.params.z - floor((_e3578.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e3591 = flags;
                                    has_lm = ((_e3591 & kFlagLightMap) != 0u);
                                    let _e3596 = flags;
                                    has_em = ((_e3596 & kFlagEmissiveMap) != 0u);
                                    let _e3604 = has_lm;
                                    if _e3604 {
                                        {
                                            let _e3605 = frame;
                                            let _e3608 = emissive_force;
                                            lm_gain = max(_e3605.sky_color.w, _e3608);
                                            let _e3611 = lm_gain;
                                            if (_e3611 > 0.002f) {
                                                {
                                                    let _e3614 = v_uv2_1;
                                                    let _e3615 = sample_light_map_clamp(_e3614);
                                                    let _e3617 = lm_gain;
                                                    let _e3618 = lm_scale;
                                                    lm_irrad = (_e3615.xyz * (_e3617 * _e3618));
                                                }
                                            }
                                        }
                                    }
                                    let _e3621 = blend_2;
                                    let _e3623 = flags;
                                    let _e3633 = flags;
                                    is_terrain_or_road = (((_e3621 == kOpaque) && ((_e3623 & 1048588u) != 0u)) && ((_e3633 & 229424u) == 0u));
                                    let _e3648 = is_terrain_or_road;
                                    let _e3649 = v_colour_1;
                                    if (_e3648 && (_e3649.w < 0.995f)) {
                                        let _e3654 = v_colour_1;
                                        let _e3656 = v_colour_1;
                                        local_47 = (_e3654.w * _e3656.w);
                                    } else {
                                        local_47 = 1f;
                                    }
                                    let _e3661 = local_47;
                                    vcol_a_dark = _e3661;
                                    let _e3663 = t;
                                    let _e3665 = vcol_a_dark;
                                    albedo_shaded = (_e3663.xyz * _e3665);
                                    let _e3668 = sun_col;
                                    let _e3669 = ndl;
                                    let _e3671 = shade;
                                    let _e3673 = hemi_amb;
                                    let _e3675 = ao;
                                    let _e3677 = lm_irrad;
                                    light = (((((_e3668 * _e3669) * _e3671) + _e3673) * _e3675) + _e3677);
                                    let _e3680 = albedo_shaded;
                                    let _e3681 = light;
                                    let _e3683 = draw;
                                    colour_4 = ((_e3680 * _e3681) * _e3683.up.w);
                                    let _e3688 = flags;
                                    is_tree_foliage = ((_e3688 & 393216u) == 393216u);
                                    let _e3698 = flags;
                                    let _e3702 = is_tree_foliage;
                                    is_foliage_sss = (((_e3698 & kFlagBillboard) != 0u) || _e3702);
                                    let _e3705 = is_foliage_sss;
                                    if _e3705 {
                                        {
                                            let _e3706 = up_10;
                                            let _e3707 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3706, _e3707), 0f, 1f);
                                            let _e3715 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3715);
                                            let _e3718 = sss_vis;
                                            if (_e3718 > 0.001f) {
                                                {
                                                    let _e3721 = view;
                                                    let _e3722 = sun_8;
                                                    bs_d = clamp(dot(_e3721, -(_e3722)), 0f, 1f);
                                                    let _e3729 = bs_d;
                                                    let _e3730 = bs_d;
                                                    let _e3732 = bs_d;
                                                    back_scatter = ((_e3729 * _e3730) * _e3732);
                                                    let _e3735 = n_14;
                                                    let _e3737 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3735), _e3737) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3747 = flags;
                                                    if ((_e3747 & kFlagBillboard) != 0u) {
                                                        local_48 = 0.42f;
                                                    } else {
                                                        local_48 = 0.3f;
                                                    }
                                                    let _e3754 = local_48;
                                                    let _e3755 = sss_vis;
                                                    sss_gain = (_e3754 * _e3755);
                                                    let _e3758 = t;
                                                    let _e3765 = sun_col;
                                                    let _e3767 = back_scatter;
                                                    let _e3770 = rim_wrap;
                                                    let _e3777 = shade;
                                                    let _e3780 = sss_gain;
                                                    let _e3782 = ao;
                                                    fol_sss = ((((((_e3758.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3765) * ((_e3767 * 0.72f) + (_e3770 * 0.28f))) * mix(0.25f, 1f, _e3777)) * _e3780) * _e3782);
                                                    let _e3785 = colour_4;
                                                    let _e3786 = fol_sss;
                                                    let _e3787 = draw;
                                                    colour_4 = (_e3785 + (_e3786 * _e3787.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3800 = flags;
                                    let _e3805 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e3800 & kFlagRoad) != 0u)) && ((_e3805 & kFlagBillboard) == 0u));
                                    let _e3811 = is_road_pix;
                                    if _e3811 {
                                        {
                                            let _e3812 = t;
                                            let _e3814 = t;
                                            rb_ratio = (_e3812.x / max(_e3814.z, 0.02f));
                                            let _e3820 = t;
                                            let _e3822 = t;
                                            gb_ratio = (_e3820.y / max(_e3822.z, 0.02f));
                                            let _e3828 = t;
                                            let _e3830 = t;
                                            rg_ratio = (_e3828.x / max(_e3830.y, 0.02f));
                                            let _e3838 = rb_ratio;
                                            let _e3842 = gb_ratio;
                                            let _e3848 = rg_ratio;
                                            ochre_mask = ((smoothstep(1.35f, 1.9f, _e3838) * smoothstep(1.12f, 1.45f, _e3842)) * (1f - smoothstep(1.75f, 2.35f, _e3848)));
                                            let _e3853 = has_real_spec;
                                            if _e3853 {
                                                let _e3854 = ochre_mask;
                                                local_49 = (_e3854 * 0.35f);
                                            } else {
                                                let _e3857 = ochre_mask;
                                                local_49 = _e3857;
                                            }
                                            let _e3859 = local_49;
                                            dirt_road = _e3859;
                                            let _e3863 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e3863));
                                            let _e3869 = layer_b_w;
                                            let _e3873 = layer_c_w;
                                            let _e3876 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e3869) * mix(1f, 0.26f, _e3873)) * _e3876);
                                            let _e3880 = layer_b_w;
                                            let _e3884 = layer_c_w;
                                            let _e3889 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e3880) * mix(1f, 0.22f, _e3884)) * mix(1f, 0.35f, _e3889));
                                            if kEnableSsr {
                                                let _e3894 = spec_mask;
                                                let _e3897 = road_spec_mod;
                                                let _e3899 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e3894)) * _e3897) * _e3899), 0.02f, 0.44f);
                                            }
                                            let _e3907 = up_10;
                                            let _e3908 = sun_8;
                                            let _e3912 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e3907, _e3908)) * (1f - clamp(_e3912.sky_color.w, 0f, 1f)));
                                            let _e3921 = road_day;
                                            if (_e3921 > 0.001f) {
                                                {
                                                    let _e3924 = n_14;
                                                    let _e3925 = view;
                                                    nv_road = clamp(dot(_e3924, _e3925), 0f, 1f);
                                                    let _e3931 = view;
                                                    let _e3933 = n_14;
                                                    road_refl_dir = reflect(-(_e3931), _e3933);
                                                    let _e3936 = road_refl_dir;
                                                    let _e3937 = sun_8;
                                                    rs_dot = max(dot(_e3936, _e3937), 0f);
                                                    let _e3942 = rs_dot;
                                                    let _e3943 = rs_dot;
                                                    rs2_ = (_e3942 * _e3943);
                                                    if kMobileFast {
                                                        let _e3946 = rs2_;
                                                        let _e3947 = rs2_;
                                                        local_50 = (_e3946 * _e3947);
                                                    } else {
                                                        let _e3949 = rs_dot;
                                                        local_50 = pow(_e3949, 4.5f);
                                                    }
                                                    let _e3953 = local_50;
                                                    road_sun_align = _e3953;
                                                    let _e3955 = sky_col;
                                                    let _e3956 = ibl_amb;
                                                    let _e3960 = frame;
                                                    let _e3966 = frame;
                                                    let _e3971 = sun_col;
                                                    let _e3975 = road_sun_align;
                                                    road_env_col = mix((((_e3955 * _e3956) * 1.15f) + (_e3960.fog_color.xyz * 0.35f)), max((_e3966.fog_scatter.xyz * 1.45f), (_e3971 * 0.85f)), vec3(_e3975));
                                                    let _e3980 = nv_road;
                                                    omv_rd = (1f - _e3980);
                                                    let _e3983 = omv_rd;
                                                    let _e3984 = omv_rd;
                                                    omv_rd2_ = (_e3983 * _e3984);
                                                    let _e3989 = omv_rd2_;
                                                    let _e3990 = omv_rd2_;
                                                    let _e3994 = road_layer_spec;
                                                    let _e3996 = road_spec_mod;
                                                    let _e4000 = shade;
                                                    let _e4003 = ao;
                                                    let _e4005 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e3989 * _e3990))) * _e3994) * _e3996) * mix(0.45f, 1f, _e4000)) * _e4003) * _e4005);
                                                    let _e4008 = colour_4;
                                                    let _e4009 = road_env_col;
                                                    let _e4010 = road_env_fres;
                                                    let _e4012 = draw;
                                                    colour_4 = (_e4008 + ((_e4009 * _e4010) * _e4012.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4021 = refl_strength;
                                    let _e4025 = flags;
                                    if (((kWorldPassMode != 2i) && (_e4021 > 0.01f)) && ((_e4025 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4032 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e4032, 0f, 1f)));
                                            let _e4038 = is_road_pix;
                                            if (kEnableSsr && !(_e4038)) {
                                                let _e4043 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e4043)), 0.3f, 0.68f);
                                            }
                                            let _e4049 = n_14;
                                            let _e4050 = view;
                                            nv_r = clamp(dot(_e4049, _e4050), 0f, 1f);
                                            let _e4056 = view;
                                            let _e4058 = n_14;
                                            r_dir_1 = reflect(-(_e4056), _e4058);
                                            let _e4061 = r_dir_1;
                                            let _e4062 = up_10;
                                            r_up_1 = dot(_e4061, _e4062);
                                            let _e4065 = r_up_1;
                                            if (_e4065 < 0.04f) {
                                                let _e4068 = r_dir_1;
                                                let _e4069 = up_10;
                                                let _e4071 = r_up_1;
                                                r_dir_1 = normalize((_e4068 + (_e4069 * (0.04f - _e4071))));
                                            }
                                            let _e4078 = refl_strength;
                                            refl_mip = mix(2.5f, 1.2f, clamp((_e4078 * 0.45f), 0f, 1f));
                                            let _e4086 = frame;
                                            if (_e4086.shadow_far_bias.z > 0.5f) {
                                                let _e4091 = r_dir_1;
                                                let _e4092 = render_to_game_dir(_e4091);
                                                let _e4093 = refl_mip;
                                                let _e4094 = textureSampleLevel(environment_tex, environment_smp, _e4092, _e4093);
                                                let _e4097 = sanitize_hdr(_e4094.xyz, 32f);
                                                local_51 = _e4097;
                                            } else {
                                                let _e4098 = gnd_col;
                                                let _e4099 = sky_col;
                                                let _e4103 = r_dir_1;
                                                let _e4104 = up_10;
                                                let _e4109 = ibl_amb;
                                                local_51 = (mix(_e4098, _e4099, vec3(smoothstep(-0.08f, 0.35f, dot(_e4103, _e4104)))) * _e4109);
                                            }
                                            let _e4112 = local_51;
                                            env_refl = _e4112;
                                            let _e4114 = n_14;
                                            let _e4115 = up_10;
                                            up_fac = clamp(((dot(_e4114, _e4115) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4125 = gnd_col;
                                            let _e4126 = sky_col;
                                            let _e4129 = up_fac;
                                            let _e4134 = ibl_amb;
                                            bounce_floor = ((mix(_e4125, _e4126, vec3((0.25f + (0.55f * _e4129)))) * _e4134) * 0.72f);
                                            let _e4139 = env_refl;
                                            let _e4140 = bounce_floor;
                                            env_refl = max(_e4139, _e4140);
                                            let _e4143 = nv_r;
                                            omv_r = (1f - _e4143);
                                            let _e4148 = omv_r;
                                            let _e4149 = omv_r;
                                            let _e4151 = omv_r;
                                            let _e4155 = refl_mask;
                                            let _e4157 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4148 * _e4149) * _e4151))) * _e4155) * clamp((_e4157 * 0.42f), 0.18f, 0.88f));
                                            let _e4165 = hemi_amb;
                                            let _e4168 = up_fac;
                                            let _e4172 = refl_mask;
                                            satin_sheen = ((_e4165 * (0.07f + (0.08f * _e4168))) * _e4172);
                                            let _e4175 = colour_4;
                                            let _e4176 = env_refl;
                                            let _e4177 = fres_refl;
                                            let _e4181 = shade;
                                            let _e4184 = satin_sheen;
                                            let _e4186 = ao;
                                            let _e4188 = draw;
                                            colour_4 = (_e4175 + (((((_e4176 * _e4177) * mix(0.62f, 1f, _e4181)) + _e4184) * _e4186) * _e4188.up.w));
                                        }
                                    }
                                    let _e4193 = ndl;
                                    let _e4196 = flags;
                                    if ((_e4193 > 0f) && ((_e4196 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4201 = view;
                                            let _e4202 = sun_8;
                                            let _e4203 = safe_half_vec(_e4201, _e4202);
                                            h_v = _e4203;
                                            let _e4205 = n_14;
                                            let _e4206 = view;
                                            nv_s = clamp(dot(_e4205, _e4206), 0f, 1f);
                                            let _e4213 = nv_s;
                                            omv_s = (1f - _e4213);
                                            let _e4216 = omv_s;
                                            let _e4217 = omv_s;
                                            omv_s2_ = (_e4216 * _e4217);
                                            let _e4220 = is_road_pix;
                                            if _e4220 {
                                                {
                                                    let _e4225 = flags;
                                                    if ((_e4225 & 16400u) == 0u) {
                                                        {
                                                            let _e4232 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4232.params.w));
                                                            let _e4238 = rp;
                                                            let _e4242 = rp;
                                                            let _e4247 = rp;
                                                            let _e4252 = rp;
                                                            if ((((_e4238.x > 0.01f) && (_e4242.x <= 4f)) && (_e4247.y >= 4f)) && (_e4252.y <= 256f)) {
                                                                {
                                                                    let _e4257 = rp;
                                                                    road_spec_scale = _e4257.x;
                                                                    let _e4259 = rp;
                                                                    road_gloss = _e4259.y;
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e4261 = road_gloss;
                                                    let _e4262 = road_layer_gloss;
                                                    eff_gloss = max((_e4261 * _e4262), 6f);
                                                    if kMobileFast {
                                                        let _e4269 = omv_s2_;
                                                        let _e4270 = omv_s2_;
                                                        local_52 = (_e4269 * _e4270);
                                                    } else {
                                                        let _e4272 = omv_s;
                                                        local_52 = pow(_e4272, 3.5f);
                                                    }
                                                    let _e4276 = local_52;
                                                    fres_r = (0.05f + (0.42f * _e4276));
                                                    let _e4280 = n_14;
                                                    let _e4281 = h_v;
                                                    nh_r = clamp(dot(_e4280, _e4281), 0f, 1f);
                                                    let _e4289 = ndl;
                                                    let _e4293 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4289) * mix(0.55f, 1f, _e4293));
                                                    let _e4297 = nh_r;
                                                    let _e4298 = eff_gloss;
                                                    let _e4299 = safe_spec_pow(_e4297, _e4298);
                                                    let _e4303 = nh_r;
                                                    let _e4304 = eff_gloss;
                                                    let _e4309 = safe_spec_pow(_e4303, max((_e4304 * 0.18f), 3.5f));
                                                    let _e4314 = road_spec_scale;
                                                    let _e4318 = road_layer_spec;
                                                    let _e4320 = fres_r;
                                                    let _e4322 = spec_mask;
                                                    let _e4324 = road_spec_mod;
                                                    let _e4326 = road_sun_vis;
                                                    let _e4328 = shade;
                                                    spec_r = (((((((((f32(_e4299) * 0.68f) + (f32(_e4309) * 0.26f)) * (_e4314 / 0.72f)) * _e4318) * _e4320) * _e4322) * _e4324) * _e4326) * _e4328);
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
                                                        nh_g = clamp(dot(_e4346, _e4347), 0f, 1f);
                                                        let _e4355 = omv_s2_;
                                                        let _e4356 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4355 * _e4356)));
                                                        let _e4361 = nh_g;
                                                        let _e4363 = safe_spec_pow(_e4361, 6.5f);
                                                        let _e4367 = nh_g;
                                                        let _e4369 = safe_spec_pow(_e4367, 36f);
                                                        let _e4374 = fres_g;
                                                        let _e4376 = refl_mask;
                                                        let _e4378 = ndl;
                                                        let _e4380 = shade;
                                                        spec_g = ((((((f32(_e4363) * 0.42f) + (f32(_e4369) * 0.48f)) * _e4374) * _e4376) * _e4378) * _e4380);
                                                        let _e4383 = colour_4;
                                                        let _e4384 = sun_col;
                                                        let _e4385 = spec_g;
                                                        let _e4387 = draw;
                                                        colour_4 = (_e4383 + ((_e4384 * _e4385) * _e4387.up.w));
                                                    }
                                                } else {
                                                    let _e4392 = has_real_spec;
                                                    if _e4392 {
                                                        {
                                                            let _e4395 = layer_b_w;
                                                            let _e4399 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4395) * mix(1f, 0.36f, _e4399));
                                                            let _e4405 = layer_b_w;
                                                            let _e4408 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4405 * 0.72f) + (_e4408 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4419 = spec_mask;
                                                                let _e4422 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4419)) * _e4422), 0f, 0.13f);
                                                            }
                                                            let _e4429 = omv_s2_;
                                                            let _e4430 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4429 * _e4430)));
                                                            let _e4435 = n_14;
                                                            let _e4436 = h_v;
                                                            let _e4438 = terrain_layer_gloss;
                                                            let _e4439 = safe_spec_pow(dot(_e4435, _e4436), _e4438);
                                                            let _e4441 = fres;
                                                            let _e4443 = spec_mask;
                                                            let _e4445 = terrain_layer_spec;
                                                            let _e4447 = ndl;
                                                            let _e4449 = shade;
                                                            spec = ((((((f32(_e4439) * _e4441) * _e4443) * _e4445) * _e4447) * _e4449) * 0.22f);
                                                            let _e4454 = colour_4;
                                                            let _e4455 = sun_col;
                                                            let _e4456 = spec;
                                                            let _e4458 = draw;
                                                            colour_4 = (_e4454 + ((_e4455 * _e4456) * _e4458.up.w));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if kMobileFast {
                                        local_53 = 6i;
                                    } else {
                                        local_53 = 24i;
                                    }
                                    let _e4466 = local_53;
                                    hl_cap = _e4466;
                                    let _e4468 = headlights;
                                    let _e4474 = hl_cap;
                                    hl_count = min(i32((_e4468.count_night.x + 0.5f)), _e4474);
                                    let _e4477 = headlights;
                                    hl_night = _e4477.count_night.y;
                                    let _e4482 = hl_count;
                                    let _e4486 = hl_night;
                                    if ((!(kEnvProbe) && (_e4482 > 0i)) && (_e4486 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4495 = i_5;
                                                let _e4496 = hl_count;
                                                if !((_e4495 < _e4496)) {
                                                    break;
                                                }
                                                {
                                                    let _e4502 = i_5;
                                                    let _e4505 = headlights.beams[_e4502];
                                                    origin_1 = _e4505.origin_range.xyz;
                                                    let _e4509 = i_5;
                                                    let _e4512 = headlights.beams[_e4509];
                                                    range_1 = _e4512.origin_range.w;
                                                    let _e4516 = v_position_1;
                                                    let _e4517 = origin_1;
                                                    to_p_1 = (_e4516 - _e4517);
                                                    let _e4520 = to_p_1;
                                                    let _e4521 = to_p_1;
                                                    d2_1 = dot(_e4520, _e4521);
                                                    let _e4524 = d2_1;
                                                    let _e4525 = range_1;
                                                    let _e4526 = range_1;
                                                    let _e4529 = d2_1;
                                                    if ((_e4524 >= (_e4525 * _e4526)) || (_e4529 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4533 = i_5;
                                                    let _e4536 = headlights.beams[_e4533];
                                                    bdir_1 = _e4536.dir_power.xyz;
                                                    let _e4540 = to_p_1;
                                                    let _e4541 = bdir_1;
                                                    fwd_dot = dot(_e4540, _e4541);
                                                    let _e4544 = fwd_dot;
                                                    if (_e4544 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4547 = i_5;
                                                    let _e4550 = headlights.beams[_e4547];
                                                    let _e4552 = v_position_1;
                                                    c_15 = (_e4550.proj * vec4<f32>(_e4552.x, _e4552.y, _e4552.z, 1f));
                                                    let _e4560 = c_15;
                                                    if (_e4560.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4564 = c_15;
                                                    let _e4566 = c_15;
                                                    buv_1 = (((_e4564.xy / vec2(_e4566.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4576 = buv_1;
                                                    let _e4580 = buv_1;
                                                    let _e4585 = buv_1;
                                                    let _e4590 = buv_1;
                                                    if ((((_e4576.x <= 0f) || (_e4580.x >= 1f)) || (_e4585.y <= 0f)) || (_e4590.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4595 = buv_1;
                                                    let _e4596 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4595);
                                                    ck_1 = _e4596;
                                                    let _e4598 = ck_1;
                                                    let _e4600 = ck_1;
                                                    let _e4603 = ck_1;
                                                    let _e4606 = ck_1;
                                                    pattern_1 = (max(max(_e4598.x, _e4600.y), _e4603.z) * max(_e4606.w, 0.25f));
                                                    let _e4612 = d2_1;
                                                    dist_1 = sqrt(_e4612);
                                                    let _e4616 = dist_1;
                                                    let _e4617 = range_1;
                                                    att_1 = pow(clamp((1f - (_e4616 / _e4617)), 0f, 1f), 1.35f);
                                                    let _e4628 = buv_1;
                                                    let _e4634 = buv_1;
                                                    let _e4641 = buv_1;
                                                    let _e4648 = buv_1;
                                                    edge_1 = (((smoothstep(0f, 0.08f, _e4628.x) * (1f - smoothstep(0.92f, 1f, _e4634.x))) * smoothstep(0f, 0.08f, _e4641.y)) * (1f - smoothstep(0.92f, 1f, _e4648.y)));
                                                    let _e4654 = n_14;
                                                    let _e4655 = to_p_1;
                                                    let _e4657 = dist_1;
                                                    nl_hl_1 = dot(_e4654, vec3<f32>((-(_e4655) / vec3(_e4657))));
                                                    let _e4666 = nl_hl_1;
                                                    let _e4670 = nl_hl_1;
                                                    facing_1 = (smoothstep(-0.05f, 0.02f, _e4666) * mix(0.35f, 1f, clamp(_e4670, 0f, 1f)));
                                                    let _e4677 = hl_sum;
                                                    let _e4678 = i_5;
                                                    let _e4681 = headlights.beams[_e4678];
                                                    let _e4684 = pattern_1;
                                                    let _e4686 = att_1;
                                                    let _e4688 = edge_1;
                                                    let _e4690 = facing_1;
                                                    let _e4692 = i_5;
                                                    let _e4695 = headlights.beams[_e4692];
                                                    hl_sum = (_e4677 + (((((_e4681.color.xyz * _e4684) * _e4686) * _e4688) * _e4690) * _e4695.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4499 = i_5;
                                                    i_5 = (_e4499 + 1i);
                                                }
                                            }
                                            let _e4700 = colour_4;
                                            let _e4701 = albedo_shaded;
                                            let _e4702 = hl_sum;
                                            let _e4704 = hl_night;
                                            let _e4706 = draw;
                                            colour_4 = (_e4700 + (((_e4701 * _e4702) * _e4704) * _e4706.up.w));
                                        }
                                    }
                                    if kMobileFast {
                                        local_54 = 2i;
                                    } else {
                                        local_54 = 6i;
                                    }
                                    let _e4714 = local_54;
                                    dyn_cap = _e4714;
                                    let _e4716 = frame;
                                    let _e4723 = dyn_cap;
                                    dyn_count = clamp(i32((_e4716.dyn_light_meta.x + 0.5f)), 0i, _e4723);
                                    let _e4727 = dyn_count;
                                    let _e4731 = flags;
                                    if ((!(kEnvProbe) && (_e4727 > 0i)) && ((_e4731 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4742 = is_road_pix;
                                            if _e4742 {
                                                local_55 = 24f;
                                            } else {
                                                local_55 = 14f;
                                            }
                                            let _e4746 = local_55;
                                            w_spec_pow = _e4746;
                                            let _e4748 = is_road_pix;
                                            if _e4748 {
                                                let _e4750 = road_layer_spec;
                                                let _e4752 = road_spec_mod;
                                                let _e4754 = spec_mask;
                                                local_58 = (((0.28f * _e4750) * _e4752) * _e4754);
                                            } else {
                                                let _e4756 = refl_strength;
                                                if (_e4756 > 0.01f) {
                                                    let _e4760 = refl_mask;
                                                    local_57 = (0.35f * _e4760);
                                                } else {
                                                    let _e4762 = has_real_spec;
                                                    if _e4762 {
                                                        let _e4764 = spec_mask;
                                                        local_56 = (0.12f * _e4764);
                                                    } else {
                                                        local_56 = 0f;
                                                    }
                                                    let _e4768 = local_56;
                                                    local_57 = _e4768;
                                                }
                                                let _e4770 = local_57;
                                                local_58 = _e4770;
                                            }
                                            let _e4772 = local_58;
                                            w_spec_gain = _e4772;
                                            loop {
                                                let _e4776 = i_6;
                                                let _e4777 = dyn_count;
                                                if !((_e4776 < _e4777)) {
                                                    break;
                                                }
                                                {
                                                    let _e4783 = i_6;
                                                    let _e4786 = frame.dyn_light_pos[_e4783];
                                                    lpos = _e4786.xyz;
                                                    let _e4789 = i_6;
                                                    let _e4792 = frame.dyn_light_pos[_e4789];
                                                    radius = max(_e4792.w, 0.5f);
                                                    let _e4797 = lpos;
                                                    let _e4798 = v_position_1;
                                                    to_l = (_e4797 - _e4798);
                                                    let _e4801 = to_l;
                                                    let _e4802 = to_l;
                                                    d2_2 = dot(_e4801, _e4802);
                                                    let _e4805 = radius;
                                                    let _e4806 = radius;
                                                    r2_ = (_e4805 * _e4806);
                                                    let _e4809 = d2_2;
                                                    let _e4810 = r2_;
                                                    let _e4812 = d2_2;
                                                    if ((_e4809 >= _e4810) || (_e4812 < 0.0001f)) {
                                                        continue;
                                                    }
                                                    let _e4816 = d2_2;
                                                    dist_2 = sqrt(_e4816);
                                                    let _e4819 = to_l;
                                                    let _e4820 = dist_2;
                                                    L = vec3<f32>((_e4819 / vec3(_e4820)));
                                                    let _e4825 = n_14;
                                                    let _e4826 = L;
                                                    ndl_l = max(dot(_e4825, _e4826), 0f);
                                                    let _e4831 = ndl_l;
                                                    if (_e4831 <= 0.001f) {
                                                        continue;
                                                    }
                                                    let _e4834 = d2_2;
                                                    let _e4835 = r2_;
                                                    ratio = f32((_e4834 / _e4835));
                                                    let _e4840 = ratio;
                                                    let _e4841 = ratio;
                                                    win = clamp((1f - (_e4840 * _e4841)), 0f, 1f);
                                                    let _e4848 = win;
                                                    let _e4849 = win;
                                                    let _e4853 = d2_2;
                                                    att_2 = ((_e4848 * _e4849) / f32((1f + (0.28f * _e4853))));
                                                    let _e4859 = i_6;
                                                    let _e4862 = frame.dyn_light_col[_e4859];
                                                    let _e4864 = att_2;
                                                    lcol = (_e4862.xyz * _e4864);
                                                    let _e4867 = dyn_diff;
                                                    let _e4868 = lcol;
                                                    let _e4869 = ndl_l;
                                                    dyn_diff = (_e4867 + (_e4868 * _e4869));
                                                    let _e4873 = w_spec_gain;
                                                    if (!(kMobileFast) && (_e4873 > 0.005f)) {
                                                        {
                                                            let _e4877 = L;
                                                            let _e4878 = view;
                                                            let _e4879 = safe_half_vec(_e4877, _e4878);
                                                            H_l = _e4879;
                                                            let _e4881 = n_14;
                                                            let _e4882 = H_l;
                                                            nh_l = clamp(dot(_e4881, _e4882), 0f, 1f);
                                                            let _e4888 = i_6;
                                                            let _e4891 = frame.dyn_light_col[_e4888];
                                                            spec_s = max(_e4891.w, 0f);
                                                            let _e4896 = dyn_spec;
                                                            let _e4897 = lcol;
                                                            let _e4898 = nh_l;
                                                            let _e4899 = w_spec_pow;
                                                            let _e4900 = safe_spec_pow(_e4898, _e4899);
                                                            let _e4903 = w_spec_gain;
                                                            let _e4904 = ndl_l;
                                                            let _e4906 = spec_s;
                                                            dyn_spec = (_e4896 + ((_e4897 * f32(_e4900)) * ((_e4903 * _e4904) * _e4906)));
                                                        }
                                                    }
                                                }
                                                continuing {
                                                    let _e4780 = i_6;
                                                    i_6 = (_e4780 + 1i);
                                                }
                                            }
                                            let _e4910 = colour_4;
                                            let _e4911 = albedo_shaded;
                                            let _e4912 = dyn_diff;
                                            let _e4914 = dyn_spec;
                                            let _e4916 = ao;
                                            let _e4918 = draw;
                                            colour_4 = (_e4910 + ((((_e4911 * _e4912) + _e4914) * _e4916) * _e4918.up.w));
                                        }
                                    }
                                    let _e4923 = has_em;
                                    if _e4923 {
                                        {
                                            let _e4924 = v_emissive_thresh_1;
                                            let _e4925 = frame;
                                            lit_flag = step(_e4924, _e4925.sky_color.w);
                                            let _e4930 = lit_flag;
                                            let _e4931 = emissive_force;
                                            em_gain = max(_e4930, _e4931);
                                            let _e4934 = em_gain;
                                            if (_e4934 > 0.002f) {
                                                {
                                                    let _e4937 = v_uv0_1;
                                                    let _e4938 = draw;
                                                    em_uv = (_e4937 * _e4938.tint.xy);
                                                    let _e4943 = has_lm;
                                                    if _e4943 {
                                                        let _e4944 = em_uv;
                                                        let _e4945 = textureSample(layer_c_tex, layer_c_smp, _e4944);
                                                        local_59 = _e4945.xyz;
                                                    } else {
                                                        let _e4947 = em_uv;
                                                        let _e4948 = textureSample(light_map_tex, light_map_smp, _e4947);
                                                        local_59 = _e4948.xyz;
                                                    }
                                                    let _e4951 = local_59;
                                                    em = _e4951;
                                                    let _e4953 = colour_4;
                                                    let _e4954 = em;
                                                    let _e4955 = em_gain;
                                                    let _e4959 = draw;
                                                    colour_4 = (_e4953 + (((_e4954 * _e4955) * 1.6f) * _e4959.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4966 = frame;
                                    let _e4973 = has_lm;
                                    let _e4974 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e4966.ground_color.w < -0.5f)) && (_e4973 || _e4974)) {
                                        {
                                            let _e4977 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e4977.params.w));
                                            let _e4983 = frame;
                                            amb = _e4983.ambient_color.xyz;
                                            let _e4987 = has_lm;
                                            if _e4987 {
                                                {
                                                    let _e4988 = flags;
                                                    if ((_e4988 & kFlagAoMap) != 0u) {
                                                        let _e4992 = v_uv2_1;
                                                        let _e4993 = textureSample(ao_map_tex, ao_map_smp, _e4992);
                                                        local_60 = _e4993.y;
                                                    } else {
                                                        local_60 = 1f;
                                                    }
                                                    let _e4997 = local_60;
                                                    ao_i = _e4997;
                                                    let _e4999 = t;
                                                    let _e5001 = ip;
                                                    let _e5004 = v_uv2_1;
                                                    let _e5005 = sample_light_map_clamp(_e5004);
                                                    let _e5007 = ao_i;
                                                    let _e5010 = amb;
                                                    colour_4 = ((_e4999.xyz * _e5001.x) * (_e5005.xyz + ((_e5007 + 0.05f) * _e5010)));
                                                    let _e5014 = has_em;
                                                    if _e5014 {
                                                        let _e5015 = colour_4;
                                                        let _e5016 = v_uv0_1;
                                                        let _e5017 = draw;
                                                        let _e5021 = textureSample(layer_c_tex, layer_c_smp, (_e5016 * _e5017.tint.xy));
                                                        let _e5023 = ip;
                                                        colour_4 = (_e5015 + (_e5021.xyz * _e5023.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e5027 = t;
                                                    let _e5029 = ip;
                                                    let _e5032 = amb;
                                                    let _e5034 = v_uv0_1;
                                                    let _e5035 = draw;
                                                    let _e5039 = textureSample(light_map_tex, light_map_smp, (_e5034 * _e5035.tint.xy));
                                                    let _e5041 = ip;
                                                    colour_4 = (((_e5027.xyz * _e5029.x) * _e5032) + (_e5039.xyz * _e5041.x));
                                                }
                                            }
                                            let _e5045 = colour_4;
                                            let _e5046 = draw;
                                            colour_4 = (_e5045 * _e5046.up.w);
                                        }
                                    }
                                    let _e5050 = colour_4;
                                    let _e5051 = eye_dist;
                                    let _e5052 = view;
                                    let _e5054 = up_10;
                                    let _e5055 = sun_8;
                                    let _e5056 = apply_haze_dir(_e5050, _e5051, -(_e5052), _e5054, _e5055);
                                    colour_4 = _e5056;
                                    let _e5063 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e5063 == kCoverage))) {
                                        {
                                            let _e5067 = a2c_alpha;
                                            alpha = _e5067;
                                        }
                                    } else {
                                        let _e5070 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e5070 == kAlpha)) {
                                            {
                                                let _e5073 = flags;
                                                let _e5077 = flags;
                                                if (((_e5073 & kFlagVertexFade) != 0u) && ((_e5077 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e5082 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e5082.params.w));
                                                        let _e5088 = v_uv0_1;
                                                        let _e5089 = draw;
                                                        let _e5093 = textureSample(splat_map_tex, splat_map_smp, (_e5088 * _e5089.tint.zw));
                                                        mask_s = _e5093;
                                                        let _e5095 = c4_;
                                                        if (_e5095.y < 0f) {
                                                            {
                                                                let _e5099 = mask_s;
                                                                if (_e5099.w < 0.99f) {
                                                                    let _e5103 = mask_s;
                                                                    local_61 = _e5103.w;
                                                                } else {
                                                                    let _e5105 = mask_s;
                                                                    local_61 = dot(_e5105.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5111 = local_61;
                                                                mask_val = _e5111;
                                                                let _e5113 = t;
                                                                let _e5115 = mask_val;
                                                                let _e5119 = v_colour_1;
                                                                alpha = ((_e5113.w * _e5115) * smoothstep(0.02f, 0.98f, clamp(_e5119.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e5126 = mask_s;
                                                                if (_e5126.w < 0.99f) {
                                                                    let _e5130 = mask_s;
                                                                    local_62 = _e5130.w;
                                                                } else {
                                                                    let _e5132 = mask_s;
                                                                    local_62 = dot(_e5132.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5138 = local_62;
                                                                noise_v = _e5138;
                                                                let _e5140 = c4_;
                                                                gain = min(abs(_e5140.x), 3.5f);
                                                                let _e5146 = c4_;
                                                                namp = min(abs(_e5146.y), 2.5f);
                                                                let _e5153 = gain;
                                                                let _e5154 = v_colour_1;
                                                                let _e5160 = namp;
                                                                let _e5161 = noise_v;
                                                                fade = clamp(((0.5f + (_e5153 * (_e5154.w - 0.5f))) - (_e5160 * (_e5161 - 0.5f))), 0f, 1f);
                                                                let _e5170 = t;
                                                                let _e5172 = fade;
                                                                alpha = (_e5170.w * _e5172);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e5174 = flags;
                                                    if ((_e5174 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e5179 = v_colour_1;
                                                            let _e5188 = eye_dist;
                                                            alpha = ((1f - clamp(_e5179.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e5188))));
                                                        }
                                                    } else {
                                                        let _e5193 = flags;
                                                        if ((_e5193 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e5197 = t;
                                                                alpha = clamp(_e5197.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e5202 = t;
                                                                let _e5204 = flags;
                                                                if ((_e5204 & kFlagVertexFade) != 0u) {
                                                                    let _e5208 = v_colour_1;
                                                                    local_63 = _e5208.x;
                                                                } else {
                                                                    let _e5210 = v_colour_1;
                                                                    local_63 = _e5210.w;
                                                                }
                                                                let _e5213 = local_63;
                                                                alpha = (_e5202.w * _e5213);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5215 = colour_4;
                                    let _e5216 = out_rgb(_e5215);
                                    encoded_2 = _e5216;
                                    let _e5218 = blend_2;
                                    if (_e5218 == kAlpha) {
                                        {
                                            let _e5220 = encoded_2;
                                            let _e5221 = alpha;
                                            let _e5222 = (_e5220 * _e5221);
                                            let _e5223 = alpha;
                                            out_color = vec4<f32>(_e5222.x, _e5222.y, _e5222.z, _e5223);
                                            return;
                                        }
                                    } else {
                                        let _e5228 = blend_2;
                                        if ((_e5228 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5231 = encoded_2;
                                                let _e5232 = surf_gloss;
                                                out_color = vec4<f32>(_e5231.x, _e5231.y, _e5231.z, _e5232);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5237 = encoded_2;
                                                let _e5238 = alpha;
                                                out_color = vec4<f32>(_e5237.x, _e5237.y, _e5237.z, _e5238);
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
