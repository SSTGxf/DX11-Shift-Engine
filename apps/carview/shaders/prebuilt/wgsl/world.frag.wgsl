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

fn out_rgb(c_7: vec3<f32>) -> vec3<f32> {
    var c_8: vec3<f32>;
    var local_5: vec3<f32>;

    c_8 = c_7;
    if kLinearOut {
        let _e200 = c_8;
        local_5 = min(max(_e200, vec3(0f)), vec3(64f));
    } else {
        let _e207 = c_8;
        let _e208 = encode_srgb(_e207);
        local_5 = _e208;
    }
    let _e210 = local_5;
    return _e210;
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
    let _e206 = s_1;
    let _e212 = inv_cascades_1;
    let _e214 = x_off_1;
    let _e216 = s_1;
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
            let _e250 = frame;
            let _e253 = inv_cascades_1;
            tx = ((_e250.shadow.y * _e253) * 0.72f);
            let _e258 = frame;
            ty = (_e258.shadow.y * 0.72f);
            let _e264 = uv_4;
            let _e266 = tx;
            let _e268 = u_lo;
            let _e269 = u_hi;
            let _e271 = uv_4;
            let _e274 = ty;
            uv0_ = vec2<f32>(clamp((_e264.x - _e266), _e268, _e269), clamp((_e271.y - (0.5f * _e274)), 0.0005f, 0.9995f));
            let _e282 = uv_4;
            let _e285 = tx;
            let _e288 = u_lo;
            let _e289 = u_hi;
            let _e291 = uv_4;
            let _e293 = ty;
            uv1_ = vec2<f32>(clamp((_e282.x + (0.5f * _e285)), _e288, _e289), clamp((_e291.y - _e293), 0.0005f, 0.9995f));
            let _e300 = uv_4;
            let _e302 = tx;
            let _e304 = u_lo;
            let _e305 = u_hi;
            let _e307 = uv_4;
            let _e310 = ty;
            uv2_ = vec2<f32>(clamp((_e300.x + _e302), _e304, _e305), clamp((_e307.y + (0.5f * _e310)), 0.0005f, 0.9995f));
            let _e318 = uv_4;
            let _e321 = tx;
            let _e324 = u_lo;
            let _e325 = u_hi;
            let _e327 = uv_4;
            let _e329 = ty;
            uv3_ = vec2<f32>(clamp((_e318.x - (0.5f * _e321)), _e324, _e325), clamp((_e327.y + _e329), 0.0005f, 0.9995f));
            let _e336 = uv0_;
            let _e337 = s_1;
            let _e341 = vec3<f32>(_e336.x, _e336.y, _e337.z);
            let _e344 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e341.xy, _e341.z);
            acc = _e344;
            let _e346 = acc;
            let _e347 = uv1_;
            let _e348 = s_1;
            let _e352 = vec3<f32>(_e347.x, _e347.y, _e348.z);
            let _e355 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e352.xy, _e352.z);
            acc = (_e346 + _e355);
            let _e357 = acc;
            let _e358 = uv2_;
            let _e359 = s_1;
            let _e363 = vec3<f32>(_e358.x, _e358.y, _e359.z);
            let _e366 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e363.xy, _e363.z);
            acc = (_e357 + _e366);
            let _e368 = acc;
            let _e369 = uv3_;
            let _e370 = s_1;
            let _e374 = vec3<f32>(_e369.x, _e369.y, _e370.z);
            let _e377 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e374.xy, _e374.z);
            acc = (_e368 + _e377);
            let _e379 = acc;
            return (_e379 * 0.25f);
        }
    }
    let _e382 = uv_4;
    let _e384 = u_lo;
    let _e385 = u_hi;
    let _e387 = uv_4;
    uvc = vec2<f32>(clamp(_e382.x, _e384, _e385), clamp(_e387.y, 0.0005f, 0.9995f));
    let _e394 = uvc;
    let _e395 = s_1;
    let _e399 = vec3<f32>(_e394.x, _e394.y, _e395.z);
    let _e402 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e399.xy, _e399.z);
    return _e402;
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
    let _e212 = pcss_mode_1;
    if ((!(kEnablePcss) || kMobileFast) || (_e212 < 0.5f)) {
        let _e216 = s_3;
        let _e217 = x_off_3;
        let _e218 = inv_cascades_3;
        let _e219 = is_far_3;
        let _e220 = sample_cascade_pcf(_e216, _e217, _e218, _e219);
        return _e220;
    }
    let _e221 = s_3;
    let _e227 = inv_cascades_3;
    let _e229 = x_off_3;
    let _e231 = s_3;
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
        local_6 = (6.2831855f * fract((_e265 + (_e266.phase_b_params.z * 0.618034f))));
    } else {
        local_6 = 0.7853982f;
    }
    let _e276 = local_6;
    ang = _e276;
    let _e278 = pcss_mode_1;
    if (_e278 > 1.5f) {
        local_7 = 6.5f;
    } else {
        local_7 = 5f;
    }
    let _e284 = local_7;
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
    let _e313 = s_3;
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
            let _e381 = s_3;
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
            let _e406 = s_3;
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
        local_8 = (1f / _e441);
    } else {
        local_8 = 720f;
    }
    let _e445 = local_8;
    depth_span_m = _e445;
    let _e447 = s_3;
    let _e449 = avg_blocker;
    let _e453 = depth_span_m;
    blocker_dist_m = (max((_e447.z - _e449), 0f) * _e453);
    let _e456 = pcss_mode_1;
    if (_e456 > 1.5f) {
        local_9 = 8.5f;
    } else {
        local_9 = 6f;
    }
    let _e462 = local_9;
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
        local_10 = 16i;
    } else {
        local_10 = 12i;
    }
    let _e485 = local_10;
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
            let _e548 = s_3;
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
    var local_11: vec3<f32>;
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
        local_11 = clamp((_e217 / vec3(_e218)), vec3(0.65f), vec3(1.35f));
    } else {
        local_11 = vec3(1f);
    }
    let _e229 = local_11;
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
    let _e222 = frame;
    if (_e222.shadow.x < 0.5f) {
        return false;
    }
    let _e228 = frame;
    three_c = (kThreeCascades && (_e228.shadow_mid_bias.y > 0.5f));
    let _e235 = three_c;
    if _e235 {
        local_12 = 0.33333334f;
    } else {
        local_12 = 0.5f;
    }
    let _e241 = local_12;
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
    var local_13: f32;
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
        local_13 = _e241.shadow_mid_bias.z;
    } else {
        local_13 = 0f;
    }
    let _e246 = local_13;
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
    var s_4: HexTileSample;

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
    s_4.cs1_ = vec2<f32>(cos(_e313), sin(_e315));
    let _e319 = a2_;
    let _e321 = a2_;
    s_4.cs2_ = vec2<f32>(cos(_e319), sin(_e321));
    let _e325 = a3_;
    let _e327 = a3_;
    s_4.cs3_ = vec2<f32>(cos(_e325), sin(_e327));
    let _e331 = s_4;
    let _e333 = uv_13;
    let _e334 = hex_rot_v(_e331.cs1_, _e333);
    let _e335 = h1_;
    s_4.uv1_ = (_e334 + _e335);
    let _e338 = s_4;
    let _e340 = uv_13;
    let _e341 = hex_rot_v(_e338.cs2_, _e340);
    let _e342 = h2_;
    s_4.uv2_ = (_e341 + _e342);
    let _e345 = s_4;
    let _e347 = uv_13;
    let _e348 = hex_rot_v(_e345.cs3_, _e347);
    let _e349 = h3_;
    s_4.uv3_ = (_e348 + _e349);
    let _e351 = w1_;
    let _e352 = w2_;
    let _e353 = w3_;
    (*base_w) = pow(max(vec3<f32>(_e351, _e352, _e353), vec3(0f)), vec3(5f));
    let _e361 = s_4;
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
    var is_tree_foliage: bool;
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
                local_14 = (_e257 >= _e258);
            } else {
                let _e260 = swap;
                let _e263 = door;
                let _e264 = swap;
                local_14 = ((_e260 > 2.5f) && (_e263 < (_e264 - 3f)));
            }
            let _e270 = local_14;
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
                        s_5 = _e305.x;
                        let _e308 = v_fade_1;
                        e = _e308.y;
                        let _e311 = flags;
                        if ((_e311 & kFlagLodNear) != 0u) {
                            let _e315 = door;
                            let _e316 = s_5;
                            local_15 = (_e315 < _e316);
                        } else {
                            let _e318 = door;
                            let _e319 = e;
                            let _e321 = flags;
                            let _e325 = door;
                            let _e326 = s_5;
                            local_15 = ((_e318 < _e319) || (((_e321 & kFlagLodFar) != 0u) && (_e325 >= _e326)));
                        }
                        let _e331 = local_15;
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
                                local_16 = 0f;
                            } else {
                                local_16 = 1f;
                            }
                            let _e582 = local_16;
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
                                a_1 = (_e909 * _e910.w);
                                let _e914 = a_1;
                                if (_e914 > 0.004f) {
                                    let _e917 = lin_col;
                                    let _e918 = draw;
                                    let _e922 = tod_gain;
                                    let _e924 = out_rgb(((_e917 * _e918.up.w) * _e922));
                                    local_17 = _e924;
                                } else {
                                    local_17 = vec3(0f);
                                }
                                let _e928 = local_17;
                                encoded = _e928;
                                let _e930 = encoded;
                                let _e931 = a_1;
                                let _e932 = (_e930 * _e931);
                                let _e933 = a_1;
                                out_color = vec4<f32>(_e932.x, _e932.y, _e932.z, _e933);
                                return;
                            }
                        } else {
                            {
                                let _e938 = v_colour_1;
                                c_9 = pow(_e938.xyz, vec3(2.2f));
                                let _e944 = c_9;
                                let _e945 = draw;
                                let _e949 = out_rgb((_e944 * _e945.up.w));
                                encoded_1 = _e949;
                                let _e951 = v_colour_1;
                                a_2 = _e951.w;
                                let _e954 = encoded_1;
                                let _e955 = a_2;
                                let _e956 = (_e954 * _e955);
                                let _e957 = a_2;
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
                                local_18 = vec3<f32>(normalize(_e1006));
                            } else {
                                let _e1009 = up_10;
                                local_18 = _e1009;
                            }
                            let _e1011 = local_18;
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
                        local_19 = _e1037.sun_color.xyz;
                    } else {
                        local_19 = kSunColour;
                    }
                    let _e1041 = local_19;
                    sun_col = _e1041;
                    let _e1043 = frame;
                    if (_e1043.sun_color.w >= 0f) {
                        let _e1048 = frame;
                        local_20 = _e1048.sky_color.xyz;
                    } else {
                        local_20 = kSkyColour;
                    }
                    let _e1052 = local_20;
                    sky_col = _e1052;
                    let _e1054 = frame;
                    if (_e1054.sun_color.w >= 0f) {
                        let _e1059 = frame;
                        local_21 = _e1059.ground_color.xyz;
                    } else {
                        local_21 = kGroundColour;
                    }
                    let _e1063 = local_21;
                    gnd_col = _e1063;
                    let _e1065 = frame;
                    if (_e1065.sun_color.w >= 0f) {
                        let _e1070 = frame;
                        local_22 = clamp(_e1070.sun_color.w, 0f, 1f);
                    } else {
                        let _e1076 = frame;
                        local_22 = clamp(_e1076.shadow.z, 0f, 1f);
                    }
                    let _e1083 = local_22;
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
                                local_23 = normalize(_e1121);
                            } else {
                                let _e1123 = t_z;
                                local_23 = _e1123;
                            }
                            let _e1125 = local_23;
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
                                        local_24 = _e1194.xy;
                                    } else {
                                        let _e1196 = wuv_b;
                                        let _e1197 = textureSample(normal_map_tex, normal_map_smp, _e1196);
                                        local_24 = _e1197.xy;
                                    }
                                    let _e1200 = local_24;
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
                                local_25 = _e1345.xyz;
                            } else {
                                let _e1347 = r_dir;
                                let _e1348 = up_10;
                                let _e1349 = sun_8;
                                let _e1350 = sky_colour(_e1347, _e1348, _e1349);
                                local_25 = _e1350;
                            }
                            let _e1352 = local_25;
                            refl = _e1352;
                            let _e1355 = sky_col;
                            let _e1358 = gnd_col;
                            amb_w = ((0.7f * _e1355) + (0.3f * _e1358));
                            let _e1362 = amb_w;
                            let _e1363 = sun_col;
                            e_lit = clamp((_e1362 + _e1363), vec3(0f), vec3(1f));
                            let _e1379 = fresnel;
                            c_body = mix(vec3<f32>(0.00121f, 0.00121f, 0.00182f), vec3<f32>(0.04971f, 0.05448f, 0.0648f), vec3(_e1379));
                            let _e1383 = e_lit;
                            let _e1384 = c_body;
                            let _e1385 = refl;
                            let _e1386 = fresnel;
                            c_base = (_e1383 * (_e1384 + ((_e1385 * _e1386) * 0.9f)));
                            let _e1396 = up_10;
                            let _e1397 = sun_8;
                            sun_above = smoothstep(-0.04f, 0.14f, dot(_e1396, _e1397));
                            let _e1401 = view;
                            let _e1402 = sun_8;
                            h_w = normalize((_e1401 + _e1402));
                            let _e1406 = nw;
                            let _e1407 = h_w;
                            nh_2 = clamp(dot(_e1406, _e1407), 0f, 1f);
                            let _e1413 = shadow_scale;
                            if (_e1413 > 0.001f) {
                                let _e1417 = v_position_1;
                                let _e1418 = n_geom;
                                let _e1419 = sun_shadow_pcf(_e1417, _e1418);
                                let _e1420 = shadow_scale;
                                local_26 = mix(1f, _e1419, _e1420);
                            } else {
                                local_26 = 1f;
                            }
                            let _e1424 = local_26;
                            shade_w = _e1424;
                            let _e1426 = sun_col;
                            let _e1427 = nh_2;
                            let _e1433 = fresnel;
                            let _e1438 = shade_w;
                            let _e1440 = sun_above;
                            spec_col = ((((_e1426 * f32(pow(_e1427, 1300f))) * ((0.2f * _e1433) * 8f)) * _e1438) * _e1440);
                            let _e1443 = c_base;
                            let _e1444 = spec_col;
                            w_col = (_e1443 + _e1444);
                            if kMobileFast {
                                local_27 = 6i;
                            } else {
                                local_27 = 24i;
                            }
                            let _e1450 = local_27;
                            hl_cap_w = _e1450;
                            let _e1452 = headlights;
                            let _e1458 = hl_cap_w;
                            hl_count_w = min(i32((_e1452.count_night.x + 0.5f)), _e1458);
                            let _e1461 = headlights;
                            hl_night_w = _e1461.count_night.y;
                            let _e1466 = hl_count_w;
                            let _e1470 = hl_night_w;
                            if ((!(kEnvProbe) && (_e1466 > 0i)) && (_e1470 > 0.004f)) {
                                {
                                    loop {
                                        let _e1479 = i_4;
                                        let _e1480 = hl_count_w;
                                        if !((_e1479 < _e1480)) {
                                            break;
                                        }
                                        {
                                            let _e1486 = i_4;
                                            let _e1489 = headlights.beams[_e1486];
                                            origin = _e1489.origin_range.xyz;
                                            let _e1493 = i_4;
                                            let _e1496 = headlights.beams[_e1493];
                                            range = _e1496.origin_range.w;
                                            let _e1500 = v_position_1;
                                            let _e1501 = origin;
                                            to_p = (_e1500 - _e1501);
                                            let _e1504 = to_p;
                                            let _e1505 = to_p;
                                            d2_ = dot(_e1504, _e1505);
                                            let _e1508 = d2_;
                                            let _e1509 = range;
                                            let _e1510 = range;
                                            let _e1513 = d2_;
                                            if ((_e1508 >= (_e1509 * _e1510)) || (_e1513 < 0.04f)) {
                                                continue;
                                            }
                                            let _e1517 = i_4;
                                            let _e1520 = headlights.beams[_e1517];
                                            bdir = _e1520.dir_power.xyz;
                                            let _e1524 = to_p;
                                            let _e1525 = bdir;
                                            if (dot(_e1524, _e1525) <= 0.15f) {
                                                continue;
                                            }
                                            let _e1529 = i_4;
                                            let _e1532 = headlights.beams[_e1529];
                                            let _e1534 = v_position_1;
                                            c_10 = (_e1532.proj * vec4<f32>(_e1534.x, _e1534.y, _e1534.z, 1f));
                                            let _e1542 = c_10;
                                            if (_e1542.w <= 0.05f) {
                                                continue;
                                            }
                                            let _e1546 = c_10;
                                            let _e1548 = c_10;
                                            buv = (((_e1546.xy / vec2(_e1548.w)) * 0.5f) + vec2(0.5f));
                                            let _e1558 = buv;
                                            let _e1562 = buv;
                                            let _e1567 = buv;
                                            let _e1572 = buv;
                                            if ((((_e1558.x <= 0f) || (_e1562.x >= 1f)) || (_e1567.y <= 0f)) || (_e1572.y >= 1f)) {
                                                continue;
                                            }
                                            let _e1577 = buv;
                                            let _e1578 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e1577);
                                            ck = _e1578;
                                            let _e1580 = ck;
                                            let _e1582 = ck;
                                            let _e1585 = ck;
                                            let _e1588 = ck;
                                            pattern = (max(max(_e1580.x, _e1582.y), _e1585.z) * max(_e1588.w, 0.25f));
                                            let _e1594 = d2_;
                                            dist = sqrt(_e1594);
                                            let _e1598 = dist;
                                            let _e1599 = range;
                                            att = pow(clamp((1f - (_e1598 / _e1599)), 0f, 1f), 1.35f);
                                            let _e1610 = buv;
                                            let _e1616 = buv;
                                            let _e1623 = buv;
                                            let _e1630 = buv;
                                            edge = (((smoothstep(0f, 0.08f, _e1610.x) * (1f - smoothstep(0.92f, 1f, _e1616.x))) * smoothstep(0f, 0.08f, _e1623.y)) * (1f - smoothstep(0.92f, 1f, _e1630.y)));
                                            let _e1636 = to_p;
                                            let _e1638 = dist;
                                            l_w = vec3<f32>((-(_e1636) / vec3(_e1638)));
                                            let _e1643 = nw;
                                            let _e1644 = l_w;
                                            nl_hl = max(dot(_e1643, _e1644), 0f);
                                            let _e1652 = n_geom;
                                            let _e1653 = l_w;
                                            let _e1658 = nl_hl;
                                            facing = (smoothstep(-0.05f, 0.02f, dot(_e1652, _e1653)) * mix(0.28f, 1f, _e1658));
                                            let _e1662 = view;
                                            let _e1663 = l_w;
                                            h_hl = normalize((_e1662 + _e1663));
                                            let _e1667 = nw;
                                            let _e1668 = h_hl;
                                            spec_hl = (pow(max(dot(_e1667, _e1668), 0f), 48f) * 0.65f);
                                            let _e1677 = i_4;
                                            let _e1680 = headlights.beams[_e1677];
                                            let _e1683 = pattern;
                                            let _e1684 = att;
                                            let _e1686 = edge;
                                            let _e1688 = i_4;
                                            let _e1691 = headlights.beams[_e1688];
                                            beam_c = (_e1680.color.xyz * (((_e1683 * _e1684) * _e1686) * _e1691.dir_power.w));
                                            let _e1697 = hl_w_sum;
                                            let _e1698 = beam_c;
                                            let _e1703 = facing;
                                            let _e1705 = spec_hl;
                                            let _e1709 = fresnel;
                                            hl_w_sum = (_e1697 + (_e1698 * ((vec3<f32>(0.08f, 0.14f, 0.15f) * _e1703) + (vec3(_e1705) * (0.35f + (0.65f * _e1709))))));
                                        }
                                        continuing {
                                            let _e1483 = i_4;
                                            i_4 = (_e1483 + 1i);
                                        }
                                    }
                                    let _e1716 = w_col;
                                    let _e1717 = hl_w_sum;
                                    let _e1718 = hl_night_w;
                                    w_col = (_e1716 + (_e1717 * _e1718));
                                }
                            }
                            let _e1721 = w_col;
                            let _e1722 = draw;
                            w_col = (_e1721 * _e1722.up.w);
                            let _e1726 = w_col;
                            let _e1727 = v_position_1;
                            let _e1728 = up_10;
                            let _e1729 = sun_8;
                            let _e1730 = apply_haze(_e1726, _e1727, _e1728, _e1729);
                            w_col = _e1730;
                            let _e1731 = w_col;
                            let _e1732 = out_rgb(_e1731);
                            w_enc = _e1732;
                            let _e1734 = has_authored_flow_uv;
                            let _e1736 = v_colour_1;
                            let _e1741 = v_colour_1;
                            let _e1746 = v_colour_1;
                            let _e1751 = v_colour_1;
                            is_fallback_water = ((((!(_e1734) && (_e1736.x > 0.995f)) && (_e1741.y > 0.995f)) && (_e1746.z > 0.995f)) && (_e1751.w > 0.995f));
                            let _e1757 = is_fallback_water;
                            if _e1757 {
                                local_28 = 0.72f;
                            } else {
                                let _e1759 = v_colour_1;
                                local_28 = clamp(_e1759.y, 0f, 1f);
                            }
                            let _e1765 = local_28;
                            base_opac = _e1765;
                            let _e1767 = base_opac;
                            let _e1769 = fresnel;
                            wa = clamp(mix(_e1767, 1f, _e1769), 0f, 1f);
                            let _e1775 = blend_2;
                            let _e1777 = wa;
                            if ((_e1775 == kAlpha) && (_e1777 < 0.004f)) {
                                discard;
                            }
                            let _e1781 = blend_2;
                            if (_e1781 == kAlpha) {
                                let _e1783 = w_enc;
                                let _e1784 = wa;
                                let _e1785 = (_e1783 * _e1784);
                                let _e1786 = wa;
                                local_29 = vec4<f32>(_e1785.x, _e1785.y, _e1785.z, _e1786);
                            } else {
                                let _e1791 = w_enc;
                                local_29 = vec4<f32>(_e1791.x, _e1791.y, _e1791.z, 1f);
                            }
                            let _e1798 = local_29;
                            out_color = _e1798;
                            return;
                        }
                    } else {
                        {
                            let _e1816 = v_uv0_1;
                            let _e1817 = draw;
                            uv_b_saved = (_e1816 * _e1817.tint.zw);
                            let _e1833 = flags;
                            if ((_e1833 & kFlagTextured) != 0u) {
                                {
                                    let _e1844 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e1844.shadow_bias.z > 0.5f));
                                    let _e1851 = hex_global;
                                    let _e1852 = flags;
                                    let _e1860 = flags;
                                    if ((_e1851 && ((_e1852 & 12u) != 0u)) && ((_e1860 & 1048608u) == 0u)) {
                                        {
                                            let _e1870 = n_geom;
                                            let _e1871 = up_10;
                                            ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e1870, _e1871)));
                                            let _e1879 = eye_dist;
                                            dist_w = (1f - smoothstep(180f, 220f, f32(_e1879)));
                                            let _e1884 = ny_w;
                                            let _e1885 = dist_w;
                                            hex_blend = (_e1884 * _e1885);
                                        }
                                    }
                                    let _e1887 = hex_blend;
                                    use_hex = (_e1887 > 0.001f);
                                    let _e1890 = v_uv0_1;
                                    let _e1891 = draw;
                                    uv_a = (_e1890 * _e1891.tint.xy);
                                    let _e1896 = hex_global;
                                    if _e1896 {
                                        {
                                            let _e1897 = uv0_dx_quad;
                                            let _e1898 = draw;
                                            uv_a_dx = (_e1897 * _e1898.tint.xy);
                                            let _e1903 = uv0_dy_quad;
                                            let _e1904 = draw;
                                            uv_a_dy = (_e1903 * _e1904.tint.xy);
                                            let _e1909 = use_hex;
                                            if _e1909 {
                                                {
                                                    loop {
                                                        {
                                                            let _e1911 = uv_a;
                                                            let _e1914 = hex_tile_setup(_e1911, (&_bw));
                                                            hex_a = _e1914;
                                                            let _e1915 = hex_a;
                                                            let _e1917 = hex_a;
                                                            let _e1919 = uv_a_dx;
                                                            let _e1920 = hex_rot_v(_e1917.cs1_, _e1919);
                                                            let _e1921 = hex_a;
                                                            let _e1923 = uv_a_dy;
                                                            let _e1924 = hex_rot_v(_e1921.cs1_, _e1923);
                                                            let _e1925 = textureSampleGrad(albedo_tex, albedo_smp, _e1915.uv1_, _e1920, _e1924);
                                                            _c1_ = _e1925;
                                                            let _e1927 = hex_a;
                                                            let _e1929 = hex_a;
                                                            let _e1931 = uv_a_dx;
                                                            let _e1932 = hex_rot_v(_e1929.cs2_, _e1931);
                                                            let _e1933 = hex_a;
                                                            let _e1935 = uv_a_dy;
                                                            let _e1936 = hex_rot_v(_e1933.cs2_, _e1935);
                                                            let _e1937 = textureSampleGrad(albedo_tex, albedo_smp, _e1927.uv2_, _e1932, _e1936);
                                                            _c2_ = _e1937;
                                                            let _e1939 = hex_a;
                                                            let _e1941 = hex_a;
                                                            let _e1943 = uv_a_dx;
                                                            let _e1944 = hex_rot_v(_e1941.cs3_, _e1943);
                                                            let _e1945 = hex_a;
                                                            let _e1947 = uv_a_dy;
                                                            let _e1948 = hex_rot_v(_e1945.cs3_, _e1947);
                                                            let _e1949 = textureSampleGrad(albedo_tex, albedo_smp, _e1939.uv3_, _e1944, _e1948);
                                                            _c3_ = _e1949;
                                                            let _e1951 = _c1_;
                                                            let _e1952 = _c2_;
                                                            let _e1953 = _c3_;
                                                            let _e1954 = _bw;
                                                            let _e1955 = hex_tile_weights(_e1951, _e1952, _e1953, _e1954);
                                                            hex_w_a = _e1955;
                                                            let _e1956 = _c1_;
                                                            let _e1957 = hex_w_a;
                                                            let _e1960 = _c2_;
                                                            let _e1961 = hex_w_a;
                                                            let _e1965 = _c3_;
                                                            let _e1966 = hex_w_a;
                                                            t = (((_e1956 * _e1957.x) + (_e1960 * _e1961.y)) + (_e1965 * _e1966.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e1972 = hex_blend;
                                                    if (_e1972 < 0.999f) {
                                                        {
                                                            let _e1975 = uv_a;
                                                            let _e1976 = uv_a_dx;
                                                            let _e1977 = uv_a_dy;
                                                            let _e1978 = textureSampleGrad(albedo_tex, albedo_smp, _e1975, _e1976, _e1977);
                                                            let _e1979 = t;
                                                            let _e1980 = hex_blend;
                                                            t = mix(_e1978, _e1979, vec4(_e1980));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e1983 = uv_a;
                                                    let _e1984 = uv_a_dx;
                                                    let _e1985 = uv_a_dy;
                                                    let _e1986 = textureSampleGrad(albedo_tex, albedo_smp, _e1983, _e1984, _e1985);
                                                    t = _e1986;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e1987 = uv_a;
                                            let _e1988 = textureSample(albedo_tex, albedo_smp, _e1987);
                                            t = _e1988;
                                        }
                                    }
                                    let _e1991 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e1991 & 12u) != 0u)) {
                                        {
                                            let _e1999 = v_uv0_1;
                                            let _e2000 = draw;
                                            uv_b = (_e1999 * _e2000.tint.zw);
                                            let _e2005 = uv_b;
                                            uv_b_saved = _e2005;
                                            let _e2007 = hex_global;
                                            if _e2007 {
                                                {
                                                    let _e2008 = uv0_dx_quad;
                                                    let _e2009 = draw;
                                                    uv_b_dx = (_e2008 * _e2009.tint.zw);
                                                    let _e2014 = uv0_dy_quad;
                                                    let _e2015 = draw;
                                                    uv_b_dy = (_e2014 * _e2015.tint.zw);
                                                    let _e2020 = use_hex;
                                                    if _e2020 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2022 = uv_b;
                                                                    let _e2025 = hex_tile_setup(_e2022, (&_bw_1));
                                                                    hex_b = _e2025;
                                                                    let _e2026 = hex_b;
                                                                    let _e2028 = hex_b;
                                                                    let _e2030 = uv_b_dx;
                                                                    let _e2031 = hex_rot_v(_e2028.cs1_, _e2030);
                                                                    let _e2032 = hex_b;
                                                                    let _e2034 = uv_b_dy;
                                                                    let _e2035 = hex_rot_v(_e2032.cs1_, _e2034);
                                                                    let _e2036 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2026.uv1_, _e2031, _e2035);
                                                                    _c1_1 = _e2036;
                                                                    let _e2038 = hex_b;
                                                                    let _e2040 = hex_b;
                                                                    let _e2042 = uv_b_dx;
                                                                    let _e2043 = hex_rot_v(_e2040.cs2_, _e2042);
                                                                    let _e2044 = hex_b;
                                                                    let _e2046 = uv_b_dy;
                                                                    let _e2047 = hex_rot_v(_e2044.cs2_, _e2046);
                                                                    let _e2048 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2038.uv2_, _e2043, _e2047);
                                                                    _c2_1 = _e2048;
                                                                    let _e2050 = hex_b;
                                                                    let _e2052 = hex_b;
                                                                    let _e2054 = uv_b_dx;
                                                                    let _e2055 = hex_rot_v(_e2052.cs3_, _e2054);
                                                                    let _e2056 = hex_b;
                                                                    let _e2058 = uv_b_dy;
                                                                    let _e2059 = hex_rot_v(_e2056.cs3_, _e2058);
                                                                    let _e2060 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2050.uv3_, _e2055, _e2059);
                                                                    _c3_1 = _e2060;
                                                                    let _e2062 = _c1_1;
                                                                    let _e2063 = _c2_1;
                                                                    let _e2064 = _c3_1;
                                                                    let _e2065 = _bw_1;
                                                                    let _e2066 = hex_tile_weights(_e2062, _e2063, _e2064, _e2065);
                                                                    hex_w_b = _e2066;
                                                                    let _e2067 = _c1_1;
                                                                    let _e2068 = hex_w_b;
                                                                    let _e2071 = _c2_1;
                                                                    let _e2072 = hex_w_b;
                                                                    let _e2076 = _c3_1;
                                                                    let _e2077 = hex_w_b;
                                                                    b = (((_e2067 * _e2068.x) + (_e2071 * _e2072.y)) + (_e2076 * _e2077.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                            let _e2083 = hex_blend;
                                                            if (_e2083 < 0.999f) {
                                                                {
                                                                    let _e2086 = uv_b;
                                                                    let _e2087 = uv_b_dx;
                                                                    let _e2088 = uv_b_dy;
                                                                    let _e2089 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2086, _e2087, _e2088);
                                                                    let _e2090 = b;
                                                                    let _e2091 = hex_blend;
                                                                    b = mix(_e2089, _e2090, vec4(_e2091));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2094 = uv_b;
                                                            let _e2095 = uv_b_dx;
                                                            let _e2096 = uv_b_dy;
                                                            let _e2097 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2094, _e2095, _e2096);
                                                            b = _e2097;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2098 = uv_b;
                                                    let _e2099 = textureSample(layer_b_tex, layer_b_smp, _e2098);
                                                    b = _e2099;
                                                }
                                            }
                                            let _e2100 = flags;
                                            if ((_e2100 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2104 = v_uv1_1;
                                                    let _e2105 = textureSample(splat_map_tex, splat_map_smp, _e2104);
                                                    sp = _e2105;
                                                    let _e2107 = sp;
                                                    layer_b_w = clamp(_e2107.x, 0f, 1f);
                                                    let _e2112 = t;
                                                    let _e2113 = b;
                                                    let _e2114 = layer_b_w;
                                                    t = mix(_e2112, _e2113, vec4(_e2114));
                                                    let _e2117 = flags;
                                                    if ((_e2117 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2121 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2121.params.w));
                                                            let _e2127 = tc;
                                                            if (abs(_e2127.x) < 0.0001f) {
                                                                let _e2133 = draw;
                                                                tc.x = _e2133.tint.z;
                                                            }
                                                            let _e2136 = tc;
                                                            if (abs(_e2136.y) < 0.0001f) {
                                                                let _e2142 = draw;
                                                                tc.y = _e2142.tint.w;
                                                            }
                                                            let _e2145 = v_uv0_1;
                                                            let _e2146 = tc;
                                                            uv_c = (_e2145 * _e2146);
                                                            let _e2150 = hex_global;
                                                            if _e2150 {
                                                                {
                                                                    let _e2151 = uv0_dx_quad;
                                                                    let _e2152 = tc;
                                                                    uv_c_dx = (_e2151 * _e2152);
                                                                    let _e2155 = uv0_dy_quad;
                                                                    let _e2156 = tc;
                                                                    uv_c_dy = (_e2155 * _e2156);
                                                                    let _e2159 = use_hex;
                                                                    if _e2159 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2163 = uv_c;
                                                                                            let _e2166 = hex_tile_setup(_e2163, (&_bw_2));
                                                                                            _hs = _e2166;
                                                                                            let _e2167 = _hs;
                                                                                            let _e2169 = _hs;
                                                                                            let _e2171 = uv_c_dx;
                                                                                            let _e2172 = hex_rot_v(_e2169.cs1_, _e2171);
                                                                                            let _e2173 = _hs;
                                                                                            let _e2175 = uv_c_dy;
                                                                                            let _e2176 = hex_rot_v(_e2173.cs1_, _e2175);
                                                                                            let _e2177 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2167.uv1_, _e2172, _e2176);
                                                                                            _c1_2 = _e2177;
                                                                                            let _e2179 = _hs;
                                                                                            let _e2181 = _hs;
                                                                                            let _e2183 = uv_c_dx;
                                                                                            let _e2184 = hex_rot_v(_e2181.cs2_, _e2183);
                                                                                            let _e2185 = _hs;
                                                                                            let _e2187 = uv_c_dy;
                                                                                            let _e2188 = hex_rot_v(_e2185.cs2_, _e2187);
                                                                                            let _e2189 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2179.uv2_, _e2184, _e2188);
                                                                                            _c2_2 = _e2189;
                                                                                            let _e2191 = _hs;
                                                                                            let _e2193 = _hs;
                                                                                            let _e2195 = uv_c_dx;
                                                                                            let _e2196 = hex_rot_v(_e2193.cs3_, _e2195);
                                                                                            let _e2197 = _hs;
                                                                                            let _e2199 = uv_c_dy;
                                                                                            let _e2200 = hex_rot_v(_e2197.cs3_, _e2199);
                                                                                            let _e2201 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2191.uv3_, _e2196, _e2200);
                                                                                            _c3_2 = _e2201;
                                                                                            let _e2203 = _c1_2;
                                                                                            let _e2204 = _c2_2;
                                                                                            let _e2205 = _c3_2;
                                                                                            let _e2206 = _bw_2;
                                                                                            let _e2207 = hex_tile_weights(_e2203, _e2204, _e2205, _e2206);
                                                                                            _hw = _e2207;
                                                                                            let _e2208 = _c1_2;
                                                                                            let _e2209 = _hw;
                                                                                            let _e2212 = _c2_2;
                                                                                            let _e2213 = _hw;
                                                                                            let _e2217 = _c3_2;
                                                                                            let _e2218 = _hw;
                                                                                            c_11 = (((_e2208 * _e2209.x) + (_e2212 * _e2213.y)) + (_e2217 * _e2218.z));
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
                                                                            let _e2226 = hex_blend;
                                                                            if (_e2226 < 0.999f) {
                                                                                {
                                                                                    let _e2229 = uv_c;
                                                                                    let _e2230 = uv_c_dx;
                                                                                    let _e2231 = uv_c_dy;
                                                                                    let _e2232 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2229, _e2230, _e2231);
                                                                                    let _e2233 = c_11;
                                                                                    let _e2234 = hex_blend;
                                                                                    c_11 = mix(_e2232, _e2233, vec4(_e2234));
                                                                                }
                                                                            }
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2237 = uv_c;
                                                                            let _e2238 = uv_c_dx;
                                                                            let _e2239 = uv_c_dy;
                                                                            let _e2240 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2237, _e2238, _e2239);
                                                                            c_11 = _e2240;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2241 = uv_c;
                                                                    let _e2242 = textureSample(layer_c_tex, layer_c_smp, _e2241);
                                                                    c_11 = _e2242;
                                                                }
                                                            }
                                                            let _e2243 = sp;
                                                            let _e2245 = c_11;
                                                            wc = clamp((_e2243.y * _e2245.w), 0f, 1f);
                                                            let _e2252 = wc;
                                                            layer_c_w = _e2252;
                                                            let _e2253 = t;
                                                            let _e2254 = c_11;
                                                            let _e2255 = wc;
                                                            t = mix(_e2253, _e2254, vec4(_e2255));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2262 = eye_dist;
                                                    let _e2267 = flags;
                                                    let _e2272 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2262 < 50f))) && ((_e2267 & kFlagRoad) != 0u)) && ((_e2272 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2277 = v_uv0_1;
                                                            let _e2280 = textureSample(splat_map_tex, splat_map_smp, (_e2277 * 0.5f));
                                                            road_noise_luma = dot(_e2280.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2287 = road_noise_luma;
                                                            noise_edge = ((_e2287 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2292 = v_colour_1;
                                                    raw_b = clamp(_e2292.x, 0f, 1f);
                                                    let _e2300 = raw_b;
                                                    let _e2305 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2300) * (1f - smoothstep(0.88f, 1f, _e2305)));
                                                    let _e2310 = raw_b;
                                                    let _e2311 = noise_edge;
                                                    let _e2312 = edge_mask_b;
                                                    layer_b_w = clamp((_e2310 + (_e2311 * _e2312)), 0f, 1f);
                                                    let _e2318 = t;
                                                    let _e2319 = b;
                                                    let _e2320 = layer_b_w;
                                                    t = mix(_e2318, _e2319, vec4(_e2320));
                                                    let _e2323 = flags;
                                                    let _e2327 = flags;
                                                    if (((_e2323 & kFlagRoad) != 0u) && ((_e2327 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2332 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2332.params.w));
                                                            let _e2338 = tc_1;
                                                            if (abs(_e2338.x) < 0.0001f) {
                                                                let _e2344 = draw;
                                                                tc_1.x = _e2344.tint.z;
                                                            }
                                                            let _e2347 = tc_1;
                                                            if (abs(_e2347.y) < 0.0001f) {
                                                                let _e2353 = draw;
                                                                tc_1.y = _e2353.tint.w;
                                                            }
                                                            let _e2356 = v_uv0_1;
                                                            let _e2357 = tc_1;
                                                            let _e2359 = textureSample(layer_c_tex, layer_c_smp, (_e2356 * _e2357));
                                                            c_12 = _e2359;
                                                            let _e2361 = v_colour_1;
                                                            raw_c = clamp(_e2361.y, 0f, 1f);
                                                            let _e2369 = raw_c;
                                                            let _e2374 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2369) * (1f - smoothstep(0.88f, 1f, _e2374)));
                                                            let _e2379 = raw_c;
                                                            let _e2380 = noise_edge;
                                                            let _e2381 = edge_mask_c;
                                                            layer_c_w = clamp((_e2379 + (_e2380 * _e2381)), 0f, 1f);
                                                            let _e2387 = t;
                                                            let _e2388 = c_12;
                                                            let _e2389 = layer_c_w;
                                                            t = mix(_e2387, _e2388, vec4(_e2389));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2396 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2396 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2401 = flags;
                                            let _e2406 = eye_dist;
                                            if (((_e2401 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2406 < 50f))) {
                                                {
                                                    let _e2411 = road_noise_luma;
                                                    if (_e2411 >= 0f) {
                                                        let _e2414 = road_noise_luma;
                                                        local_30 = _e2414;
                                                    } else {
                                                        let _e2415 = v_uv0_1;
                                                        let _e2418 = textureSample(splat_map_tex, splat_map_smp, (_e2415 * 0.5f));
                                                        local_30 = dot(_e2418.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2426 = local_30;
                                                    rn_spec = _e2426;
                                                    let _e2428 = road_spec_mod;
                                                    let _e2431 = rn_spec;
                                                    road_spec_mod = (_e2428 * mix(0.88f, 1.12f, _e2431));
                                                }
                                            }
                                            let _e2434 = flags;
                                            let _e2439 = eye_dist;
                                            if (((_e2434 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2439 < 85f))) {
                                                {
                                                    let _e2444 = v_uv1_1;
                                                    let _e2445 = textureSample(spec_map_tex, spec_map_smp, _e2444);
                                                    r_mod = _e2445.xyz;
                                                    let _e2448 = t;
                                                    let _e2450 = t;
                                                    let _e2456 = r_mod;
                                                    let _e2463 = (_e2450.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2456), vec3(0.75f), vec3(1.22f)));
                                                    t.x = _e2463.x;
                                                    t.y = _e2463.y;
                                                    t.z = _e2463.z;
                                                    let _e2470 = road_spec_mod;
                                                    let _e2473 = r_mod;
                                                    road_spec_mod = (_e2470 * mix(0.86f, 1.14f, dot(_e2473, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                let _e2479 = flags;
                                if ((_e2479 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2483 = v_colour_1;
                                        let _e2488 = draw;
                                        let _e2491 = (pow(_e2483.xyz, vec3(2.2f)) * _e2488.tint.xyz);
                                        let _e2492 = v_colour_1;
                                        t = vec4<f32>(_e2491.x, _e2491.y, _e2491.z, _e2492.w);
                                    }
                                } else {
                                    {
                                        let _e2498 = draw;
                                        let _e2500 = _e2498.tint.xyz;
                                        t = vec4<f32>(_e2500.x, _e2500.y, _e2500.z, 1f);
                                    }
                                }
                            }
                            let _e2508 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2508 == kAdditive)) {
                                {
                                    let _e2511 = t;
                                    add_col = _e2511;
                                    let _e2513 = flags;
                                    let _e2517 = flags;
                                    let _e2522 = flags;
                                    if ((((_e2513 & kFlagTextured) != 0u) && ((_e2517 & kFlagVertexBlend) != 0u)) && ((_e2522 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2527 = frame;
                                            t_sec_1 = _e2527.env_basis_x.w;
                                            let _e2531 = v_uv0_1;
                                            let _e2532 = draw;
                                            base_uv = (_e2531 * _e2532.tint.xy);
                                            let _e2537 = base_uv;
                                            let _e2539 = t_sec_1;
                                            let _e2545 = textureSample(albedo_tex, albedo_smp, (_e2537 + vec2<f32>(0f, (-(_e2539) * 0.78f))));
                                            f1_ = _e2545;
                                            let _e2547 = base_uv;
                                            let _e2553 = t_sec_1;
                                            let _e2559 = textureSample(albedo_tex, albedo_smp, ((_e2547 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2553) * 1.24f))));
                                            f2_ = _e2559;
                                            let _e2561 = f1_;
                                            let _e2563 = f2_;
                                            let _e2567 = mix(_e2561.xyz, _e2563.xyz, vec3(0.42f));
                                            let _e2568 = f1_;
                                            let _e2570 = f2_;
                                            add_col = vec4<f32>(_e2567.x, _e2567.y, _e2567.z, clamp(max(_e2568.w, (_e2570.w * 0.85f)), 0f, 1f));
                                            let _e2582 = v_uv0_1;
                                            let _e2583 = draw;
                                            let _e2588 = t_sec_1;
                                            let _e2594 = textureSample(layer_b_tex, layer_b_smp, ((_e2582 * _e2583.tint.zw) + vec2<f32>(0f, (-(_e2588) * 0.45f))));
                                            op = _e2594;
                                            let _e2597 = add_col;
                                            let _e2599 = op;
                                            if (_e2599.w < 0.99f) {
                                                let _e2603 = op;
                                                local_31 = _e2603.w;
                                            } else {
                                                let _e2605 = op;
                                                local_31 = dot(_e2605.xyz, vec3(0.3333f));
                                            }
                                            let _e2611 = local_31;
                                            add_col.w = (_e2597.w * clamp(_e2611, 0f, 1f));
                                            let _e2619 = up_10;
                                            let _e2620 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2619, _e2620));
                                            let _e2624 = sky_col;
                                            let _e2627 = sun_col;
                                            let _e2629 = sun_above_a;
                                            foam_lit = ((_e2624 * 0.78f) + (_e2627 * (0.48f * _e2629)));
                                            let _e2634 = add_col;
                                            let _e2636 = add_col;
                                            let _e2638 = foam_lit;
                                            let _e2644 = (_e2636.xyz * clamp(_e2638, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2644.x;
                                            add_col.y = _e2644.y;
                                            add_col.z = _e2644.z;
                                        }
                                    }
                                    let _e2651 = add_col;
                                    let _e2653 = add_col;
                                    let _e2656 = v_colour_1;
                                    let _e2659 = draw;
                                    let _e2663 = v_position_1;
                                    let _e2664 = up_10;
                                    let _e2665 = haze_transmittance(_e2663, _e2664);
                                    add_lin = ((((_e2651.xyz * _e2653.w) * _e2656.w) * _e2659.up.w) * _e2665);
                                    let _e2668 = add_lin;
                                    let _e2669 = out_rgb(_e2668);
                                    out_color = vec4<f32>(_e2669.x, _e2669.y, _e2669.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2680 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2680 == kCoverage)) {
                                        {
                                            let _e2683 = t;
                                            let _e2685 = fwidth(_e2683.w);
                                            a_fw = clamp(max(_e2685, 0.0001f), 0.015f, 0.16f);
                                            let _e2692 = t;
                                            if (_e2692.w >= 0.85f) {
                                                local_32 = 1f;
                                            } else {
                                                let _e2697 = t;
                                                let _e2701 = a_fw;
                                                local_32 = clamp((((_e2697.w - 0.42f) / _e2701) + 0.5f), 0f, 1f);
                                            }
                                            let _e2709 = local_32;
                                            a2c_alpha = _e2709;
                                            let _e2710 = flags;
                                            let _e2714 = t;
                                            let _e2719 = a2c_alpha;
                                            if ((((_e2710 & kFlagAlphaTest) != 0u) && (_e2714.w < 0.42f)) || (_e2719 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e2723 = flags;
                                    if ((_e2723 & kFlagBillboard) != 0u) {
                                        let _e2727 = t;
                                        let _e2729 = t;
                                        let _e2732 = v_colour_1;
                                        let _e2741 = (_e2729.xyz * (1.85f * pow(max(_e2732.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e2741.x;
                                        t.y = _e2741.y;
                                        t.z = _e2741.z;
                                    }
                                    let _e2748 = n_geom;
                                    n_14 = _e2748;
                                    let _e2755 = flags;
                                    let _e2760 = flags;
                                    let _e2765 = flags;
                                    let _e2773 = flags;
                                    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e2755 & kFlagNormalMap) != 0u)) && ((_e2760 & kFlagBillboard) == 0u)) && ((_e2765 & 12u) != 0u)) && ((_e2773 & kFlagRoadModulate) == 0u)) {
                                        {
                                            let _e2778 = flags;
                                            let _e2785 = flags;
                                            explicit_norm_b = (((_e2778 & 1081344u) == 0u) && ((_e2785 & kFlagWaterNormalB) != 0u));
                                            let _e2791 = explicit_norm_b;
                                            if _e2791 {
                                                {
                                                    spec_slot_is_norm_b = true;
                                                }
                                            } else {
                                                let _e2793 = flags;
                                                if ((_e2793 & kFlagSpecMap) != 0u) {
                                                    {
                                                        let _e2800 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                        sp_avg = _e2800;
                                                        let _e2802 = sp_avg;
                                                        let _e2806 = sp_avg;
                                                        let _e2811 = sp_avg;
                                                        let _e2819 = sp_avg;
                                                        if ((((_e2802.z < 0.001f) && (_e2806.w > 0.995f)) && (abs((_e2811.x - 0.5f)) < 0.2f)) && (abs((_e2819.y - 0.5f)) < 0.2f)) {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2829 = flags;
                                    let _e2834 = flags;
                                    let _e2839 = draw;
                                    if (((!(kEnvProbe) && ((_e2829 & kFlagNormalMap) != 0u)) && ((_e2834 & kFlagBillboard) == 0u)) && (_e2839.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e2845 = flags;
                                                if ((_e2845 & kFlagRoad) != 0u) {
                                                    local_33 = 55f;
                                                } else {
                                                    local_33 = 45f;
                                                }
                                                let _e2852 = local_33;
                                                local_35 = _e2852;
                                            } else {
                                                let _e2853 = flags;
                                                if ((_e2853 & kFlagRoad) != 0u) {
                                                    local_34 = 95f;
                                                } else {
                                                    local_34 = 75f;
                                                }
                                                let _e2860 = local_34;
                                                local_35 = _e2860;
                                            }
                                            let _e2862 = local_35;
                                            nm_near = _e2862;
                                            if kMobileFast {
                                                let _e2864 = flags;
                                                if ((_e2864 & kFlagRoad) != 0u) {
                                                    local_36 = 95f;
                                                } else {
                                                    local_36 = 80f;
                                                }
                                                let _e2871 = local_36;
                                                local_38 = _e2871;
                                            } else {
                                                let _e2872 = flags;
                                                if ((_e2872 & kFlagRoad) != 0u) {
                                                    local_37 = 165f;
                                                } else {
                                                    local_37 = 130f;
                                                }
                                                let _e2879 = local_37;
                                                local_38 = _e2879;
                                            }
                                            let _e2881 = local_38;
                                            nm_far = _e2881;
                                            let _e2884 = nm_near;
                                            let _e2885 = nm_far;
                                            let _e2886 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e2884, _e2885, _e2886));
                                            let _e2890 = fade_nm;
                                            if (_e2890 > 0.001f) {
                                                {
                                                    let _e2898 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e2898.shadow_bias.z > 0.5f));
                                                    let _e2905 = v_uv0_1;
                                                    let _e2906 = draw;
                                                    nm_uv = (_e2905 * _e2906.tint.xy);
                                                    let _e2911 = uv0_dx_quad;
                                                    let _e2912 = draw;
                                                    nm_dx = (_e2911 * _e2912.tint.xy);
                                                    let _e2917 = uv0_dy_quad;
                                                    let _e2918 = draw;
                                                    nm_dy = (_e2917 * _e2918.tint.xy);
                                                    let _e2924 = hex_global_nm;
                                                    if _e2924 {
                                                        {
                                                            let _e2925 = use_hex;
                                                            if _e2925 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e2926 = hex_a;
                                                                            let _e2928 = hex_a;
                                                                            let _e2930 = hex_a;
                                                                            let _e2932 = nm_dx;
                                                                            let _e2933 = hex_rot_v(_e2930.cs1_, _e2932);
                                                                            let _e2934 = hex_a;
                                                                            let _e2936 = nm_dy;
                                                                            let _e2937 = hex_rot_v(_e2934.cs1_, _e2936);
                                                                            let _e2938 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2928.uv1_, _e2933, _e2937);
                                                                            let _e2945 = hex_rot_t(_e2926.cs1_, ((_e2938.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e2945;
                                                                            let _e2947 = hex_a;
                                                                            let _e2949 = hex_a;
                                                                            let _e2951 = hex_a;
                                                                            let _e2953 = nm_dx;
                                                                            let _e2954 = hex_rot_v(_e2951.cs2_, _e2953);
                                                                            let _e2955 = hex_a;
                                                                            let _e2957 = nm_dy;
                                                                            let _e2958 = hex_rot_v(_e2955.cs2_, _e2957);
                                                                            let _e2959 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2949.uv2_, _e2954, _e2958);
                                                                            let _e2966 = hex_rot_t(_e2947.cs2_, ((_e2959.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e2966;
                                                                            let _e2968 = hex_a;
                                                                            let _e2970 = hex_a;
                                                                            let _e2972 = hex_a;
                                                                            let _e2974 = nm_dx;
                                                                            let _e2975 = hex_rot_v(_e2972.cs3_, _e2974);
                                                                            let _e2976 = hex_a;
                                                                            let _e2978 = nm_dy;
                                                                            let _e2979 = hex_rot_v(_e2976.cs3_, _e2978);
                                                                            let _e2980 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2970.uv3_, _e2975, _e2979);
                                                                            let _e2987 = hex_rot_t(_e2968.cs3_, ((_e2980.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e2987;
                                                                            let _e2989 = _n1_;
                                                                            let _e2990 = hex_w_a;
                                                                            let _e2993 = _n2_;
                                                                            let _e2994 = hex_w_a;
                                                                            let _e2998 = _n3_;
                                                                            let _e2999 = hex_w_a;
                                                                            nm_dxy = (((_e2989 * _e2990.x) + (_e2993 * _e2994.y)) + (_e2998 * _e2999.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3005 = hex_blend;
                                                                    if (_e3005 < 0.999f) {
                                                                        {
                                                                            let _e3008 = nm_uv;
                                                                            let _e3009 = nm_dx;
                                                                            let _e3010 = nm_dy;
                                                                            let _e3011 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3008, _e3009, _e3010);
                                                                            let _e3018 = nm_dxy;
                                                                            let _e3019 = hex_blend;
                                                                            nm_dxy = mix(((_e3011.xy * 2f) - vec2(1f)), _e3018, vec2(_e3019));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3022 = nm_uv;
                                                                    let _e3023 = nm_dx;
                                                                    let _e3024 = nm_dy;
                                                                    let _e3025 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3022, _e3023, _e3024);
                                                                    nm_dxy = ((_e3025.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3032 = nm_uv;
                                                            let _e3033 = nm_dx;
                                                            let _e3034 = nm_dy;
                                                            let _e3035 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3032, _e3033, _e3034);
                                                            nm_dxy = ((_e3035.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3042 = n_geom;
                                                    let _e3043 = dp1_quad;
                                                    let _e3044 = dp2_quad;
                                                    let _e3045 = nm_dx;
                                                    let _e3046 = nm_dy;
                                                    let _e3047 = nm_dxy;
                                                    let _e3048 = perturb_normal_dxy_dp_duv(_e3042, _e3043, _e3044, _e3045, _e3046, _e3047);
                                                    np = _e3048;
                                                    let _e3052 = spec_slot_is_norm_b;
                                                    let _e3053 = layer_b_w;
                                                    if (_e3052 && (_e3053 > 0.01f)) {
                                                        {
                                                            let _e3057 = uv0_dx_quad;
                                                            let _e3058 = draw;
                                                            sb_dx = (_e3057 * _e3058.tint.zw);
                                                            let _e3063 = uv0_dy_quad;
                                                            let _e3064 = draw;
                                                            sb_dy = (_e3063 * _e3064.tint.zw);
                                                            let _e3070 = hex_global_nm;
                                                            let _e3071 = use_hex;
                                                            if (_e3070 && _e3071) {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3073 = hex_b;
                                                                            let _e3075 = hex_b;
                                                                            let _e3077 = hex_b;
                                                                            let _e3079 = sb_dx;
                                                                            let _e3080 = hex_rot_v(_e3077.cs1_, _e3079);
                                                                            let _e3081 = hex_b;
                                                                            let _e3083 = sb_dy;
                                                                            let _e3084 = hex_rot_v(_e3081.cs1_, _e3083);
                                                                            let _e3085 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3075.uv1_, _e3080, _e3084);
                                                                            let _e3092 = hex_rot_t(_e3073.cs1_, ((_e3085.xy * 2f) - vec2(1f)));
                                                                            _n1_1 = _e3092;
                                                                            let _e3094 = hex_b;
                                                                            let _e3096 = hex_b;
                                                                            let _e3098 = hex_b;
                                                                            let _e3100 = sb_dx;
                                                                            let _e3101 = hex_rot_v(_e3098.cs2_, _e3100);
                                                                            let _e3102 = hex_b;
                                                                            let _e3104 = sb_dy;
                                                                            let _e3105 = hex_rot_v(_e3102.cs2_, _e3104);
                                                                            let _e3106 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3096.uv2_, _e3101, _e3105);
                                                                            let _e3113 = hex_rot_t(_e3094.cs2_, ((_e3106.xy * 2f) - vec2(1f)));
                                                                            _n2_1 = _e3113;
                                                                            let _e3115 = hex_b;
                                                                            let _e3117 = hex_b;
                                                                            let _e3119 = hex_b;
                                                                            let _e3121 = sb_dx;
                                                                            let _e3122 = hex_rot_v(_e3119.cs3_, _e3121);
                                                                            let _e3123 = hex_b;
                                                                            let _e3125 = sb_dy;
                                                                            let _e3126 = hex_rot_v(_e3123.cs3_, _e3125);
                                                                            let _e3127 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3117.uv3_, _e3122, _e3126);
                                                                            let _e3134 = hex_rot_t(_e3115.cs3_, ((_e3127.xy * 2f) - vec2(1f)));
                                                                            _n3_1 = _e3134;
                                                                            let _e3136 = _n1_1;
                                                                            let _e3137 = hex_w_b;
                                                                            let _e3140 = _n2_1;
                                                                            let _e3141 = hex_w_b;
                                                                            let _e3145 = _n3_1;
                                                                            let _e3146 = hex_w_b;
                                                                            nm_b_dxy = (((_e3136 * _e3137.x) + (_e3140 * _e3141.y)) + (_e3145 * _e3146.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3152 = hex_blend;
                                                                    if (_e3152 < 0.999f) {
                                                                        {
                                                                            let _e3155 = uv_b_saved;
                                                                            let _e3156 = sb_dx;
                                                                            let _e3157 = sb_dy;
                                                                            let _e3158 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3155, _e3156, _e3157);
                                                                            let _e3165 = nm_b_dxy;
                                                                            let _e3166 = hex_blend;
                                                                            nm_b_dxy = mix(((_e3158.xy * 2f) - vec2(1f)), _e3165, vec2(_e3166));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3169 = uv_b_saved;
                                                                    let _e3170 = sb_dx;
                                                                    let _e3171 = sb_dy;
                                                                    let _e3172 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3169, _e3170, _e3171);
                                                                    nm_b_dxy = ((_e3172.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                            let _e3179 = n_geom;
                                                            let _e3180 = dp1_quad;
                                                            let _e3181 = dp2_quad;
                                                            let _e3182 = sb_dx;
                                                            let _e3183 = sb_dy;
                                                            let _e3184 = nm_b_dxy;
                                                            let _e3185 = perturb_normal_dxy_dp_duv(_e3179, _e3180, _e3181, _e3182, _e3183, _e3184);
                                                            np_b = _e3185;
                                                            let _e3187 = np;
                                                            let _e3188 = np_b;
                                                            let _e3189 = layer_b_w;
                                                            np = normalize(mix(_e3187, _e3188, vec3(_e3189)));
                                                        }
                                                    }
                                                    let _e3193 = spec_slot_is_norm_b;
                                                    let _e3195 = flags;
                                                    let _e3200 = layer_b_w;
                                                    let _e3203 = layer_c_w;
                                                    if ((!(_e3193) && ((_e3195 & kFlagRoad) != 0u)) && ((_e3200 > 0.01f) || (_e3203 > 0.01f))) {
                                                        {
                                                            let _e3208 = nm_strength;
                                                            let _e3211 = layer_b_w;
                                                            let _e3215 = layer_c_w;
                                                            nm_strength = (_e3208 * (mix(1f, 0.58f, _e3211) * mix(1f, 0.45f, _e3215)));
                                                        }
                                                    }
                                                    let _e3219 = n_geom;
                                                    let _e3220 = np;
                                                    let _e3221 = fade_nm;
                                                    let _e3222 = nm_strength;
                                                    n_14 = normalize(mix(_e3219, _e3220, vec3((_e3221 * _e3222))));
                                                }
                                            }
                                        }
                                    }
                                    let _e3230 = flags;
                                    let _e3235 = spec_slot_is_norm_b;
                                    let _e3238 = flags;
                                    let _e3243 = flags;
                                    let _e3251 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3230 & kFlagSpecMap) != 0u)) && !(_e3235)) && ((_e3238 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3243 & 12u) != 0u)) && ((_e3251 & kFlagNormalMap) != 0u))));
                                    let _e3259 = has_real_spec;
                                    if _e3259 {
                                        {
                                            let _e3260 = v_uv0_1;
                                            let _e3261 = draw;
                                            sp_uv = (_e3260 * _e3261.tint.xy);
                                            let _e3266 = uv0_dx_quad;
                                            let _e3267 = draw;
                                            sp_dx = (_e3266 * _e3267.tint.xy);
                                            let _e3272 = uv0_dy_quad;
                                            let _e3273 = draw;
                                            sp_dy = (_e3272 * _e3273.tint.xy);
                                            let _e3281 = frame;
                                            let _e3287 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3281.shadow_bias.z > 0.5f)) && _e3287) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3289 = hex_a;
                                                            let _e3291 = hex_a;
                                                            let _e3293 = sp_dx;
                                                            let _e3294 = hex_rot_v(_e3291.cs1_, _e3293);
                                                            let _e3295 = hex_a;
                                                            let _e3297 = sp_dy;
                                                            let _e3298 = hex_rot_v(_e3295.cs1_, _e3297);
                                                            let _e3299 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3289.uv1_, _e3294, _e3298);
                                                            _s1_ = _e3299;
                                                            let _e3301 = hex_a;
                                                            let _e3303 = hex_a;
                                                            let _e3305 = sp_dx;
                                                            let _e3306 = hex_rot_v(_e3303.cs2_, _e3305);
                                                            let _e3307 = hex_a;
                                                            let _e3309 = sp_dy;
                                                            let _e3310 = hex_rot_v(_e3307.cs2_, _e3309);
                                                            let _e3311 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3301.uv2_, _e3306, _e3310);
                                                            _s2_ = _e3311;
                                                            let _e3313 = hex_a;
                                                            let _e3315 = hex_a;
                                                            let _e3317 = sp_dx;
                                                            let _e3318 = hex_rot_v(_e3315.cs3_, _e3317);
                                                            let _e3319 = hex_a;
                                                            let _e3321 = sp_dy;
                                                            let _e3322 = hex_rot_v(_e3319.cs3_, _e3321);
                                                            let _e3323 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3313.uv3_, _e3318, _e3322);
                                                            _s3_ = _e3323;
                                                            let _e3325 = _s1_;
                                                            let _e3326 = hex_w_a;
                                                            let _e3329 = _s2_;
                                                            let _e3330 = hex_w_a;
                                                            let _e3334 = _s3_;
                                                            let _e3335 = hex_w_a;
                                                            sp_sample = (((_e3325 * _e3326.x) + (_e3329 * _e3330.y)) + (_e3334 * _e3335.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e3341 = hex_blend;
                                                    if (_e3341 < 0.999f) {
                                                        {
                                                            let _e3344 = sp_uv;
                                                            let _e3345 = sp_dx;
                                                            let _e3346 = sp_dy;
                                                            let _e3347 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3344, _e3345, _e3346);
                                                            let _e3348 = sp_sample;
                                                            let _e3349 = hex_blend;
                                                            sp_sample = mix(_e3347, _e3348, vec4(_e3349));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3352 = sp_uv;
                                                    let _e3353 = sp_dx;
                                                    let _e3354 = sp_dy;
                                                    let _e3355 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3352, _e3353, _e3354);
                                                    sp_sample = _e3355;
                                                }
                                            }
                                            let _e3356 = sp_sample;
                                            spec_mask = dot(_e3356.xyz, vec3(0.3333f));
                                        }
                                    }
                                    let _e3367 = flags;
                                    if ((_e3367 & 1097776u) == 0u) {
                                        {
                                            let _e3380 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3380.params.w));
                                            let _e3386 = lmp;
                                            let _e3391 = lmp;
                                            if ((_e3386.y < -0.01f) && (_e3391.y >= -4.5f)) {
                                                {
                                                    let _e3397 = lmp;
                                                    refl_strength = -(_e3397.y);
                                                    let _e3400 = flags;
                                                    let _e3404 = lmp;
                                                    let _e3409 = lmp;
                                                    if ((((_e3400 & kFlagLightMap) != 0u) && (_e3404.x > 0.01f)) && (_e3409.x <= 6f)) {
                                                        let _e3414 = lmp;
                                                        lm_scale = _e3414.x;
                                                    }
                                                }
                                            } else {
                                                let _e3416 = flags;
                                                let _e3420 = lmp;
                                                let _e3425 = lmp;
                                                if ((((_e3416 & kFlagLightMap) != 0u) && (_e3420.x > 0.01f)) && (_e3425.x <= 6f)) {
                                                    {
                                                        let _e3430 = lmp;
                                                        lm_scale = _e3430.x;
                                                        let _e3432 = lmp;
                                                        let _e3436 = lmp;
                                                        if ((_e3432.y >= 0f) && (_e3436.y <= 0.5f)) {
                                                            let _e3441 = lmp;
                                                            ao_floor = _e3441.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3445 = flags;
                                    let _e3449 = flags;
                                    if (((_e3445 & kFlagAoMap) != 0u) && ((_e3449 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3454 = ao_floor;
                                            let _e3456 = ao_floor;
                                            let _e3458 = v_uv2_1;
                                            let _e3459 = textureSample(ao_map_tex, ao_map_smp, _e3458);
                                            ao = (_e3454 + ((1f - _e3456) * _e3459.y));
                                        }
                                    }
                                    let _e3463 = n_14;
                                    let _e3464 = sun_8;
                                    ndl = max(dot(_e3463, _e3464), 0f);
                                    let _e3471 = flags;
                                    is_bb_shadow = ((_e3471 & kFlagBillboard) != 0u);
                                    let _e3476 = shadow_scale;
                                    let _e3479 = is_bb_shadow;
                                    let _e3480 = ndl;
                                    if ((_e3476 > 0.001f) && (_e3479 || (_e3480 > 0f))) {
                                        {
                                            let _e3485 = v_position_1;
                                            let _e3486 = is_bb_shadow;
                                            if _e3486 {
                                                let _e3487 = up_10;
                                                local_39 = _e3487;
                                            } else {
                                                let _e3488 = n_geom;
                                                local_39 = _e3488;
                                            }
                                            let _e3490 = local_39;
                                            let _e3491 = is_bb_shadow;
                                            let _e3493 = blend_2;
                                            let _e3498 = blend_2;
                                            let _e3501 = is_bb_shadow;
                                            let _e3503 = eye_dist;
                                            let _e3508 = sun_shadow(_e3485, _e3490, (!(_e3491) && (_e3493 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3498 == kCoverage)) || _e3501) || (kMobileFast && (_e3503 > 45f))));
                                            s_val = _e3508;
                                            let _e3510 = is_bb_shadow;
                                            if _e3510 {
                                                let _e3513 = s_val;
                                                local_40 = mix(0.32f, 1f, _e3513);
                                            } else {
                                                let _e3515 = s_val;
                                                local_40 = _e3515;
                                            }
                                            let _e3517 = local_40;
                                            raw_shade = _e3517;
                                        }
                                    }
                                    let _e3519 = raw_shade;
                                    let _e3520 = shadow_scale;
                                    shade = mix(1f, _e3519, _e3520);
                                    let _e3523 = frame;
                                    if (_e3523.sun_color.w >= 0f) {
                                        let _e3528 = frame;
                                        local_41 = max(_e3528.car_light_top.w, 0.01f);
                                    } else {
                                        local_41 = 1f;
                                    }
                                    let _e3535 = local_41;
                                    ibl_amb = _e3535;
                                    let _e3537 = flags;
                                    let _e3546 = flags;
                                    is_prop_pix = (((_e3537 & 896u) != 0u) && ((_e3546 & kFlagBillboard) == 0u));
                                    let _e3552 = is_prop_pix;
                                    if _e3552 {
                                        let _e3554 = sky_col;
                                        let _e3557 = gnd_col;
                                        local_42 = ((0.7f * _e3554) + (0.3f * _e3557));
                                    } else {
                                        let _e3560 = gnd_col;
                                        let _e3561 = sky_col;
                                        let _e3564 = n_14;
                                        let _e3565 = up_10;
                                        local_42 = mix(_e3560, _e3561, vec3((0.5f + (0.5f * dot(_e3564, _e3565)))));
                                    }
                                    let _e3572 = local_42;
                                    hemi_amb = _e3572;
                                    let _e3574 = draw;
                                    let _e3577 = draw;
                                    emissive_force = clamp(((_e3574.params.z - floor((_e3577.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e3590 = flags;
                                    has_lm = ((_e3590 & kFlagLightMap) != 0u);
                                    let _e3595 = flags;
                                    has_em = ((_e3595 & kFlagEmissiveMap) != 0u);
                                    let _e3603 = has_lm;
                                    if _e3603 {
                                        {
                                            let _e3604 = frame;
                                            let _e3607 = emissive_force;
                                            lm_gain = max(_e3604.sky_color.w, _e3607);
                                            let _e3610 = lm_gain;
                                            if (_e3610 > 0.002f) {
                                                {
                                                    let _e3613 = v_uv2_1;
                                                    let _e3614 = sample_light_map_clamp(_e3613);
                                                    let _e3616 = lm_gain;
                                                    let _e3617 = lm_scale;
                                                    lm_irrad = (_e3614.xyz * (_e3616 * _e3617));
                                                }
                                            }
                                        }
                                    }
                                    let _e3620 = blend_2;
                                    let _e3622 = flags;
                                    let _e3632 = flags;
                                    is_terrain_or_road = (((_e3620 == kOpaque) && ((_e3622 & 1048588u) != 0u)) && ((_e3632 & 229424u) == 0u));
                                    let _e3647 = is_terrain_or_road;
                                    let _e3648 = v_colour_1;
                                    if (_e3647 && (_e3648.w < 0.995f)) {
                                        let _e3653 = v_colour_1;
                                        let _e3655 = v_colour_1;
                                        local_43 = (_e3653.w * _e3655.w);
                                    } else {
                                        local_43 = 1f;
                                    }
                                    let _e3660 = local_43;
                                    vcol_a_dark = _e3660;
                                    let _e3662 = t;
                                    let _e3664 = vcol_a_dark;
                                    albedo_shaded = (_e3662.xyz * _e3664);
                                    let _e3667 = sun_col;
                                    let _e3668 = ndl;
                                    let _e3670 = shade;
                                    let _e3672 = hemi_amb;
                                    let _e3674 = ao;
                                    let _e3676 = lm_irrad;
                                    light = (((((_e3667 * _e3668) * _e3670) + _e3672) * _e3674) + _e3676);
                                    let _e3679 = albedo_shaded;
                                    let _e3680 = light;
                                    let _e3682 = draw;
                                    colour_4 = ((_e3679 * _e3680) * _e3682.up.w);
                                    let _e3687 = flags;
                                    is_tree_foliage = ((_e3687 & 393216u) == 393216u);
                                    let _e3697 = flags;
                                    let _e3701 = is_tree_foliage;
                                    is_foliage_sss = (((_e3697 & kFlagBillboard) != 0u) || _e3701);
                                    let _e3704 = is_foliage_sss;
                                    if _e3704 {
                                        {
                                            let _e3705 = up_10;
                                            let _e3706 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3705, _e3706), 0f, 1f);
                                            let _e3714 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3714);
                                            let _e3717 = sss_vis;
                                            if (_e3717 > 0.001f) {
                                                {
                                                    let _e3720 = view;
                                                    let _e3721 = sun_8;
                                                    bs_d = clamp(dot(_e3720, -(_e3721)), 0f, 1f);
                                                    let _e3728 = bs_d;
                                                    let _e3729 = bs_d;
                                                    let _e3731 = bs_d;
                                                    back_scatter = ((_e3728 * _e3729) * _e3731);
                                                    let _e3734 = n_14;
                                                    let _e3736 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3734), _e3736) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3746 = flags;
                                                    if ((_e3746 & kFlagBillboard) != 0u) {
                                                        local_44 = 0.42f;
                                                    } else {
                                                        local_44 = 0.3f;
                                                    }
                                                    let _e3753 = local_44;
                                                    let _e3754 = sss_vis;
                                                    sss_gain = (_e3753 * _e3754);
                                                    let _e3757 = t;
                                                    let _e3764 = sun_col;
                                                    let _e3766 = back_scatter;
                                                    let _e3769 = rim_wrap;
                                                    let _e3776 = shade;
                                                    let _e3779 = sss_gain;
                                                    let _e3781 = ao;
                                                    fol_sss = ((((((_e3757.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3764) * ((_e3766 * 0.72f) + (_e3769 * 0.28f))) * mix(0.25f, 1f, _e3776)) * _e3779) * _e3781);
                                                    let _e3784 = colour_4;
                                                    let _e3785 = fol_sss;
                                                    let _e3786 = draw;
                                                    colour_4 = (_e3784 + (_e3785 * _e3786.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3799 = flags;
                                    let _e3804 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e3799 & kFlagRoad) != 0u)) && ((_e3804 & kFlagBillboard) == 0u));
                                    let _e3810 = is_road_pix;
                                    if _e3810 {
                                        {
                                            let _e3811 = t;
                                            let _e3813 = t;
                                            rb_ratio = (_e3811.x / max(_e3813.z, 0.02f));
                                            let _e3819 = t;
                                            let _e3821 = t;
                                            gb_ratio = (_e3819.y / max(_e3821.z, 0.02f));
                                            let _e3827 = t;
                                            let _e3829 = t;
                                            rg_ratio = (_e3827.x / max(_e3829.y, 0.02f));
                                            let _e3837 = rb_ratio;
                                            let _e3841 = gb_ratio;
                                            let _e3847 = rg_ratio;
                                            ochre_mask = ((smoothstep(1.35f, 1.9f, _e3837) * smoothstep(1.12f, 1.45f, _e3841)) * (1f - smoothstep(1.75f, 2.35f, _e3847)));
                                            let _e3852 = has_real_spec;
                                            if _e3852 {
                                                let _e3853 = ochre_mask;
                                                local_45 = (_e3853 * 0.35f);
                                            } else {
                                                let _e3856 = ochre_mask;
                                                local_45 = _e3856;
                                            }
                                            let _e3858 = local_45;
                                            dirt_road = _e3858;
                                            let _e3862 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e3862));
                                            let _e3868 = layer_b_w;
                                            let _e3872 = layer_c_w;
                                            let _e3875 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e3868) * mix(1f, 0.26f, _e3872)) * _e3875);
                                            let _e3879 = layer_b_w;
                                            let _e3883 = layer_c_w;
                                            let _e3888 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e3879) * mix(1f, 0.22f, _e3883)) * mix(1f, 0.35f, _e3888));
                                            if kEnableSsr {
                                                let _e3893 = spec_mask;
                                                let _e3896 = road_spec_mod;
                                                let _e3898 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e3893)) * _e3896) * _e3898), 0.02f, 0.44f);
                                            }
                                            let _e3906 = up_10;
                                            let _e3907 = sun_8;
                                            let _e3911 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e3906, _e3907)) * (1f - clamp(_e3911.sky_color.w, 0f, 1f)));
                                            let _e3920 = road_day;
                                            if (_e3920 > 0.001f) {
                                                {
                                                    let _e3923 = n_14;
                                                    let _e3924 = view;
                                                    nv_road = clamp(dot(_e3923, _e3924), 0f, 1f);
                                                    let _e3930 = view;
                                                    let _e3932 = n_14;
                                                    road_refl_dir = reflect(-(_e3930), _e3932);
                                                    let _e3935 = road_refl_dir;
                                                    let _e3936 = sun_8;
                                                    rs_dot = max(dot(_e3935, _e3936), 0f);
                                                    let _e3941 = rs_dot;
                                                    let _e3942 = rs_dot;
                                                    rs2_ = (_e3941 * _e3942);
                                                    if kMobileFast {
                                                        let _e3945 = rs2_;
                                                        let _e3946 = rs2_;
                                                        local_46 = (_e3945 * _e3946);
                                                    } else {
                                                        let _e3948 = rs_dot;
                                                        local_46 = pow(_e3948, 4.5f);
                                                    }
                                                    let _e3952 = local_46;
                                                    road_sun_align = _e3952;
                                                    let _e3954 = sky_col;
                                                    let _e3955 = ibl_amb;
                                                    let _e3959 = frame;
                                                    let _e3965 = frame;
                                                    let _e3970 = sun_col;
                                                    let _e3974 = road_sun_align;
                                                    road_env_col = mix((((_e3954 * _e3955) * 1.15f) + (_e3959.fog_color.xyz * 0.35f)), max((_e3965.fog_scatter.xyz * 1.45f), (_e3970 * 0.85f)), vec3(_e3974));
                                                    let _e3979 = nv_road;
                                                    omv_rd = (1f - _e3979);
                                                    let _e3982 = omv_rd;
                                                    let _e3983 = omv_rd;
                                                    omv_rd2_ = (_e3982 * _e3983);
                                                    let _e3988 = omv_rd2_;
                                                    let _e3989 = omv_rd2_;
                                                    let _e3993 = road_layer_spec;
                                                    let _e3995 = road_spec_mod;
                                                    let _e3999 = shade;
                                                    let _e4002 = ao;
                                                    let _e4004 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e3988 * _e3989))) * _e3993) * _e3995) * mix(0.45f, 1f, _e3999)) * _e4002) * _e4004);
                                                    let _e4007 = colour_4;
                                                    let _e4008 = road_env_col;
                                                    let _e4009 = road_env_fres;
                                                    let _e4011 = draw;
                                                    colour_4 = (_e4007 + ((_e4008 * _e4009) * _e4011.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4020 = refl_strength;
                                    let _e4024 = flags;
                                    if (((kWorldPassMode != 2i) && (_e4020 > 0.01f)) && ((_e4024 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4031 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e4031, 0f, 1f)));
                                            let _e4037 = is_road_pix;
                                            if (kEnableSsr && !(_e4037)) {
                                                let _e4042 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e4042)), 0.3f, 0.68f);
                                            }
                                            let _e4048 = n_14;
                                            let _e4049 = view;
                                            nv_r = clamp(dot(_e4048, _e4049), 0f, 1f);
                                            let _e4055 = view;
                                            let _e4057 = n_14;
                                            r_dir_1 = reflect(-(_e4055), _e4057);
                                            let _e4060 = r_dir_1;
                                            let _e4061 = up_10;
                                            r_up_1 = dot(_e4060, _e4061);
                                            let _e4064 = r_up_1;
                                            if (_e4064 < 0.04f) {
                                                let _e4067 = r_dir_1;
                                                let _e4068 = up_10;
                                                let _e4070 = r_up_1;
                                                r_dir_1 = normalize((_e4067 + (_e4068 * (0.04f - _e4070))));
                                            }
                                            let _e4077 = refl_strength;
                                            refl_mip = mix(2.5f, 1.2f, clamp((_e4077 * 0.45f), 0f, 1f));
                                            let _e4085 = frame;
                                            if (_e4085.shadow_far_bias.z > 0.5f) {
                                                let _e4090 = r_dir_1;
                                                let _e4091 = render_to_game_dir(_e4090);
                                                let _e4092 = refl_mip;
                                                let _e4093 = textureSampleLevel(environment_tex, environment_smp, _e4091, _e4092);
                                                local_47 = _e4093.xyz;
                                            } else {
                                                let _e4095 = gnd_col;
                                                let _e4096 = sky_col;
                                                let _e4100 = r_dir_1;
                                                let _e4101 = up_10;
                                                let _e4106 = ibl_amb;
                                                local_47 = (mix(_e4095, _e4096, vec3(smoothstep(-0.08f, 0.35f, dot(_e4100, _e4101)))) * _e4106);
                                            }
                                            let _e4109 = local_47;
                                            env_refl = _e4109;
                                            let _e4111 = n_14;
                                            let _e4112 = up_10;
                                            up_fac = clamp(((dot(_e4111, _e4112) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4122 = gnd_col;
                                            let _e4123 = sky_col;
                                            let _e4126 = up_fac;
                                            let _e4131 = ibl_amb;
                                            bounce_floor = ((mix(_e4122, _e4123, vec3((0.25f + (0.55f * _e4126)))) * _e4131) * 0.72f);
                                            let _e4136 = env_refl;
                                            let _e4137 = bounce_floor;
                                            env_refl = max(_e4136, _e4137);
                                            let _e4140 = nv_r;
                                            omv_r = (1f - _e4140);
                                            let _e4145 = omv_r;
                                            let _e4146 = omv_r;
                                            let _e4148 = omv_r;
                                            let _e4152 = refl_mask;
                                            let _e4154 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4145 * _e4146) * _e4148))) * _e4152) * clamp((_e4154 * 0.42f), 0.18f, 0.88f));
                                            let _e4162 = hemi_amb;
                                            let _e4165 = up_fac;
                                            let _e4169 = refl_mask;
                                            satin_sheen = ((_e4162 * (0.07f + (0.08f * _e4165))) * _e4169);
                                            let _e4172 = colour_4;
                                            let _e4173 = env_refl;
                                            let _e4174 = fres_refl;
                                            let _e4178 = shade;
                                            let _e4181 = satin_sheen;
                                            let _e4183 = ao;
                                            let _e4185 = draw;
                                            colour_4 = (_e4172 + (((((_e4173 * _e4174) * mix(0.62f, 1f, _e4178)) + _e4181) * _e4183) * _e4185.up.w));
                                        }
                                    }
                                    let _e4190 = ndl;
                                    let _e4193 = flags;
                                    if ((_e4190 > 0f) && ((_e4193 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4198 = view;
                                            let _e4199 = sun_8;
                                            h_v = normalize((_e4198 + _e4199));
                                            let _e4203 = n_14;
                                            let _e4204 = view;
                                            nv_s = clamp(dot(_e4203, _e4204), 0f, 1f);
                                            let _e4211 = nv_s;
                                            omv_s = (1f - _e4211);
                                            let _e4214 = omv_s;
                                            let _e4215 = omv_s;
                                            omv_s2_ = (_e4214 * _e4215);
                                            let _e4218 = is_road_pix;
                                            if _e4218 {
                                                {
                                                    let _e4223 = flags;
                                                    if ((_e4223 & 16400u) == 0u) {
                                                        {
                                                            let _e4230 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4230.params.w));
                                                            let _e4236 = rp;
                                                            let _e4240 = rp;
                                                            let _e4245 = rp;
                                                            let _e4250 = rp;
                                                            if ((((_e4236.x > 0.01f) && (_e4240.x <= 4f)) && (_e4245.y >= 4f)) && (_e4250.y <= 256f)) {
                                                                {
                                                                    let _e4255 = rp;
                                                                    road_spec_scale = _e4255.x;
                                                                    let _e4257 = rp;
                                                                    road_gloss = _e4257.y;
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e4259 = road_gloss;
                                                    let _e4260 = road_layer_gloss;
                                                    eff_gloss = max((_e4259 * _e4260), 6f);
                                                    if kMobileFast {
                                                        let _e4267 = omv_s2_;
                                                        let _e4268 = omv_s2_;
                                                        local_48 = (_e4267 * _e4268);
                                                    } else {
                                                        let _e4270 = omv_s;
                                                        local_48 = pow(_e4270, 3.5f);
                                                    }
                                                    let _e4274 = local_48;
                                                    fres_r = (0.05f + (0.42f * _e4274));
                                                    let _e4278 = n_14;
                                                    let _e4279 = h_v;
                                                    nh_r = max(dot(_e4278, _e4279), 0f);
                                                    let _e4286 = ndl;
                                                    let _e4290 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4286) * mix(0.55f, 1f, _e4290));
                                                    let _e4294 = nh_r;
                                                    let _e4295 = eff_gloss;
                                                    let _e4299 = nh_r;
                                                    let _e4300 = eff_gloss;
                                                    let _e4309 = road_spec_scale;
                                                    let _e4313 = road_layer_spec;
                                                    let _e4315 = fres_r;
                                                    let _e4317 = spec_mask;
                                                    let _e4319 = road_spec_mod;
                                                    let _e4321 = road_sun_vis;
                                                    let _e4323 = shade;
                                                    spec_r = (((((((((pow(_e4294, _e4295) * 0.68f) + (pow(_e4299, max((_e4300 * 0.18f), 3.5f)) * 0.26f)) * (_e4309 / 0.72f)) * _e4313) * _e4315) * _e4317) * _e4319) * _e4321) * _e4323);
                                                    let _e4326 = colour_4;
                                                    let _e4327 = sun_col;
                                                    let _e4328 = spec_r;
                                                    let _e4330 = draw;
                                                    colour_4 = (_e4326 + ((_e4327 * _e4328) * _e4330.up.w));
                                                }
                                            } else {
                                                let _e4337 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4337 > 0.01f)) {
                                                    {
                                                        let _e4341 = n_14;
                                                        let _e4342 = h_v;
                                                        nh_g = max(dot(_e4341, _e4342), 0f);
                                                        let _e4349 = omv_s2_;
                                                        let _e4350 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4349 * _e4350)));
                                                        let _e4355 = nh_g;
                                                        let _e4360 = nh_g;
                                                        let _e4366 = fres_g;
                                                        let _e4368 = refl_mask;
                                                        let _e4370 = ndl;
                                                        let _e4372 = shade;
                                                        spec_g = ((((((pow(_e4355, 6.5f) * 0.42f) + (pow(_e4360, 36f) * 0.48f)) * _e4366) * _e4368) * _e4370) * _e4372);
                                                        let _e4375 = colour_4;
                                                        let _e4376 = sun_col;
                                                        let _e4377 = spec_g;
                                                        let _e4379 = draw;
                                                        colour_4 = (_e4375 + ((_e4376 * _e4377) * _e4379.up.w));
                                                    }
                                                } else {
                                                    let _e4384 = has_real_spec;
                                                    if _e4384 {
                                                        {
                                                            let _e4387 = layer_b_w;
                                                            let _e4391 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4387) * mix(1f, 0.36f, _e4391));
                                                            let _e4397 = layer_b_w;
                                                            let _e4400 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4397 * 0.72f) + (_e4400 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4411 = spec_mask;
                                                                let _e4414 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4411)) * _e4414), 0f, 0.13f);
                                                            }
                                                            let _e4421 = omv_s2_;
                                                            let _e4422 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4421 * _e4422)));
                                                            let _e4427 = n_14;
                                                            let _e4428 = h_v;
                                                            let _e4432 = terrain_layer_gloss;
                                                            let _e4434 = fres;
                                                            let _e4436 = spec_mask;
                                                            let _e4438 = terrain_layer_spec;
                                                            let _e4440 = ndl;
                                                            let _e4442 = shade;
                                                            spec = ((((((pow(max(dot(_e4427, _e4428), 0f), _e4432) * _e4434) * _e4436) * _e4438) * _e4440) * _e4442) * 0.22f);
                                                            let _e4447 = colour_4;
                                                            let _e4448 = sun_col;
                                                            let _e4449 = spec;
                                                            let _e4451 = draw;
                                                            colour_4 = (_e4447 + ((_e4448 * _e4449) * _e4451.up.w));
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
                                    let _e4459 = local_49;
                                    hl_cap = _e4459;
                                    let _e4461 = headlights;
                                    let _e4467 = hl_cap;
                                    hl_count = min(i32((_e4461.count_night.x + 0.5f)), _e4467);
                                    let _e4470 = headlights;
                                    hl_night = _e4470.count_night.y;
                                    let _e4475 = hl_count;
                                    let _e4479 = hl_night;
                                    if ((!(kEnvProbe) && (_e4475 > 0i)) && (_e4479 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4488 = i_5;
                                                let _e4489 = hl_count;
                                                if !((_e4488 < _e4489)) {
                                                    break;
                                                }
                                                {
                                                    let _e4495 = i_5;
                                                    let _e4498 = headlights.beams[_e4495];
                                                    origin_1 = _e4498.origin_range.xyz;
                                                    let _e4502 = i_5;
                                                    let _e4505 = headlights.beams[_e4502];
                                                    range_1 = _e4505.origin_range.w;
                                                    let _e4509 = v_position_1;
                                                    let _e4510 = origin_1;
                                                    to_p_1 = (_e4509 - _e4510);
                                                    let _e4513 = to_p_1;
                                                    let _e4514 = to_p_1;
                                                    d2_1 = dot(_e4513, _e4514);
                                                    let _e4517 = d2_1;
                                                    let _e4518 = range_1;
                                                    let _e4519 = range_1;
                                                    let _e4522 = d2_1;
                                                    if ((_e4517 >= (_e4518 * _e4519)) || (_e4522 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4526 = i_5;
                                                    let _e4529 = headlights.beams[_e4526];
                                                    bdir_1 = _e4529.dir_power.xyz;
                                                    let _e4533 = to_p_1;
                                                    let _e4534 = bdir_1;
                                                    fwd_dot = dot(_e4533, _e4534);
                                                    let _e4537 = fwd_dot;
                                                    if (_e4537 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4540 = i_5;
                                                    let _e4543 = headlights.beams[_e4540];
                                                    let _e4545 = v_position_1;
                                                    c_13 = (_e4543.proj * vec4<f32>(_e4545.x, _e4545.y, _e4545.z, 1f));
                                                    let _e4553 = c_13;
                                                    if (_e4553.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4557 = c_13;
                                                    let _e4559 = c_13;
                                                    buv_1 = (((_e4557.xy / vec2(_e4559.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4569 = buv_1;
                                                    let _e4573 = buv_1;
                                                    let _e4578 = buv_1;
                                                    let _e4583 = buv_1;
                                                    if ((((_e4569.x <= 0f) || (_e4573.x >= 1f)) || (_e4578.y <= 0f)) || (_e4583.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4588 = buv_1;
                                                    let _e4589 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4588);
                                                    ck_1 = _e4589;
                                                    let _e4591 = ck_1;
                                                    let _e4593 = ck_1;
                                                    let _e4596 = ck_1;
                                                    let _e4599 = ck_1;
                                                    pattern_1 = (max(max(_e4591.x, _e4593.y), _e4596.z) * max(_e4599.w, 0.25f));
                                                    let _e4605 = d2_1;
                                                    dist_1 = sqrt(_e4605);
                                                    let _e4609 = dist_1;
                                                    let _e4610 = range_1;
                                                    att_1 = pow(clamp((1f - (_e4609 / _e4610)), 0f, 1f), 1.35f);
                                                    let _e4621 = buv_1;
                                                    let _e4627 = buv_1;
                                                    let _e4634 = buv_1;
                                                    let _e4641 = buv_1;
                                                    edge_1 = (((smoothstep(0f, 0.08f, _e4621.x) * (1f - smoothstep(0.92f, 1f, _e4627.x))) * smoothstep(0f, 0.08f, _e4634.y)) * (1f - smoothstep(0.92f, 1f, _e4641.y)));
                                                    let _e4647 = n_14;
                                                    let _e4648 = to_p_1;
                                                    let _e4650 = dist_1;
                                                    nl_hl_1 = dot(_e4647, vec3<f32>((-(_e4648) / vec3(_e4650))));
                                                    let _e4659 = nl_hl_1;
                                                    let _e4663 = nl_hl_1;
                                                    facing_1 = (smoothstep(-0.05f, 0.02f, _e4659) * mix(0.35f, 1f, clamp(_e4663, 0f, 1f)));
                                                    let _e4670 = hl_sum;
                                                    let _e4671 = i_5;
                                                    let _e4674 = headlights.beams[_e4671];
                                                    let _e4677 = pattern_1;
                                                    let _e4679 = att_1;
                                                    let _e4681 = edge_1;
                                                    let _e4683 = facing_1;
                                                    let _e4685 = i_5;
                                                    let _e4688 = headlights.beams[_e4685];
                                                    hl_sum = (_e4670 + (((((_e4674.color.xyz * _e4677) * _e4679) * _e4681) * _e4683) * _e4688.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4492 = i_5;
                                                    i_5 = (_e4492 + 1i);
                                                }
                                            }
                                            let _e4693 = colour_4;
                                            let _e4694 = albedo_shaded;
                                            let _e4695 = hl_sum;
                                            let _e4697 = hl_night;
                                            let _e4699 = draw;
                                            colour_4 = (_e4693 + (((_e4694 * _e4695) * _e4697) * _e4699.up.w));
                                        }
                                    }
                                    if kMobileFast {
                                        local_50 = 2i;
                                    } else {
                                        local_50 = 6i;
                                    }
                                    let _e4707 = local_50;
                                    dyn_cap = _e4707;
                                    let _e4709 = frame;
                                    let _e4716 = dyn_cap;
                                    dyn_count = clamp(i32((_e4709.dyn_light_meta.x + 0.5f)), 0i, _e4716);
                                    let _e4720 = dyn_count;
                                    let _e4724 = flags;
                                    if ((!(kEnvProbe) && (_e4720 > 0i)) && ((_e4724 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4735 = is_road_pix;
                                            if _e4735 {
                                                local_51 = 24f;
                                            } else {
                                                local_51 = 14f;
                                            }
                                            let _e4739 = local_51;
                                            w_spec_pow = _e4739;
                                            let _e4741 = is_road_pix;
                                            if _e4741 {
                                                let _e4743 = road_layer_spec;
                                                let _e4745 = road_spec_mod;
                                                let _e4747 = spec_mask;
                                                local_54 = (((0.28f * _e4743) * _e4745) * _e4747);
                                            } else {
                                                let _e4749 = refl_strength;
                                                if (_e4749 > 0.01f) {
                                                    let _e4753 = refl_mask;
                                                    local_53 = (0.35f * _e4753);
                                                } else {
                                                    let _e4755 = has_real_spec;
                                                    if _e4755 {
                                                        let _e4757 = spec_mask;
                                                        local_52 = (0.12f * _e4757);
                                                    } else {
                                                        local_52 = 0f;
                                                    }
                                                    let _e4761 = local_52;
                                                    local_53 = _e4761;
                                                }
                                                let _e4763 = local_53;
                                                local_54 = _e4763;
                                            }
                                            let _e4765 = local_54;
                                            w_spec_gain = _e4765;
                                            loop {
                                                let _e4769 = i_6;
                                                let _e4770 = dyn_count;
                                                if !((_e4769 < _e4770)) {
                                                    break;
                                                }
                                                {
                                                    let _e4776 = i_6;
                                                    let _e4779 = frame.dyn_light_pos[_e4776];
                                                    lpos = _e4779.xyz;
                                                    let _e4782 = i_6;
                                                    let _e4785 = frame.dyn_light_pos[_e4782];
                                                    radius = max(_e4785.w, 0.5f);
                                                    let _e4790 = lpos;
                                                    let _e4791 = v_position_1;
                                                    to_l = (_e4790 - _e4791);
                                                    let _e4794 = to_l;
                                                    let _e4795 = to_l;
                                                    d2_2 = dot(_e4794, _e4795);
                                                    let _e4798 = radius;
                                                    let _e4799 = radius;
                                                    r2_ = (_e4798 * _e4799);
                                                    let _e4802 = d2_2;
                                                    let _e4803 = r2_;
                                                    let _e4805 = d2_2;
                                                    if ((_e4802 >= _e4803) || (_e4805 < 0.0001f)) {
                                                        continue;
                                                    }
                                                    let _e4809 = d2_2;
                                                    dist_2 = sqrt(_e4809);
                                                    let _e4812 = to_l;
                                                    let _e4813 = dist_2;
                                                    L = vec3<f32>((_e4812 / vec3(_e4813)));
                                                    let _e4818 = n_14;
                                                    let _e4819 = L;
                                                    ndl_l = max(dot(_e4818, _e4819), 0f);
                                                    let _e4824 = ndl_l;
                                                    if (_e4824 <= 0.001f) {
                                                        continue;
                                                    }
                                                    let _e4827 = d2_2;
                                                    let _e4828 = r2_;
                                                    ratio = f32((_e4827 / _e4828));
                                                    let _e4833 = ratio;
                                                    let _e4834 = ratio;
                                                    win = clamp((1f - (_e4833 * _e4834)), 0f, 1f);
                                                    let _e4841 = win;
                                                    let _e4842 = win;
                                                    let _e4846 = d2_2;
                                                    att_2 = ((_e4841 * _e4842) / f32((1f + (0.28f * _e4846))));
                                                    let _e4852 = i_6;
                                                    let _e4855 = frame.dyn_light_col[_e4852];
                                                    let _e4857 = att_2;
                                                    lcol = (_e4855.xyz * _e4857);
                                                    let _e4860 = dyn_diff;
                                                    let _e4861 = lcol;
                                                    let _e4862 = ndl_l;
                                                    dyn_diff = (_e4860 + (_e4861 * _e4862));
                                                    let _e4866 = w_spec_gain;
                                                    if (!(kMobileFast) && (_e4866 > 0.005f)) {
                                                        {
                                                            let _e4870 = L;
                                                            let _e4871 = view;
                                                            H_l = normalize((_e4870 + _e4871));
                                                            let _e4875 = n_14;
                                                            let _e4876 = H_l;
                                                            nh_l = max(dot(_e4875, _e4876), 0f);
                                                            let _e4881 = i_6;
                                                            let _e4884 = frame.dyn_light_col[_e4881];
                                                            spec_s = max(_e4884.w, 0f);
                                                            let _e4889 = dyn_spec;
                                                            let _e4890 = lcol;
                                                            let _e4891 = nh_l;
                                                            let _e4892 = w_spec_pow;
                                                            let _e4895 = w_spec_gain;
                                                            let _e4896 = ndl_l;
                                                            let _e4898 = spec_s;
                                                            dyn_spec = (_e4889 + ((_e4890 * pow(_e4891, _e4892)) * ((_e4895 * _e4896) * _e4898)));
                                                        }
                                                    }
                                                }
                                                continuing {
                                                    let _e4773 = i_6;
                                                    i_6 = (_e4773 + 1i);
                                                }
                                            }
                                            let _e4902 = colour_4;
                                            let _e4903 = albedo_shaded;
                                            let _e4904 = dyn_diff;
                                            let _e4906 = dyn_spec;
                                            let _e4908 = ao;
                                            let _e4910 = draw;
                                            colour_4 = (_e4902 + ((((_e4903 * _e4904) + _e4906) * _e4908) * _e4910.up.w));
                                        }
                                    }
                                    let _e4915 = has_em;
                                    if _e4915 {
                                        {
                                            let _e4916 = v_emissive_thresh_1;
                                            let _e4917 = frame;
                                            lit_flag = step(_e4916, _e4917.sky_color.w);
                                            let _e4922 = lit_flag;
                                            let _e4923 = emissive_force;
                                            em_gain = max(_e4922, _e4923);
                                            let _e4926 = em_gain;
                                            if (_e4926 > 0.002f) {
                                                {
                                                    let _e4929 = v_uv0_1;
                                                    let _e4930 = draw;
                                                    em_uv = (_e4929 * _e4930.tint.xy);
                                                    let _e4935 = has_lm;
                                                    if _e4935 {
                                                        let _e4936 = em_uv;
                                                        let _e4937 = textureSample(layer_c_tex, layer_c_smp, _e4936);
                                                        local_55 = _e4937.xyz;
                                                    } else {
                                                        let _e4939 = em_uv;
                                                        let _e4940 = textureSample(light_map_tex, light_map_smp, _e4939);
                                                        local_55 = _e4940.xyz;
                                                    }
                                                    let _e4943 = local_55;
                                                    em = _e4943;
                                                    let _e4945 = colour_4;
                                                    let _e4946 = em;
                                                    let _e4947 = em_gain;
                                                    let _e4951 = draw;
                                                    colour_4 = (_e4945 + (((_e4946 * _e4947) * 1.6f) * _e4951.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4958 = frame;
                                    let _e4965 = has_lm;
                                    let _e4966 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e4958.ground_color.w < -0.5f)) && (_e4965 || _e4966)) {
                                        {
                                            let _e4969 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e4969.params.w));
                                            let _e4975 = frame;
                                            amb = _e4975.ambient_color.xyz;
                                            let _e4979 = has_lm;
                                            if _e4979 {
                                                {
                                                    let _e4980 = flags;
                                                    if ((_e4980 & kFlagAoMap) != 0u) {
                                                        let _e4984 = v_uv2_1;
                                                        let _e4985 = textureSample(ao_map_tex, ao_map_smp, _e4984);
                                                        local_56 = _e4985.y;
                                                    } else {
                                                        local_56 = 1f;
                                                    }
                                                    let _e4989 = local_56;
                                                    ao_i = _e4989;
                                                    let _e4991 = t;
                                                    let _e4993 = ip;
                                                    let _e4996 = v_uv2_1;
                                                    let _e4997 = sample_light_map_clamp(_e4996);
                                                    let _e4999 = ao_i;
                                                    let _e5002 = amb;
                                                    colour_4 = ((_e4991.xyz * _e4993.x) * (_e4997.xyz + ((_e4999 + 0.05f) * _e5002)));
                                                    let _e5006 = has_em;
                                                    if _e5006 {
                                                        let _e5007 = colour_4;
                                                        let _e5008 = v_uv0_1;
                                                        let _e5009 = draw;
                                                        let _e5013 = textureSample(layer_c_tex, layer_c_smp, (_e5008 * _e5009.tint.xy));
                                                        let _e5015 = ip;
                                                        colour_4 = (_e5007 + (_e5013.xyz * _e5015.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e5019 = t;
                                                    let _e5021 = ip;
                                                    let _e5024 = amb;
                                                    let _e5026 = v_uv0_1;
                                                    let _e5027 = draw;
                                                    let _e5031 = textureSample(light_map_tex, light_map_smp, (_e5026 * _e5027.tint.xy));
                                                    let _e5033 = ip;
                                                    colour_4 = (((_e5019.xyz * _e5021.x) * _e5024) + (_e5031.xyz * _e5033.x));
                                                }
                                            }
                                            let _e5037 = colour_4;
                                            let _e5038 = draw;
                                            colour_4 = (_e5037 * _e5038.up.w);
                                        }
                                    }
                                    let _e5042 = colour_4;
                                    let _e5043 = eye_dist;
                                    let _e5044 = view;
                                    let _e5046 = up_10;
                                    let _e5047 = sun_8;
                                    let _e5048 = apply_haze_dir(_e5042, _e5043, -(_e5044), _e5046, _e5047);
                                    colour_4 = _e5048;
                                    let _e5055 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e5055 == kCoverage))) {
                                        {
                                            let _e5059 = a2c_alpha;
                                            alpha = _e5059;
                                        }
                                    } else {
                                        let _e5062 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e5062 == kAlpha)) {
                                            {
                                                let _e5065 = flags;
                                                let _e5069 = flags;
                                                if (((_e5065 & kFlagVertexFade) != 0u) && ((_e5069 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e5074 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e5074.params.w));
                                                        let _e5080 = v_uv0_1;
                                                        let _e5081 = draw;
                                                        let _e5085 = textureSample(splat_map_tex, splat_map_smp, (_e5080 * _e5081.tint.zw));
                                                        mask_s = _e5085;
                                                        let _e5087 = c4_;
                                                        if (_e5087.y < 0f) {
                                                            {
                                                                let _e5091 = mask_s;
                                                                if (_e5091.w < 0.99f) {
                                                                    let _e5095 = mask_s;
                                                                    local_57 = _e5095.w;
                                                                } else {
                                                                    let _e5097 = mask_s;
                                                                    local_57 = dot(_e5097.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5103 = local_57;
                                                                mask_val = _e5103;
                                                                let _e5105 = t;
                                                                let _e5107 = mask_val;
                                                                let _e5111 = v_colour_1;
                                                                alpha = ((_e5105.w * _e5107) * smoothstep(0.02f, 0.98f, clamp(_e5111.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e5118 = mask_s;
                                                                if (_e5118.w < 0.99f) {
                                                                    let _e5122 = mask_s;
                                                                    local_58 = _e5122.w;
                                                                } else {
                                                                    let _e5124 = mask_s;
                                                                    local_58 = dot(_e5124.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5130 = local_58;
                                                                noise_v = _e5130;
                                                                let _e5132 = c4_;
                                                                gain = min(abs(_e5132.x), 3.5f);
                                                                let _e5138 = c4_;
                                                                namp = min(abs(_e5138.y), 2.5f);
                                                                let _e5145 = gain;
                                                                let _e5146 = v_colour_1;
                                                                let _e5152 = namp;
                                                                let _e5153 = noise_v;
                                                                fade = clamp(((0.5f + (_e5145 * (_e5146.w - 0.5f))) - (_e5152 * (_e5153 - 0.5f))), 0f, 1f);
                                                                let _e5162 = t;
                                                                let _e5164 = fade;
                                                                alpha = (_e5162.w * _e5164);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e5166 = flags;
                                                    if ((_e5166 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e5171 = v_colour_1;
                                                            let _e5180 = eye_dist;
                                                            alpha = ((1f - clamp(_e5171.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e5180))));
                                                        }
                                                    } else {
                                                        let _e5185 = flags;
                                                        if ((_e5185 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e5189 = t;
                                                                alpha = clamp(_e5189.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e5194 = t;
                                                                let _e5196 = flags;
                                                                if ((_e5196 & kFlagVertexFade) != 0u) {
                                                                    let _e5200 = v_colour_1;
                                                                    local_59 = _e5200.x;
                                                                } else {
                                                                    let _e5202 = v_colour_1;
                                                                    local_59 = _e5202.w;
                                                                }
                                                                let _e5205 = local_59;
                                                                alpha = (_e5194.w * _e5205);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5207 = colour_4;
                                    let _e5208 = out_rgb(_e5207);
                                    encoded_2 = _e5208;
                                    let _e5210 = blend_2;
                                    if (_e5210 == kAlpha) {
                                        {
                                            let _e5212 = encoded_2;
                                            let _e5213 = alpha;
                                            let _e5214 = (_e5212 * _e5213);
                                            let _e5215 = alpha;
                                            out_color = vec4<f32>(_e5214.x, _e5214.y, _e5214.z, _e5215);
                                            return;
                                        }
                                    } else {
                                        let _e5220 = blend_2;
                                        if ((_e5220 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5223 = encoded_2;
                                                let _e5224 = surf_gloss;
                                                out_color = vec4<f32>(_e5223.x, _e5223.y, _e5223.z, _e5224);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5229 = encoded_2;
                                                let _e5230 = alpha;
                                                out_color = vec4<f32>(_e5229.x, _e5229.y, _e5229.z, _e5230);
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
