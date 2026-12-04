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

fn perturb_normal_dxy_dp_duv(n_4: vec3<f32>, dp1_: vec3<f32>, dp2_: vec3<f32>, duv1_: vec2<f32>, duv2_: vec2<f32>, dxy: vec2<f32>) -> vec3<f32> {
    var n_5: vec3<f32>;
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

    n_5 = n_4;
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
    let _e222 = n_5;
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
        let _e267 = n_5;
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
        let _e306 = n_5;
        local_18 = _e306;
    }
    let _e308 = local_18;
    return _e308;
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
    let _e208 = n_7;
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

fn perturb_normal_dxy(n_8: vec3<f32>, pos: vec3<f32>, uv_8: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_9: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_9 = n_8;
    pos_1 = pos;
    uv_9 = uv_8;
    dxy_5 = dxy_4;
    let _e206 = n_9;
    let _e207 = pos_1;
    let _e208 = dpdx(_e207);
    let _e209 = pos_1;
    let _e210 = dpdy(_e209);
    let _e211 = uv_9;
    let _e212 = dxy_5;
    let _e213 = perturb_normal_dxy_dp(_e206, _e208, _e210, _e211, _e212);
    return _e213;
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
    let _e206 = n_11;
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

fn hex_hash22_(p_10: vec2<f32>) -> vec2<f32> {
    var p_11: vec2<f32>;
    var p3_: vec3<f32>;

    p_11 = p_10;
    let _e200 = p_11;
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
    var local_19: vec3<f32>;
    var local_20: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_21: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_22: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_23: f32;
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
    var local_24: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var n_12: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_25: f32;
    var local_26: f32;
    var local_27: f32;
    var nm_near: f32;
    var local_28: f32;
    var local_29: f32;
    var local_30: f32;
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
    var local_31: vec3<f32>;
    var n_h0_: vec3<f32>;
    var n_h1_: vec3<f32>;
    var n_m: vec3<f32>;
    var n_l2_: f32;
    var local_32: vec3<f32>;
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
    var local_33: vec3<f32>;
    var s_val: f32;
    var local_34: f32;
    var shade: f32;
    var local_35: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_36: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_37: f32;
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
    var local_38: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_39: f32;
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
    var local_40: vec3<f32>;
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
    var local_41: f32;
    var aa_gloss_cap: f32;
    var eff_gloss: f32;
    var local_42: f32;
    var fres_r: f32;
    var nh_r: f32;
    var road_sun_vis: f32;
    var spec_r: f32;
    var local_43: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_44: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_45: f32;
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
    var local_51: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_52: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var encoded: vec3<f32>;

    let _e198 = draw;
    blend_1 = u32((_e198.params.x + 0.5f));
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
    let _e223 = draw;
    up_10 = normalize(_e223.up.xyz);
    let _e228 = draw;
    sun_8 = normalize(_e228.sun.xyz);
    let _e233 = frame;
    let _e236 = v_position_1;
    to_eye = (_e233.eye.xyz - _e236);
    let _e239 = to_eye;
    eye_dist = length(_e239);
    let _e242 = to_eye;
    let _e243 = eye_dist;
    view = vec3<f32>((_e242 / vec3(max(_e243, 0.0001f))));
    let _e251 = v_normal_1;
    let _e252 = v_normal_1;
    if (dot(_e251, _e252) > 0.00000001f) {
        {
            let _e256 = v_normal_1;
            n_geom = normalize(_e256);
        }
    } else {
        {
            let _e258 = dp1_quad;
            let _e259 = dp2_quad;
            fn_ = cross(_e258, _e259);
            let _e262 = fn_;
            let _e263 = fn_;
            if (dot(_e262, _e263) > 0.0000000001f) {
                let _e267 = fn_;
                local_19 = vec3<f32>(normalize(_e267));
            } else {
                let _e270 = up_10;
                local_19 = _e270;
            }
            let _e272 = local_19;
            n_geom = _e272;
        }
    }
    let _e273 = blend_1;
    let _e275 = flags;
    let _e280 = flags;
    let _e285 = n_geom;
    let _e286 = view;
    if ((((_e273 == kCoverage) || ((_e275 & kFlagAnimFlag) != 0u)) && ((_e280 & kFlagBillboard) == 0u)) && (dot(_e285, _e286) < 0f)) {
        {
            let _e291 = n_geom;
            n_geom = -(_e291);
        }
    }
    let _e293 = frame;
    if (_e293.sun_color.w >= 0f) {
        let _e298 = frame;
        local_20 = _e298.sun_color.xyz;
    } else {
        local_20 = kSunColour;
    }
    let _e302 = local_20;
    sun_col = _e302;
    let _e304 = frame;
    if (_e304.sun_color.w >= 0f) {
        let _e309 = frame;
        local_21 = _e309.sky_color.xyz;
    } else {
        local_21 = kSkyColour;
    }
    let _e313 = local_21;
    sky_col = _e313;
    let _e315 = frame;
    if (_e315.sun_color.w >= 0f) {
        let _e320 = frame;
        local_22 = _e320.ground_color.xyz;
    } else {
        local_22 = kGroundColour;
    }
    let _e324 = local_22;
    gnd_col = _e324;
    let _e326 = frame;
    if (_e326.sun_color.w >= 0f) {
        let _e331 = frame;
        local_23 = clamp(_e331.sun_color.w, 0f, 1f);
    } else {
        let _e337 = frame;
        local_23 = clamp(_e337.shadow.z, 0f, 1f);
    }
    let _e344 = local_23;
    shadow_scale = _e344;
    let _e363 = v_uv0_1;
    let _e364 = draw;
    uv_b_saved = (_e363 * _e364.tint.zw);
    let _e380 = flags;
    if ((_e380 & kFlagTextured) != 0u) {
        {
            let _e391 = frame;
            hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e391.shadow_bias.z > 0.5f));
            let _e398 = hex_global;
            let _e399 = flags;
            let _e407 = flags;
            if ((_e398 && ((_e399 & 12u) != 0u)) && ((_e407 & 1048608u) == 0u)) {
                {
                    let _e417 = n_geom;
                    let _e418 = up_10;
                    ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e417, _e418)));
                    let _e426 = eye_dist;
                    dist_w = (1f - smoothstep(180f, 220f, f32(_e426)));
                    let _e431 = ny_w;
                    let _e432 = dist_w;
                    hex_blend = (_e431 * _e432);
                }
            }
            let _e434 = hex_blend;
            use_hex = (_e434 > 0.001f);
            let _e437 = v_uv0_1;
            let _e438 = draw;
            uv_a = (_e437 * _e438.tint.xy);
            let _e443 = hex_global;
            if _e443 {
                {
                    let _e444 = uv0_dx_quad;
                    let _e445 = draw;
                    uv_a_dx = (_e444 * _e445.tint.xy);
                    let _e450 = uv0_dy_quad;
                    let _e451 = draw;
                    uv_a_dy = (_e450 * _e451.tint.xy);
                    let _e456 = use_hex;
                    if _e456 {
                        {
                            loop {
                                {
                                    let _e458 = uv_a;
                                    let _e461 = hex_tile_setup(_e458, (&_bw));
                                    hex_a = _e461;
                                    let _e462 = hex_a;
                                    let _e464 = hex_a;
                                    let _e466 = uv_a_dx;
                                    let _e467 = hex_rot_v(_e464.cs1_, _e466);
                                    let _e468 = hex_a;
                                    let _e470 = uv_a_dy;
                                    let _e471 = hex_rot_v(_e468.cs1_, _e470);
                                    let _e472 = textureSampleGrad(albedo_tex, albedo_smp, _e462.uv1_, _e467, _e471);
                                    _c1_ = _e472;
                                    let _e474 = hex_a;
                                    let _e476 = hex_a;
                                    let _e478 = uv_a_dx;
                                    let _e479 = hex_rot_v(_e476.cs2_, _e478);
                                    let _e480 = hex_a;
                                    let _e482 = uv_a_dy;
                                    let _e483 = hex_rot_v(_e480.cs2_, _e482);
                                    let _e484 = textureSampleGrad(albedo_tex, albedo_smp, _e474.uv2_, _e479, _e483);
                                    _c2_ = _e484;
                                    let _e486 = hex_a;
                                    let _e488 = hex_a;
                                    let _e490 = uv_a_dx;
                                    let _e491 = hex_rot_v(_e488.cs3_, _e490);
                                    let _e492 = hex_a;
                                    let _e494 = uv_a_dy;
                                    let _e495 = hex_rot_v(_e492.cs3_, _e494);
                                    let _e496 = textureSampleGrad(albedo_tex, albedo_smp, _e486.uv3_, _e491, _e495);
                                    _c3_ = _e496;
                                    let _e498 = _c1_;
                                    let _e499 = _c2_;
                                    let _e500 = _c3_;
                                    let _e501 = _bw;
                                    let _e502 = hex_tile_weights(_e498, _e499, _e500, _e501);
                                    hex_w_a = _e502;
                                    let _e503 = _c1_;
                                    let _e504 = hex_w_a;
                                    let _e507 = _c2_;
                                    let _e508 = hex_w_a;
                                    let _e512 = _c3_;
                                    let _e513 = hex_w_a;
                                    t = (((_e503 * _e504.x) + (_e507 * _e508.y)) + (_e512 * _e513.z));
                                }
                                if true {
                                    break;
                                }
                            }
                            let _e519 = hex_blend;
                            if (_e519 < 0.999f) {
                                {
                                    let _e522 = uv_a;
                                    let _e523 = uv_a_dx;
                                    let _e524 = uv_a_dy;
                                    let _e525 = textureSampleGrad(albedo_tex, albedo_smp, _e522, _e523, _e524);
                                    let _e526 = t;
                                    let _e527 = hex_blend;
                                    t = mix(_e525, _e526, vec4(_e527));
                                }
                            }
                        }
                    } else {
                        {
                            let _e530 = uv_a;
                            let _e531 = uv_a_dx;
                            let _e532 = uv_a_dy;
                            let _e533 = textureSampleGrad(albedo_tex, albedo_smp, _e530, _e531, _e532);
                            t = _e533;
                        }
                    }
                }
            } else {
                {
                    let _e534 = uv_a;
                    let _e535 = textureSample(albedo_tex, albedo_smp, _e534);
                    t = _e535;
                }
            }
            let _e538 = flags;
            if ((kWorldPassMode != 2i) && ((_e538 & 12u) != 0u)) {
                {
                    let _e546 = v_uv0_1;
                    let _e547 = draw;
                    uv_b = (_e546 * _e547.tint.zw);
                    let _e552 = uv_b;
                    uv_b_saved = _e552;
                    let _e554 = hex_global;
                    if _e554 {
                        {
                            let _e555 = uv0_dx_quad;
                            let _e556 = draw;
                            uv_b_dx = (_e555 * _e556.tint.zw);
                            let _e561 = uv0_dy_quad;
                            let _e562 = draw;
                            uv_b_dy = (_e561 * _e562.tint.zw);
                            let _e567 = use_hex;
                            if _e567 {
                                {
                                    loop {
                                        {
                                            let _e569 = uv_b;
                                            let _e572 = hex_tile_setup(_e569, (&_bw_1));
                                            hex_b = _e572;
                                            let _e573 = hex_b;
                                            let _e575 = hex_b;
                                            let _e577 = uv_b_dx;
                                            let _e578 = hex_rot_v(_e575.cs1_, _e577);
                                            let _e579 = hex_b;
                                            let _e581 = uv_b_dy;
                                            let _e582 = hex_rot_v(_e579.cs1_, _e581);
                                            let _e583 = textureSampleGrad(layer_b_tex, layer_b_smp, _e573.uv1_, _e578, _e582);
                                            _c1_1 = _e583;
                                            let _e585 = hex_b;
                                            let _e587 = hex_b;
                                            let _e589 = uv_b_dx;
                                            let _e590 = hex_rot_v(_e587.cs2_, _e589);
                                            let _e591 = hex_b;
                                            let _e593 = uv_b_dy;
                                            let _e594 = hex_rot_v(_e591.cs2_, _e593);
                                            let _e595 = textureSampleGrad(layer_b_tex, layer_b_smp, _e585.uv2_, _e590, _e594);
                                            _c2_1 = _e595;
                                            let _e597 = hex_b;
                                            let _e599 = hex_b;
                                            let _e601 = uv_b_dx;
                                            let _e602 = hex_rot_v(_e599.cs3_, _e601);
                                            let _e603 = hex_b;
                                            let _e605 = uv_b_dy;
                                            let _e606 = hex_rot_v(_e603.cs3_, _e605);
                                            let _e607 = textureSampleGrad(layer_b_tex, layer_b_smp, _e597.uv3_, _e602, _e606);
                                            _c3_1 = _e607;
                                            let _e609 = _c1_1;
                                            let _e610 = _c2_1;
                                            let _e611 = _c3_1;
                                            let _e612 = _bw_1;
                                            let _e613 = hex_tile_weights(_e609, _e610, _e611, _e612);
                                            hex_w_b = _e613;
                                            let _e614 = _c1_1;
                                            let _e615 = hex_w_b;
                                            let _e618 = _c2_1;
                                            let _e619 = hex_w_b;
                                            let _e623 = _c3_1;
                                            let _e624 = hex_w_b;
                                            b_2 = (((_e614 * _e615.x) + (_e618 * _e619.y)) + (_e623 * _e624.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e630 = hex_blend;
                                    if (_e630 < 0.999f) {
                                        {
                                            let _e633 = uv_b;
                                            let _e634 = uv_b_dx;
                                            let _e635 = uv_b_dy;
                                            let _e636 = textureSampleGrad(layer_b_tex, layer_b_smp, _e633, _e634, _e635);
                                            let _e637 = b_2;
                                            let _e638 = hex_blend;
                                            b_2 = mix(_e636, _e637, vec4(_e638));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e641 = uv_b;
                                    let _e642 = uv_b_dx;
                                    let _e643 = uv_b_dy;
                                    let _e644 = textureSampleGrad(layer_b_tex, layer_b_smp, _e641, _e642, _e643);
                                    b_2 = _e644;
                                }
                            }
                        }
                    } else {
                        {
                            let _e645 = uv_b;
                            let _e646 = textureSample(layer_b_tex, layer_b_smp, _e645);
                            b_2 = _e646;
                        }
                    }
                    let _e647 = flags;
                    if ((_e647 & kFlagSplat) != 0u) {
                        {
                            let _e651 = v_uv1_1;
                            let _e652 = textureSample(splat_map_tex, splat_map_smp, _e651);
                            sp = _e652;
                            let _e654 = sp;
                            layer_b_w = clamp(_e654.x, 0f, 1f);
                            let _e659 = t;
                            let _e660 = b_2;
                            let _e661 = layer_b_w;
                            t = mix(_e659, _e660, vec4(_e661));
                            let _e664 = flags;
                            if ((_e664 & kFlagLayerC) != 0u) {
                                {
                                    let _e668 = draw;
                                    tc = unpack2x16float(bitcast<u32>(_e668.params.w));
                                    let _e674 = tc;
                                    if (abs(_e674.x) < 0.0001f) {
                                        let _e680 = draw;
                                        tc.x = _e680.tint.z;
                                    }
                                    let _e683 = tc;
                                    if (abs(_e683.y) < 0.0001f) {
                                        let _e689 = draw;
                                        tc.y = _e689.tint.w;
                                    }
                                    let _e692 = v_uv0_1;
                                    let _e693 = tc;
                                    uv_c = (_e692 * _e693);
                                    let _e697 = hex_global;
                                    if _e697 {
                                        {
                                            let _e698 = uv0_dx_quad;
                                            let _e699 = tc;
                                            uv_c_dx = (_e698 * _e699);
                                            let _e702 = uv0_dy_quad;
                                            let _e703 = tc;
                                            uv_c_dy = (_e702 * _e703);
                                            let _e706 = use_hex;
                                            if _e706 {
                                                {
                                                    loop {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e710 = uv_c;
                                                                    let _e713 = hex_tile_setup(_e710, (&_bw_2));
                                                                    _hs = _e713;
                                                                    let _e714 = _hs;
                                                                    let _e716 = _hs;
                                                                    let _e718 = uv_c_dx;
                                                                    let _e719 = hex_rot_v(_e716.cs1_, _e718);
                                                                    let _e720 = _hs;
                                                                    let _e722 = uv_c_dy;
                                                                    let _e723 = hex_rot_v(_e720.cs1_, _e722);
                                                                    let _e724 = textureSampleGrad(layer_c_tex, layer_c_smp, _e714.uv1_, _e719, _e723);
                                                                    _c1_2 = _e724;
                                                                    let _e726 = _hs;
                                                                    let _e728 = _hs;
                                                                    let _e730 = uv_c_dx;
                                                                    let _e731 = hex_rot_v(_e728.cs2_, _e730);
                                                                    let _e732 = _hs;
                                                                    let _e734 = uv_c_dy;
                                                                    let _e735 = hex_rot_v(_e732.cs2_, _e734);
                                                                    let _e736 = textureSampleGrad(layer_c_tex, layer_c_smp, _e726.uv2_, _e731, _e735);
                                                                    _c2_2 = _e736;
                                                                    let _e738 = _hs;
                                                                    let _e740 = _hs;
                                                                    let _e742 = uv_c_dx;
                                                                    let _e743 = hex_rot_v(_e740.cs3_, _e742);
                                                                    let _e744 = _hs;
                                                                    let _e746 = uv_c_dy;
                                                                    let _e747 = hex_rot_v(_e744.cs3_, _e746);
                                                                    let _e748 = textureSampleGrad(layer_c_tex, layer_c_smp, _e738.uv3_, _e743, _e747);
                                                                    _c3_2 = _e748;
                                                                    let _e750 = _c1_2;
                                                                    let _e751 = _c2_2;
                                                                    let _e752 = _c3_2;
                                                                    let _e753 = _bw_2;
                                                                    let _e754 = hex_tile_weights(_e750, _e751, _e752, _e753);
                                                                    _hw = _e754;
                                                                    let _e755 = _c1_2;
                                                                    let _e756 = _hw;
                                                                    let _e759 = _c2_2;
                                                                    let _e760 = _hw;
                                                                    let _e764 = _c3_2;
                                                                    let _e765 = _hw;
                                                                    c_11 = (((_e755 * _e756.x) + (_e759 * _e760.y)) + (_e764 * _e765.z));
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
                                                    let _e773 = hex_blend;
                                                    if (_e773 < 0.999f) {
                                                        {
                                                            let _e776 = uv_c;
                                                            let _e777 = uv_c_dx;
                                                            let _e778 = uv_c_dy;
                                                            let _e779 = textureSampleGrad(layer_c_tex, layer_c_smp, _e776, _e777, _e778);
                                                            let _e780 = c_11;
                                                            let _e781 = hex_blend;
                                                            c_11 = mix(_e779, _e780, vec4(_e781));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e784 = uv_c;
                                                    let _e785 = uv_c_dx;
                                                    let _e786 = uv_c_dy;
                                                    let _e787 = textureSampleGrad(layer_c_tex, layer_c_smp, _e784, _e785, _e786);
                                                    c_11 = _e787;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e788 = uv_c;
                                            let _e789 = textureSample(layer_c_tex, layer_c_smp, _e788);
                                            c_11 = _e789;
                                        }
                                    }
                                    let _e790 = sp;
                                    let _e792 = c_11;
                                    wc = clamp((_e790.y * _e792.w), 0f, 1f);
                                    let _e799 = wc;
                                    layer_c_w = _e799;
                                    let _e800 = t;
                                    let _e801 = c_11;
                                    let _e802 = wc;
                                    t = mix(_e800, _e801, vec4(_e802));
                                }
                            }
                        }
                    } else {
                        {
                            let _e809 = eye_dist;
                            let _e814 = flags;
                            let _e819 = flags;
                            if (((!(kEnvProbe) && (!(kMobileFast) || (_e809 < 50f))) && ((_e814 & kFlagRoad) != 0u)) && ((_e819 & kFlagRoadNoise) != 0u)) {
                                {
                                    let _e824 = v_uv0_1;
                                    let _e827 = textureSample(splat_map_tex, splat_map_smp, (_e824 * 0.5f));
                                    road_noise_luma = dot(_e827.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                    let _e834 = road_noise_luma;
                                    noise_edge = ((_e834 - 0.5f) * 0.3f);
                                }
                            }
                            let _e839 = v_colour_1;
                            raw_b = clamp(_e839.x, 0f, 1f);
                            let _e847 = raw_b;
                            let _e852 = raw_b;
                            edge_mask_b = (smoothstep(0f, 0.12f, _e847) * (1f - smoothstep(0.88f, 1f, _e852)));
                            let _e857 = raw_b;
                            let _e858 = noise_edge;
                            let _e859 = edge_mask_b;
                            layer_b_w = clamp((_e857 + (_e858 * _e859)), 0f, 1f);
                            let _e865 = t;
                            let _e866 = b_2;
                            let _e867 = layer_b_w;
                            t = mix(_e865, _e866, vec4(_e867));
                            let _e870 = flags;
                            let _e874 = flags;
                            if (((_e870 & kFlagRoad) != 0u) && ((_e874 & kFlagLayerC) != 0u)) {
                                {
                                    let _e879 = draw;
                                    tc_1 = unpack2x16float(bitcast<u32>(_e879.params.w));
                                    let _e885 = tc_1;
                                    if (abs(_e885.x) < 0.0001f) {
                                        let _e891 = draw;
                                        tc_1.x = _e891.tint.z;
                                    }
                                    let _e894 = tc_1;
                                    if (abs(_e894.y) < 0.0001f) {
                                        let _e900 = draw;
                                        tc_1.y = _e900.tint.w;
                                    }
                                    let _e903 = v_uv0_1;
                                    let _e904 = tc_1;
                                    let _e906 = textureSample(layer_c_tex, layer_c_smp, (_e903 * _e904));
                                    c_12 = _e906;
                                    let _e908 = v_colour_1;
                                    raw_c = clamp(_e908.y, 0f, 1f);
                                    let _e916 = raw_c;
                                    let _e921 = raw_c;
                                    edge_mask_c = (smoothstep(0f, 0.12f, _e916) * (1f - smoothstep(0.88f, 1f, _e921)));
                                    let _e926 = raw_c;
                                    let _e927 = noise_edge;
                                    let _e928 = edge_mask_c;
                                    layer_c_w = clamp((_e926 + (_e927 * _e928)), 0f, 1f);
                                    let _e934 = t;
                                    let _e935 = c_12;
                                    let _e936 = layer_c_w;
                                    t = mix(_e934, _e935, vec4(_e936));
                                }
                            }
                        }
                    }
                }
            }
            let _e943 = flags;
            if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e943 & kFlagRoad) != 0u)) {
                {
                    let _e948 = flags;
                    let _e953 = eye_dist;
                    if (((_e948 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e953 < 50f))) {
                        {
                            let _e958 = road_noise_luma;
                            if (_e958 >= 0f) {
                                let _e961 = road_noise_luma;
                                local_24 = _e961;
                            } else {
                                let _e962 = v_uv0_1;
                                let _e965 = textureSample(splat_map_tex, splat_map_smp, (_e962 * 0.5f));
                                local_24 = dot(_e965.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                            }
                            let _e973 = local_24;
                            rn_spec = _e973;
                            let _e975 = road_spec_mod;
                            let _e978 = rn_spec;
                            road_spec_mod = (_e975 * mix(0.88f, 1.12f, _e978));
                        }
                    }
                    let _e981 = flags;
                    let _e986 = eye_dist;
                    if (((_e981 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e986 < 85f))) {
                        {
                            let _e991 = v_uv1_1;
                            let _e992 = textureSample(spec_map_tex, spec_map_smp, _e991);
                            r_mod = _e992.xyz;
                            let _e995 = t;
                            let _e997 = t;
                            let _e1003 = r_mod;
                            let _e1010 = (_e997.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e1003), vec3(0.75f), vec3(1.22f)));
                            t.x = _e1010.x;
                            t.y = _e1010.y;
                            t.z = _e1010.z;
                            let _e1017 = road_spec_mod;
                            let _e1020 = r_mod;
                            road_spec_mod = (_e1017 * mix(0.86f, 1.14f, dot(_e1020, vec3(0.3333f))));
                        }
                    }
                }
            }
            let _e1026 = flags;
            if ((_e1026 & kFlagVertexLit) != 0u) {
                {
                    let _e1030 = t;
                    let _e1032 = t;
                    let _e1034 = v_colour_1;
                    let _e1042 = (_e1032.xyz * pow(max(_e1034.xyz, vec3(0f)), vec3(2.2f)));
                    t.x = _e1042.x;
                    t.y = _e1042.y;
                    t.z = _e1042.z;
                }
            }
        }
    } else {
        let _e1049 = flags;
        if ((_e1049 & kFlagVertexLit) != 0u) {
            {
                let _e1053 = v_colour_1;
                let _e1058 = draw;
                let _e1061 = (pow(_e1053.xyz, vec3(2.2f)) * _e1058.tint.xyz);
                let _e1062 = v_colour_1;
                t = vec4<f32>(_e1061.x, _e1061.y, _e1061.z, _e1062.w);
            }
        } else {
            {
                let _e1068 = draw;
                let _e1070 = _e1068.tint.xyz;
                t = vec4<f32>(_e1070.x, _e1070.y, _e1070.z, 1f);
            }
        }
    }
    let _e1076 = n_geom;
    n_12 = _e1076;
    let _e1083 = flags;
    let _e1088 = flags;
    let _e1093 = flags;
    let _e1101 = flags;
    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e1083 & kFlagNormalMap) != 0u)) && ((_e1088 & kFlagBillboard) == 0u)) && ((_e1093 & 12u) != 0u)) && ((_e1101 & kFlagRoadModulate) == 0u)) {
        {
            let _e1106 = flags;
            let _e1113 = flags;
            explicit_norm_b = (((_e1106 & 1081344u) == 0u) && ((_e1113 & kFlagWaterNormalB) != 0u));
            let _e1119 = explicit_norm_b;
            if _e1119 {
                {
                    spec_slot_is_norm_b = true;
                }
            } else {
                let _e1121 = flags;
                if ((_e1121 & kFlagSpecMap) != 0u) {
                    {
                        let _e1128 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                        sp_avg = _e1128;
                        let _e1130 = sp_avg;
                        let _e1134 = sp_avg;
                        let _e1139 = sp_avg;
                        let _e1147 = sp_avg;
                        if ((((_e1130.z < 0.001f) && (_e1134.w > 0.995f)) && (abs((_e1139.x - 0.5f)) < 0.2f)) && (abs((_e1147.y - 0.5f)) < 0.2f)) {
                            {
                                spec_slot_is_norm_b = true;
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1157 = flags;
    let _e1162 = flags;
    let _e1167 = draw;
    if (((!(kEnvProbe) && ((_e1157 & kFlagNormalMap) != 0u)) && ((_e1162 & kFlagBillboard) == 0u)) && (_e1167.params.z < 0.5f)) {
        {
            if kMobileFast {
                let _e1173 = flags;
                if ((_e1173 & kFlagRoad) != 0u) {
                    local_25 = 36f;
                } else {
                    local_25 = 32f;
                }
                let _e1180 = local_25;
                local_27 = _e1180;
            } else {
                let _e1181 = flags;
                if ((_e1181 & kFlagRoad) != 0u) {
                    local_26 = 95f;
                } else {
                    local_26 = 75f;
                }
                let _e1188 = local_26;
                local_27 = _e1188;
            }
            let _e1190 = local_27;
            nm_near = _e1190;
            if kMobileFast {
                let _e1192 = flags;
                if ((_e1192 & kFlagRoad) != 0u) {
                    local_28 = 64f;
                } else {
                    local_28 = 56f;
                }
                let _e1199 = local_28;
                local_30 = _e1199;
            } else {
                let _e1200 = flags;
                if ((_e1200 & kFlagRoad) != 0u) {
                    local_29 = 165f;
                } else {
                    local_29 = 130f;
                }
                let _e1207 = local_29;
                local_30 = _e1207;
            }
            let _e1209 = local_30;
            nm_far = _e1209;
            let _e1212 = nm_near;
            let _e1213 = nm_far;
            let _e1214 = eye_dist;
            fade_nm = (1f - smoothstep(_e1212, _e1213, _e1214));
            let _e1218 = fade_nm;
            if (_e1218 > 0.001f) {
                {
                    let _e1226 = frame;
                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e1226.shadow_bias.z > 0.5f));
                    let _e1233 = v_uv0_1;
                    let _e1234 = draw;
                    nm_uv = (_e1233 * _e1234.tint.xy);
                    let _e1239 = uv0_dx_quad;
                    let _e1240 = draw;
                    nm_dx = (_e1239 * _e1240.tint.xy);
                    let _e1245 = uv0_dy_quad;
                    let _e1246 = draw;
                    nm_dy = (_e1245 * _e1246.tint.xy);
                    let _e1252 = hex_global_nm;
                    if _e1252 {
                        {
                            let _e1253 = use_hex;
                            if _e1253 {
                                {
                                    loop {
                                        {
                                            let _e1254 = hex_a;
                                            let _e1256 = hex_a;
                                            let _e1258 = hex_a;
                                            let _e1260 = nm_dx;
                                            let _e1261 = hex_rot_v(_e1258.cs1_, _e1260);
                                            let _e1262 = hex_a;
                                            let _e1264 = nm_dy;
                                            let _e1265 = hex_rot_v(_e1262.cs1_, _e1264);
                                            let _e1266 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1256.uv1_, _e1261, _e1265);
                                            let _e1273 = hex_rot_t(_e1254.cs1_, ((_e1266.xy * 2f) - vec2(1f)));
                                            _n1_ = _e1273;
                                            let _e1275 = hex_a;
                                            let _e1277 = hex_a;
                                            let _e1279 = hex_a;
                                            let _e1281 = nm_dx;
                                            let _e1282 = hex_rot_v(_e1279.cs2_, _e1281);
                                            let _e1283 = hex_a;
                                            let _e1285 = nm_dy;
                                            let _e1286 = hex_rot_v(_e1283.cs2_, _e1285);
                                            let _e1287 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1277.uv2_, _e1282, _e1286);
                                            let _e1294 = hex_rot_t(_e1275.cs2_, ((_e1287.xy * 2f) - vec2(1f)));
                                            _n2_ = _e1294;
                                            let _e1296 = hex_a;
                                            let _e1298 = hex_a;
                                            let _e1300 = hex_a;
                                            let _e1302 = nm_dx;
                                            let _e1303 = hex_rot_v(_e1300.cs3_, _e1302);
                                            let _e1304 = hex_a;
                                            let _e1306 = nm_dy;
                                            let _e1307 = hex_rot_v(_e1304.cs3_, _e1306);
                                            let _e1308 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1298.uv3_, _e1303, _e1307);
                                            let _e1315 = hex_rot_t(_e1296.cs3_, ((_e1308.xy * 2f) - vec2(1f)));
                                            _n3_ = _e1315;
                                            let _e1317 = _n1_;
                                            let _e1318 = hex_w_a;
                                            let _e1321 = _n2_;
                                            let _e1322 = hex_w_a;
                                            let _e1326 = _n3_;
                                            let _e1327 = hex_w_a;
                                            nm_dxy = (((_e1317 * _e1318.x) + (_e1321 * _e1322.y)) + (_e1326 * _e1327.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1333 = hex_blend;
                                    if (_e1333 < 0.999f) {
                                        {
                                            let _e1336 = nm_uv;
                                            let _e1337 = nm_dx;
                                            let _e1338 = nm_dy;
                                            let _e1339 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1336, _e1337, _e1338);
                                            let _e1346 = nm_dxy;
                                            let _e1347 = hex_blend;
                                            nm_dxy = mix(((_e1339.xy * 2f) - vec2(1f)), _e1346, vec2(_e1347));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1350 = nm_uv;
                                    let _e1351 = nm_dx;
                                    let _e1352 = nm_dy;
                                    let _e1353 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1350, _e1351, _e1352);
                                    nm_dxy = ((_e1353.xy * 2f) - vec2(1f));
                                }
                            }
                        }
                    } else {
                        {
                            let _e1360 = nm_uv;
                            let _e1361 = nm_dx;
                            let _e1362 = nm_dy;
                            let _e1363 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1360, _e1361, _e1362);
                            nm_dxy = ((_e1363.xy * 2f) - vec2(1f));
                        }
                    }
                    let _e1370 = n_geom;
                    let _e1371 = dp1_quad;
                    let _e1372 = dp2_quad;
                    let _e1373 = nm_dx;
                    let _e1374 = nm_dy;
                    let _e1375 = nm_dxy;
                    let _e1376 = perturb_normal_dxy_dp_duv(_e1370, _e1371, _e1372, _e1373, _e1374, _e1375);
                    np = _e1376;
                    let _e1380 = spec_slot_is_norm_b;
                    let _e1381 = layer_b_w;
                    if (_e1380 && (_e1381 > 0.01f)) {
                        {
                            let _e1385 = uv0_dx_quad;
                            let _e1386 = draw;
                            sb_dx = (_e1385 * _e1386.tint.zw);
                            let _e1391 = uv0_dy_quad;
                            let _e1392 = draw;
                            sb_dy = (_e1391 * _e1392.tint.zw);
                            let _e1398 = hex_global_nm;
                            let _e1399 = use_hex;
                            if (_e1398 && _e1399) {
                                {
                                    loop {
                                        {
                                            let _e1401 = hex_b;
                                            let _e1403 = hex_b;
                                            let _e1405 = hex_b;
                                            let _e1407 = sb_dx;
                                            let _e1408 = hex_rot_v(_e1405.cs1_, _e1407);
                                            let _e1409 = hex_b;
                                            let _e1411 = sb_dy;
                                            let _e1412 = hex_rot_v(_e1409.cs1_, _e1411);
                                            let _e1413 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1403.uv1_, _e1408, _e1412);
                                            let _e1420 = hex_rot_t(_e1401.cs1_, ((_e1413.xy * 2f) - vec2(1f)));
                                            _n1_1 = _e1420;
                                            let _e1422 = hex_b;
                                            let _e1424 = hex_b;
                                            let _e1426 = hex_b;
                                            let _e1428 = sb_dx;
                                            let _e1429 = hex_rot_v(_e1426.cs2_, _e1428);
                                            let _e1430 = hex_b;
                                            let _e1432 = sb_dy;
                                            let _e1433 = hex_rot_v(_e1430.cs2_, _e1432);
                                            let _e1434 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1424.uv2_, _e1429, _e1433);
                                            let _e1441 = hex_rot_t(_e1422.cs2_, ((_e1434.xy * 2f) - vec2(1f)));
                                            _n2_1 = _e1441;
                                            let _e1443 = hex_b;
                                            let _e1445 = hex_b;
                                            let _e1447 = hex_b;
                                            let _e1449 = sb_dx;
                                            let _e1450 = hex_rot_v(_e1447.cs3_, _e1449);
                                            let _e1451 = hex_b;
                                            let _e1453 = sb_dy;
                                            let _e1454 = hex_rot_v(_e1451.cs3_, _e1453);
                                            let _e1455 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1445.uv3_, _e1450, _e1454);
                                            let _e1462 = hex_rot_t(_e1443.cs3_, ((_e1455.xy * 2f) - vec2(1f)));
                                            _n3_1 = _e1462;
                                            let _e1464 = _n1_1;
                                            let _e1465 = hex_w_b;
                                            let _e1468 = _n2_1;
                                            let _e1469 = hex_w_b;
                                            let _e1473 = _n3_1;
                                            let _e1474 = hex_w_b;
                                            nm_b_dxy = (((_e1464 * _e1465.x) + (_e1468 * _e1469.y)) + (_e1473 * _e1474.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1480 = hex_blend;
                                    if (_e1480 < 0.999f) {
                                        {
                                            let _e1483 = uv_b_saved;
                                            let _e1484 = sb_dx;
                                            let _e1485 = sb_dy;
                                            let _e1486 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1483, _e1484, _e1485);
                                            let _e1493 = nm_b_dxy;
                                            let _e1494 = hex_blend;
                                            nm_b_dxy = mix(((_e1486.xy * 2f) - vec2(1f)), _e1493, vec2(_e1494));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1497 = uv_b_saved;
                                    let _e1498 = sb_dx;
                                    let _e1499 = sb_dy;
                                    let _e1500 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1497, _e1498, _e1499);
                                    nm_b_dxy = ((_e1500.xy * 2f) - vec2(1f));
                                }
                            }
                            let _e1507 = n_geom;
                            let _e1508 = dp1_quad;
                            let _e1509 = dp2_quad;
                            let _e1510 = sb_dx;
                            let _e1511 = sb_dy;
                            let _e1512 = nm_b_dxy;
                            let _e1513 = perturb_normal_dxy_dp_duv(_e1507, _e1508, _e1509, _e1510, _e1511, _e1512);
                            np_b = _e1513;
                            let _e1515 = np;
                            np_h0_ = _e1515;
                            let _e1517 = np_b;
                            np_h1_ = _e1517;
                            let _e1519 = np_h0_;
                            let _e1520 = np_h1_;
                            let _e1521 = layer_b_w;
                            np_m = mix(_e1519, _e1520, vec3(_e1521));
                            let _e1525 = np_m;
                            let _e1526 = np_m;
                            np_l2_ = dot(_e1525, _e1526);
                            let _e1529 = np_l2_;
                            if (_e1529 > 0.000001f) {
                                let _e1532 = np_m;
                                let _e1533 = np_l2_;
                                local_31 = vec3<f32>((_e1532 * inverseSqrt(_e1533)));
                            } else {
                                let _e1537 = n_geom;
                                local_31 = _e1537;
                            }
                            let _e1539 = local_31;
                            np = _e1539;
                        }
                    }
                    let _e1540 = spec_slot_is_norm_b;
                    let _e1542 = flags;
                    let _e1547 = layer_b_w;
                    let _e1550 = layer_c_w;
                    if ((!(_e1540) && ((_e1542 & kFlagRoad) != 0u)) && ((_e1547 > 0.01f) || (_e1550 > 0.01f))) {
                        {
                            let _e1555 = nm_strength;
                            let _e1558 = layer_b_w;
                            let _e1562 = layer_c_w;
                            nm_strength = (_e1555 * (mix(1f, 0.58f, _e1558) * mix(1f, 0.45f, _e1562)));
                        }
                    }
                    let _e1566 = n_geom;
                    n_h0_ = _e1566;
                    let _e1568 = np;
                    n_h1_ = _e1568;
                    let _e1570 = n_h0_;
                    let _e1571 = n_h1_;
                    let _e1572 = fade_nm;
                    let _e1573 = nm_strength;
                    n_m = mix(_e1570, _e1571, vec3((_e1572 * _e1573)));
                    let _e1578 = n_m;
                    let _e1579 = n_m;
                    n_l2_ = dot(_e1578, _e1579);
                    let _e1582 = n_l2_;
                    if (_e1582 > 0.000001f) {
                        let _e1585 = n_m;
                        let _e1586 = n_l2_;
                        local_32 = vec3<f32>((_e1585 * inverseSqrt(_e1586)));
                    } else {
                        let _e1590 = n_geom;
                        local_32 = _e1590;
                    }
                    let _e1592 = local_32;
                    n_12 = _e1592;
                }
            }
        }
    }
    let _e1596 = flags;
    let _e1601 = spec_slot_is_norm_b;
    let _e1604 = flags;
    let _e1609 = flags;
    let _e1617 = flags;
    has_real_spec = ((((!(kEnvProbe) && ((_e1596 & kFlagSpecMap) != 0u)) && !(_e1601)) && ((_e1604 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e1609 & 12u) != 0u)) && ((_e1617 & kFlagNormalMap) != 0u))));
    let _e1625 = has_real_spec;
    if _e1625 {
        {
            let _e1626 = v_uv0_1;
            let _e1627 = draw;
            sp_uv = (_e1626 * _e1627.tint.xy);
            let _e1632 = uv0_dx_quad;
            let _e1633 = draw;
            sp_dx = (_e1632 * _e1633.tint.xy);
            let _e1638 = uv0_dy_quad;
            let _e1639 = draw;
            sp_dy = (_e1638 * _e1639.tint.xy);
            let _e1647 = frame;
            let _e1653 = use_hex;
            if (((kEnableHexTiling && !(kMobileFast)) && (_e1647.shadow_bias.z > 0.5f)) && _e1653) {
                {
                    loop {
                        {
                            let _e1655 = hex_a;
                            let _e1657 = hex_a;
                            let _e1659 = sp_dx;
                            let _e1660 = hex_rot_v(_e1657.cs1_, _e1659);
                            let _e1661 = hex_a;
                            let _e1663 = sp_dy;
                            let _e1664 = hex_rot_v(_e1661.cs1_, _e1663);
                            let _e1665 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1655.uv1_, _e1660, _e1664);
                            _s1_ = _e1665;
                            let _e1667 = hex_a;
                            let _e1669 = hex_a;
                            let _e1671 = sp_dx;
                            let _e1672 = hex_rot_v(_e1669.cs2_, _e1671);
                            let _e1673 = hex_a;
                            let _e1675 = sp_dy;
                            let _e1676 = hex_rot_v(_e1673.cs2_, _e1675);
                            let _e1677 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1667.uv2_, _e1672, _e1676);
                            _s2_ = _e1677;
                            let _e1679 = hex_a;
                            let _e1681 = hex_a;
                            let _e1683 = sp_dx;
                            let _e1684 = hex_rot_v(_e1681.cs3_, _e1683);
                            let _e1685 = hex_a;
                            let _e1687 = sp_dy;
                            let _e1688 = hex_rot_v(_e1685.cs3_, _e1687);
                            let _e1689 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1679.uv3_, _e1684, _e1688);
                            _s3_ = _e1689;
                            let _e1691 = _s1_;
                            let _e1692 = hex_w_a;
                            let _e1695 = _s2_;
                            let _e1696 = hex_w_a;
                            let _e1700 = _s3_;
                            let _e1701 = hex_w_a;
                            sp_sample = (((_e1691 * _e1692.x) + (_e1695 * _e1696.y)) + (_e1700 * _e1701.z));
                        }
                        if true {
                            break;
                        }
                    }
                    let _e1707 = hex_blend;
                    if (_e1707 < 0.999f) {
                        {
                            let _e1710 = sp_uv;
                            let _e1711 = sp_dx;
                            let _e1712 = sp_dy;
                            let _e1713 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1710, _e1711, _e1712);
                            let _e1714 = sp_sample;
                            let _e1715 = hex_blend;
                            sp_sample = mix(_e1713, _e1714, vec4(_e1715));
                        }
                    }
                }
            } else {
                {
                    let _e1718 = sp_uv;
                    let _e1719 = sp_dx;
                    let _e1720 = sp_dy;
                    let _e1721 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1718, _e1719, _e1720);
                    sp_sample = _e1721;
                }
            }
            let _e1722 = sp_sample;
            spec_mask = dot(_e1722.xyz, vec3(0.3333f));
        }
    }
    let _e1733 = flags;
    if ((_e1733 & 1097776u) == 0u) {
        {
            let _e1746 = draw;
            lmp = unpack2x16float(bitcast<u32>(_e1746.params.w));
            let _e1752 = lmp;
            let _e1757 = lmp;
            if ((_e1752.y < -0.01f) && (_e1757.y >= -4.5f)) {
                {
                    let _e1763 = lmp;
                    refl_strength = -(_e1763.y);
                    let _e1766 = flags;
                    let _e1770 = lmp;
                    let _e1775 = lmp;
                    if ((((_e1766 & kFlagLightMap) != 0u) && (_e1770.x > 0.01f)) && (_e1775.x <= 6f)) {
                        let _e1780 = lmp;
                        lm_scale = _e1780.x;
                    }
                }
            } else {
                let _e1782 = flags;
                let _e1786 = lmp;
                let _e1791 = lmp;
                if ((((_e1782 & kFlagLightMap) != 0u) && (_e1786.x > 0.01f)) && (_e1791.x <= 6f)) {
                    {
                        let _e1796 = lmp;
                        lm_scale = _e1796.x;
                        let _e1798 = lmp;
                        let _e1802 = lmp;
                        if ((_e1798.y >= 0f) && (_e1802.y <= 0.5f)) {
                            let _e1807 = lmp;
                            ao_floor = _e1807.y;
                        }
                    }
                }
            }
        }
    }
    let _e1811 = flags;
    let _e1815 = flags;
    if (((_e1811 & kFlagAoMap) != 0u) && ((_e1815 & kFlagBillboard) == 0u)) {
        {
            let _e1820 = ao_floor;
            let _e1822 = ao_floor;
            let _e1824 = v_uv2_1;
            let _e1825 = textureSample(ao_map_tex, ao_map_smp, _e1824);
            ao = (_e1820 + ((1f - _e1822) * _e1825.y));
        }
    }
    let _e1829 = n_12;
    let _e1830 = sun_8;
    ndl = max(dot(_e1829, _e1830), 0f);
    let _e1837 = flags;
    is_bb_shadow = ((_e1837 & kFlagBillboard) != 0u);
    let _e1842 = shadow_scale;
    let _e1845 = is_bb_shadow;
    let _e1846 = ndl;
    if ((_e1842 > 0.001f) && (_e1845 || (_e1846 > 0f))) {
        {
            let _e1851 = v_position_1;
            let _e1852 = is_bb_shadow;
            if _e1852 {
                let _e1853 = up_10;
                local_33 = _e1853;
            } else {
                let _e1854 = n_geom;
                local_33 = _e1854;
            }
            let _e1856 = local_33;
            let _e1857 = is_bb_shadow;
            let _e1859 = blend_1;
            let _e1864 = blend_1;
            let _e1867 = is_bb_shadow;
            let _e1869 = eye_dist;
            let _e1874 = sun_shadow(_e1851, _e1856, (!(_e1857) && (_e1859 != kCoverage)), ((((kWorldPassMode == 2i) || (_e1864 == kCoverage)) || _e1867) || (kMobileFast && (_e1869 > 32f))));
            s_val = _e1874;
            let _e1876 = is_bb_shadow;
            if _e1876 {
                let _e1879 = s_val;
                local_34 = mix(0.32f, 1f, _e1879);
            } else {
                let _e1881 = s_val;
                local_34 = _e1881;
            }
            let _e1883 = local_34;
            raw_shade = _e1883;
        }
    }
    let _e1885 = raw_shade;
    let _e1886 = shadow_scale;
    shade = mix(1f, _e1885, _e1886);
    let _e1889 = frame;
    if (_e1889.sun_color.w >= 0f) {
        let _e1894 = frame;
        local_35 = max(_e1894.car_light_top.w, 0.01f);
    } else {
        local_35 = 1f;
    }
    let _e1901 = local_35;
    ibl_amb = _e1901;
    let _e1903 = flags;
    let _e1912 = flags;
    is_prop_pix = (((_e1903 & 896u) != 0u) && ((_e1912 & kFlagBillboard) == 0u));
    let _e1918 = is_prop_pix;
    if _e1918 {
        let _e1920 = sky_col;
        let _e1923 = gnd_col;
        local_36 = ((0.7f * _e1920) + (0.3f * _e1923));
    } else {
        let _e1926 = gnd_col;
        let _e1927 = sky_col;
        let _e1930 = n_12;
        let _e1931 = up_10;
        local_36 = mix(_e1926, _e1927, vec3((0.5f + (0.5f * dot(_e1930, _e1931)))));
    }
    let _e1938 = local_36;
    hemi_amb = _e1938;
    let _e1940 = draw;
    let _e1943 = draw;
    emissive_force = clamp(((_e1940.params.z - floor((_e1943.params.z + 0.01f))) / 0.45f), 0f, 1f);
    let _e1956 = flags;
    has_lm = ((_e1956 & kFlagLightMap) != 0u);
    let _e1961 = flags;
    has_em = ((_e1961 & kFlagEmissiveMap) != 0u);
    let _e1969 = has_lm;
    if _e1969 {
        {
            let _e1970 = frame;
            let _e1973 = emissive_force;
            lm_gain = max(_e1970.sky_color.w, _e1973);
            let _e1976 = lm_gain;
            if (_e1976 > 0.002f) {
                {
                    let _e1979 = v_uv2_1;
                    let _e1980 = sample_light_map_clamp(_e1979);
                    let _e1982 = lm_gain;
                    let _e1983 = lm_scale;
                    lm_irrad = (_e1980.xyz * (_e1982 * _e1983));
                }
            }
        }
    }
    let _e1986 = blend_1;
    let _e1988 = flags;
    let _e1998 = flags;
    is_terrain_or_road = (((_e1986 == kOpaque) && ((_e1988 & 1048588u) != 0u)) && ((_e1998 & 229424u) == 0u));
    let _e2013 = is_terrain_or_road;
    let _e2014 = v_colour_1;
    if (_e2013 && (_e2014.w < 0.995f)) {
        let _e2019 = v_colour_1;
        let _e2021 = v_colour_1;
        local_37 = (_e2019.w * _e2021.w);
    } else {
        local_37 = 1f;
    }
    let _e2026 = local_37;
    vcol_a_dark = _e2026;
    let _e2028 = t;
    let _e2030 = vcol_a_dark;
    albedo_shaded = (_e2028.xyz * _e2030);
    let _e2033 = sun_col;
    let _e2034 = ndl;
    let _e2036 = shade;
    let _e2038 = hemi_amb;
    let _e2040 = ao;
    let _e2042 = lm_irrad;
    light = (((((_e2033 * _e2034) * _e2036) + _e2038) * _e2040) + _e2042);
    let _e2045 = albedo_shaded;
    let _e2046 = light;
    let _e2048 = draw;
    colour_4 = ((_e2045 * _e2046) * _e2048.up.w);
    let _e2061 = flags;
    let _e2066 = flags;
    is_road_pix = (((kWorldPassMode != 2i) && ((_e2061 & kFlagRoad) != 0u)) && ((_e2066 & kFlagBillboard) == 0u));
    let _e2072 = is_road_pix;
    if _e2072 {
        {
            let _e2073 = t;
            let _e2075 = t;
            rb_ratio = (_e2073.x / max(_e2075.z, 0.02f));
            let _e2081 = t;
            let _e2083 = t;
            gb_ratio = (_e2081.y / max(_e2083.z, 0.02f));
            let _e2089 = t;
            let _e2091 = t;
            rg_ratio = (_e2089.x / max(_e2091.y, 0.02f));
            let _e2099 = rb_ratio;
            let _e2103 = gb_ratio;
            let _e2109 = rg_ratio;
            ochre_mask = ((smoothstep(1.35f, 1.9f, _e2099) * smoothstep(1.12f, 1.45f, _e2103)) * (1f - smoothstep(1.75f, 2.35f, _e2109)));
            let _e2114 = has_real_spec;
            if _e2114 {
                let _e2115 = ochre_mask;
                local_38 = (_e2115 * 0.35f);
            } else {
                let _e2118 = ochre_mask;
                local_38 = _e2118;
            }
            let _e2120 = local_38;
            dirt_road = _e2120;
            let _e2124 = dirt_road;
            road_asphalt_w = (1f - (0.85f * _e2124));
            let _e2130 = layer_b_w;
            let _e2134 = layer_c_w;
            let _e2137 = road_asphalt_w;
            road_layer_spec = ((mix(1f, 0.4f, _e2130) * mix(1f, 0.26f, _e2134)) * _e2137);
            let _e2141 = layer_b_w;
            let _e2145 = layer_c_w;
            let _e2150 = dirt_road;
            road_layer_gloss = ((mix(1f, 0.34f, _e2141) * mix(1f, 0.22f, _e2145)) * mix(1f, 0.35f, _e2150));
            if kEnableSsr {
                let _e2155 = spec_mask;
                let _e2158 = road_spec_mod;
                let _e2160 = road_layer_spec;
                surf_gloss = clamp((((0.18f + (0.24f * _e2155)) * _e2158) * _e2160), 0.02f, 0.44f);
            }
            let _e2168 = up_10;
            let _e2169 = sun_8;
            let _e2173 = frame;
            road_day = (smoothstep(-0.04f, 0.16f, dot(_e2168, _e2169)) * (1f - clamp(_e2173.sky_color.w, 0f, 1f)));
            let _e2182 = road_day;
            if (_e2182 > 0.001f) {
                {
                    let _e2185 = n_12;
                    let _e2186 = view;
                    nv_road = clamp(dot(_e2185, _e2186), 0f, 1f);
                    let _e2192 = view;
                    let _e2194 = n_12;
                    road_refl_dir = reflect(-(_e2192), _e2194);
                    let _e2197 = road_refl_dir;
                    let _e2198 = sun_8;
                    rs_dot = max(dot(_e2197, _e2198), 0f);
                    let _e2203 = rs_dot;
                    let _e2204 = rs_dot;
                    rs2_ = (_e2203 * _e2204);
                    if kMobileFast {
                        let _e2207 = rs2_;
                        let _e2208 = rs2_;
                        local_39 = (_e2207 * _e2208);
                    } else {
                        let _e2210 = rs_dot;
                        local_39 = pow(_e2210, 4.5f);
                    }
                    let _e2214 = local_39;
                    road_sun_align = _e2214;
                    let _e2216 = sky_col;
                    let _e2217 = ibl_amb;
                    let _e2221 = frame;
                    let _e2227 = frame;
                    let _e2232 = sun_col;
                    let _e2236 = road_sun_align;
                    road_env_col = mix((((_e2216 * _e2217) * 1.15f) + (_e2221.fog_color.xyz * 0.35f)), max((_e2227.fog_scatter.xyz * 1.45f), (_e2232 * 0.85f)), vec3(_e2236));
                    let _e2241 = nv_road;
                    omv_rd = (1f - _e2241);
                    let _e2244 = omv_rd;
                    let _e2245 = omv_rd;
                    omv_rd2_ = (_e2244 * _e2245);
                    let _e2250 = omv_rd2_;
                    let _e2251 = omv_rd2_;
                    let _e2255 = road_layer_spec;
                    let _e2257 = road_spec_mod;
                    let _e2261 = shade;
                    let _e2264 = ao;
                    let _e2266 = road_day;
                    road_env_fres = ((((((0.04f + (0.28f * (_e2250 * _e2251))) * _e2255) * _e2257) * mix(0.45f, 1f, _e2261)) * _e2264) * _e2266);
                    let _e2269 = colour_4;
                    let _e2270 = road_env_col;
                    let _e2271 = road_env_fres;
                    let _e2273 = draw;
                    colour_4 = (_e2269 + ((_e2270 * _e2271) * _e2273.up.w));
                }
            }
        }
    }
    let _e2282 = refl_strength;
    let _e2286 = flags;
    if (((kWorldPassMode != 2i) && (_e2282 > 0.01f)) && ((_e2286 & kFlagBillboard) == 0u)) {
        {
            let _e2293 = spec_mask;
            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e2293, 0f, 1f)));
            let _e2299 = is_road_pix;
            if (kEnableSsr && !(_e2299)) {
                let _e2304 = refl_mask;
                surf_gloss = clamp((0.32f + (0.36f * _e2304)), 0.3f, 0.68f);
            }
            let _e2310 = n_12;
            let _e2311 = view;
            nv_r = clamp(dot(_e2310, _e2311), 0f, 1f);
            let _e2317 = view;
            let _e2319 = n_12;
            r_dir = reflect(-(_e2317), _e2319);
            let _e2322 = r_dir;
            let _e2323 = up_10;
            r_up = dot(_e2322, _e2323);
            let _e2326 = r_up;
            if (_e2326 < 0.04f) {
                let _e2329 = r_dir;
                let _e2330 = up_10;
                let _e2332 = r_up;
                r_dir = normalize((_e2329 + (_e2330 * (0.04f - _e2332))));
            }
            let _e2339 = refl_strength;
            refl_mip = mix(2.5f, 1.2f, clamp((_e2339 * 0.45f), 0f, 1f));
            let _e2347 = frame;
            if (_e2347.shadow_far_bias.z > 0.5f) {
                let _e2352 = r_dir;
                let _e2353 = render_to_game_dir(_e2352);
                let _e2354 = refl_mip;
                let _e2355 = textureSampleLevel(environment_tex, environment_smp, _e2353, _e2354);
                let _e2358 = sanitize_hdr(_e2355.xyz, 32f);
                local_40 = _e2358;
            } else {
                let _e2359 = gnd_col;
                let _e2360 = sky_col;
                let _e2364 = r_dir;
                let _e2365 = up_10;
                let _e2370 = ibl_amb;
                local_40 = (mix(_e2359, _e2360, vec3(smoothstep(-0.08f, 0.35f, dot(_e2364, _e2365)))) * _e2370);
            }
            let _e2373 = local_40;
            env_refl = _e2373;
            let _e2375 = n_12;
            let _e2376 = up_10;
            up_fac = clamp(((dot(_e2375, _e2376) * 0.5f) + 0.5f), 0f, 1f);
            let _e2386 = gnd_col;
            let _e2387 = sky_col;
            let _e2390 = up_fac;
            let _e2395 = ibl_amb;
            bounce_floor = ((mix(_e2386, _e2387, vec3((0.25f + (0.55f * _e2390)))) * _e2395) * 0.72f);
            let _e2400 = env_refl;
            let _e2401 = bounce_floor;
            env_refl = max(_e2400, _e2401);
            let _e2404 = nv_r;
            omv_r = (1f - _e2404);
            let _e2409 = omv_r;
            let _e2410 = omv_r;
            let _e2412 = omv_r;
            let _e2416 = refl_mask;
            let _e2418 = refl_strength;
            fres_refl = (((0.15f + (0.65f * ((_e2409 * _e2410) * _e2412))) * _e2416) * clamp((_e2418 * 0.42f), 0.18f, 0.88f));
            let _e2426 = hemi_amb;
            let _e2429 = up_fac;
            let _e2433 = refl_mask;
            satin_sheen = ((_e2426 * (0.07f + (0.08f * _e2429))) * _e2433);
            let _e2436 = colour_4;
            let _e2437 = env_refl;
            let _e2438 = fres_refl;
            let _e2442 = shade;
            let _e2445 = satin_sheen;
            let _e2447 = ao;
            let _e2449 = draw;
            colour_4 = (_e2436 + (((((_e2437 * _e2438) * mix(0.62f, 1f, _e2442)) + _e2445) * _e2447) * _e2449.up.w));
        }
    }
    let _e2454 = ndl;
    let _e2457 = flags;
    if ((_e2454 > 0f) && ((_e2457 & kFlagBillboard) == 0u)) {
        {
            let _e2462 = n_12;
            n_hp = _e2462;
            let _e2464 = view;
            v_hp = _e2464;
            let _e2466 = sun_8;
            s_hp = _e2466;
            let _e2468 = v_hp;
            let _e2469 = s_hp;
            let _e2470 = safe_half_vec(_e2468, _e2469);
            h_v = _e2470;
            let _e2472 = n_hp;
            let _e2473 = v_hp;
            nv_s = clamp(dot(_e2472, _e2473), 0f, 1f);
            let _e2480 = nv_s;
            omv_s = (1f - _e2480);
            let _e2483 = omv_s;
            let _e2484 = omv_s;
            omv_s2_ = (_e2483 * _e2484);
            let _e2487 = is_road_pix;
            if _e2487 {
                {
                    let _e2492 = flags;
                    if ((_e2492 & 16400u) == 0u) {
                        {
                            let _e2499 = draw;
                            rp = unpack2x16float(bitcast<u32>(_e2499.params.w));
                            let _e2505 = rp;
                            let _e2509 = rp;
                            let _e2514 = rp;
                            let _e2519 = rp;
                            if ((((_e2505.x > 0.01f) && (_e2509.x <= 4f)) && (_e2514.y >= 4f)) && (_e2519.y <= 256f)) {
                                {
                                    let _e2524 = rp;
                                    road_spec_scale = _e2524.x;
                                    let _e2526 = rp;
                                    road_gloss = _e2526.y;
                                }
                            }
                        }
                    }
                    if kMobileFast {
                        local_41 = 48f;
                    } else {
                        local_41 = 96f;
                    }
                    let _e2531 = local_41;
                    let _e2533 = eye_dist;
                    aa_gloss_cap = mix(_e2531, 18f, clamp((_e2533 / 90f), 0f, 1f));
                    let _e2541 = road_gloss;
                    let _e2542 = road_layer_gloss;
                    let _e2546 = aa_gloss_cap;
                    eff_gloss = min(max((_e2541 * _e2542), 6f), _e2546);
                    if kMobileFast {
                        let _e2551 = omv_s2_;
                        let _e2552 = omv_s2_;
                        local_42 = (_e2551 * _e2552);
                    } else {
                        let _e2554 = omv_s;
                        local_42 = pow(_e2554, 3.5f);
                    }
                    let _e2558 = local_42;
                    fres_r = (0.05f + (0.42f * _e2558));
                    let _e2562 = n_hp;
                    let _e2563 = h_v;
                    nh_r = clamp(dot(_e2562, _e2563), 0f, 1f);
                    let _e2571 = ndl;
                    let _e2575 = ndl;
                    road_sun_vis = (smoothstep(0f, 0.14f, _e2571) * mix(0.55f, 1f, _e2575));
                    let _e2579 = nh_r;
                    let _e2580 = eff_gloss;
                    let _e2581 = safe_spec_pow(_e2579, _e2580);
                    let _e2584 = nh_r;
                    let _e2585 = eff_gloss;
                    let _e2590 = safe_spec_pow(_e2584, max((_e2585 * 0.18f), 3.5f));
                    let _e2594 = road_spec_scale;
                    let _e2598 = road_layer_spec;
                    let _e2600 = fres_r;
                    let _e2602 = spec_mask;
                    let _e2604 = road_spec_mod;
                    let _e2606 = road_sun_vis;
                    let _e2608 = shade;
                    spec_r = (((((((((_e2581 * 0.68f) + (_e2590 * 0.26f)) * (_e2594 / 0.72f)) * _e2598) * _e2600) * _e2602) * _e2604) * _e2606) * _e2608);
                    let _e2611 = spec_r;
                    if kMobileFast {
                        local_43 = 1.15f;
                    } else {
                        local_43 = 2.2f;
                    }
                    let _e2615 = local_43;
                    spec_r = min(_e2611, _e2615);
                    let _e2617 = colour_4;
                    let _e2618 = sun_col;
                    let _e2619 = spec_r;
                    let _e2622 = draw;
                    colour_4 = (_e2617 + ((_e2618 * f32(_e2619)) * _e2622.up.w));
                }
            } else {
                let _e2629 = refl_strength;
                if ((kWorldPassMode != 2i) && (_e2629 > 0.01f)) {
                    {
                        let _e2633 = n_hp;
                        let _e2634 = h_v;
                        nh_g = clamp(dot(_e2633, _e2634), 0f, 1f);
                        let _e2642 = omv_s2_;
                        let _e2643 = omv_s;
                        fres_g = (0.14f + (0.48f * (_e2642 * _e2643)));
                        let _e2648 = nh_g;
                        let _e2650 = safe_spec_pow(_e2648, 6.5f);
                        let _e2653 = nh_g;
                        let _e2655 = safe_spec_pow(_e2653, 36f);
                        let _e2659 = fres_g;
                        let _e2661 = refl_mask;
                        let _e2663 = ndl;
                        let _e2665 = shade;
                        spec_g = ((((((_e2650 * 0.42f) + (_e2655 * 0.48f)) * _e2659) * _e2661) * _e2663) * _e2665);
                        let _e2668 = colour_4;
                        let _e2669 = sun_col;
                        let _e2670 = spec_g;
                        let _e2673 = draw;
                        colour_4 = (_e2668 + ((_e2669 * f32(_e2670)) * _e2673.up.w));
                    }
                } else {
                    let _e2678 = has_real_spec;
                    if _e2678 {
                        {
                            let _e2681 = layer_b_w;
                            let _e2685 = layer_c_w;
                            terrain_layer_spec = (mix(1f, 0.5f, _e2681) * mix(1f, 0.36f, _e2685));
                            let _e2691 = layer_b_w;
                            let _e2694 = layer_c_w;
                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e2691 * 0.72f) + (_e2694 * 0.88f)), 0f, 1f));
                            if kEnableSsr {
                                let _e2705 = spec_mask;
                                let _e2708 = terrain_layer_spec;
                                surf_gloss = clamp(((0.05f + (0.08f * _e2705)) * _e2708), 0f, 0.13f);
                            }
                            let _e2715 = omv_s2_;
                            let _e2716 = omv_s2_;
                            fres = (0.03f + (0.12f * (_e2715 * _e2716)));
                            let _e2721 = n_hp;
                            let _e2722 = h_v;
                            let _e2724 = terrain_layer_gloss;
                            let _e2725 = safe_spec_pow(dot(_e2721, _e2722), _e2724);
                            let _e2726 = fres;
                            let _e2728 = spec_mask;
                            let _e2730 = terrain_layer_spec;
                            let _e2732 = ndl;
                            let _e2734 = shade;
                            spec = ((((((_e2725 * _e2726) * _e2728) * _e2730) * _e2732) * _e2734) * 0.22f);
                            let _e2739 = colour_4;
                            let _e2740 = sun_col;
                            let _e2741 = spec;
                            let _e2744 = draw;
                            colour_4 = (_e2739 + ((_e2740 * f32(_e2741)) * _e2744.up.w));
                        }
                    }
                }
            }
        }
    }
    if kMobileFast {
        local_44 = 4i;
    } else {
        local_44 = 24i;
    }
    let _e2752 = local_44;
    hl_cap = _e2752;
    let _e2754 = headlights;
    let _e2760 = hl_cap;
    hl_count = min(i32((_e2754.count_night.x + 0.5f)), _e2760);
    let _e2763 = headlights;
    hl_night = _e2763.count_night.y;
    let _e2768 = hl_count;
    let _e2772 = hl_night;
    if kMobileFast {
        local_45 = 0.02f;
    } else {
        local_45 = 0.004f;
    }
    let _e2776 = local_45;
    let _e2780 = eye_dist;
    if (((!(kEnvProbe) && (_e2768 > 0i)) && (_e2772 > _e2776)) && (!(kMobileFast) || (_e2780 < 110f))) {
        {
            loop {
                let _e2790 = i_4;
                let _e2791 = hl_count;
                if !((_e2790 < _e2791)) {
                    break;
                }
                {
                    let _e2797 = i_4;
                    let _e2800 = headlights.beams[_e2797];
                    origin = _e2800.origin_range.xyz;
                    let _e2804 = i_4;
                    let _e2807 = headlights.beams[_e2804];
                    range = _e2807.origin_range.w;
                    let _e2811 = v_position_1;
                    let _e2812 = origin;
                    to_p = (_e2811 - _e2812);
                    let _e2815 = to_p;
                    let _e2816 = to_p;
                    d2_ = dot(_e2815, _e2816);
                    let _e2819 = d2_;
                    let _e2820 = range;
                    let _e2821 = range;
                    let _e2824 = d2_;
                    if ((_e2819 >= (_e2820 * _e2821)) || (_e2824 < 0.04f)) {
                        continue;
                    }
                    let _e2828 = i_4;
                    let _e2831 = headlights.beams[_e2828];
                    bdir = _e2831.dir_power.xyz;
                    let _e2835 = to_p;
                    let _e2836 = bdir;
                    fwd_dot = dot(_e2835, _e2836);
                    let _e2839 = fwd_dot;
                    if (_e2839 <= 0.15f) {
                        continue;
                    }
                    let _e2842 = i_4;
                    let _e2845 = headlights.beams[_e2842];
                    let _e2847 = v_position_1;
                    c_13 = (_e2845.proj * vec4<f32>(_e2847.x, _e2847.y, _e2847.z, 1f));
                    let _e2855 = c_13;
                    if (_e2855.w <= 0.05f) {
                        continue;
                    }
                    let _e2859 = c_13;
                    let _e2861 = c_13;
                    buv = (((_e2859.xy / vec2(_e2861.w)) * 0.5f) + vec2(0.5f));
                    let _e2871 = buv;
                    let _e2875 = buv;
                    let _e2880 = buv;
                    let _e2885 = buv;
                    if ((((_e2871.x <= 0f) || (_e2875.x >= 1f)) || (_e2880.y <= 0f)) || (_e2885.y >= 1f)) {
                        continue;
                    }
                    let _e2890 = buv;
                    let _e2891 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2890);
                    ck = _e2891;
                    let _e2893 = ck;
                    let _e2895 = ck;
                    let _e2898 = ck;
                    let _e2901 = ck;
                    pattern = (max(max(_e2893.x, _e2895.y), _e2898.z) * max(_e2901.w, 0.25f));
                    let _e2907 = d2_;
                    dist = sqrt(_e2907);
                    let _e2911 = dist;
                    let _e2912 = range;
                    att = pow(clamp((1f - (_e2911 / _e2912)), 0f, 1f), 1.35f);
                    let _e2923 = buv;
                    let _e2929 = buv;
                    let _e2936 = buv;
                    let _e2943 = buv;
                    edge = (((smoothstep(0f, 0.08f, _e2923.x) * (1f - smoothstep(0.92f, 1f, _e2929.x))) * smoothstep(0f, 0.08f, _e2936.y)) * (1f - smoothstep(0.92f, 1f, _e2943.y)));
                    let _e2949 = n_12;
                    let _e2950 = to_p;
                    let _e2952 = dist;
                    nl_hl = dot(_e2949, vec3<f32>((-(_e2950) / vec3(_e2952))));
                    let _e2961 = nl_hl;
                    let _e2965 = nl_hl;
                    facing = (smoothstep(-0.05f, 0.02f, _e2961) * mix(0.35f, 1f, clamp(_e2965, 0f, 1f)));
                    let _e2972 = hl_sum;
                    let _e2973 = i_4;
                    let _e2976 = headlights.beams[_e2973];
                    let _e2979 = pattern;
                    let _e2981 = att;
                    let _e2983 = edge;
                    let _e2985 = facing;
                    let _e2987 = i_4;
                    let _e2990 = headlights.beams[_e2987];
                    hl_sum = (_e2972 + (((((_e2976.color.xyz * _e2979) * _e2981) * _e2983) * _e2985) * _e2990.dir_power.w));
                }
                continuing {
                    let _e2794 = i_4;
                    i_4 = (_e2794 + 1i);
                }
            }
            let _e2995 = colour_4;
            let _e2996 = albedo_shaded;
            let _e2997 = hl_sum;
            let _e2999 = hl_night;
            let _e3001 = draw;
            colour_4 = (_e2995 + (((_e2996 * _e2997) * _e2999) * _e3001.up.w));
        }
    }
    if kMobileFast {
        local_46 = 2i;
    } else {
        local_46 = 6i;
    }
    let _e3009 = local_46;
    dyn_cap = _e3009;
    let _e3011 = frame;
    let _e3018 = dyn_cap;
    dyn_count = clamp(i32((_e3011.dyn_light_meta.x + 0.5f)), 0i, _e3018);
    let _e3022 = dyn_count;
    let _e3026 = flags;
    if ((!(kEnvProbe) && (_e3022 > 0i)) && ((_e3026 & kFlagBillboard) == 0u)) {
        {
            let _e3037 = is_road_pix;
            if _e3037 {
                local_47 = 24f;
            } else {
                local_47 = 14f;
            }
            let _e3041 = local_47;
            w_spec_pow = _e3041;
            let _e3043 = is_road_pix;
            if _e3043 {
                let _e3045 = road_layer_spec;
                let _e3047 = road_spec_mod;
                let _e3049 = spec_mask;
                local_50 = (((0.28f * _e3045) * _e3047) * _e3049);
            } else {
                let _e3051 = refl_strength;
                if (_e3051 > 0.01f) {
                    let _e3055 = refl_mask;
                    local_49 = (0.35f * _e3055);
                } else {
                    let _e3057 = has_real_spec;
                    if _e3057 {
                        let _e3059 = spec_mask;
                        local_48 = (0.12f * _e3059);
                    } else {
                        local_48 = 0f;
                    }
                    let _e3063 = local_48;
                    local_49 = _e3063;
                }
                let _e3065 = local_49;
                local_50 = _e3065;
            }
            let _e3067 = local_50;
            w_spec_gain = _e3067;
            loop {
                let _e3071 = i_5;
                let _e3072 = dyn_count;
                if !((_e3071 < _e3072)) {
                    break;
                }
                {
                    let _e3078 = i_5;
                    let _e3081 = frame.dyn_light_pos[_e3078];
                    lpos = _e3081.xyz;
                    let _e3084 = i_5;
                    let _e3087 = frame.dyn_light_pos[_e3084];
                    radius = max(_e3087.w, 0.5f);
                    let _e3092 = lpos;
                    let _e3093 = v_position_1;
                    to_l = (_e3092 - _e3093);
                    let _e3096 = to_l;
                    let _e3097 = to_l;
                    d2_1 = dot(_e3096, _e3097);
                    let _e3100 = radius;
                    let _e3101 = radius;
                    r2_ = (_e3100 * _e3101);
                    let _e3104 = d2_1;
                    let _e3105 = r2_;
                    let _e3107 = d2_1;
                    if ((_e3104 >= _e3105) || (_e3107 < 0.0001f)) {
                        continue;
                    }
                    let _e3111 = d2_1;
                    dist_1 = sqrt(_e3111);
                    let _e3114 = to_l;
                    let _e3115 = dist_1;
                    L = vec3<f32>((_e3114 / vec3(_e3115)));
                    let _e3120 = n_12;
                    let _e3121 = L;
                    ndl_l = max(dot(_e3120, _e3121), 0f);
                    let _e3126 = ndl_l;
                    if (_e3126 <= 0.001f) {
                        continue;
                    }
                    let _e3129 = d2_1;
                    let _e3130 = r2_;
                    ratio = f32((_e3129 / _e3130));
                    let _e3135 = ratio;
                    let _e3136 = ratio;
                    win = clamp((1f - (_e3135 * _e3136)), 0f, 1f);
                    let _e3143 = win;
                    let _e3144 = win;
                    let _e3148 = d2_1;
                    att_1 = ((_e3143 * _e3144) / f32((1f + (0.28f * _e3148))));
                    let _e3154 = i_5;
                    let _e3157 = frame.dyn_light_col[_e3154];
                    let _e3159 = att_1;
                    lcol = (_e3157.xyz * _e3159);
                    let _e3162 = dyn_diff;
                    let _e3163 = lcol;
                    let _e3164 = ndl_l;
                    dyn_diff = (_e3162 + (_e3163 * _e3164));
                    let _e3168 = w_spec_gain;
                    if (!(kMobileFast) && (_e3168 > 0.005f)) {
                        {
                            let _e3172 = L;
                            let _e3173 = view;
                            let _e3174 = safe_half_vec(_e3172, _e3173);
                            H_l = _e3174;
                            let _e3176 = n_12;
                            let _e3177 = H_l;
                            nh_l = clamp(dot(_e3176, _e3177), 0f, 1f);
                            let _e3183 = i_5;
                            let _e3186 = frame.dyn_light_col[_e3183];
                            spec_s = max(_e3186.w, 0f);
                            let _e3191 = dyn_spec;
                            let _e3192 = lcol;
                            let _e3193 = nh_l;
                            let _e3194 = w_spec_pow;
                            let _e3195 = safe_spec_pow(_e3193, _e3194);
                            let _e3198 = w_spec_gain;
                            let _e3199 = ndl_l;
                            let _e3201 = spec_s;
                            dyn_spec = (_e3191 + ((_e3192 * f32(_e3195)) * ((_e3198 * _e3199) * _e3201)));
                        }
                    }
                }
                continuing {
                    let _e3075 = i_5;
                    i_5 = (_e3075 + 1i);
                }
            }
            let _e3205 = colour_4;
            let _e3206 = albedo_shaded;
            let _e3207 = dyn_diff;
            let _e3209 = dyn_spec;
            let _e3211 = ao;
            let _e3213 = draw;
            colour_4 = (_e3205 + ((((_e3206 * _e3207) + _e3209) * _e3211) * _e3213.up.w));
        }
    }
    let _e3218 = has_em;
    if _e3218 {
        {
            let _e3219 = v_emissive_thresh_1;
            let _e3220 = frame;
            lit_flag = step(_e3219, _e3220.sky_color.w);
            let _e3225 = lit_flag;
            let _e3226 = emissive_force;
            em_gain = max(_e3225, _e3226);
            let _e3229 = em_gain;
            if (_e3229 > 0.002f) {
                {
                    let _e3232 = v_uv0_1;
                    let _e3233 = draw;
                    em_uv = (_e3232 * _e3233.tint.xy);
                    let _e3238 = has_lm;
                    if _e3238 {
                        let _e3239 = em_uv;
                        let _e3240 = textureSample(layer_c_tex, layer_c_smp, _e3239);
                        local_51 = _e3240.xyz;
                    } else {
                        let _e3242 = em_uv;
                        let _e3243 = textureSample(light_map_tex, light_map_smp, _e3242);
                        local_51 = _e3243.xyz;
                    }
                    let _e3246 = local_51;
                    em = _e3246;
                    let _e3248 = colour_4;
                    let _e3249 = em;
                    let _e3250 = em_gain;
                    let _e3254 = draw;
                    colour_4 = (_e3248 + (((_e3249 * _e3250) * 1.6f) * _e3254.up.w));
                }
            }
        }
    }
    let _e3261 = frame;
    let _e3268 = has_lm;
    let _e3269 = has_em;
    if (((kWorldPassMode != 2i) && (_e3261.ground_color.w < -0.5f)) && (_e3268 || _e3269)) {
        {
            let _e3272 = draw;
            ip = unpack2x16float(bitcast<u32>(_e3272.params.w));
            let _e3278 = frame;
            amb = _e3278.ambient_color.xyz;
            let _e3282 = has_lm;
            if _e3282 {
                {
                    let _e3283 = flags;
                    if ((_e3283 & kFlagAoMap) != 0u) {
                        let _e3287 = v_uv2_1;
                        let _e3288 = textureSample(ao_map_tex, ao_map_smp, _e3287);
                        local_52 = _e3288.y;
                    } else {
                        local_52 = 1f;
                    }
                    let _e3292 = local_52;
                    ao_i = _e3292;
                    let _e3294 = t;
                    let _e3296 = ip;
                    let _e3299 = v_uv2_1;
                    let _e3300 = sample_light_map_clamp(_e3299);
                    let _e3302 = ao_i;
                    let _e3305 = amb;
                    colour_4 = ((_e3294.xyz * _e3296.x) * (_e3300.xyz + ((_e3302 + 0.05f) * _e3305)));
                    let _e3309 = has_em;
                    if _e3309 {
                        let _e3310 = colour_4;
                        let _e3311 = v_uv0_1;
                        let _e3312 = draw;
                        let _e3316 = textureSample(layer_c_tex, layer_c_smp, (_e3311 * _e3312.tint.xy));
                        let _e3318 = ip;
                        colour_4 = (_e3310 + (_e3316.xyz * _e3318.x));
                    }
                }
            } else {
                {
                    let _e3322 = t;
                    let _e3324 = ip;
                    let _e3327 = amb;
                    let _e3329 = v_uv0_1;
                    let _e3330 = draw;
                    let _e3334 = textureSample(light_map_tex, light_map_smp, (_e3329 * _e3330.tint.xy));
                    let _e3336 = ip;
                    colour_4 = (((_e3322.xyz * _e3324.x) * _e3327) + (_e3334.xyz * _e3336.x));
                }
            }
            let _e3340 = colour_4;
            let _e3341 = draw;
            colour_4 = (_e3340 * _e3341.up.w);
        }
    }
    let _e3345 = colour_4;
    let _e3346 = eye_dist;
    let _e3347 = view;
    let _e3349 = up_10;
    let _e3350 = sun_8;
    let _e3351 = apply_haze_dir(_e3345, _e3346, -(_e3347), _e3349, _e3350);
    colour_4 = _e3351;
    let _e3354 = colour_4;
    let _e3355 = out_rgb(_e3354);
    encoded = _e3355;
    let _e3357 = blend_1;
    if (_e3357 == kAlpha) {
        {
            let _e3359 = encoded;
            let _e3360 = alpha;
            let _e3361 = (_e3359 * _e3360);
            let _e3362 = alpha;
            out_color = vec4<f32>(_e3361.x, _e3361.y, _e3361.z, _e3362);
            return;
        }
    } else {
        let _e3367 = blend_1;
        if ((_e3367 == kOpaque) && kLinearOut) {
            {
                let _e3370 = encoded;
                let _e3371 = surf_gloss;
                out_color = vec4<f32>(_e3370.x, _e3370.y, _e3370.z, _e3371);
                return;
            }
        } else {
            {
                let _e3376 = encoded;
                let _e3377 = alpha;
                out_color = vec4<f32>(_e3376.x, _e3376.y, _e3376.z, _e3377);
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
    let _e296 = out_color;
    return FragmentOutput(_e296);
}
