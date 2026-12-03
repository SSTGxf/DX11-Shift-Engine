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
    let _e211 = dxy_1;
    let _e212 = dxy_1;
    nz = sqrt(max((1f - dot(_e211, _e212)), 0.01f));
    let _e219 = n_5;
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
        let _e264 = n_5;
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
    let _e283 = n_5;
    let _e284 = nz;
    return normalize((vec3<f32>(((_e275 * _e276) + (_e278 * _e279))) + (_e283 * _e284)));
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
    var local_18: vec3<f32>;
    var local_19: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_20: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_21: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_22: f32;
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
    var local_23: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var n_12: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_24: f32;
    var local_25: f32;
    var local_26: f32;
    var nm_near: f32;
    var local_27: f32;
    var local_28: f32;
    var local_29: f32;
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
    var local_30: vec3<f32>;
    var s_val: f32;
    var local_31: f32;
    var shade: f32;
    var local_32: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_33: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_34: f32;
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
    var local_35: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_36: f32;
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
    var local_37: vec3<f32>;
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
    var local_38: f32;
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
    var local_39: i32;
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
    var c_13: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pattern: f32;
    var dist: f32;
    var att: f32;
    var edge: f32;
    var nl_hl: f32;
    var facing: f32;
    var local_40: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_41: f32;
    var w_spec_pow: f32;
    var local_42: f32;
    var local_43: f32;
    var local_44: f32;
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
    var local_45: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_46: f32;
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
                local_18 = vec3<f32>(normalize(_e267));
            } else {
                let _e270 = up_10;
                local_18 = _e270;
            }
            let _e272 = local_18;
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
        local_19 = _e298.sun_color.xyz;
    } else {
        local_19 = kSunColour;
    }
    let _e302 = local_19;
    sun_col = _e302;
    let _e304 = frame;
    if (_e304.sun_color.w >= 0f) {
        let _e309 = frame;
        local_20 = _e309.sky_color.xyz;
    } else {
        local_20 = kSkyColour;
    }
    let _e313 = local_20;
    sky_col = _e313;
    let _e315 = frame;
    if (_e315.sun_color.w >= 0f) {
        let _e320 = frame;
        local_21 = _e320.ground_color.xyz;
    } else {
        local_21 = kGroundColour;
    }
    let _e324 = local_21;
    gnd_col = _e324;
    let _e326 = frame;
    if (_e326.sun_color.w >= 0f) {
        let _e331 = frame;
        local_22 = clamp(_e331.sun_color.w, 0f, 1f);
    } else {
        let _e337 = frame;
        local_22 = clamp(_e337.shadow.z, 0f, 1f);
    }
    let _e344 = local_22;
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
                                local_23 = _e961;
                            } else {
                                let _e962 = v_uv0_1;
                                let _e965 = textureSample(splat_map_tex, splat_map_smp, (_e962 * 0.5f));
                                local_23 = dot(_e965.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                            }
                            let _e973 = local_23;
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
        }
    } else {
        let _e1026 = flags;
        if ((_e1026 & kFlagVertexLit) != 0u) {
            {
                let _e1030 = v_colour_1;
                let _e1035 = draw;
                let _e1038 = (pow(_e1030.xyz, vec3(2.2f)) * _e1035.tint.xyz);
                let _e1039 = v_colour_1;
                t = vec4<f32>(_e1038.x, _e1038.y, _e1038.z, _e1039.w);
            }
        } else {
            {
                let _e1045 = draw;
                let _e1047 = _e1045.tint.xyz;
                t = vec4<f32>(_e1047.x, _e1047.y, _e1047.z, 1f);
            }
        }
    }
    let _e1053 = n_geom;
    n_12 = _e1053;
    let _e1060 = flags;
    let _e1065 = flags;
    let _e1070 = flags;
    let _e1078 = flags;
    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e1060 & kFlagNormalMap) != 0u)) && ((_e1065 & kFlagBillboard) == 0u)) && ((_e1070 & 12u) != 0u)) && ((_e1078 & kFlagRoadModulate) == 0u)) {
        {
            let _e1083 = flags;
            let _e1090 = flags;
            explicit_norm_b = (((_e1083 & 1081344u) == 0u) && ((_e1090 & kFlagWaterNormalB) != 0u));
            let _e1096 = explicit_norm_b;
            if _e1096 {
                {
                    spec_slot_is_norm_b = true;
                }
            } else {
                let _e1098 = flags;
                if ((_e1098 & kFlagSpecMap) != 0u) {
                    {
                        let _e1105 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                        sp_avg = _e1105;
                        let _e1107 = sp_avg;
                        let _e1111 = sp_avg;
                        let _e1116 = sp_avg;
                        let _e1124 = sp_avg;
                        if ((((_e1107.z < 0.001f) && (_e1111.w > 0.995f)) && (abs((_e1116.x - 0.5f)) < 0.2f)) && (abs((_e1124.y - 0.5f)) < 0.2f)) {
                            {
                                spec_slot_is_norm_b = true;
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1134 = flags;
    let _e1139 = flags;
    let _e1144 = draw;
    if (((!(kEnvProbe) && ((_e1134 & kFlagNormalMap) != 0u)) && ((_e1139 & kFlagBillboard) == 0u)) && (_e1144.params.z < 0.5f)) {
        {
            if kMobileFast {
                let _e1150 = flags;
                if ((_e1150 & kFlagRoad) != 0u) {
                    local_24 = 36f;
                } else {
                    local_24 = 32f;
                }
                let _e1157 = local_24;
                local_26 = _e1157;
            } else {
                let _e1158 = flags;
                if ((_e1158 & kFlagRoad) != 0u) {
                    local_25 = 95f;
                } else {
                    local_25 = 75f;
                }
                let _e1165 = local_25;
                local_26 = _e1165;
            }
            let _e1167 = local_26;
            nm_near = _e1167;
            if kMobileFast {
                let _e1169 = flags;
                if ((_e1169 & kFlagRoad) != 0u) {
                    local_27 = 64f;
                } else {
                    local_27 = 56f;
                }
                let _e1176 = local_27;
                local_29 = _e1176;
            } else {
                let _e1177 = flags;
                if ((_e1177 & kFlagRoad) != 0u) {
                    local_28 = 165f;
                } else {
                    local_28 = 130f;
                }
                let _e1184 = local_28;
                local_29 = _e1184;
            }
            let _e1186 = local_29;
            nm_far = _e1186;
            let _e1189 = nm_near;
            let _e1190 = nm_far;
            let _e1191 = eye_dist;
            fade_nm = (1f - smoothstep(_e1189, _e1190, _e1191));
            let _e1195 = fade_nm;
            if (_e1195 > 0.001f) {
                {
                    let _e1203 = frame;
                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e1203.shadow_bias.z > 0.5f));
                    let _e1210 = v_uv0_1;
                    let _e1211 = draw;
                    nm_uv = (_e1210 * _e1211.tint.xy);
                    let _e1216 = uv0_dx_quad;
                    let _e1217 = draw;
                    nm_dx = (_e1216 * _e1217.tint.xy);
                    let _e1222 = uv0_dy_quad;
                    let _e1223 = draw;
                    nm_dy = (_e1222 * _e1223.tint.xy);
                    let _e1229 = hex_global_nm;
                    if _e1229 {
                        {
                            let _e1230 = use_hex;
                            if _e1230 {
                                {
                                    loop {
                                        {
                                            let _e1231 = hex_a;
                                            let _e1233 = hex_a;
                                            let _e1235 = hex_a;
                                            let _e1237 = nm_dx;
                                            let _e1238 = hex_rot_v(_e1235.cs1_, _e1237);
                                            let _e1239 = hex_a;
                                            let _e1241 = nm_dy;
                                            let _e1242 = hex_rot_v(_e1239.cs1_, _e1241);
                                            let _e1243 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1233.uv1_, _e1238, _e1242);
                                            let _e1250 = hex_rot_t(_e1231.cs1_, ((_e1243.xy * 2f) - vec2(1f)));
                                            _n1_ = _e1250;
                                            let _e1252 = hex_a;
                                            let _e1254 = hex_a;
                                            let _e1256 = hex_a;
                                            let _e1258 = nm_dx;
                                            let _e1259 = hex_rot_v(_e1256.cs2_, _e1258);
                                            let _e1260 = hex_a;
                                            let _e1262 = nm_dy;
                                            let _e1263 = hex_rot_v(_e1260.cs2_, _e1262);
                                            let _e1264 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1254.uv2_, _e1259, _e1263);
                                            let _e1271 = hex_rot_t(_e1252.cs2_, ((_e1264.xy * 2f) - vec2(1f)));
                                            _n2_ = _e1271;
                                            let _e1273 = hex_a;
                                            let _e1275 = hex_a;
                                            let _e1277 = hex_a;
                                            let _e1279 = nm_dx;
                                            let _e1280 = hex_rot_v(_e1277.cs3_, _e1279);
                                            let _e1281 = hex_a;
                                            let _e1283 = nm_dy;
                                            let _e1284 = hex_rot_v(_e1281.cs3_, _e1283);
                                            let _e1285 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1275.uv3_, _e1280, _e1284);
                                            let _e1292 = hex_rot_t(_e1273.cs3_, ((_e1285.xy * 2f) - vec2(1f)));
                                            _n3_ = _e1292;
                                            let _e1294 = _n1_;
                                            let _e1295 = hex_w_a;
                                            let _e1298 = _n2_;
                                            let _e1299 = hex_w_a;
                                            let _e1303 = _n3_;
                                            let _e1304 = hex_w_a;
                                            nm_dxy = (((_e1294 * _e1295.x) + (_e1298 * _e1299.y)) + (_e1303 * _e1304.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1310 = hex_blend;
                                    if (_e1310 < 0.999f) {
                                        {
                                            let _e1313 = nm_uv;
                                            let _e1314 = nm_dx;
                                            let _e1315 = nm_dy;
                                            let _e1316 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1313, _e1314, _e1315);
                                            let _e1323 = nm_dxy;
                                            let _e1324 = hex_blend;
                                            nm_dxy = mix(((_e1316.xy * 2f) - vec2(1f)), _e1323, vec2(_e1324));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1327 = nm_uv;
                                    let _e1328 = nm_dx;
                                    let _e1329 = nm_dy;
                                    let _e1330 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1327, _e1328, _e1329);
                                    nm_dxy = ((_e1330.xy * 2f) - vec2(1f));
                                }
                            }
                        }
                    } else {
                        {
                            let _e1337 = nm_uv;
                            let _e1338 = nm_dx;
                            let _e1339 = nm_dy;
                            let _e1340 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1337, _e1338, _e1339);
                            nm_dxy = ((_e1340.xy * 2f) - vec2(1f));
                        }
                    }
                    let _e1347 = n_geom;
                    let _e1348 = dp1_quad;
                    let _e1349 = dp2_quad;
                    let _e1350 = nm_dx;
                    let _e1351 = nm_dy;
                    let _e1352 = nm_dxy;
                    let _e1353 = perturb_normal_dxy_dp_duv(_e1347, _e1348, _e1349, _e1350, _e1351, _e1352);
                    np = _e1353;
                    let _e1357 = spec_slot_is_norm_b;
                    let _e1358 = layer_b_w;
                    if (_e1357 && (_e1358 > 0.01f)) {
                        {
                            let _e1362 = uv0_dx_quad;
                            let _e1363 = draw;
                            sb_dx = (_e1362 * _e1363.tint.zw);
                            let _e1368 = uv0_dy_quad;
                            let _e1369 = draw;
                            sb_dy = (_e1368 * _e1369.tint.zw);
                            let _e1375 = hex_global_nm;
                            let _e1376 = use_hex;
                            if (_e1375 && _e1376) {
                                {
                                    loop {
                                        {
                                            let _e1378 = hex_b;
                                            let _e1380 = hex_b;
                                            let _e1382 = hex_b;
                                            let _e1384 = sb_dx;
                                            let _e1385 = hex_rot_v(_e1382.cs1_, _e1384);
                                            let _e1386 = hex_b;
                                            let _e1388 = sb_dy;
                                            let _e1389 = hex_rot_v(_e1386.cs1_, _e1388);
                                            let _e1390 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1380.uv1_, _e1385, _e1389);
                                            let _e1397 = hex_rot_t(_e1378.cs1_, ((_e1390.xy * 2f) - vec2(1f)));
                                            _n1_1 = _e1397;
                                            let _e1399 = hex_b;
                                            let _e1401 = hex_b;
                                            let _e1403 = hex_b;
                                            let _e1405 = sb_dx;
                                            let _e1406 = hex_rot_v(_e1403.cs2_, _e1405);
                                            let _e1407 = hex_b;
                                            let _e1409 = sb_dy;
                                            let _e1410 = hex_rot_v(_e1407.cs2_, _e1409);
                                            let _e1411 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1401.uv2_, _e1406, _e1410);
                                            let _e1418 = hex_rot_t(_e1399.cs2_, ((_e1411.xy * 2f) - vec2(1f)));
                                            _n2_1 = _e1418;
                                            let _e1420 = hex_b;
                                            let _e1422 = hex_b;
                                            let _e1424 = hex_b;
                                            let _e1426 = sb_dx;
                                            let _e1427 = hex_rot_v(_e1424.cs3_, _e1426);
                                            let _e1428 = hex_b;
                                            let _e1430 = sb_dy;
                                            let _e1431 = hex_rot_v(_e1428.cs3_, _e1430);
                                            let _e1432 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1422.uv3_, _e1427, _e1431);
                                            let _e1439 = hex_rot_t(_e1420.cs3_, ((_e1432.xy * 2f) - vec2(1f)));
                                            _n3_1 = _e1439;
                                            let _e1441 = _n1_1;
                                            let _e1442 = hex_w_b;
                                            let _e1445 = _n2_1;
                                            let _e1446 = hex_w_b;
                                            let _e1450 = _n3_1;
                                            let _e1451 = hex_w_b;
                                            nm_b_dxy = (((_e1441 * _e1442.x) + (_e1445 * _e1446.y)) + (_e1450 * _e1451.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1457 = hex_blend;
                                    if (_e1457 < 0.999f) {
                                        {
                                            let _e1460 = uv_b_saved;
                                            let _e1461 = sb_dx;
                                            let _e1462 = sb_dy;
                                            let _e1463 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1460, _e1461, _e1462);
                                            let _e1470 = nm_b_dxy;
                                            let _e1471 = hex_blend;
                                            nm_b_dxy = mix(((_e1463.xy * 2f) - vec2(1f)), _e1470, vec2(_e1471));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1474 = uv_b_saved;
                                    let _e1475 = sb_dx;
                                    let _e1476 = sb_dy;
                                    let _e1477 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1474, _e1475, _e1476);
                                    nm_b_dxy = ((_e1477.xy * 2f) - vec2(1f));
                                }
                            }
                            let _e1484 = n_geom;
                            let _e1485 = dp1_quad;
                            let _e1486 = dp2_quad;
                            let _e1487 = sb_dx;
                            let _e1488 = sb_dy;
                            let _e1489 = nm_b_dxy;
                            let _e1490 = perturb_normal_dxy_dp_duv(_e1484, _e1485, _e1486, _e1487, _e1488, _e1489);
                            np_b = _e1490;
                            let _e1492 = np;
                            let _e1493 = np_b;
                            let _e1494 = layer_b_w;
                            np = normalize(mix(_e1492, _e1493, vec3(_e1494)));
                        }
                    }
                    let _e1498 = spec_slot_is_norm_b;
                    let _e1500 = flags;
                    let _e1505 = layer_b_w;
                    let _e1508 = layer_c_w;
                    if ((!(_e1498) && ((_e1500 & kFlagRoad) != 0u)) && ((_e1505 > 0.01f) || (_e1508 > 0.01f))) {
                        {
                            let _e1513 = nm_strength;
                            let _e1516 = layer_b_w;
                            let _e1520 = layer_c_w;
                            nm_strength = (_e1513 * (mix(1f, 0.58f, _e1516) * mix(1f, 0.45f, _e1520)));
                        }
                    }
                    let _e1524 = n_geom;
                    let _e1525 = np;
                    let _e1526 = fade_nm;
                    let _e1527 = nm_strength;
                    n_12 = normalize(mix(_e1524, _e1525, vec3((_e1526 * _e1527))));
                }
            }
        }
    }
    let _e1535 = flags;
    let _e1540 = spec_slot_is_norm_b;
    let _e1543 = flags;
    let _e1548 = flags;
    let _e1556 = flags;
    has_real_spec = ((((!(kEnvProbe) && ((_e1535 & kFlagSpecMap) != 0u)) && !(_e1540)) && ((_e1543 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e1548 & 12u) != 0u)) && ((_e1556 & kFlagNormalMap) != 0u))));
    let _e1564 = has_real_spec;
    if _e1564 {
        {
            let _e1565 = v_uv0_1;
            let _e1566 = draw;
            sp_uv = (_e1565 * _e1566.tint.xy);
            let _e1571 = uv0_dx_quad;
            let _e1572 = draw;
            sp_dx = (_e1571 * _e1572.tint.xy);
            let _e1577 = uv0_dy_quad;
            let _e1578 = draw;
            sp_dy = (_e1577 * _e1578.tint.xy);
            let _e1586 = frame;
            let _e1592 = use_hex;
            if (((kEnableHexTiling && !(kMobileFast)) && (_e1586.shadow_bias.z > 0.5f)) && _e1592) {
                {
                    loop {
                        {
                            let _e1594 = hex_a;
                            let _e1596 = hex_a;
                            let _e1598 = sp_dx;
                            let _e1599 = hex_rot_v(_e1596.cs1_, _e1598);
                            let _e1600 = hex_a;
                            let _e1602 = sp_dy;
                            let _e1603 = hex_rot_v(_e1600.cs1_, _e1602);
                            let _e1604 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1594.uv1_, _e1599, _e1603);
                            _s1_ = _e1604;
                            let _e1606 = hex_a;
                            let _e1608 = hex_a;
                            let _e1610 = sp_dx;
                            let _e1611 = hex_rot_v(_e1608.cs2_, _e1610);
                            let _e1612 = hex_a;
                            let _e1614 = sp_dy;
                            let _e1615 = hex_rot_v(_e1612.cs2_, _e1614);
                            let _e1616 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1606.uv2_, _e1611, _e1615);
                            _s2_ = _e1616;
                            let _e1618 = hex_a;
                            let _e1620 = hex_a;
                            let _e1622 = sp_dx;
                            let _e1623 = hex_rot_v(_e1620.cs3_, _e1622);
                            let _e1624 = hex_a;
                            let _e1626 = sp_dy;
                            let _e1627 = hex_rot_v(_e1624.cs3_, _e1626);
                            let _e1628 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1618.uv3_, _e1623, _e1627);
                            _s3_ = _e1628;
                            let _e1630 = _s1_;
                            let _e1631 = hex_w_a;
                            let _e1634 = _s2_;
                            let _e1635 = hex_w_a;
                            let _e1639 = _s3_;
                            let _e1640 = hex_w_a;
                            sp_sample = (((_e1630 * _e1631.x) + (_e1634 * _e1635.y)) + (_e1639 * _e1640.z));
                        }
                        if true {
                            break;
                        }
                    }
                    let _e1646 = hex_blend;
                    if (_e1646 < 0.999f) {
                        {
                            let _e1649 = sp_uv;
                            let _e1650 = sp_dx;
                            let _e1651 = sp_dy;
                            let _e1652 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1649, _e1650, _e1651);
                            let _e1653 = sp_sample;
                            let _e1654 = hex_blend;
                            sp_sample = mix(_e1652, _e1653, vec4(_e1654));
                        }
                    }
                }
            } else {
                {
                    let _e1657 = sp_uv;
                    let _e1658 = sp_dx;
                    let _e1659 = sp_dy;
                    let _e1660 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1657, _e1658, _e1659);
                    sp_sample = _e1660;
                }
            }
            let _e1661 = sp_sample;
            spec_mask = dot(_e1661.xyz, vec3(0.3333f));
        }
    }
    let _e1672 = flags;
    if ((_e1672 & 1097776u) == 0u) {
        {
            let _e1685 = draw;
            lmp = unpack2x16float(bitcast<u32>(_e1685.params.w));
            let _e1691 = lmp;
            let _e1696 = lmp;
            if ((_e1691.y < -0.01f) && (_e1696.y >= -4.5f)) {
                {
                    let _e1702 = lmp;
                    refl_strength = -(_e1702.y);
                    let _e1705 = flags;
                    let _e1709 = lmp;
                    let _e1714 = lmp;
                    if ((((_e1705 & kFlagLightMap) != 0u) && (_e1709.x > 0.01f)) && (_e1714.x <= 6f)) {
                        let _e1719 = lmp;
                        lm_scale = _e1719.x;
                    }
                }
            } else {
                let _e1721 = flags;
                let _e1725 = lmp;
                let _e1730 = lmp;
                if ((((_e1721 & kFlagLightMap) != 0u) && (_e1725.x > 0.01f)) && (_e1730.x <= 6f)) {
                    {
                        let _e1735 = lmp;
                        lm_scale = _e1735.x;
                        let _e1737 = lmp;
                        let _e1741 = lmp;
                        if ((_e1737.y >= 0f) && (_e1741.y <= 0.5f)) {
                            let _e1746 = lmp;
                            ao_floor = _e1746.y;
                        }
                    }
                }
            }
        }
    }
    let _e1750 = flags;
    let _e1754 = flags;
    if (((_e1750 & kFlagAoMap) != 0u) && ((_e1754 & kFlagBillboard) == 0u)) {
        {
            let _e1759 = ao_floor;
            let _e1761 = ao_floor;
            let _e1763 = v_uv2_1;
            let _e1764 = textureSample(ao_map_tex, ao_map_smp, _e1763);
            ao = (_e1759 + ((1f - _e1761) * _e1764.y));
        }
    }
    let _e1768 = n_12;
    let _e1769 = sun_8;
    ndl = max(dot(_e1768, _e1769), 0f);
    let _e1776 = flags;
    is_bb_shadow = ((_e1776 & kFlagBillboard) != 0u);
    let _e1781 = shadow_scale;
    let _e1784 = is_bb_shadow;
    let _e1785 = ndl;
    if ((_e1781 > 0.001f) && (_e1784 || (_e1785 > 0f))) {
        {
            let _e1790 = v_position_1;
            let _e1791 = is_bb_shadow;
            if _e1791 {
                let _e1792 = up_10;
                local_30 = _e1792;
            } else {
                let _e1793 = n_geom;
                local_30 = _e1793;
            }
            let _e1795 = local_30;
            let _e1796 = is_bb_shadow;
            let _e1798 = blend_1;
            let _e1803 = blend_1;
            let _e1806 = is_bb_shadow;
            let _e1808 = eye_dist;
            let _e1813 = sun_shadow(_e1790, _e1795, (!(_e1796) && (_e1798 != kCoverage)), ((((kWorldPassMode == 2i) || (_e1803 == kCoverage)) || _e1806) || (kMobileFast && (_e1808 > 32f))));
            s_val = _e1813;
            let _e1815 = is_bb_shadow;
            if _e1815 {
                let _e1818 = s_val;
                local_31 = mix(0.32f, 1f, _e1818);
            } else {
                let _e1820 = s_val;
                local_31 = _e1820;
            }
            let _e1822 = local_31;
            raw_shade = _e1822;
        }
    }
    let _e1824 = raw_shade;
    let _e1825 = shadow_scale;
    shade = mix(1f, _e1824, _e1825);
    let _e1828 = frame;
    if (_e1828.sun_color.w >= 0f) {
        let _e1833 = frame;
        local_32 = max(_e1833.car_light_top.w, 0.01f);
    } else {
        local_32 = 1f;
    }
    let _e1840 = local_32;
    ibl_amb = _e1840;
    let _e1842 = flags;
    let _e1851 = flags;
    is_prop_pix = (((_e1842 & 896u) != 0u) && ((_e1851 & kFlagBillboard) == 0u));
    let _e1857 = is_prop_pix;
    if _e1857 {
        let _e1859 = sky_col;
        let _e1862 = gnd_col;
        local_33 = ((0.7f * _e1859) + (0.3f * _e1862));
    } else {
        let _e1865 = gnd_col;
        let _e1866 = sky_col;
        let _e1869 = n_12;
        let _e1870 = up_10;
        local_33 = mix(_e1865, _e1866, vec3((0.5f + (0.5f * dot(_e1869, _e1870)))));
    }
    let _e1877 = local_33;
    hemi_amb = _e1877;
    let _e1879 = draw;
    let _e1882 = draw;
    emissive_force = clamp(((_e1879.params.z - floor((_e1882.params.z + 0.01f))) / 0.45f), 0f, 1f);
    let _e1895 = flags;
    has_lm = ((_e1895 & kFlagLightMap) != 0u);
    let _e1900 = flags;
    has_em = ((_e1900 & kFlagEmissiveMap) != 0u);
    let _e1908 = has_lm;
    if _e1908 {
        {
            let _e1909 = frame;
            let _e1912 = emissive_force;
            lm_gain = max(_e1909.sky_color.w, _e1912);
            let _e1915 = lm_gain;
            if (_e1915 > 0.002f) {
                {
                    let _e1918 = v_uv2_1;
                    let _e1919 = sample_light_map_clamp(_e1918);
                    let _e1921 = lm_gain;
                    let _e1922 = lm_scale;
                    lm_irrad = (_e1919.xyz * (_e1921 * _e1922));
                }
            }
        }
    }
    let _e1925 = blend_1;
    let _e1927 = flags;
    let _e1937 = flags;
    is_terrain_or_road = (((_e1925 == kOpaque) && ((_e1927 & 1048588u) != 0u)) && ((_e1937 & 229424u) == 0u));
    let _e1952 = is_terrain_or_road;
    let _e1953 = v_colour_1;
    if (_e1952 && (_e1953.w < 0.995f)) {
        let _e1958 = v_colour_1;
        let _e1960 = v_colour_1;
        local_34 = (_e1958.w * _e1960.w);
    } else {
        local_34 = 1f;
    }
    let _e1965 = local_34;
    vcol_a_dark = _e1965;
    let _e1967 = t;
    let _e1969 = vcol_a_dark;
    albedo_shaded = (_e1967.xyz * _e1969);
    let _e1972 = sun_col;
    let _e1973 = ndl;
    let _e1975 = shade;
    let _e1977 = hemi_amb;
    let _e1979 = ao;
    let _e1981 = lm_irrad;
    light = (((((_e1972 * _e1973) * _e1975) + _e1977) * _e1979) + _e1981);
    let _e1984 = albedo_shaded;
    let _e1985 = light;
    let _e1987 = draw;
    colour_4 = ((_e1984 * _e1985) * _e1987.up.w);
    let _e2000 = flags;
    let _e2005 = flags;
    is_road_pix = (((kWorldPassMode != 2i) && ((_e2000 & kFlagRoad) != 0u)) && ((_e2005 & kFlagBillboard) == 0u));
    let _e2011 = is_road_pix;
    if _e2011 {
        {
            let _e2012 = t;
            let _e2014 = t;
            rb_ratio = (_e2012.x / max(_e2014.z, 0.02f));
            let _e2020 = t;
            let _e2022 = t;
            gb_ratio = (_e2020.y / max(_e2022.z, 0.02f));
            let _e2028 = t;
            let _e2030 = t;
            rg_ratio = (_e2028.x / max(_e2030.y, 0.02f));
            let _e2038 = rb_ratio;
            let _e2042 = gb_ratio;
            let _e2048 = rg_ratio;
            ochre_mask = ((smoothstep(1.35f, 1.9f, _e2038) * smoothstep(1.12f, 1.45f, _e2042)) * (1f - smoothstep(1.75f, 2.35f, _e2048)));
            let _e2053 = has_real_spec;
            if _e2053 {
                let _e2054 = ochre_mask;
                local_35 = (_e2054 * 0.35f);
            } else {
                let _e2057 = ochre_mask;
                local_35 = _e2057;
            }
            let _e2059 = local_35;
            dirt_road = _e2059;
            let _e2063 = dirt_road;
            road_asphalt_w = (1f - (0.85f * _e2063));
            let _e2069 = layer_b_w;
            let _e2073 = layer_c_w;
            let _e2076 = road_asphalt_w;
            road_layer_spec = ((mix(1f, 0.4f, _e2069) * mix(1f, 0.26f, _e2073)) * _e2076);
            let _e2080 = layer_b_w;
            let _e2084 = layer_c_w;
            let _e2089 = dirt_road;
            road_layer_gloss = ((mix(1f, 0.34f, _e2080) * mix(1f, 0.22f, _e2084)) * mix(1f, 0.35f, _e2089));
            if kEnableSsr {
                let _e2094 = spec_mask;
                let _e2097 = road_spec_mod;
                let _e2099 = road_layer_spec;
                surf_gloss = clamp((((0.18f + (0.24f * _e2094)) * _e2097) * _e2099), 0.02f, 0.44f);
            }
            let _e2107 = up_10;
            let _e2108 = sun_8;
            let _e2112 = frame;
            road_day = (smoothstep(-0.04f, 0.16f, dot(_e2107, _e2108)) * (1f - clamp(_e2112.sky_color.w, 0f, 1f)));
            let _e2121 = road_day;
            if (_e2121 > 0.001f) {
                {
                    let _e2124 = n_12;
                    let _e2125 = view;
                    nv_road = clamp(dot(_e2124, _e2125), 0f, 1f);
                    let _e2131 = view;
                    let _e2133 = n_12;
                    road_refl_dir = reflect(-(_e2131), _e2133);
                    let _e2136 = road_refl_dir;
                    let _e2137 = sun_8;
                    rs_dot = max(dot(_e2136, _e2137), 0f);
                    let _e2142 = rs_dot;
                    let _e2143 = rs_dot;
                    rs2_ = (_e2142 * _e2143);
                    if kMobileFast {
                        let _e2146 = rs2_;
                        let _e2147 = rs2_;
                        local_36 = (_e2146 * _e2147);
                    } else {
                        let _e2149 = rs_dot;
                        local_36 = pow(_e2149, 4.5f);
                    }
                    let _e2153 = local_36;
                    road_sun_align = _e2153;
                    let _e2155 = sky_col;
                    let _e2156 = ibl_amb;
                    let _e2160 = frame;
                    let _e2166 = frame;
                    let _e2171 = sun_col;
                    let _e2175 = road_sun_align;
                    road_env_col = mix((((_e2155 * _e2156) * 1.15f) + (_e2160.fog_color.xyz * 0.35f)), max((_e2166.fog_scatter.xyz * 1.45f), (_e2171 * 0.85f)), vec3(_e2175));
                    let _e2180 = nv_road;
                    omv_rd = (1f - _e2180);
                    let _e2183 = omv_rd;
                    let _e2184 = omv_rd;
                    omv_rd2_ = (_e2183 * _e2184);
                    let _e2189 = omv_rd2_;
                    let _e2190 = omv_rd2_;
                    let _e2194 = road_layer_spec;
                    let _e2196 = road_spec_mod;
                    let _e2200 = shade;
                    let _e2203 = ao;
                    let _e2205 = road_day;
                    road_env_fres = ((((((0.04f + (0.28f * (_e2189 * _e2190))) * _e2194) * _e2196) * mix(0.45f, 1f, _e2200)) * _e2203) * _e2205);
                    let _e2208 = colour_4;
                    let _e2209 = road_env_col;
                    let _e2210 = road_env_fres;
                    let _e2212 = draw;
                    colour_4 = (_e2208 + ((_e2209 * _e2210) * _e2212.up.w));
                }
            }
        }
    }
    let _e2221 = refl_strength;
    let _e2225 = flags;
    if (((kWorldPassMode != 2i) && (_e2221 > 0.01f)) && ((_e2225 & kFlagBillboard) == 0u)) {
        {
            let _e2232 = spec_mask;
            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e2232, 0f, 1f)));
            let _e2238 = is_road_pix;
            if (kEnableSsr && !(_e2238)) {
                let _e2243 = refl_mask;
                surf_gloss = clamp((0.32f + (0.36f * _e2243)), 0.3f, 0.68f);
            }
            let _e2249 = n_12;
            let _e2250 = view;
            nv_r = clamp(dot(_e2249, _e2250), 0f, 1f);
            let _e2256 = view;
            let _e2258 = n_12;
            r_dir = reflect(-(_e2256), _e2258);
            let _e2261 = r_dir;
            let _e2262 = up_10;
            r_up = dot(_e2261, _e2262);
            let _e2265 = r_up;
            if (_e2265 < 0.04f) {
                let _e2268 = r_dir;
                let _e2269 = up_10;
                let _e2271 = r_up;
                r_dir = normalize((_e2268 + (_e2269 * (0.04f - _e2271))));
            }
            let _e2278 = refl_strength;
            refl_mip = mix(2.5f, 1.2f, clamp((_e2278 * 0.45f), 0f, 1f));
            let _e2286 = frame;
            if (_e2286.shadow_far_bias.z > 0.5f) {
                let _e2291 = r_dir;
                let _e2292 = render_to_game_dir(_e2291);
                let _e2293 = refl_mip;
                let _e2294 = textureSampleLevel(environment_tex, environment_smp, _e2292, _e2293);
                let _e2297 = sanitize_hdr(_e2294.xyz, 32f);
                local_37 = _e2297;
            } else {
                let _e2298 = gnd_col;
                let _e2299 = sky_col;
                let _e2303 = r_dir;
                let _e2304 = up_10;
                let _e2309 = ibl_amb;
                local_37 = (mix(_e2298, _e2299, vec3(smoothstep(-0.08f, 0.35f, dot(_e2303, _e2304)))) * _e2309);
            }
            let _e2312 = local_37;
            env_refl = _e2312;
            let _e2314 = n_12;
            let _e2315 = up_10;
            up_fac = clamp(((dot(_e2314, _e2315) * 0.5f) + 0.5f), 0f, 1f);
            let _e2325 = gnd_col;
            let _e2326 = sky_col;
            let _e2329 = up_fac;
            let _e2334 = ibl_amb;
            bounce_floor = ((mix(_e2325, _e2326, vec3((0.25f + (0.55f * _e2329)))) * _e2334) * 0.72f);
            let _e2339 = env_refl;
            let _e2340 = bounce_floor;
            env_refl = max(_e2339, _e2340);
            let _e2343 = nv_r;
            omv_r = (1f - _e2343);
            let _e2348 = omv_r;
            let _e2349 = omv_r;
            let _e2351 = omv_r;
            let _e2355 = refl_mask;
            let _e2357 = refl_strength;
            fres_refl = (((0.15f + (0.65f * ((_e2348 * _e2349) * _e2351))) * _e2355) * clamp((_e2357 * 0.42f), 0.18f, 0.88f));
            let _e2365 = hemi_amb;
            let _e2368 = up_fac;
            let _e2372 = refl_mask;
            satin_sheen = ((_e2365 * (0.07f + (0.08f * _e2368))) * _e2372);
            let _e2375 = colour_4;
            let _e2376 = env_refl;
            let _e2377 = fres_refl;
            let _e2381 = shade;
            let _e2384 = satin_sheen;
            let _e2386 = ao;
            let _e2388 = draw;
            colour_4 = (_e2375 + (((((_e2376 * _e2377) * mix(0.62f, 1f, _e2381)) + _e2384) * _e2386) * _e2388.up.w));
        }
    }
    let _e2393 = ndl;
    let _e2396 = flags;
    if ((_e2393 > 0f) && ((_e2396 & kFlagBillboard) == 0u)) {
        {
            let _e2401 = view;
            let _e2402 = sun_8;
            let _e2403 = safe_half_vec(_e2401, _e2402);
            h_v = _e2403;
            let _e2405 = n_12;
            let _e2406 = view;
            nv_s = clamp(dot(_e2405, _e2406), 0f, 1f);
            let _e2413 = nv_s;
            omv_s = (1f - _e2413);
            let _e2416 = omv_s;
            let _e2417 = omv_s;
            omv_s2_ = (_e2416 * _e2417);
            let _e2420 = is_road_pix;
            if _e2420 {
                {
                    let _e2425 = flags;
                    if ((_e2425 & 16400u) == 0u) {
                        {
                            let _e2432 = draw;
                            rp = unpack2x16float(bitcast<u32>(_e2432.params.w));
                            let _e2438 = rp;
                            let _e2442 = rp;
                            let _e2447 = rp;
                            let _e2452 = rp;
                            if ((((_e2438.x > 0.01f) && (_e2442.x <= 4f)) && (_e2447.y >= 4f)) && (_e2452.y <= 256f)) {
                                {
                                    let _e2457 = rp;
                                    road_spec_scale = _e2457.x;
                                    let _e2459 = rp;
                                    road_gloss = _e2459.y;
                                }
                            }
                        }
                    }
                    let _e2461 = road_gloss;
                    let _e2462 = road_layer_gloss;
                    eff_gloss = max((_e2461 * _e2462), 6f);
                    if kMobileFast {
                        let _e2469 = omv_s2_;
                        let _e2470 = omv_s2_;
                        local_38 = (_e2469 * _e2470);
                    } else {
                        let _e2472 = omv_s;
                        local_38 = pow(_e2472, 3.5f);
                    }
                    let _e2476 = local_38;
                    fres_r = (0.05f + (0.42f * _e2476));
                    let _e2480 = n_12;
                    let _e2481 = h_v;
                    nh_r = clamp(dot(_e2480, _e2481), 0f, 1f);
                    let _e2489 = ndl;
                    let _e2493 = ndl;
                    road_sun_vis = (smoothstep(0f, 0.14f, _e2489) * mix(0.55f, 1f, _e2493));
                    let _e2497 = nh_r;
                    let _e2498 = eff_gloss;
                    let _e2499 = safe_spec_pow(_e2497, _e2498);
                    let _e2503 = nh_r;
                    let _e2504 = eff_gloss;
                    let _e2509 = safe_spec_pow(_e2503, max((_e2504 * 0.18f), 3.5f));
                    let _e2514 = road_spec_scale;
                    let _e2518 = road_layer_spec;
                    let _e2520 = fres_r;
                    let _e2522 = spec_mask;
                    let _e2524 = road_spec_mod;
                    let _e2526 = road_sun_vis;
                    let _e2528 = shade;
                    spec_r = (((((((((f32(_e2499) * 0.68f) + (f32(_e2509) * 0.26f)) * (_e2514 / 0.72f)) * _e2518) * _e2520) * _e2522) * _e2524) * _e2526) * _e2528);
                    let _e2531 = colour_4;
                    let _e2532 = sun_col;
                    let _e2533 = spec_r;
                    let _e2535 = draw;
                    colour_4 = (_e2531 + ((_e2532 * _e2533) * _e2535.up.w));
                }
            } else {
                let _e2542 = refl_strength;
                if ((kWorldPassMode != 2i) && (_e2542 > 0.01f)) {
                    {
                        let _e2546 = n_12;
                        let _e2547 = h_v;
                        nh_g = clamp(dot(_e2546, _e2547), 0f, 1f);
                        let _e2555 = omv_s2_;
                        let _e2556 = omv_s;
                        fres_g = (0.14f + (0.48f * (_e2555 * _e2556)));
                        let _e2561 = nh_g;
                        let _e2563 = safe_spec_pow(_e2561, 6.5f);
                        let _e2567 = nh_g;
                        let _e2569 = safe_spec_pow(_e2567, 36f);
                        let _e2574 = fres_g;
                        let _e2576 = refl_mask;
                        let _e2578 = ndl;
                        let _e2580 = shade;
                        spec_g = ((((((f32(_e2563) * 0.42f) + (f32(_e2569) * 0.48f)) * _e2574) * _e2576) * _e2578) * _e2580);
                        let _e2583 = colour_4;
                        let _e2584 = sun_col;
                        let _e2585 = spec_g;
                        let _e2587 = draw;
                        colour_4 = (_e2583 + ((_e2584 * _e2585) * _e2587.up.w));
                    }
                } else {
                    let _e2592 = has_real_spec;
                    if _e2592 {
                        {
                            let _e2595 = layer_b_w;
                            let _e2599 = layer_c_w;
                            terrain_layer_spec = (mix(1f, 0.5f, _e2595) * mix(1f, 0.36f, _e2599));
                            let _e2605 = layer_b_w;
                            let _e2608 = layer_c_w;
                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e2605 * 0.72f) + (_e2608 * 0.88f)), 0f, 1f));
                            if kEnableSsr {
                                let _e2619 = spec_mask;
                                let _e2622 = terrain_layer_spec;
                                surf_gloss = clamp(((0.05f + (0.08f * _e2619)) * _e2622), 0f, 0.13f);
                            }
                            let _e2629 = omv_s2_;
                            let _e2630 = omv_s2_;
                            fres = (0.03f + (0.12f * (_e2629 * _e2630)));
                            let _e2635 = n_12;
                            let _e2636 = h_v;
                            let _e2638 = terrain_layer_gloss;
                            let _e2639 = safe_spec_pow(dot(_e2635, _e2636), _e2638);
                            let _e2641 = fres;
                            let _e2643 = spec_mask;
                            let _e2645 = terrain_layer_spec;
                            let _e2647 = ndl;
                            let _e2649 = shade;
                            spec = ((((((f32(_e2639) * _e2641) * _e2643) * _e2645) * _e2647) * _e2649) * 0.22f);
                            let _e2654 = colour_4;
                            let _e2655 = sun_col;
                            let _e2656 = spec;
                            let _e2658 = draw;
                            colour_4 = (_e2654 + ((_e2655 * _e2656) * _e2658.up.w));
                        }
                    }
                }
            }
        }
    }
    if kMobileFast {
        local_39 = 6i;
    } else {
        local_39 = 24i;
    }
    let _e2666 = local_39;
    hl_cap = _e2666;
    let _e2668 = headlights;
    let _e2674 = hl_cap;
    hl_count = min(i32((_e2668.count_night.x + 0.5f)), _e2674);
    let _e2677 = headlights;
    hl_night = _e2677.count_night.y;
    let _e2682 = hl_count;
    let _e2686 = hl_night;
    if ((!(kEnvProbe) && (_e2682 > 0i)) && (_e2686 > 0.004f)) {
        {
            loop {
                let _e2695 = i_4;
                let _e2696 = hl_count;
                if !((_e2695 < _e2696)) {
                    break;
                }
                {
                    let _e2702 = i_4;
                    let _e2705 = headlights.beams[_e2702];
                    origin = _e2705.origin_range.xyz;
                    let _e2709 = i_4;
                    let _e2712 = headlights.beams[_e2709];
                    range = _e2712.origin_range.w;
                    let _e2716 = v_position_1;
                    let _e2717 = origin;
                    to_p = (_e2716 - _e2717);
                    let _e2720 = to_p;
                    let _e2721 = to_p;
                    d2_ = dot(_e2720, _e2721);
                    let _e2724 = d2_;
                    let _e2725 = range;
                    let _e2726 = range;
                    let _e2729 = d2_;
                    if ((_e2724 >= (_e2725 * _e2726)) || (_e2729 < 0.04f)) {
                        continue;
                    }
                    let _e2733 = i_4;
                    let _e2736 = headlights.beams[_e2733];
                    bdir = _e2736.dir_power.xyz;
                    let _e2740 = to_p;
                    let _e2741 = bdir;
                    fwd_dot = dot(_e2740, _e2741);
                    let _e2744 = fwd_dot;
                    if (_e2744 <= 0.15f) {
                        continue;
                    }
                    let _e2747 = i_4;
                    let _e2750 = headlights.beams[_e2747];
                    let _e2752 = v_position_1;
                    c_13 = (_e2750.proj * vec4<f32>(_e2752.x, _e2752.y, _e2752.z, 1f));
                    let _e2760 = c_13;
                    if (_e2760.w <= 0.05f) {
                        continue;
                    }
                    let _e2764 = c_13;
                    let _e2766 = c_13;
                    buv = (((_e2764.xy / vec2(_e2766.w)) * 0.5f) + vec2(0.5f));
                    let _e2776 = buv;
                    let _e2780 = buv;
                    let _e2785 = buv;
                    let _e2790 = buv;
                    if ((((_e2776.x <= 0f) || (_e2780.x >= 1f)) || (_e2785.y <= 0f)) || (_e2790.y >= 1f)) {
                        continue;
                    }
                    let _e2795 = buv;
                    let _e2796 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2795);
                    ck = _e2796;
                    let _e2798 = ck;
                    let _e2800 = ck;
                    let _e2803 = ck;
                    let _e2806 = ck;
                    pattern = (max(max(_e2798.x, _e2800.y), _e2803.z) * max(_e2806.w, 0.25f));
                    let _e2812 = d2_;
                    dist = sqrt(_e2812);
                    let _e2816 = dist;
                    let _e2817 = range;
                    att = pow(clamp((1f - (_e2816 / _e2817)), 0f, 1f), 1.35f);
                    let _e2828 = buv;
                    let _e2834 = buv;
                    let _e2841 = buv;
                    let _e2848 = buv;
                    edge = (((smoothstep(0f, 0.08f, _e2828.x) * (1f - smoothstep(0.92f, 1f, _e2834.x))) * smoothstep(0f, 0.08f, _e2841.y)) * (1f - smoothstep(0.92f, 1f, _e2848.y)));
                    let _e2854 = n_12;
                    let _e2855 = to_p;
                    let _e2857 = dist;
                    nl_hl = dot(_e2854, vec3<f32>((-(_e2855) / vec3(_e2857))));
                    let _e2866 = nl_hl;
                    let _e2870 = nl_hl;
                    facing = (smoothstep(-0.05f, 0.02f, _e2866) * mix(0.35f, 1f, clamp(_e2870, 0f, 1f)));
                    let _e2877 = hl_sum;
                    let _e2878 = i_4;
                    let _e2881 = headlights.beams[_e2878];
                    let _e2884 = pattern;
                    let _e2886 = att;
                    let _e2888 = edge;
                    let _e2890 = facing;
                    let _e2892 = i_4;
                    let _e2895 = headlights.beams[_e2892];
                    hl_sum = (_e2877 + (((((_e2881.color.xyz * _e2884) * _e2886) * _e2888) * _e2890) * _e2895.dir_power.w));
                }
                continuing {
                    let _e2699 = i_4;
                    i_4 = (_e2699 + 1i);
                }
            }
            let _e2900 = colour_4;
            let _e2901 = albedo_shaded;
            let _e2902 = hl_sum;
            let _e2904 = hl_night;
            let _e2906 = draw;
            colour_4 = (_e2900 + (((_e2901 * _e2902) * _e2904) * _e2906.up.w));
        }
    }
    if kMobileFast {
        local_40 = 2i;
    } else {
        local_40 = 6i;
    }
    let _e2914 = local_40;
    dyn_cap = _e2914;
    let _e2916 = frame;
    let _e2923 = dyn_cap;
    dyn_count = clamp(i32((_e2916.dyn_light_meta.x + 0.5f)), 0i, _e2923);
    let _e2927 = dyn_count;
    let _e2931 = flags;
    if ((!(kEnvProbe) && (_e2927 > 0i)) && ((_e2931 & kFlagBillboard) == 0u)) {
        {
            let _e2942 = is_road_pix;
            if _e2942 {
                local_41 = 24f;
            } else {
                local_41 = 14f;
            }
            let _e2946 = local_41;
            w_spec_pow = _e2946;
            let _e2948 = is_road_pix;
            if _e2948 {
                let _e2950 = road_layer_spec;
                let _e2952 = road_spec_mod;
                let _e2954 = spec_mask;
                local_44 = (((0.28f * _e2950) * _e2952) * _e2954);
            } else {
                let _e2956 = refl_strength;
                if (_e2956 > 0.01f) {
                    let _e2960 = refl_mask;
                    local_43 = (0.35f * _e2960);
                } else {
                    let _e2962 = has_real_spec;
                    if _e2962 {
                        let _e2964 = spec_mask;
                        local_42 = (0.12f * _e2964);
                    } else {
                        local_42 = 0f;
                    }
                    let _e2968 = local_42;
                    local_43 = _e2968;
                }
                let _e2970 = local_43;
                local_44 = _e2970;
            }
            let _e2972 = local_44;
            w_spec_gain = _e2972;
            loop {
                let _e2976 = i_5;
                let _e2977 = dyn_count;
                if !((_e2976 < _e2977)) {
                    break;
                }
                {
                    let _e2983 = i_5;
                    let _e2986 = frame.dyn_light_pos[_e2983];
                    lpos = _e2986.xyz;
                    let _e2989 = i_5;
                    let _e2992 = frame.dyn_light_pos[_e2989];
                    radius = max(_e2992.w, 0.5f);
                    let _e2997 = lpos;
                    let _e2998 = v_position_1;
                    to_l = (_e2997 - _e2998);
                    let _e3001 = to_l;
                    let _e3002 = to_l;
                    d2_1 = dot(_e3001, _e3002);
                    let _e3005 = radius;
                    let _e3006 = radius;
                    r2_ = (_e3005 * _e3006);
                    let _e3009 = d2_1;
                    let _e3010 = r2_;
                    let _e3012 = d2_1;
                    if ((_e3009 >= _e3010) || (_e3012 < 0.0001f)) {
                        continue;
                    }
                    let _e3016 = d2_1;
                    dist_1 = sqrt(_e3016);
                    let _e3019 = to_l;
                    let _e3020 = dist_1;
                    L = vec3<f32>((_e3019 / vec3(_e3020)));
                    let _e3025 = n_12;
                    let _e3026 = L;
                    ndl_l = max(dot(_e3025, _e3026), 0f);
                    let _e3031 = ndl_l;
                    if (_e3031 <= 0.001f) {
                        continue;
                    }
                    let _e3034 = d2_1;
                    let _e3035 = r2_;
                    ratio = f32((_e3034 / _e3035));
                    let _e3040 = ratio;
                    let _e3041 = ratio;
                    win = clamp((1f - (_e3040 * _e3041)), 0f, 1f);
                    let _e3048 = win;
                    let _e3049 = win;
                    let _e3053 = d2_1;
                    att_1 = ((_e3048 * _e3049) / f32((1f + (0.28f * _e3053))));
                    let _e3059 = i_5;
                    let _e3062 = frame.dyn_light_col[_e3059];
                    let _e3064 = att_1;
                    lcol = (_e3062.xyz * _e3064);
                    let _e3067 = dyn_diff;
                    let _e3068 = lcol;
                    let _e3069 = ndl_l;
                    dyn_diff = (_e3067 + (_e3068 * _e3069));
                    let _e3073 = w_spec_gain;
                    if (!(kMobileFast) && (_e3073 > 0.005f)) {
                        {
                            let _e3077 = L;
                            let _e3078 = view;
                            let _e3079 = safe_half_vec(_e3077, _e3078);
                            H_l = _e3079;
                            let _e3081 = n_12;
                            let _e3082 = H_l;
                            nh_l = clamp(dot(_e3081, _e3082), 0f, 1f);
                            let _e3088 = i_5;
                            let _e3091 = frame.dyn_light_col[_e3088];
                            spec_s = max(_e3091.w, 0f);
                            let _e3096 = dyn_spec;
                            let _e3097 = lcol;
                            let _e3098 = nh_l;
                            let _e3099 = w_spec_pow;
                            let _e3100 = safe_spec_pow(_e3098, _e3099);
                            let _e3103 = w_spec_gain;
                            let _e3104 = ndl_l;
                            let _e3106 = spec_s;
                            dyn_spec = (_e3096 + ((_e3097 * f32(_e3100)) * ((_e3103 * _e3104) * _e3106)));
                        }
                    }
                }
                continuing {
                    let _e2980 = i_5;
                    i_5 = (_e2980 + 1i);
                }
            }
            let _e3110 = colour_4;
            let _e3111 = albedo_shaded;
            let _e3112 = dyn_diff;
            let _e3114 = dyn_spec;
            let _e3116 = ao;
            let _e3118 = draw;
            colour_4 = (_e3110 + ((((_e3111 * _e3112) + _e3114) * _e3116) * _e3118.up.w));
        }
    }
    let _e3123 = has_em;
    if _e3123 {
        {
            let _e3124 = v_emissive_thresh_1;
            let _e3125 = frame;
            lit_flag = step(_e3124, _e3125.sky_color.w);
            let _e3130 = lit_flag;
            let _e3131 = emissive_force;
            em_gain = max(_e3130, _e3131);
            let _e3134 = em_gain;
            if (_e3134 > 0.002f) {
                {
                    let _e3137 = v_uv0_1;
                    let _e3138 = draw;
                    em_uv = (_e3137 * _e3138.tint.xy);
                    let _e3143 = has_lm;
                    if _e3143 {
                        let _e3144 = em_uv;
                        let _e3145 = textureSample(layer_c_tex, layer_c_smp, _e3144);
                        local_45 = _e3145.xyz;
                    } else {
                        let _e3147 = em_uv;
                        let _e3148 = textureSample(light_map_tex, light_map_smp, _e3147);
                        local_45 = _e3148.xyz;
                    }
                    let _e3151 = local_45;
                    em = _e3151;
                    let _e3153 = colour_4;
                    let _e3154 = em;
                    let _e3155 = em_gain;
                    let _e3159 = draw;
                    colour_4 = (_e3153 + (((_e3154 * _e3155) * 1.6f) * _e3159.up.w));
                }
            }
        }
    }
    let _e3166 = frame;
    let _e3173 = has_lm;
    let _e3174 = has_em;
    if (((kWorldPassMode != 2i) && (_e3166.ground_color.w < -0.5f)) && (_e3173 || _e3174)) {
        {
            let _e3177 = draw;
            ip = unpack2x16float(bitcast<u32>(_e3177.params.w));
            let _e3183 = frame;
            amb = _e3183.ambient_color.xyz;
            let _e3187 = has_lm;
            if _e3187 {
                {
                    let _e3188 = flags;
                    if ((_e3188 & kFlagAoMap) != 0u) {
                        let _e3192 = v_uv2_1;
                        let _e3193 = textureSample(ao_map_tex, ao_map_smp, _e3192);
                        local_46 = _e3193.y;
                    } else {
                        local_46 = 1f;
                    }
                    let _e3197 = local_46;
                    ao_i = _e3197;
                    let _e3199 = t;
                    let _e3201 = ip;
                    let _e3204 = v_uv2_1;
                    let _e3205 = sample_light_map_clamp(_e3204);
                    let _e3207 = ao_i;
                    let _e3210 = amb;
                    colour_4 = ((_e3199.xyz * _e3201.x) * (_e3205.xyz + ((_e3207 + 0.05f) * _e3210)));
                    let _e3214 = has_em;
                    if _e3214 {
                        let _e3215 = colour_4;
                        let _e3216 = v_uv0_1;
                        let _e3217 = draw;
                        let _e3221 = textureSample(layer_c_tex, layer_c_smp, (_e3216 * _e3217.tint.xy));
                        let _e3223 = ip;
                        colour_4 = (_e3215 + (_e3221.xyz * _e3223.x));
                    }
                }
            } else {
                {
                    let _e3227 = t;
                    let _e3229 = ip;
                    let _e3232 = amb;
                    let _e3234 = v_uv0_1;
                    let _e3235 = draw;
                    let _e3239 = textureSample(light_map_tex, light_map_smp, (_e3234 * _e3235.tint.xy));
                    let _e3241 = ip;
                    colour_4 = (((_e3227.xyz * _e3229.x) * _e3232) + (_e3239.xyz * _e3241.x));
                }
            }
            let _e3245 = colour_4;
            let _e3246 = draw;
            colour_4 = (_e3245 * _e3246.up.w);
        }
    }
    let _e3250 = colour_4;
    let _e3251 = eye_dist;
    let _e3252 = view;
    let _e3254 = up_10;
    let _e3255 = sun_8;
    let _e3256 = apply_haze_dir(_e3250, _e3251, -(_e3252), _e3254, _e3255);
    colour_4 = _e3256;
    let _e3259 = colour_4;
    let _e3260 = out_rgb(_e3259);
    encoded = _e3260;
    let _e3262 = blend_1;
    if (_e3262 == kAlpha) {
        {
            let _e3264 = encoded;
            let _e3265 = alpha;
            let _e3266 = (_e3264 * _e3265);
            let _e3267 = alpha;
            out_color = vec4<f32>(_e3266.x, _e3266.y, _e3266.z, _e3267);
            return;
        }
    } else {
        let _e3272 = blend_1;
        if ((_e3272 == kOpaque) && kLinearOut) {
            {
                let _e3275 = encoded;
                let _e3276 = surf_gloss;
                out_color = vec4<f32>(_e3275.x, _e3275.y, _e3275.z, _e3276);
                return;
            }
        } else {
            {
                let _e3281 = encoded;
                let _e3282 = alpha;
                out_color = vec4<f32>(_e3281.x, _e3281.y, _e3281.z, _e3282);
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
