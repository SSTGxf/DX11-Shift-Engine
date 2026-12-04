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
    var fog_col: vec3<f32>;
    var sc_ang: f32;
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
            let _e298 = frame;
            fog_col = _e298.fog_color.xyz;
            let _e303 = sc_dist;
            if (!(kMobileFast) || (_e303 > 0.005f)) {
                {
                    let _e307 = view_dir_1;
                    let _e308 = sun_5;
                    let _e313 = frame;
                    sc_ang = pow(clamp(dot(_e307, _e308), 0f, 1f), max(_e313.fog_scatter.w, 1f));
                    let _e320 = fog_col;
                    let _e321 = frame;
                    let _e324 = sc_dist;
                    let _e325 = sc_ang;
                    fog_col = mix(_e320, _e321.fog_scatter.xyz, vec3((_e324 * _e325)));
                }
            }
            let _e329 = colour_1;
            let _e331 = fog_amt_1;
            let _e334 = fog_amt_1;
            let _e335 = fog_col;
            return ((_e329 * (1f - _e331)) + (_e334 * _e335));
        }
    }
    let _e339 = d_2;
    f_2 = (kFogMax * (1f - exp((-(max((_e339 - kFogNear), 0f)) / 1786f))));
    let _e354 = colour_1;
    let _e355 = view_dir_1;
    let _e356 = up_7;
    let _e357 = sun_5;
    let _e358 = haze_colour(_e355, _e356, _e357);
    let _e359 = f_2;
    return mix(_e354, _e358, vec3(_e359));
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
    let _e204 = s_2;
    uv_4 = ((_e204.xy * 0.5f) + vec2(0.5f));
    let _e212 = is_far_1;
    let _e214 = frame;
    if (!(_e212) && (_e214.shadow.w > 1.5f)) {
        {
            if kMobileFast {
                local_9 = 0.95f;
            } else {
                local_9 = 0.72f;
            }
            let _e223 = local_9;
            pcf_r = _e223;
            let _e225 = frame;
            let _e228 = pcf_r;
            t = (_e225.shadow.y * _e228);
            let _e231 = uv_4;
            let _e232 = t;
            let _e236 = t;
            uv0_ = clamp((_e231 + vec2<f32>(-(_e232), (-0.5f * _e236))), vec2(0.0005f), vec2(0.9995f));
            let _e246 = uv_4;
            let _e248 = t;
            let _e250 = t;
            uv1_ = clamp((_e246 + vec2<f32>((0.5f * _e248), -(_e250))), vec2(0.0005f), vec2(0.9995f));
            let _e260 = uv_4;
            let _e261 = t;
            let _e263 = t;
            uv2_ = clamp((_e260 + vec2<f32>(_e261, (0.5f * _e263))), vec2(0.0005f), vec2(0.9995f));
            let _e273 = uv_4;
            let _e276 = t;
            let _e278 = t;
            uv3_ = clamp((_e273 + vec2<f32>((-0.5f * _e276), _e278)), vec2(0.0005f), vec2(0.9995f));
            let _e287 = uv0_;
            let _e288 = layer_1;
            let _e289 = s_2;
            let _e293 = vec4<f32>(_e287.x, _e287.y, _e288, _e289.z);
            let _e298 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e293.xy, i32(_e293.z), _e293.w);
            acc = _e298;
            let _e300 = acc;
            let _e301 = uv1_;
            let _e302 = layer_1;
            let _e303 = s_2;
            let _e307 = vec4<f32>(_e301.x, _e301.y, _e302, _e303.z);
            let _e312 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e307.xy, i32(_e307.z), _e307.w);
            acc = (_e300 + _e312);
            let _e314 = acc;
            let _e315 = uv2_;
            let _e316 = layer_1;
            let _e317 = s_2;
            let _e321 = vec4<f32>(_e315.x, _e315.y, _e316, _e317.z);
            let _e326 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e321.xy, i32(_e321.z), _e321.w);
            acc = (_e314 + _e326);
            let _e328 = acc;
            let _e329 = uv3_;
            let _e330 = layer_1;
            let _e331 = s_2;
            let _e335 = vec4<f32>(_e329.x, _e329.y, _e330, _e331.z);
            let _e340 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e335.xy, i32(_e335.z), _e335.w);
            acc = (_e328 + _e340);
            let _e342 = acc;
            return (_e342 * 0.25f);
        }
    }
    let _e345 = uv_4;
    uvc = clamp(_e345, vec2(0.0005f), vec2(0.9995f));
    let _e352 = uvc;
    let _e353 = layer_1;
    let _e354 = s_2;
    let _e358 = vec4<f32>(_e352.x, _e352.y, _e353, _e354.z);
    let _e363 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e358.xy, i32(_e358.z), _e358.w);
    return _e363;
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
    let _e210 = pcss_mode_1;
    if ((!(kEnablePcss) || kMobileFast) || (_e210 < 0.5f)) {
        let _e214 = s_4;
        let _e215 = layer_3;
        let _e216 = is_far_3;
        let _e217 = sample_cascade_pcf(_e214, _e215, _e216);
        return _e217;
    }
    let _e218 = s_4;
    uv_5 = ((_e218.xy * 0.5f) + vec2(0.5f));
    let _e226 = frame;
    texel = _e226.shadow.y;
    let _e230 = frame;
    if (_e230.phase_b_params.z > 0.0001f) {
        let _e236 = dither_threshold();
        let _e237 = frame;
        local_10 = (6.2831855f * fract((_e236 + (_e237.phase_b_params.z * 0.618034f))));
    } else {
        local_10 = 0.7853982f;
    }
    let _e247 = local_10;
    ang = _e247;
    let _e249 = pcss_mode_1;
    if (_e249 > 1.5f) {
        local_11 = 6.5f;
    } else {
        local_11 = 5f;
    }
    let _e255 = local_11;
    let _e256 = cascade_scale_1;
    search_r = (_e255 * _e256);
    let _e259 = texel;
    let _e260 = search_r;
    search_uv = (_e259 * _e260);
    let _e267 = uv_5;
    uvc_1 = clamp(_e267, vec2(0.0005f), vec2(0.9995f));
    let _e274 = uvc_1;
    let _e275 = layer_3;
    let _e278 = vec3<f32>(_e274.x, _e274.y, _e275);
    let _e282 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, _e278.xy, i32(_e278.z));
    d_center = _e282.x;
    let _e285 = d_center;
    let _e286 = s_4;
    if (_e285 < (_e286.z - 0.0002f)) {
        {
            let _e291 = blocker_sum;
            let _e292 = d_center;
            blocker_sum = (_e291 + _e292);
            let _e294 = blockers;
            blockers = (_e294 + 1i);
        }
    }
    loop {
        let _e299 = i_2;
        if !((_e299 < 8i)) {
            break;
        }
        {
            let _e306 = i_2;
            r = sqrt(((f32(_e306) + 0.5f) * 0.125f));
            let _e314 = i_2;
            let _e318 = ang;
            th = ((f32(_e314) * 2.3999631f) + _e318);
            let _e321 = th;
            let _e323 = th;
            let _e326 = r;
            let _e327 = search_uv;
            o = (vec2<f32>(cos(_e321), sin(_e323)) * (_e326 * _e327));
            let _e331 = uv_5;
            let _e332 = o;
            suv = clamp((_e331 + _e332), vec2(0.0005f), vec2(0.9995f));
            let _e340 = suv;
            let _e341 = layer_3;
            let _e344 = vec3<f32>(_e340.x, _e340.y, _e341);
            let _e348 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, _e344.xy, i32(_e344.z));
            d_4 = _e348.x;
            let _e351 = d_4;
            let _e352 = s_4;
            if (_e351 < (_e352.z - 0.00025f)) {
                {
                    let _e357 = blocker_sum;
                    let _e358 = d_4;
                    blocker_sum = (_e357 + _e358);
                    let _e360 = blockers;
                    blockers = (_e360 + 1i);
                }
            }
        }
        continuing {
            let _e303 = i_2;
            i_2 = (_e303 + 1i);
        }
    }
    let _e363 = blockers;
    if (_e363 == 0i) {
        {
            let _e366 = uvc_1;
            let _e367 = layer_3;
            let _e368 = s_4;
            let _e372 = vec4<f32>(_e366.x, _e366.y, _e367, _e368.z);
            let _e377 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e372.xy, i32(_e372.z), _e372.w);
            return _e377;
        }
    }
    let _e378 = blocker_sum;
    let _e379 = blockers;
    avg_blocker = (_e378 / f32(_e379));
    let _e386 = frame.shadow_matrix[0];
    let _e391 = frame.shadow_matrix[1];
    let _e396 = frame.shadow_matrix[2];
    inv_depth_span = length(vec3<f32>(_e386.z, _e391.z, _e396.z));
    let _e401 = inv_depth_span;
    if (_e401 > 0.000001f) {
        let _e405 = inv_depth_span;
        local_12 = (1f / _e405);
    } else {
        local_12 = 720f;
    }
    let _e409 = local_12;
    depth_span_m = _e409;
    let _e411 = s_4;
    let _e413 = avg_blocker;
    let _e417 = depth_span_m;
    blocker_dist_m = (max((_e411.z - _e413), 0f) * _e417);
    let _e420 = pcss_mode_1;
    if (_e420 > 1.5f) {
        local_13 = 8.5f;
    } else {
        local_13 = 6f;
    }
    let _e426 = local_13;
    max_r = _e426;
    let _e428 = blocker_dist_m;
    let _e431 = cascade_scale_1;
    let _e434 = max_r;
    penumbra = clamp(((_e428 * 0.62f) * _e431), 0.85f, _e434);
    let _e437 = texel;
    let _e438 = penumbra;
    filter_uv = (_e437 * _e438);
    let _e441 = pcss_mode_1;
    if (_e441 > 1.5f) {
        local_14 = 16i;
    } else {
        local_14 = 12i;
    }
    let _e447 = local_14;
    taps = _e447;
    let _e450 = taps;
    inv_taps = (1f / f32(_e450));
    loop {
        let _e458 = i_3;
        let _e459 = taps;
        if !((_e458 < _e459)) {
            break;
        }
        {
            let _e465 = i_3;
            let _e469 = inv_taps;
            r_1 = sqrt(((f32(_e465) + 0.5f) * _e469));
            let _e473 = i_3;
            let _e477 = ang;
            th_1 = ((f32(_e473) * 2.3999631f) + _e477);
            let _e480 = th_1;
            let _e482 = th_1;
            let _e485 = r_1;
            let _e486 = filter_uv;
            o_1 = (vec2<f32>(cos(_e480), sin(_e482)) * (_e485 * _e486));
            let _e490 = uv_5;
            let _e491 = o_1;
            suv_1 = clamp((_e490 + _e491), vec2(0.0005f), vec2(0.9995f));
            let _e499 = lit;
            let _e500 = suv_1;
            let _e501 = layer_3;
            let _e502 = s_4;
            let _e506 = vec4<f32>(_e500.x, _e500.y, _e501, _e502.z);
            let _e511 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e506.xy, i32(_e506.z), _e506.w);
            lit = (_e499 + _e511);
        }
        continuing {
            let _e462 = i_3;
            i_3 = (_e462 + 1i);
        }
    }
    let _e513 = lit;
    let _e514 = inv_taps;
    return (_e513 * _e514);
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
    let _e220 = frame;
    if (_e220.shadow.x < 0.5f) {
        return false;
    }
    let _e226 = frame;
    three_c = (kThreeCascades && (_e226.shadow_mid_bias.y > 0.5f));
    let _e233 = n_1;
    nh = vec3<f32>(_e233);
    let _e236 = frame;
    let _e238 = p_7;
    let _e239 = nh;
    let _e240 = frame;
    let _e244 = (_e238 + (_e239 * _e240.shadow_bias.x));
    sn = (_e236.shadow_matrix * vec4<f32>(_e244.x, _e244.y, _e244.z, 1f));
    let _e252 = sn;
    let _e255 = sn;
    edge_n = max(abs(_e252.x), abs(_e255.y));
    let _e260 = edge_n;
    let _e263 = sn;
    let _e268 = sn;
    near_ok = (((_e260 < 1f) && (_e263.z > 0f)) && (_e268.z < 1f));
    let _e274 = three_c;
    if _e274 {
        {
            let _e275 = near_ok;
            if _e275 {
                {
                    let _e276 = sn;
                    (*out_sc) = _e276;
                    let _e277 = edge_n;
                    if (_e277 >= 0.8f) {
                        {
                            let _e280 = frame;
                            let _e282 = p_7;
                            let _e283 = nh;
                            let _e284 = frame;
                            let _e288 = (_e282 + (_e283 * _e284.shadow_mid_bias.x));
                            sm = (_e280.shadow_matrix_mid * vec4<f32>(_e288.x, _e288.y, _e288.z, 1f));
                            let _e296 = sm;
                            let _e299 = sm;
                            edge_m = max(abs(_e296.x), abs(_e299.y));
                            let _e304 = edge_m;
                            let _e307 = sm;
                            let _e312 = sm;
                            if (((_e304 < 1f) && (_e307.z > 0f)) && (_e312.z < 1f)) {
                                {
                                    let _e317 = sm;
                                    (*out_sc2_) = _e317;
                                    (*out_layer2_) = 1f;
                                    let _e321 = edge_n;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e321);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e324 = frame;
            let _e326 = p_7;
            let _e327 = nh;
            let _e328 = frame;
            let _e332 = (_e326 + (_e327 * _e328.shadow_mid_bias.x));
            sm_1 = (_e324.shadow_matrix_mid * vec4<f32>(_e332.x, _e332.y, _e332.z, 1f));
            let _e340 = sm_1;
            let _e343 = sm_1;
            edge_m_1 = max(abs(_e340.x), abs(_e343.y));
            let _e348 = edge_m_1;
            let _e351 = sm_1;
            let _e356 = sm_1;
            mid_ok = (((_e348 < 1f) && (_e351.z > 0f)) && (_e356.z < 1f));
            let _e362 = mid_ok;
            if _e362 {
                {
                    let _e363 = sm_1;
                    (*out_sc) = _e363;
                    (*out_layer) = 1f;
                    (*out_c_scale) = 0.35f;
                    let _e366 = edge_m_1;
                    if (_e366 >= 0.8f) {
                        {
                            let _e369 = frame;
                            let _e371 = p_7;
                            let _e372 = nh;
                            let _e373 = frame;
                            let _e377 = (_e371 + (_e372 * _e373.shadow_far_bias.x));
                            sf = (_e369.shadow_matrix_far * vec4<f32>(_e377.x, _e377.y, _e377.z, 1f));
                            let _e385 = sf;
                            let _e388 = sf;
                            edge_f = max(abs(_e385.x), abs(_e388.y));
                            let _e393 = edge_f;
                            let _e396 = sf;
                            let _e401 = sf;
                            if (((_e393 < 1f) && (_e396.z > 0f)) && (_e401.z < 1f)) {
                                {
                                    let _e406 = sf;
                                    (*out_sc2_) = _e406;
                                    (*out_layer2_) = 2f;
                                    let _e410 = edge_m_1;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e410);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e413 = frame;
            let _e415 = p_7;
            let _e416 = nh;
            let _e417 = frame;
            let _e421 = (_e415 + (_e416 * _e417.shadow_far_bias.x));
            sf_1 = (_e413.shadow_matrix_far * vec4<f32>(_e421.x, _e421.y, _e421.z, 1f));
            let _e429 = sf_1;
            let _e432 = sf_1;
            edge_f_1 = max(abs(_e429.x), abs(_e432.y));
            let _e437 = edge_f_1;
            let _e440 = sf_1;
            let _e445 = sf_1;
            if (((_e437 < 1f) && (_e440.z > 0f)) && (_e445.z < 1f)) {
                {
                    let _e450 = sf_1;
                    (*out_sc) = _e450;
                    (*out_layer) = 2f;
                    let _e454 = edge_f_1;
                    (*out_fade) = smoothstep(0.88f, 1f, _e454);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e459 = frame;
    if (_e459.shadow_far_bias.y > 0.5f) {
        {
            let _e464 = near_ok;
            if _e464 {
                {
                    let _e465 = sn;
                    (*out_sc) = _e465;
                    let _e466 = edge_n;
                    if (_e466 >= 0.78f) {
                        {
                            let _e469 = frame;
                            let _e471 = p_7;
                            let _e472 = nh;
                            let _e473 = frame;
                            let _e477 = (_e471 + (_e472 * _e473.shadow_far_bias.x));
                            sf_2 = (_e469.shadow_matrix_far * vec4<f32>(_e477.x, _e477.y, _e477.z, 1f));
                            let _e485 = sf_2;
                            let _e488 = sf_2;
                            edge_f_2 = max(abs(_e485.x), abs(_e488.y));
                            let _e493 = edge_f_2;
                            let _e496 = sf_2;
                            let _e501 = sf_2;
                            if (((_e493 < 1f) && (_e496.z > 0f)) && (_e501.z < 1f)) {
                                {
                                    let _e506 = sf_2;
                                    (*out_sc2_) = _e506;
                                    (*out_layer2_) = 1f;
                                    let _e510 = edge_n;
                                    (*out_blend) = smoothstep(0.78f, 0.98f, _e510);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e513 = frame;
            let _e515 = p_7;
            let _e516 = nh;
            let _e517 = frame;
            let _e521 = (_e515 + (_e516 * _e517.shadow_far_bias.x));
            sf_3 = (_e513.shadow_matrix_far * vec4<f32>(_e521.x, _e521.y, _e521.z, 1f));
            let _e529 = sf_3;
            let _e532 = sf_3;
            edge_f_3 = max(abs(_e529.x), abs(_e532.y));
            let _e537 = edge_f_3;
            let _e540 = sf_3;
            let _e545 = sf_3;
            if (((_e537 < 1f) && (_e540.z > 0f)) && (_e545.z < 1f)) {
                {
                    let _e550 = sf_3;
                    (*out_sc) = _e550;
                    (*out_layer) = 1f;
                    let _e554 = edge_f_3;
                    (*out_fade) = smoothstep(0.88f, 1f, _e554);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e559 = near_ok;
    if !(_e559) {
        return false;
    }
    let _e562 = sn;
    (*out_sc) = _e562;
    let _e565 = edge_n;
    (*out_fade) = smoothstep(0.8f, 1f, _e565);
    return true;
}

fn sun_shadow(p_8: vec3<f32>, n_2: vec3<f32>, allow_pcss: bool, fast_1tap: bool) -> f32 {
    var p_9: vec3<f32>;
    var n_3: vec3<f32>;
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
    var lit_1: f32;

    p_9 = p_8;
    n_3 = n_2;
    allow_pcss_1 = allow_pcss;
    fast_1tap_1 = fast_1tap;
    let _e214 = p_9;
    let _e215 = n_3;
    let _e232 = select_sun_cascade(_e214, _e215, (&sc_1), (&layer_4), (&c_scale), (&fade_out), (&use_pcss), (&sc2_), (&layer2_), (&blend));
    if !(_e232) {
        return 1f;
    }
    let _e235 = allow_pcss_1;
    let _e236 = use_pcss;
    if (_e235 && _e236) {
        let _e238 = frame;
        local_16 = _e238.shadow_mid_bias.z;
    } else {
        local_16 = 0f;
    }
    let _e243 = local_16;
    pcss_mode_2 = _e243;
    let _e245 = sc_1;
    let _e246 = layer_4;
    let _e247 = pcss_mode_2;
    let _e248 = c_scale;
    let _e249 = fast_1tap_1;
    let _e250 = use_pcss;
    let _e253 = sample_cascade_pcss(_e245, _e246, _e247, _e248, (_e249 || !(_e250)));
    lit_1 = _e253;
    let _e255 = fast_1tap_1;
    let _e257 = blend;
    if (!(_e255) && (_e257 > 0.001f)) {
        {
            let _e261 = lit_1;
            let _e262 = sc2_;
            let _e263 = layer2_;
            let _e265 = sample_cascade_pcf(_e262, _e263, true);
            let _e266 = blend;
            lit_1 = mix(_e261, _e265, _e266);
        }
    }
    let _e268 = lit_1;
    let _e270 = fade_out;
    return clamp(mix(_e268, 1f, _e270), 0f, 1f);
}

fn sun_shadow_pcf(p_10: vec3<f32>, n_4: vec3<f32>) -> f32 {
    var p_11: vec3<f32>;
    var n_5: vec3<f32>;
    var sc_2: vec4<f32>;
    var sc2_1: vec4<f32>;
    var layer_5: f32;
    var layer2_1: f32;
    var c_scale_1: f32;
    var fade_out_1: f32;
    var blend_1: f32;
    var use_pcss_1: bool;
    var lit_2: f32;

    p_11 = p_10;
    n_5 = n_4;
    let _e210 = p_11;
    let _e211 = n_5;
    let _e228 = select_sun_cascade(_e210, _e211, (&sc_2), (&layer_5), (&c_scale_1), (&fade_out_1), (&use_pcss_1), (&sc2_1), (&layer2_1), (&blend_1));
    if !(_e228) {
        return 1f;
    }
    let _e231 = sc_2;
    let _e232 = layer_5;
    let _e233 = use_pcss_1;
    let _e235 = sample_cascade_pcf(_e231, _e232, !(_e233));
    lit_2 = _e235;
    let _e237 = blend_1;
    if (_e237 > 0.001f) {
        {
            let _e240 = lit_2;
            let _e241 = sc2_1;
            let _e242 = layer2_1;
            let _e244 = sample_cascade_pcf(_e241, _e242, true);
            let _e245 = blend_1;
            lit_2 = mix(_e240, _e244, _e245);
        }
    }
    let _e247 = lit_2;
    let _e249 = fade_out_1;
    return clamp(mix(_e247, 1f, _e249), 0f, 1f);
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
    var local_17: vec3<f32>;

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
        local_17 = vec3<f32>((_e301 * inverseSqrt(_e302)));
    } else {
        let _e306 = n_7;
        local_17 = _e306;
    }
    let _e308 = local_17;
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
    var door: f32;
    var swap: f32;
    var local_22: bool;
    var s_6: f32;
    var e_4: f32;
    var local_23: bool;
    var early_cutout_t: vec4<f32> = vec4(1f);
    var early_a2c_alpha: f32 = 1f;
    var have_early_cutout: bool = false;
    var a_fw_e: f32;
    var local_24: f32;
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
    var local_25: f32;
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
    var local_26: vec3<f32>;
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
    var local_27: vec3<f32>;
    var local_28: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_29: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_30: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_31: f32;
    var shadow_scale: f32;
    var t_sec: f32;
    var wp: vec2<f32>;
    var t_x: vec3<f32>;
    var t_z: vec3<f32>;
    var t_proj: vec3<f32>;
    var local_32: vec3<f32>;
    var t_hat: vec3<f32>;
    var b_hat: vec3<f32>;
    var has_authored_flow_uv: bool;
    var nw: vec3<f32>;
    var wuv_a: vec2<f32>;
    var wuv_b: vec2<f32>;
    var na: vec2<f32>;
    var local_33: vec2<f32>;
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
    var local_34: vec3<f32>;
    var refl: vec3<f32>;
    var amb_w: vec3<f32>;
    var e_lit: vec3<f32>;
    var c_body: vec3<f32>;
    var c_base: vec3<f32>;
    var sun_above: f32;
    var h_w: vec3<f32>;
    var nh_2: f32;
    var local_35: f32;
    var shade_w: f32;
    var spec_col: vec3<f32>;
    var w_col: vec3<f32>;
    var local_36: i32;
    var hl_cap_w: i32;
    var hl_count_w: i32;
    var hl_night_w: f32;
    var local_37: f32;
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
    var local_38: f32;
    var base_opac: f32;
    var wa: f32;
    var local_39: vec4<f32>;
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
    var local_40: vec4<f32>;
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
    var local_41: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var vc: vec3<f32>;
    var local_42: vec3<f32>;
    var vc_1: vec3<f32>;
    var local_43: vec3<f32>;
    var add_col: vec4<f32>;
    var t_sec_1: f32;
    var base_uv: vec2<f32>;
    var f1_: vec4<f32>;
    var f2_: vec4<f32>;
    var op: vec4<f32>;
    var local_44: f32;
    var sun_above_a: f32;
    var foam_lit: vec3<f32>;
    var add_lin: vec3<f32>;
    var a_fw: f32;
    var local_45: f32;
    var n_14: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var explicit_norm_b: bool;
    var sp_avg: vec4<f32>;
    var local_46: f32;
    var local_47: f32;
    var local_48: f32;
    var nm_near: f32;
    var local_49: f32;
    var local_50: f32;
    var local_51: f32;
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
    var local_52: vec3<f32>;
    var n_h0_: vec3<f32>;
    var n_h1_: vec3<f32>;
    var n_m: vec3<f32>;
    var n_l2_: f32;
    var local_53: vec3<f32>;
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
    var local_54: vec3<f32>;
    var s_val: f32;
    var local_55: f32;
    var shade: f32;
    var local_56: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_57: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_58: f32;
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
    var local_59: f32;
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
    var local_60: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_61: f32;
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
    var local_62: vec3<f32>;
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
    var local_63: f32;
    var aa_gloss_cap: f32;
    var eff_gloss: f32;
    var local_64: f32;
    var fres_r: f32;
    var nh_r: f32;
    var road_sun_vis: f32;
    var spec_r: f32;
    var local_65: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_66: i32;
    var local_67: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_68: f32;
    var hl_max_dist: f32;
    var local_69: f32;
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
    var local_70: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_71: f32;
    var w_spec_pow: f32;
    var local_72: f32;
    var local_73: f32;
    var local_74: f32;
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
    var local_75: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_76: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_77: f32;
    var mask_val: f32;
    var local_78: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var local_79: f32;
    var encoded_2: vec3<f32>;

    let _e198 = draw;
    blend_2 = u32((_e198.params.x + 0.5f));
    let _e205 = draw;
    flags = u32(round(_e205.params.y));
    let _e212 = flags;
    need_quad_uv_deriv = (!(kMobileFast) || ((_e212 & 561152u) != 0u));
    let _e224 = flags;
    let _e229 = v_normal_1;
    let _e230 = v_normal_1;
    need_quad_pos_deriv = ((!(kMobileFast) || ((_e224 & kFlagNormalMap) != 0u)) || (dot(_e229, _e230) <= 0.00000001f));
    let _e236 = need_quad_pos_deriv;
    if _e236 {
        let _e237 = v_position_1;
        let _e238 = dpdx(_e237);
        local_18 = _e238;
    } else {
        local_18 = vec3(0f);
    }
    let _e242 = local_18;
    dp1_quad = _e242;
    let _e244 = need_quad_pos_deriv;
    if _e244 {
        let _e245 = v_position_1;
        let _e246 = dpdy(_e245);
        local_19 = _e246;
    } else {
        local_19 = vec3(0f);
    }
    let _e250 = local_19;
    dp2_quad = _e250;
    let _e252 = need_quad_uv_deriv;
    if _e252 {
        let _e253 = v_uv0_1;
        let _e254 = dpdx(_e253);
        local_20 = _e254;
    } else {
        local_20 = vec2(0f);
    }
    let _e258 = local_20;
    uv0_dx_quad = _e258;
    let _e260 = need_quad_uv_deriv;
    if _e260 {
        let _e261 = v_uv0_1;
        let _e262 = dpdy(_e261);
        local_21 = _e262;
    } else {
        local_21 = vec2(0f);
    }
    let _e266 = local_21;
    uv0_dy_quad = _e266;
    let _e270 = flags;
    if ((kWorldPassMode != 2i) && ((_e270 & kFlagSky) != 0u)) {
        {
            let _e275 = v_position_1;
            let _e277 = draw;
            let _e281 = draw;
            let _e285 = sky_colour(normalize(_e275), normalize(_e277.up.xyz), normalize(_e281.sun.xyz));
            let _e286 = sky_grade(_e285);
            let _e287 = out_rgb(_e286);
            out_color = vec4<f32>(_e287.x, _e287.y, _e287.z, 1f);
            return;
        }
    } else {
        {
            let _e293 = dither_threshold();
            door = _e293;
            let _e295 = draw;
            swap = _e295.sun.w;
            let _e299 = swap;
            if (_e299 < 1.5f) {
                let _e302 = door;
                let _e303 = swap;
                local_22 = (_e302 >= _e303);
            } else {
                let _e305 = swap;
                let _e308 = door;
                let _e309 = swap;
                local_22 = ((_e305 > 2.5f) && (_e308 < (_e309 - 3f)));
            }
            let _e315 = local_22;
            if _e315 {
                discard;
            }
            let _e316 = flags;
            let _e320 = frame;
            if (((_e316 & kFlagBillboard) != 0u) && (_e320.world_fade.y > 0f)) {
                {
                    let _e326 = door;
                    let _e327 = v_fade_1;
                    let _e330 = door;
                    let _e331 = v_fade_1;
                    if ((_e326 >= _e327.x) || (_e330 < _e331.y)) {
                        discard;
                    }
                }
            } else {
                let _e335 = flags;
                let _e344 = frame;
                if (((_e335 & 896u) != 0u) && (_e344.world_fade.y > 0f)) {
                    {
                        let _e350 = v_fade_1;
                        s_6 = _e350.x;
                        let _e353 = v_fade_1;
                        e_4 = _e353.y;
                        let _e356 = flags;
                        if ((_e356 & kFlagLodNear) != 0u) {
                            let _e360 = door;
                            let _e361 = s_6;
                            local_23 = (_e360 < _e361);
                        } else {
                            let _e363 = door;
                            let _e364 = e_4;
                            let _e366 = flags;
                            let _e370 = door;
                            let _e371 = s_6;
                            local_23 = ((_e363 < _e364) || (((_e366 & kFlagLodFar) != 0u) && (_e370 >= _e371)));
                        }
                        let _e376 = local_23;
                        if _e376 {
                            discard;
                        }
                    }
                }
            }
            let _e386 = flags;
            let _e391 = blend_2;
            if (((kWorldPassMode == 2i) && ((_e386 & kFlagTextured) != 0u)) && (_e391 == kCoverage)) {
                {
                    let _e394 = v_uv0_1;
                    let _e395 = draw;
                    let _e399 = textureSample(albedo_tex, albedo_smp, (_e394 * _e395.tint.xy));
                    early_cutout_t = _e399;
                    let _e400 = early_cutout_t;
                    let _e402 = fwidth(_e400.w);
                    a_fw_e = clamp(max(_e402, 0.0001f), 0.015f, 0.16f);
                    let _e409 = early_cutout_t;
                    if (_e409.w >= 0.85f) {
                        local_24 = 1f;
                    } else {
                        let _e414 = early_cutout_t;
                        let _e418 = a_fw_e;
                        local_24 = clamp((((_e414.w - 0.42f) / _e418) + 0.5f), 0f, 1f);
                    }
                    let _e426 = local_24;
                    early_a2c_alpha = _e426;
                    let _e427 = flags;
                    let _e431 = early_cutout_t;
                    let _e436 = early_a2c_alpha;
                    if ((((_e427 & kFlagAlphaTest) != 0u) && (_e431.w < 0.42f)) || (_e436 <= 0.004f)) {
                        discard;
                    }
                    have_early_cutout = true;
                }
            }
            let _e443 = flags;
            if ((kWorldPassMode != 2i) && ((_e443 & kFlagUnlitVertexColor) != 0u)) {
                {
                    let _e448 = flags;
                    if ((_e448 & kFlagTextured) != 0u) {
                        {
                            let _e452 = draw;
                            up_led = normalize(_e452.up.xyz);
                            let _e457 = draw;
                            sun_led = normalize(_e457.sun.xyz);
                            let _e462 = frame;
                            t_led = max(_e462.env_basis_x.w, 0f);
                            let _e468 = draw;
                            mask_rep = clamp(_e468.tint.z, 4f, 128f);
                            let _e475 = v_uv0_1;
                            anim_uv = _e475;
                            let _e479 = draw;
                            if (_e479.tint.w < 1.5f) {
                                {
                                    let _e488 = t_led;
                                    if (_e488 < 1.5f) {
                                        {
                                            row_idx = 0i;
                                            let _e494 = t_led;
                                            beat = (1f + (0.3f * exp((-(fract((_e494 / 1.5f))) * 4f))));
                                        }
                                    } else {
                                        let _e504 = t_led;
                                        if (_e504 < 3f) {
                                            {
                                                row_idx = 1i;
                                                let _e510 = t_led;
                                                beat = (1f + (0.3f * exp((-(fract(((_e510 - 1.5f) / 1.5f))) * 4f))));
                                            }
                                        } else {
                                            let _e522 = t_led;
                                            if (_e522 < 4f) {
                                                {
                                                    row_idx = 2i;
                                                    let _e528 = t_led;
                                                    beat = (1.05f + (0.38f * exp((-(fract(_e528)) * 4.5f))));
                                                }
                                            } else {
                                                let _e536 = t_led;
                                                if (_e536 < 5f) {
                                                    {
                                                        row_idx = 3i;
                                                        let _e542 = t_led;
                                                        beat = (1.1f + (0.42f * exp((-(fract(_e542)) * 4.5f))));
                                                    }
                                                } else {
                                                    let _e550 = t_led;
                                                    if (_e550 < 6f) {
                                                        {
                                                            row_idx = 4i;
                                                            let _e556 = t_led;
                                                            beat = (1.15f + (0.48f * exp((-(fract(_e556)) * 4.5f))));
                                                        }
                                                    } else {
                                                        let _e564 = t_led;
                                                        if (_e564 < 10.5f) {
                                                            {
                                                                let _e568 = t_led;
                                                                row_idx = (5i + i32(floor((fract((_e568 * 2.5f)) * 2f))));
                                                                let _e579 = t_led;
                                                                beat = (1.25f + (0.3f * sin((_e579 * 15.707963f))));
                                                            }
                                                        } else {
                                                            {
                                                                row_idx = 7i;
                                                                let _e588 = t_led;
                                                                beat = (0.95f + (0.08f * sin((_e588 * 2.2f))));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e594 = v_uv0_1;
                                    let _e596 = v_uv0_1;
                                    let _e598 = row_idx;
                                    anim_uv = vec2<f32>(_e594.x, fract((_e596.y + (f32(_e598) * 0.125f))));
                                    let _e606 = beat;
                                    emissive_boost = (1.55f * _e606);
                                }
                            } else {
                                {
                                    let _e608 = t_led;
                                    let _e611 = floor((_e608 * 0.75f));
                                    frame_idx = i32((_e611 - (floor((_e611 / 16f)) * 16f)));
                                    let _e619 = frame_idx;
                                    col_i = (_e619 % 8i);
                                    let _e623 = frame_idx;
                                    row_i = (_e623 / 8i);
                                    let _e627 = v_uv0_1;
                                    let _e629 = col_i;
                                    let _e635 = v_uv0_1;
                                    let _e637 = row_i;
                                    anim_uv = vec2<f32>(fract((_e627.x + (f32(_e629) * 0.125f))), fract((_e635.y + (f32(_e637) * 0.5f))));
                                    emissive_boost = 1.3f;
                                }
                            }
                            let _e645 = anim_uv;
                            let _e646 = textureSample(albedo_tex, albedo_smp, _e645);
                            led_rgb = _e646.xyz;
                            let _e649 = flags;
                            if ((_e649 & kFlagVertexBlend) != 0u) {
                                {
                                    let _e653 = v_uv0_1;
                                    let _e654 = mask_rep;
                                    let _e656 = textureSample(layer_b_tex, layer_b_smp, (_e653 * _e654));
                                    mask_rgb = _e656.xyz;
                                    let _e659 = mask_rgb;
                                    mask_luma = clamp(dot(_e659, vec3(0.3333f)), 0f, 1f);
                                    let _e667 = led_rgb;
                                    let _e670 = mask_luma;
                                    led_rgb = (_e667 * mix(0.62f, 1.18f, _e670));
                                }
                            }
                            let _e673 = led_rgb;
                            let _e674 = emissive_boost;
                            let _e676 = draw;
                            led_col = ((_e673 * _e674) * _e676.up.w);
                            let _e681 = led_col;
                            let _e682 = v_position_1;
                            let _e683 = up_led;
                            let _e684 = sun_led;
                            let _e685 = apply_haze(_e681, _e682, _e683, _e684);
                            led_col = _e685;
                            let _e686 = led_col;
                            let _e687 = out_rgb(_e686);
                            if kLinearOut {
                                local_25 = 0f;
                            } else {
                                local_25 = 1f;
                            }
                            let _e691 = local_25;
                            out_color = vec4<f32>(_e687.x, _e687.y, _e687.z, _e691);
                            return;
                        }
                    } else {
                        let _e696 = draw;
                        if (_e696.params.w > 1.5f) {
                            {
                                let _e701 = v_colour_1;
                                t_lo = clamp(((_e701.x - 0.17255f) / 0.58039f), 0f, 1f);
                                let _e715 = t_lo;
                                g_expected = (0.57647f + (0.06667f * _e715));
                                let _e719 = g_expected;
                                let _e720 = v_colour_1;
                                t_hi = clamp(((_e719 - _e720.y) / 0.4902f), 0f, 1f);
                                let _e732 = t_lo;
                                let _e733 = t_hi;
                                u_heat = (0.5f * (_e732 + _e733));
                                let _e757 = srgb_green;
                                let _e758 = srgb_yellow;
                                let _e761 = u_heat;
                                srgb_col = mix(_e757, _e758, vec3(smoothstep(0f, 0.48f, _e761)));
                                let _e766 = srgb_col;
                                let _e767 = srgb_orange;
                                let _e770 = u_heat;
                                srgb_col = mix(_e766, _e767, vec3(smoothstep(0.46f, 0.76f, _e770)));
                                let _e774 = srgb_col;
                                let _e775 = srgb_red;
                                let _e778 = u_heat;
                                srgb_col = mix(_e774, _e775, vec3(smoothstep(0.72f, 1f, _e778)));
                                let _e786 = v_uv0_1;
                                au = abs(_e786.x);
                                let _e790 = v_uv0_1;
                                let _e792 = au;
                                let _e793 = kChevronSweep;
                                chev_s = (_e790.y + (_e792 * _e793));
                                let _e797 = chev_s;
                                let _e798 = kChevronPitch;
                                cell_u = (_e797 / _e798);
                                let _e801 = cell_u;
                                phase = f32(fract(_e801));
                                let _e805 = cell_u;
                                let _e806 = fwidth(_e805);
                                aa_s = max(_e806, 0.012f);
                                let _e810 = v_uv0_1;
                                let _e812 = fwidth(_e810.x);
                                aa_u = f32(max(_e812, 0.014f));
                                let _e819 = aa_u;
                                let _e822 = aa_u;
                                let _e824 = au;
                                lat_ribbon = (1f - smoothstep((0.6f - _e819), (0.96f + _e822), _e824));
                                let _e831 = au;
                                spine_soft = (1f - smoothstep(0f, 0.72f, _e831));
                                let _e836 = aa_u;
                                let _e839 = au;
                                let _e844 = aa_u;
                                let _e846 = au;
                                edge_frame = (smoothstep((0.76f - _e836), 0.88f, _e839) * (1f - smoothstep(0.9f, (0.98f + _e844), _e846)));
                                let _e851 = au;
                                wing_taper = (_e851 * 0.055f);
                                let _e856 = wing_taper;
                                let _e858 = aa_s;
                                let _e863 = wing_taper;
                                let _e865 = aa_s;
                                let _e869 = phase;
                                back_edge = smoothstep(((0.46f + _e856) - (_e858 * 0.85f)), ((0.51f + _e863) + (_e865 * 0.85f)), _e869);
                                let _e874 = aa_s;
                                let _e879 = aa_s;
                                let _e883 = phase;
                                front_edge = (1f - smoothstep((0.84f - (_e874 * 0.85f)), (0.89f + (_e879 * 0.85f)), _e883));
                                let _e887 = back_edge;
                                let _e888 = front_edge;
                                chev_raw = (_e887 * _e888);
                                let _e893 = aa_s;
                                far_filter = smoothstep(0.18f, 0.48f, _e893);
                                let _e896 = chev_raw;
                                let _e898 = far_filter;
                                chev_mask = mix(_e896, 0.38f, _e898);
                                let _e903 = aa_u;
                                let _e906 = aa_u;
                                let _e908 = au;
                                chev_lat = (1f - smoothstep((0.74f - _e903), (0.94f + _e906), _e908));
                                let _e912 = chev_mask;
                                let _e913 = chev_lat;
                                chev = (_e912 * _e913);
                                let _e918 = phase;
                                let _e920 = front_edge;
                                let _e923 = far_filter;
                                let _e926 = chev_lat;
                                lead_rim = (((smoothstep(0.68f, 0.85f, _e918) * _e920) * (1f - _e923)) * _e926);
                                let _e929 = lead_rim;
                                let _e932 = chev;
                                let _e936 = spine_soft;
                                highlight = clamp((((_e929 * 0.42f) + (_e932 * 0.18f)) + (_e936 * 0.1f)), 0f, 0.55f);
                                let _e944 = srgb_col;
                                let _e945 = srgb_col;
                                let _e954 = highlight;
                                srgb_lit = mix(_e944, min((_e945 + vec3<f32>(0.18f, 0.18f, 0.16f)), vec3(1f)), vec3(_e954));
                                let _e958 = srgb_lit;
                                let _e961 = edge_frame;
                                srgb_lit = (_e958 * (1f - (0.35f * _e961)));
                                let _e965 = srgb_lit;
                                lin_col = pow(max(_e965, vec3(0f)), vec3(2.2f));
                                let _e973 = frame;
                                night_k = clamp(_e973.sky_color.w, 0f, 1f);
                                let _e982 = night_k;
                                tod_gain = mix(2.15f, 0.92f, _e982);
                                let _e989 = u_heat;
                                brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e989));
                                let _e993 = lat_ribbon;
                                let _e996 = spine_soft;
                                let _e1000 = edge_frame;
                                ribbon_a = ((_e993 * (0.34f + (0.12f * _e996))) + (_e1000 * 0.22f));
                                let _e1005 = chev;
                                chev_a = (_e1005 * 0.56f);
                                let _e1009 = ribbon_a;
                                let _e1010 = chev_a;
                                let _e1012 = brake_presence;
                                shape_a = clamp(((_e1009 + _e1010) * _e1012), 0f, 0.9f);
                                let _e1018 = shape_a;
                                let _e1019 = v_colour_1;
                                a_3 = (_e1018 * _e1019.w);
                                let _e1023 = a_3;
                                if (_e1023 > 0.004f) {
                                    let _e1026 = lin_col;
                                    let _e1027 = draw;
                                    let _e1031 = tod_gain;
                                    let _e1033 = out_rgb(((_e1026 * _e1027.up.w) * _e1031));
                                    local_26 = _e1033;
                                } else {
                                    local_26 = vec3(0f);
                                }
                                let _e1037 = local_26;
                                encoded = _e1037;
                                let _e1039 = encoded;
                                let _e1040 = a_3;
                                let _e1041 = (_e1039 * _e1040);
                                let _e1042 = a_3;
                                out_color = vec4<f32>(_e1041.x, _e1041.y, _e1041.z, _e1042);
                                return;
                            }
                        } else {
                            {
                                let _e1047 = v_colour_1;
                                c_11 = pow(_e1047.xyz, vec3(2.2f));
                                let _e1053 = c_11;
                                let _e1054 = draw;
                                let _e1058 = out_rgb((_e1053 * _e1054.up.w));
                                encoded_1 = _e1058;
                                let _e1060 = v_colour_1;
                                a_4 = _e1060.w;
                                let _e1063 = encoded_1;
                                let _e1064 = a_4;
                                let _e1065 = (_e1063 * _e1064);
                                let _e1066 = a_4;
                                out_color = vec4<f32>(_e1065.x, _e1065.y, _e1065.z, _e1066);
                                return;
                            }
                        }
                    }
                }
            } else {
                {
                    let _e1071 = draw;
                    up_10 = normalize(_e1071.up.xyz);
                    let _e1076 = draw;
                    sun_8 = normalize(_e1076.sun.xyz);
                    let _e1081 = frame;
                    let _e1084 = v_position_1;
                    to_eye = (_e1081.eye.xyz - _e1084);
                    let _e1087 = to_eye;
                    eye_dist = length(_e1087);
                    let _e1090 = to_eye;
                    let _e1091 = eye_dist;
                    view = vec3<f32>((_e1090 / vec3(max(_e1091, 0.0001f))));
                    let _e1099 = v_normal_1;
                    let _e1100 = v_normal_1;
                    if (dot(_e1099, _e1100) > 0.00000001f) {
                        {
                            let _e1104 = v_normal_1;
                            n_geom = normalize(_e1104);
                        }
                    } else {
                        {
                            let _e1106 = dp1_quad;
                            let _e1107 = dp2_quad;
                            fn_ = cross(_e1106, _e1107);
                            let _e1110 = fn_;
                            let _e1111 = fn_;
                            if (dot(_e1110, _e1111) > 0.0000000001f) {
                                let _e1115 = fn_;
                                local_27 = vec3<f32>(normalize(_e1115));
                            } else {
                                let _e1118 = up_10;
                                local_27 = _e1118;
                            }
                            let _e1120 = local_27;
                            n_geom = _e1120;
                        }
                    }
                    let _e1121 = blend_2;
                    let _e1123 = flags;
                    let _e1128 = flags;
                    let _e1133 = n_geom;
                    let _e1134 = view;
                    if ((((_e1121 == kCoverage) || ((_e1123 & kFlagAnimFlag) != 0u)) && ((_e1128 & kFlagBillboard) == 0u)) && (dot(_e1133, _e1134) < 0f)) {
                        {
                            let _e1139 = n_geom;
                            n_geom = -(_e1139);
                        }
                    }
                    let _e1141 = frame;
                    if (_e1141.sun_color.w >= 0f) {
                        let _e1146 = frame;
                        local_28 = _e1146.sun_color.xyz;
                    } else {
                        local_28 = kSunColour;
                    }
                    let _e1150 = local_28;
                    sun_col = _e1150;
                    let _e1152 = frame;
                    if (_e1152.sun_color.w >= 0f) {
                        let _e1157 = frame;
                        local_29 = _e1157.sky_color.xyz;
                    } else {
                        local_29 = kSkyColour;
                    }
                    let _e1161 = local_29;
                    sky_col = _e1161;
                    let _e1163 = frame;
                    if (_e1163.sun_color.w >= 0f) {
                        let _e1168 = frame;
                        local_30 = _e1168.ground_color.xyz;
                    } else {
                        local_30 = kGroundColour;
                    }
                    let _e1172 = local_30;
                    gnd_col = _e1172;
                    let _e1174 = frame;
                    if (_e1174.sun_color.w >= 0f) {
                        let _e1179 = frame;
                        local_31 = clamp(_e1179.sun_color.w, 0f, 1f);
                    } else {
                        let _e1185 = frame;
                        local_31 = clamp(_e1185.shadow.z, 0f, 1f);
                    }
                    let _e1192 = local_31;
                    shadow_scale = _e1192;
                    let _e1196 = flags;
                    if ((kWorldPassMode == 3i) && ((_e1196 & kFlagWater) != 0u)) {
                        {
                            let _e1201 = frame;
                            t_sec = _e1201.env_basis_x.w;
                            let _e1205 = v_uv2_1;
                            wp = _e1205;
                            let _e1207 = frame;
                            t_x = normalize(_e1207.env_basis_x.xyz);
                            let _e1212 = frame;
                            t_z = normalize(_e1212.env_basis_z.xyz);
                            let _e1217 = t_x;
                            let _e1218 = n_geom;
                            let _e1219 = t_x;
                            let _e1220 = n_geom;
                            t_proj = (_e1217 - (_e1218 * dot(_e1219, _e1220)));
                            let _e1225 = t_proj;
                            let _e1226 = t_proj;
                            if (dot(_e1225, _e1226) > 0.0001f) {
                                let _e1230 = t_proj;
                                local_32 = normalize(_e1230);
                            } else {
                                let _e1232 = t_z;
                                local_32 = _e1232;
                            }
                            let _e1234 = local_32;
                            t_hat = _e1234;
                            let _e1236 = n_geom;
                            let _e1237 = t_hat;
                            b_hat = normalize(cross(_e1236, _e1237));
                            let _e1241 = uv0_dx_quad;
                            let _e1243 = uv0_dy_quad;
                            has_authored_flow_uv = ((length(_e1241) + length(_e1243)) > 0.00001f);
                            let _e1249 = n_geom;
                            nw = _e1249;
                            let _e1251 = flags;
                            if ((_e1251 & kFlagNormalMap) != 0u) {
                                {
                                    let _e1257 = has_authored_flow_uv;
                                    if _e1257 {
                                        {
                                            let _e1258 = v_uv0_1;
                                            let _e1261 = t_sec;
                                            wuv_a = ((_e1258 * 50f) + (_e1261 * vec2<f32>(0.1f, 0.01f)));
                                            let _e1267 = v_uv0_1;
                                            let _e1270 = t_sec;
                                            wuv_b = ((_e1267 * 30f) + (_e1270 * vec2<f32>(0.1f, 0.015f)));
                                        }
                                    } else {
                                        {
                                            let _e1276 = wp;
                                            let _e1279 = t_sec;
                                            wuv_a = ((_e1276 * 0.145f) + (_e1279 * vec2<f32>(0.1f, 0.01f)));
                                            let _e1285 = wp;
                                            let _e1288 = t_sec;
                                            wuv_b = ((_e1285 * 0.09f) + (_e1288 * vec2<f32>(0.1f, 0.015f)));
                                        }
                                    }
                                    let _e1294 = wuv_a;
                                    let _e1295 = textureSample(normal_map_tex, normal_map_smp, _e1294);
                                    na = _e1295.xy;
                                    let _e1298 = flags;
                                    if ((_e1298 & kFlagWaterNormalB) != 0u) {
                                        let _e1302 = wuv_b;
                                        let _e1303 = textureSample(layer_b_tex, layer_b_smp, _e1302);
                                        local_33 = _e1303.xy;
                                    } else {
                                        let _e1305 = wuv_b;
                                        let _e1306 = textureSample(normal_map_tex, normal_map_smp, _e1305);
                                        local_33 = _e1306.xy;
                                    }
                                    let _e1309 = local_33;
                                    nb = _e1309;
                                    let _e1311 = nb;
                                    let _e1312 = na;
                                    let _e1313 = water_overlay(_e1311, _e1312);
                                    nm = _e1313;
                                    let _e1316 = nm;
                                    t_xy = ((2f * _e1316) - vec2(1f));
                                    let _e1323 = t_xy;
                                    let _e1324 = t_xy;
                                    t_zn = sqrt(max((1f - dot(_e1323, _e1324)), 0f));
                                    let _e1331 = t_hat;
                                    let _e1333 = t_xy;
                                    let _e1336 = b_hat;
                                    let _e1337 = t_xy;
                                    let _e1341 = n_geom;
                                    let _e1342 = t_zn;
                                    n_ts = normalize((((-(_e1331) * _e1333.x) + (_e1336 * _e1337.y)) + (_e1341 * _e1342)));
                                    let _e1347 = n_geom;
                                    let _e1348 = n_ts;
                                    nw = normalize(mix(_e1347, _e1348, vec3(0.1f)));
                                }
                            } else {
                                {
                                    let _e1353 = wp;
                                    let _e1358 = t_sec;
                                    s0_ = (dot(_e1353, vec2<f32>(0.82f, 0.28f)) - (_e1358 * 1.25f));
                                    let _e1363 = wp;
                                    let _e1369 = t_sec;
                                    s1_ = (dot(_e1363, vec2<f32>(-0.44f, 1.18f)) - (_e1369 * 1.65f));
                                    let _e1375 = s0_;
                                    let _e1381 = s1_;
                                    let _e1388 = s0_;
                                    let _e1394 = s1_;
                                    grad = vec2<f32>((((0.82f * cos(_e1375)) * 0.08f) - ((0.44f * cos(_e1381)) * 0.06f)), (((0.28f * cos(_e1388)) * 0.08f) + ((1.18f * cos(_e1394)) * 0.06f)));
                                    let _e1402 = n_geom;
                                    let _e1403 = t_hat;
                                    let _e1404 = grad;
                                    let _e1407 = b_hat;
                                    let _e1408 = grad;
                                    nw = normalize((_e1402 + ((_e1403 * _e1404.x) + (_e1407 * _e1408.y))));
                                }
                            }
                            let _e1416 = view;
                            let _e1417 = nw;
                            fresnel = clamp((0.6f * (1f - abs(dot(_e1416, _e1417)))), 0f, 1f);
                            let _e1426 = view;
                            let _e1428 = nw;
                            r_dir = reflect(-(_e1426), _e1428);
                            let _e1431 = r_dir;
                            let _e1432 = up_10;
                            r_up = dot(_e1431, _e1432);
                            let _e1435 = r_up;
                            if (_e1435 < 0.02f) {
                                {
                                    let _e1438 = r_dir;
                                    let _e1439 = up_10;
                                    let _e1441 = r_up;
                                    r_dir = normalize((_e1438 + (_e1439 * (0.02f - _e1441))));
                                }
                            }
                            let _e1446 = frame;
                            if (_e1446.shadow_far_bias.z > 0.5f) {
                                let _e1451 = r_dir;
                                let _e1452 = render_to_game_dir(_e1451);
                                let _e1454 = textureSampleLevel(environment_tex, environment_smp, _e1452, 0.25f);
                                let _e1457 = sanitize_hdr(_e1454.xyz, 32f);
                                local_34 = _e1457;
                            } else {
                                let _e1458 = r_dir;
                                let _e1459 = up_10;
                                let _e1460 = sun_8;
                                let _e1461 = sky_colour(_e1458, _e1459, _e1460);
                                let _e1463 = sanitize_hdr(_e1461, 32f);
                                local_34 = _e1463;
                            }
                            let _e1465 = local_34;
                            refl = _e1465;
                            let _e1468 = sky_col;
                            let _e1471 = gnd_col;
                            amb_w = ((0.7f * _e1468) + (0.3f * _e1471));
                            let _e1475 = amb_w;
                            let _e1476 = sun_col;
                            e_lit = clamp((_e1475 + _e1476), vec3(0f), vec3(1f));
                            let _e1492 = fresnel;
                            c_body = mix(vec3<f32>(0.00121f, 0.00121f, 0.00182f), vec3<f32>(0.04971f, 0.05448f, 0.0648f), vec3(_e1492));
                            let _e1496 = e_lit;
                            let _e1497 = c_body;
                            let _e1498 = refl;
                            let _e1499 = fresnel;
                            c_base = (_e1496 * (_e1497 + ((_e1498 * _e1499) * 0.9f)));
                            let _e1509 = up_10;
                            let _e1510 = sun_8;
                            sun_above = smoothstep(-0.04f, 0.14f, dot(_e1509, _e1510));
                            let _e1514 = view;
                            let _e1515 = sun_8;
                            let _e1516 = safe_half_vec(_e1514, _e1515);
                            h_w = _e1516;
                            let _e1518 = nw;
                            let _e1519 = h_w;
                            nh_2 = clamp(dot(_e1518, _e1519), 0f, 1f);
                            let _e1525 = shadow_scale;
                            if (_e1525 > 0.001f) {
                                let _e1529 = v_position_1;
                                let _e1530 = n_geom;
                                let _e1531 = sun_shadow_pcf(_e1529, _e1530);
                                let _e1532 = shadow_scale;
                                local_35 = mix(1f, _e1531, _e1532);
                            } else {
                                local_35 = 1f;
                            }
                            let _e1536 = local_35;
                            shade_w = _e1536;
                            let _e1538 = sun_col;
                            let _e1539 = nh_2;
                            let _e1541 = safe_spec_pow_hp(_e1539, 1300f);
                            let _e1545 = fresnel;
                            let _e1550 = shade_w;
                            let _e1552 = sun_above;
                            spec_col = ((((_e1538 * f32(_e1541)) * ((0.2f * _e1545) * 8f)) * _e1550) * _e1552);
                            let _e1555 = c_base;
                            let _e1556 = spec_col;
                            w_col = (_e1555 + _e1556);
                            if kMobileFast {
                                local_36 = 4i;
                            } else {
                                local_36 = 24i;
                            }
                            let _e1562 = local_36;
                            hl_cap_w = _e1562;
                            let _e1564 = headlights;
                            let _e1570 = hl_cap_w;
                            hl_count_w = min(i32((_e1564.count_night.x + 0.5f)), _e1570);
                            let _e1573 = headlights;
                            hl_night_w = _e1573.count_night.y;
                            let _e1578 = hl_count_w;
                            let _e1582 = hl_night_w;
                            if kMobileFast {
                                local_37 = 0.02f;
                            } else {
                                local_37 = 0.004f;
                            }
                            let _e1586 = local_37;
                            let _e1590 = eye_dist;
                            if (((!(kEnvProbe) && (_e1578 > 0i)) && (_e1582 > _e1586)) && (!(kMobileFast) || (_e1590 < 110f))) {
                                {
                                    loop {
                                        let _e1600 = i_4;
                                        let _e1601 = hl_count_w;
                                        if !((_e1600 < _e1601)) {
                                            break;
                                        }
                                        {
                                            let _e1607 = i_4;
                                            let _e1610 = headlights.beams[_e1607];
                                            origin = _e1610.origin_range.xyz;
                                            let _e1614 = i_4;
                                            let _e1617 = headlights.beams[_e1614];
                                            range = _e1617.origin_range.w;
                                            let _e1621 = v_position_1;
                                            let _e1622 = origin;
                                            to_p = (_e1621 - _e1622);
                                            let _e1625 = to_p;
                                            let _e1626 = to_p;
                                            d2_ = dot(_e1625, _e1626);
                                            let _e1629 = d2_;
                                            let _e1630 = range;
                                            let _e1631 = range;
                                            let _e1634 = d2_;
                                            if ((_e1629 >= (_e1630 * _e1631)) || (_e1634 < 0.04f)) {
                                                continue;
                                            }
                                            let _e1638 = i_4;
                                            let _e1641 = headlights.beams[_e1638];
                                            bdir = _e1641.dir_power.xyz;
                                            let _e1645 = to_p;
                                            let _e1646 = bdir;
                                            if (dot(_e1645, _e1646) <= 0.15f) {
                                                continue;
                                            }
                                            let _e1650 = i_4;
                                            let _e1653 = headlights.beams[_e1650];
                                            let _e1655 = v_position_1;
                                            c_12 = (_e1653.proj * vec4<f32>(_e1655.x, _e1655.y, _e1655.z, 1f));
                                            let _e1663 = c_12;
                                            if (_e1663.w <= 0.05f) {
                                                continue;
                                            }
                                            let _e1667 = c_12;
                                            let _e1669 = c_12;
                                            buv = (((_e1667.xy / vec2(_e1669.w)) * 0.5f) + vec2(0.5f));
                                            let _e1679 = buv;
                                            let _e1683 = buv;
                                            let _e1688 = buv;
                                            let _e1693 = buv;
                                            if ((((_e1679.x <= 0f) || (_e1683.x >= 1f)) || (_e1688.y <= 0f)) || (_e1693.y >= 1f)) {
                                                continue;
                                            }
                                            let _e1698 = buv;
                                            let _e1699 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e1698);
                                            ck = _e1699;
                                            let _e1701 = ck;
                                            let _e1703 = ck;
                                            let _e1706 = ck;
                                            let _e1709 = ck;
                                            pattern = (max(max(_e1701.x, _e1703.y), _e1706.z) * max(_e1709.w, 0.25f));
                                            let _e1715 = d2_;
                                            dist = sqrt(_e1715);
                                            let _e1719 = dist;
                                            let _e1720 = range;
                                            att = pow(clamp((1f - (_e1719 / _e1720)), 0f, 1f), 1.35f);
                                            let _e1731 = buv;
                                            let _e1737 = buv;
                                            let _e1744 = buv;
                                            let _e1751 = buv;
                                            edge = (((smoothstep(0f, 0.08f, _e1731.x) * (1f - smoothstep(0.92f, 1f, _e1737.x))) * smoothstep(0f, 0.08f, _e1744.y)) * (1f - smoothstep(0.92f, 1f, _e1751.y)));
                                            let _e1757 = to_p;
                                            let _e1759 = dist;
                                            l_w = vec3<f32>((-(_e1757) / vec3(_e1759)));
                                            let _e1764 = nw;
                                            let _e1765 = l_w;
                                            nl_hl = max(dot(_e1764, _e1765), 0f);
                                            let _e1773 = n_geom;
                                            let _e1774 = l_w;
                                            let _e1779 = nl_hl;
                                            facing = (smoothstep(-0.05f, 0.02f, dot(_e1773, _e1774)) * mix(0.28f, 1f, _e1779));
                                            let _e1783 = view;
                                            let _e1784 = l_w;
                                            let _e1785 = safe_half_vec(_e1783, _e1784);
                                            h_hl = _e1785;
                                            let _e1787 = nw;
                                            let _e1788 = h_hl;
                                            let _e1791 = safe_spec_pow(dot(_e1787, _e1788), 48f);
                                            spec_hl = (f32(_e1791) * 0.65f);
                                            let _e1796 = i_4;
                                            let _e1799 = headlights.beams[_e1796];
                                            let _e1802 = pattern;
                                            let _e1803 = att;
                                            let _e1805 = edge;
                                            let _e1807 = i_4;
                                            let _e1810 = headlights.beams[_e1807];
                                            beam_c = (_e1799.color.xyz * (((_e1802 * _e1803) * _e1805) * _e1810.dir_power.w));
                                            let _e1816 = hl_w_sum;
                                            let _e1817 = beam_c;
                                            let _e1822 = facing;
                                            let _e1824 = spec_hl;
                                            let _e1828 = fresnel;
                                            hl_w_sum = (_e1816 + (_e1817 * ((vec3<f32>(0.08f, 0.14f, 0.15f) * _e1822) + (vec3(_e1824) * (0.35f + (0.65f * _e1828))))));
                                        }
                                        continuing {
                                            let _e1604 = i_4;
                                            i_4 = (_e1604 + 1i);
                                        }
                                    }
                                    let _e1835 = w_col;
                                    let _e1836 = hl_w_sum;
                                    let _e1837 = hl_night_w;
                                    w_col = (_e1835 + (_e1836 * _e1837));
                                }
                            }
                            let _e1840 = w_col;
                            let _e1841 = draw;
                            w_col = (_e1840 * _e1841.up.w);
                            let _e1845 = w_col;
                            let _e1846 = v_position_1;
                            let _e1847 = up_10;
                            let _e1848 = sun_8;
                            let _e1849 = apply_haze(_e1845, _e1846, _e1847, _e1848);
                            w_col = _e1849;
                            let _e1850 = w_col;
                            let _e1851 = out_rgb(_e1850);
                            w_enc = _e1851;
                            let _e1853 = has_authored_flow_uv;
                            let _e1855 = v_colour_1;
                            let _e1860 = v_colour_1;
                            let _e1865 = v_colour_1;
                            let _e1870 = v_colour_1;
                            is_fallback_water = ((((!(_e1853) && (_e1855.x > 0.995f)) && (_e1860.y > 0.995f)) && (_e1865.z > 0.995f)) && (_e1870.w > 0.995f));
                            let _e1876 = is_fallback_water;
                            if _e1876 {
                                local_38 = 0.72f;
                            } else {
                                let _e1878 = v_colour_1;
                                local_38 = clamp(_e1878.y, 0f, 1f);
                            }
                            let _e1884 = local_38;
                            base_opac = _e1884;
                            let _e1886 = base_opac;
                            let _e1888 = fresnel;
                            wa = clamp(mix(_e1886, 1f, _e1888), 0f, 1f);
                            let _e1894 = blend_2;
                            let _e1896 = wa;
                            if ((_e1894 == kAlpha) && (_e1896 < 0.004f)) {
                                discard;
                            }
                            let _e1900 = blend_2;
                            if (_e1900 == kAlpha) {
                                let _e1902 = w_enc;
                                let _e1903 = wa;
                                let _e1904 = (_e1902 * _e1903);
                                let _e1905 = wa;
                                local_39 = vec4<f32>(_e1904.x, _e1904.y, _e1904.z, _e1905);
                            } else {
                                let _e1910 = w_enc;
                                local_39 = vec4<f32>(_e1910.x, _e1910.y, _e1910.z, 1f);
                            }
                            let _e1917 = local_39;
                            out_color = _e1917;
                            return;
                        }
                    } else {
                        {
                            let _e1935 = v_uv0_1;
                            let _e1936 = draw;
                            uv_b_saved = (_e1935 * _e1936.tint.zw);
                            let _e1952 = flags;
                            if ((_e1952 & kFlagTextured) != 0u) {
                                {
                                    let _e1963 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e1963.shadow_bias.z > 0.5f));
                                    let _e1970 = hex_global;
                                    let _e1971 = flags;
                                    let _e1979 = flags;
                                    if ((_e1970 && ((_e1971 & 12u) != 0u)) && ((_e1979 & 1048608u) == 0u)) {
                                        {
                                            let _e1989 = n_geom;
                                            let _e1990 = up_10;
                                            ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e1989, _e1990)));
                                            let _e1998 = eye_dist;
                                            dist_w = (1f - smoothstep(180f, 220f, f32(_e1998)));
                                            let _e2003 = ny_w;
                                            let _e2004 = dist_w;
                                            hex_blend = (_e2003 * _e2004);
                                        }
                                    }
                                    let _e2006 = hex_blend;
                                    use_hex = (_e2006 > 0.001f);
                                    let _e2009 = v_uv0_1;
                                    let _e2010 = draw;
                                    uv_a = (_e2009 * _e2010.tint.xy);
                                    let _e2015 = hex_global;
                                    if _e2015 {
                                        {
                                            let _e2016 = uv0_dx_quad;
                                            let _e2017 = draw;
                                            uv_a_dx = (_e2016 * _e2017.tint.xy);
                                            let _e2022 = uv0_dy_quad;
                                            let _e2023 = draw;
                                            uv_a_dy = (_e2022 * _e2023.tint.xy);
                                            let _e2028 = use_hex;
                                            if _e2028 {
                                                {
                                                    loop {
                                                        {
                                                            let _e2030 = uv_a;
                                                            let _e2033 = hex_tile_setup(_e2030, (&_bw));
                                                            hex_a = _e2033;
                                                            let _e2034 = hex_a;
                                                            let _e2036 = hex_a;
                                                            let _e2038 = uv_a_dx;
                                                            let _e2039 = hex_rot_v(_e2036.cs1_, _e2038);
                                                            let _e2040 = hex_a;
                                                            let _e2042 = uv_a_dy;
                                                            let _e2043 = hex_rot_v(_e2040.cs1_, _e2042);
                                                            let _e2044 = textureSampleGrad(albedo_tex, albedo_smp, _e2034.uv1_, _e2039, _e2043);
                                                            _c1_ = _e2044;
                                                            let _e2046 = hex_a;
                                                            let _e2048 = hex_a;
                                                            let _e2050 = uv_a_dx;
                                                            let _e2051 = hex_rot_v(_e2048.cs2_, _e2050);
                                                            let _e2052 = hex_a;
                                                            let _e2054 = uv_a_dy;
                                                            let _e2055 = hex_rot_v(_e2052.cs2_, _e2054);
                                                            let _e2056 = textureSampleGrad(albedo_tex, albedo_smp, _e2046.uv2_, _e2051, _e2055);
                                                            _c2_ = _e2056;
                                                            let _e2058 = hex_a;
                                                            let _e2060 = hex_a;
                                                            let _e2062 = uv_a_dx;
                                                            let _e2063 = hex_rot_v(_e2060.cs3_, _e2062);
                                                            let _e2064 = hex_a;
                                                            let _e2066 = uv_a_dy;
                                                            let _e2067 = hex_rot_v(_e2064.cs3_, _e2066);
                                                            let _e2068 = textureSampleGrad(albedo_tex, albedo_smp, _e2058.uv3_, _e2063, _e2067);
                                                            _c3_ = _e2068;
                                                            let _e2070 = _c1_;
                                                            let _e2071 = _c2_;
                                                            let _e2072 = _c3_;
                                                            let _e2073 = _bw;
                                                            let _e2074 = hex_tile_weights(_e2070, _e2071, _e2072, _e2073);
                                                            hex_w_a = _e2074;
                                                            let _e2075 = _c1_;
                                                            let _e2076 = hex_w_a;
                                                            let _e2079 = _c2_;
                                                            let _e2080 = hex_w_a;
                                                            let _e2084 = _c3_;
                                                            let _e2085 = hex_w_a;
                                                            t_1 = (((_e2075 * _e2076.x) + (_e2079 * _e2080.y)) + (_e2084 * _e2085.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e2091 = hex_blend;
                                                    if (_e2091 < 0.999f) {
                                                        {
                                                            let _e2094 = uv_a;
                                                            let _e2095 = uv_a_dx;
                                                            let _e2096 = uv_a_dy;
                                                            let _e2097 = textureSampleGrad(albedo_tex, albedo_smp, _e2094, _e2095, _e2096);
                                                            let _e2098 = t_1;
                                                            let _e2099 = hex_blend;
                                                            t_1 = mix(_e2097, _e2098, vec4(_e2099));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2102 = uv_a;
                                                    let _e2103 = uv_a_dx;
                                                    let _e2104 = uv_a_dy;
                                                    let _e2105 = textureSampleGrad(albedo_tex, albedo_smp, _e2102, _e2103, _e2104);
                                                    t_1 = _e2105;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e2108 = have_early_cutout;
                                            if ((kWorldPassMode == 2i) && _e2108) {
                                                let _e2110 = early_cutout_t;
                                                local_40 = _e2110;
                                            } else {
                                                let _e2111 = uv_a;
                                                let _e2112 = textureSample(albedo_tex, albedo_smp, _e2111);
                                                local_40 = _e2112;
                                            }
                                            let _e2114 = local_40;
                                            t_1 = _e2114;
                                        }
                                    }
                                    let _e2117 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e2117 & 12u) != 0u)) {
                                        {
                                            let _e2125 = v_uv0_1;
                                            let _e2126 = draw;
                                            uv_b = (_e2125 * _e2126.tint.zw);
                                            let _e2131 = uv_b;
                                            uv_b_saved = _e2131;
                                            let _e2133 = hex_global;
                                            if _e2133 {
                                                {
                                                    let _e2134 = uv0_dx_quad;
                                                    let _e2135 = draw;
                                                    uv_b_dx = (_e2134 * _e2135.tint.zw);
                                                    let _e2140 = uv0_dy_quad;
                                                    let _e2141 = draw;
                                                    uv_b_dy = (_e2140 * _e2141.tint.zw);
                                                    let _e2146 = use_hex;
                                                    if _e2146 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2148 = uv_b;
                                                                    let _e2151 = hex_tile_setup(_e2148, (&_bw_1));
                                                                    hex_b = _e2151;
                                                                    let _e2152 = hex_b;
                                                                    let _e2154 = hex_b;
                                                                    let _e2156 = uv_b_dx;
                                                                    let _e2157 = hex_rot_v(_e2154.cs1_, _e2156);
                                                                    let _e2158 = hex_b;
                                                                    let _e2160 = uv_b_dy;
                                                                    let _e2161 = hex_rot_v(_e2158.cs1_, _e2160);
                                                                    let _e2162 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2152.uv1_, _e2157, _e2161);
                                                                    _c1_1 = _e2162;
                                                                    let _e2164 = hex_b;
                                                                    let _e2166 = hex_b;
                                                                    let _e2168 = uv_b_dx;
                                                                    let _e2169 = hex_rot_v(_e2166.cs2_, _e2168);
                                                                    let _e2170 = hex_b;
                                                                    let _e2172 = uv_b_dy;
                                                                    let _e2173 = hex_rot_v(_e2170.cs2_, _e2172);
                                                                    let _e2174 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2164.uv2_, _e2169, _e2173);
                                                                    _c2_1 = _e2174;
                                                                    let _e2176 = hex_b;
                                                                    let _e2178 = hex_b;
                                                                    let _e2180 = uv_b_dx;
                                                                    let _e2181 = hex_rot_v(_e2178.cs3_, _e2180);
                                                                    let _e2182 = hex_b;
                                                                    let _e2184 = uv_b_dy;
                                                                    let _e2185 = hex_rot_v(_e2182.cs3_, _e2184);
                                                                    let _e2186 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2176.uv3_, _e2181, _e2185);
                                                                    _c3_1 = _e2186;
                                                                    let _e2188 = _c1_1;
                                                                    let _e2189 = _c2_1;
                                                                    let _e2190 = _c3_1;
                                                                    let _e2191 = _bw_1;
                                                                    let _e2192 = hex_tile_weights(_e2188, _e2189, _e2190, _e2191);
                                                                    hex_w_b = _e2192;
                                                                    let _e2193 = _c1_1;
                                                                    let _e2194 = hex_w_b;
                                                                    let _e2197 = _c2_1;
                                                                    let _e2198 = hex_w_b;
                                                                    let _e2202 = _c3_1;
                                                                    let _e2203 = hex_w_b;
                                                                    b_2 = (((_e2193 * _e2194.x) + (_e2197 * _e2198.y)) + (_e2202 * _e2203.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                            let _e2209 = hex_blend;
                                                            if (_e2209 < 0.999f) {
                                                                {
                                                                    let _e2212 = uv_b;
                                                                    let _e2213 = uv_b_dx;
                                                                    let _e2214 = uv_b_dy;
                                                                    let _e2215 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2212, _e2213, _e2214);
                                                                    let _e2216 = b_2;
                                                                    let _e2217 = hex_blend;
                                                                    b_2 = mix(_e2215, _e2216, vec4(_e2217));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2220 = uv_b;
                                                            let _e2221 = uv_b_dx;
                                                            let _e2222 = uv_b_dy;
                                                            let _e2223 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2220, _e2221, _e2222);
                                                            b_2 = _e2223;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2224 = uv_b;
                                                    let _e2225 = textureSample(layer_b_tex, layer_b_smp, _e2224);
                                                    b_2 = _e2225;
                                                }
                                            }
                                            let _e2226 = flags;
                                            if ((_e2226 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2230 = v_uv1_1;
                                                    let _e2231 = textureSample(splat_map_tex, splat_map_smp, _e2230);
                                                    sp = _e2231;
                                                    let _e2233 = sp;
                                                    layer_b_w = clamp(_e2233.x, 0f, 1f);
                                                    let _e2238 = t_1;
                                                    let _e2239 = b_2;
                                                    let _e2240 = layer_b_w;
                                                    t_1 = mix(_e2238, _e2239, vec4(_e2240));
                                                    let _e2243 = flags;
                                                    if ((_e2243 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2247 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2247.params.w));
                                                            let _e2253 = tc;
                                                            if (abs(_e2253.x) < 0.0001f) {
                                                                let _e2259 = draw;
                                                                tc.x = _e2259.tint.z;
                                                            }
                                                            let _e2262 = tc;
                                                            if (abs(_e2262.y) < 0.0001f) {
                                                                let _e2268 = draw;
                                                                tc.y = _e2268.tint.w;
                                                            }
                                                            let _e2271 = v_uv0_1;
                                                            let _e2272 = tc;
                                                            uv_c = (_e2271 * _e2272);
                                                            let _e2276 = hex_global;
                                                            if _e2276 {
                                                                {
                                                                    let _e2277 = uv0_dx_quad;
                                                                    let _e2278 = tc;
                                                                    uv_c_dx = (_e2277 * _e2278);
                                                                    let _e2281 = uv0_dy_quad;
                                                                    let _e2282 = tc;
                                                                    uv_c_dy = (_e2281 * _e2282);
                                                                    let _e2285 = use_hex;
                                                                    if _e2285 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2289 = uv_c;
                                                                                            let _e2292 = hex_tile_setup(_e2289, (&_bw_2));
                                                                                            _hs = _e2292;
                                                                                            let _e2293 = _hs;
                                                                                            let _e2295 = _hs;
                                                                                            let _e2297 = uv_c_dx;
                                                                                            let _e2298 = hex_rot_v(_e2295.cs1_, _e2297);
                                                                                            let _e2299 = _hs;
                                                                                            let _e2301 = uv_c_dy;
                                                                                            let _e2302 = hex_rot_v(_e2299.cs1_, _e2301);
                                                                                            let _e2303 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2293.uv1_, _e2298, _e2302);
                                                                                            _c1_2 = _e2303;
                                                                                            let _e2305 = _hs;
                                                                                            let _e2307 = _hs;
                                                                                            let _e2309 = uv_c_dx;
                                                                                            let _e2310 = hex_rot_v(_e2307.cs2_, _e2309);
                                                                                            let _e2311 = _hs;
                                                                                            let _e2313 = uv_c_dy;
                                                                                            let _e2314 = hex_rot_v(_e2311.cs2_, _e2313);
                                                                                            let _e2315 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2305.uv2_, _e2310, _e2314);
                                                                                            _c2_2 = _e2315;
                                                                                            let _e2317 = _hs;
                                                                                            let _e2319 = _hs;
                                                                                            let _e2321 = uv_c_dx;
                                                                                            let _e2322 = hex_rot_v(_e2319.cs3_, _e2321);
                                                                                            let _e2323 = _hs;
                                                                                            let _e2325 = uv_c_dy;
                                                                                            let _e2326 = hex_rot_v(_e2323.cs3_, _e2325);
                                                                                            let _e2327 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2317.uv3_, _e2322, _e2326);
                                                                                            _c3_2 = _e2327;
                                                                                            let _e2329 = _c1_2;
                                                                                            let _e2330 = _c2_2;
                                                                                            let _e2331 = _c3_2;
                                                                                            let _e2332 = _bw_2;
                                                                                            let _e2333 = hex_tile_weights(_e2329, _e2330, _e2331, _e2332);
                                                                                            _hw = _e2333;
                                                                                            let _e2334 = _c1_2;
                                                                                            let _e2335 = _hw;
                                                                                            let _e2338 = _c2_2;
                                                                                            let _e2339 = _hw;
                                                                                            let _e2343 = _c3_2;
                                                                                            let _e2344 = _hw;
                                                                                            c_13 = (((_e2334 * _e2335.x) + (_e2338 * _e2339.y)) + (_e2343 * _e2344.z));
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
                                                                            let _e2352 = hex_blend;
                                                                            if (_e2352 < 0.999f) {
                                                                                {
                                                                                    let _e2355 = uv_c;
                                                                                    let _e2356 = uv_c_dx;
                                                                                    let _e2357 = uv_c_dy;
                                                                                    let _e2358 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2355, _e2356, _e2357);
                                                                                    let _e2359 = c_13;
                                                                                    let _e2360 = hex_blend;
                                                                                    c_13 = mix(_e2358, _e2359, vec4(_e2360));
                                                                                }
                                                                            }
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2363 = uv_c;
                                                                            let _e2364 = uv_c_dx;
                                                                            let _e2365 = uv_c_dy;
                                                                            let _e2366 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2363, _e2364, _e2365);
                                                                            c_13 = _e2366;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2367 = uv_c;
                                                                    let _e2368 = textureSample(layer_c_tex, layer_c_smp, _e2367);
                                                                    c_13 = _e2368;
                                                                }
                                                            }
                                                            let _e2369 = sp;
                                                            let _e2371 = c_13;
                                                            wc = clamp((_e2369.y * _e2371.w), 0f, 1f);
                                                            let _e2378 = wc;
                                                            layer_c_w = _e2378;
                                                            let _e2379 = t_1;
                                                            let _e2380 = c_13;
                                                            let _e2381 = wc;
                                                            t_1 = mix(_e2379, _e2380, vec4(_e2381));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2388 = eye_dist;
                                                    let _e2393 = flags;
                                                    let _e2398 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2388 < 50f))) && ((_e2393 & kFlagRoad) != 0u)) && ((_e2398 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2403 = v_uv0_1;
                                                            let _e2406 = textureSample(splat_map_tex, splat_map_smp, (_e2403 * 0.5f));
                                                            road_noise_luma = dot(_e2406.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2413 = road_noise_luma;
                                                            noise_edge = ((_e2413 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2418 = v_colour_1;
                                                    raw_b = clamp(_e2418.x, 0f, 1f);
                                                    let _e2426 = raw_b;
                                                    let _e2431 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2426) * (1f - smoothstep(0.88f, 1f, _e2431)));
                                                    let _e2436 = raw_b;
                                                    let _e2437 = noise_edge;
                                                    let _e2438 = edge_mask_b;
                                                    layer_b_w = clamp((_e2436 + (_e2437 * _e2438)), 0f, 1f);
                                                    let _e2444 = t_1;
                                                    let _e2445 = b_2;
                                                    let _e2446 = layer_b_w;
                                                    t_1 = mix(_e2444, _e2445, vec4(_e2446));
                                                    let _e2449 = flags;
                                                    let _e2453 = flags;
                                                    if (((_e2449 & kFlagRoad) != 0u) && ((_e2453 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2458 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2458.params.w));
                                                            let _e2464 = tc_1;
                                                            if (abs(_e2464.x) < 0.0001f) {
                                                                let _e2470 = draw;
                                                                tc_1.x = _e2470.tint.z;
                                                            }
                                                            let _e2473 = tc_1;
                                                            if (abs(_e2473.y) < 0.0001f) {
                                                                let _e2479 = draw;
                                                                tc_1.y = _e2479.tint.w;
                                                            }
                                                            let _e2482 = v_uv0_1;
                                                            let _e2483 = tc_1;
                                                            let _e2485 = textureSample(layer_c_tex, layer_c_smp, (_e2482 * _e2483));
                                                            c_14 = _e2485;
                                                            let _e2487 = v_colour_1;
                                                            raw_c = clamp(_e2487.y, 0f, 1f);
                                                            let _e2495 = raw_c;
                                                            let _e2500 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2495) * (1f - smoothstep(0.88f, 1f, _e2500)));
                                                            let _e2505 = raw_c;
                                                            let _e2506 = noise_edge;
                                                            let _e2507 = edge_mask_c;
                                                            layer_c_w = clamp((_e2505 + (_e2506 * _e2507)), 0f, 1f);
                                                            let _e2513 = t_1;
                                                            let _e2514 = c_14;
                                                            let _e2515 = layer_c_w;
                                                            t_1 = mix(_e2513, _e2514, vec4(_e2515));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2522 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2522 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2527 = flags;
                                            let _e2532 = eye_dist;
                                            if (((_e2527 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2532 < 50f))) {
                                                {
                                                    let _e2537 = road_noise_luma;
                                                    if (_e2537 >= 0f) {
                                                        let _e2540 = road_noise_luma;
                                                        local_41 = _e2540;
                                                    } else {
                                                        let _e2541 = v_uv0_1;
                                                        let _e2544 = textureSample(splat_map_tex, splat_map_smp, (_e2541 * 0.5f));
                                                        local_41 = dot(_e2544.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2552 = local_41;
                                                    rn_spec = _e2552;
                                                    let _e2554 = road_spec_mod;
                                                    let _e2557 = rn_spec;
                                                    road_spec_mod = (_e2554 * mix(0.88f, 1.12f, _e2557));
                                                }
                                            }
                                            let _e2560 = flags;
                                            let _e2565 = eye_dist;
                                            if (((_e2560 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2565 < 85f))) {
                                                {
                                                    let _e2570 = v_uv1_1;
                                                    let _e2571 = textureSample(spec_map_tex, spec_map_smp, _e2570);
                                                    r_mod = _e2571.xyz;
                                                    let _e2574 = t_1;
                                                    let _e2576 = t_1;
                                                    let _e2582 = r_mod;
                                                    let _e2589 = (_e2576.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2582), vec3(0.75f), vec3(1.22f)));
                                                    t_1.x = _e2589.x;
                                                    t_1.y = _e2589.y;
                                                    t_1.z = _e2589.z;
                                                    let _e2596 = road_spec_mod;
                                                    let _e2599 = r_mod;
                                                    road_spec_mod = (_e2596 * mix(0.86f, 1.14f, dot(_e2599, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                    let _e2605 = flags;
                                    if ((_e2605 & kFlagVertexLit) != 0u) {
                                        {
                                            let _e2609 = v_colour_1;
                                            vc = max(_e2609.xyz, vec3(0f));
                                            let _e2615 = t_1;
                                            let _e2617 = t_1;
                                            if kMobileFast {
                                                let _e2619 = vc;
                                                let _e2620 = vc;
                                                local_42 = (_e2619 * _e2620);
                                            } else {
                                                let _e2622 = vc;
                                                local_42 = pow(_e2622, vec3(2.2f));
                                            }
                                            let _e2627 = local_42;
                                            let _e2628 = (_e2617.xyz * _e2627);
                                            t_1.x = _e2628.x;
                                            t_1.y = _e2628.y;
                                            t_1.z = _e2628.z;
                                        }
                                    }
                                }
                            } else {
                                let _e2635 = flags;
                                if ((_e2635 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2639 = v_colour_1;
                                        vc_1 = max(_e2639.xyz, vec3(0f));
                                        if kMobileFast {
                                            let _e2645 = vc_1;
                                            let _e2646 = vc_1;
                                            local_43 = (_e2645 * _e2646);
                                        } else {
                                            let _e2648 = vc_1;
                                            local_43 = pow(_e2648, vec3(2.2f));
                                        }
                                        let _e2653 = local_43;
                                        let _e2654 = draw;
                                        let _e2657 = (_e2653 * _e2654.tint.xyz);
                                        let _e2658 = v_colour_1;
                                        t_1 = vec4<f32>(_e2657.x, _e2657.y, _e2657.z, _e2658.w);
                                    }
                                } else {
                                    {
                                        let _e2664 = draw;
                                        let _e2666 = _e2664.tint.xyz;
                                        t_1 = vec4<f32>(_e2666.x, _e2666.y, _e2666.z, 1f);
                                    }
                                }
                            }
                            let _e2674 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2674 == kAdditive)) {
                                {
                                    let _e2677 = t_1;
                                    add_col = _e2677;
                                    let _e2679 = flags;
                                    let _e2683 = flags;
                                    let _e2688 = flags;
                                    if ((((_e2679 & kFlagTextured) != 0u) && ((_e2683 & kFlagVertexBlend) != 0u)) && ((_e2688 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2693 = frame;
                                            t_sec_1 = _e2693.env_basis_x.w;
                                            let _e2697 = v_uv0_1;
                                            let _e2698 = draw;
                                            base_uv = (_e2697 * _e2698.tint.xy);
                                            let _e2703 = base_uv;
                                            let _e2705 = t_sec_1;
                                            let _e2711 = textureSample(albedo_tex, albedo_smp, (_e2703 + vec2<f32>(0f, (-(_e2705) * 0.78f))));
                                            f1_ = _e2711;
                                            let _e2713 = base_uv;
                                            let _e2719 = t_sec_1;
                                            let _e2725 = textureSample(albedo_tex, albedo_smp, ((_e2713 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2719) * 1.24f))));
                                            f2_ = _e2725;
                                            let _e2727 = f1_;
                                            let _e2729 = f2_;
                                            let _e2733 = mix(_e2727.xyz, _e2729.xyz, vec3(0.42f));
                                            let _e2734 = f1_;
                                            let _e2736 = f2_;
                                            add_col = vec4<f32>(_e2733.x, _e2733.y, _e2733.z, clamp(max(_e2734.w, (_e2736.w * 0.85f)), 0f, 1f));
                                            let _e2748 = v_uv0_1;
                                            let _e2749 = draw;
                                            let _e2754 = t_sec_1;
                                            let _e2760 = textureSample(layer_b_tex, layer_b_smp, ((_e2748 * _e2749.tint.zw) + vec2<f32>(0f, (-(_e2754) * 0.45f))));
                                            op = _e2760;
                                            let _e2763 = add_col;
                                            let _e2765 = op;
                                            if (_e2765.w < 0.99f) {
                                                let _e2769 = op;
                                                local_44 = _e2769.w;
                                            } else {
                                                let _e2771 = op;
                                                local_44 = dot(_e2771.xyz, vec3(0.3333f));
                                            }
                                            let _e2777 = local_44;
                                            add_col.w = (_e2763.w * clamp(_e2777, 0f, 1f));
                                            let _e2785 = up_10;
                                            let _e2786 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2785, _e2786));
                                            let _e2790 = sky_col;
                                            let _e2793 = sun_col;
                                            let _e2795 = sun_above_a;
                                            foam_lit = ((_e2790 * 0.78f) + (_e2793 * (0.48f * _e2795)));
                                            let _e2800 = add_col;
                                            let _e2802 = add_col;
                                            let _e2804 = foam_lit;
                                            let _e2810 = (_e2802.xyz * clamp(_e2804, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2810.x;
                                            add_col.y = _e2810.y;
                                            add_col.z = _e2810.z;
                                        }
                                    }
                                    let _e2817 = add_col;
                                    let _e2819 = add_col;
                                    let _e2822 = v_colour_1;
                                    let _e2825 = draw;
                                    let _e2829 = v_position_1;
                                    let _e2830 = up_10;
                                    let _e2831 = haze_transmittance(_e2829, _e2830);
                                    add_lin = ((((_e2817.xyz * _e2819.w) * _e2822.w) * _e2825.up.w) * _e2831);
                                    let _e2834 = add_lin;
                                    let _e2835 = out_rgb(_e2834);
                                    out_color = vec4<f32>(_e2835.x, _e2835.y, _e2835.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2846 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2846 == kCoverage)) {
                                        {
                                            let _e2851 = have_early_cutout;
                                            if ((kWorldPassMode == 2i) && _e2851) {
                                                {
                                                    let _e2853 = early_a2c_alpha;
                                                    a2c_alpha = _e2853;
                                                }
                                            } else {
                                                {
                                                    let _e2854 = t_1;
                                                    let _e2856 = fwidth(_e2854.w);
                                                    a_fw = clamp(max(_e2856, 0.0001f), 0.015f, 0.16f);
                                                    let _e2863 = t_1;
                                                    if (_e2863.w >= 0.85f) {
                                                        local_45 = 1f;
                                                    } else {
                                                        let _e2868 = t_1;
                                                        let _e2872 = a_fw;
                                                        local_45 = clamp((((_e2868.w - 0.42f) / _e2872) + 0.5f), 0f, 1f);
                                                    }
                                                    let _e2880 = local_45;
                                                    a2c_alpha = _e2880;
                                                    let _e2881 = flags;
                                                    let _e2885 = t_1;
                                                    let _e2890 = a2c_alpha;
                                                    if ((((_e2881 & kFlagAlphaTest) != 0u) && (_e2885.w < 0.42f)) || (_e2890 <= 0.004f)) {
                                                        discard;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2894 = flags;
                                    if ((_e2894 & kFlagBillboard) != 0u) {
                                        let _e2898 = t_1;
                                        let _e2900 = t_1;
                                        let _e2903 = v_colour_1;
                                        let _e2912 = (_e2900.xyz * (1.85f * pow(max(_e2903.xyz, vec3(0f)), vec3(1.35f))));
                                        t_1.x = _e2912.x;
                                        t_1.y = _e2912.y;
                                        t_1.z = _e2912.z;
                                    }
                                    let _e2919 = n_geom;
                                    n_14 = _e2919;
                                    let _e2926 = flags;
                                    let _e2931 = flags;
                                    let _e2936 = flags;
                                    let _e2944 = flags;
                                    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e2926 & kFlagNormalMap) != 0u)) && ((_e2931 & kFlagBillboard) == 0u)) && ((_e2936 & 12u) != 0u)) && ((_e2944 & kFlagRoadModulate) == 0u)) {
                                        {
                                            let _e2949 = flags;
                                            let _e2956 = flags;
                                            explicit_norm_b = (((_e2949 & 1081344u) == 0u) && ((_e2956 & kFlagWaterNormalB) != 0u));
                                            let _e2962 = explicit_norm_b;
                                            if _e2962 {
                                                {
                                                    spec_slot_is_norm_b = true;
                                                }
                                            } else {
                                                let _e2964 = flags;
                                                if ((_e2964 & kFlagSpecMap) != 0u) {
                                                    {
                                                        let _e2971 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                                                        sp_avg = _e2971;
                                                        let _e2973 = sp_avg;
                                                        let _e2977 = sp_avg;
                                                        let _e2982 = sp_avg;
                                                        let _e2990 = sp_avg;
                                                        if ((((_e2973.z < 0.001f) && (_e2977.w > 0.995f)) && (abs((_e2982.x - 0.5f)) < 0.2f)) && (abs((_e2990.y - 0.5f)) < 0.2f)) {
                                                            {
                                                                spec_slot_is_norm_b = true;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3000 = flags;
                                    let _e3005 = flags;
                                    let _e3010 = draw;
                                    if (((!(kEnvProbe) && ((_e3000 & kFlagNormalMap) != 0u)) && ((_e3005 & kFlagBillboard) == 0u)) && (_e3010.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e3016 = flags;
                                                if ((_e3016 & kFlagRoad) != 0u) {
                                                    local_46 = 36f;
                                                } else {
                                                    local_46 = 32f;
                                                }
                                                let _e3023 = local_46;
                                                local_48 = _e3023;
                                            } else {
                                                let _e3024 = flags;
                                                if ((_e3024 & kFlagRoad) != 0u) {
                                                    local_47 = 95f;
                                                } else {
                                                    local_47 = 75f;
                                                }
                                                let _e3031 = local_47;
                                                local_48 = _e3031;
                                            }
                                            let _e3033 = local_48;
                                            nm_near = _e3033;
                                            if kMobileFast {
                                                let _e3035 = flags;
                                                if ((_e3035 & kFlagRoad) != 0u) {
                                                    local_49 = 64f;
                                                } else {
                                                    local_49 = 56f;
                                                }
                                                let _e3042 = local_49;
                                                local_51 = _e3042;
                                            } else {
                                                let _e3043 = flags;
                                                if ((_e3043 & kFlagRoad) != 0u) {
                                                    local_50 = 165f;
                                                } else {
                                                    local_50 = 130f;
                                                }
                                                let _e3050 = local_50;
                                                local_51 = _e3050;
                                            }
                                            let _e3052 = local_51;
                                            nm_far = _e3052;
                                            let _e3055 = nm_near;
                                            let _e3056 = nm_far;
                                            let _e3057 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e3055, _e3056, _e3057));
                                            let _e3061 = fade_nm;
                                            if (_e3061 > 0.001f) {
                                                {
                                                    let _e3069 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e3069.shadow_bias.z > 0.5f));
                                                    let _e3076 = v_uv0_1;
                                                    let _e3077 = draw;
                                                    nm_uv = (_e3076 * _e3077.tint.xy);
                                                    let _e3082 = uv0_dx_quad;
                                                    let _e3083 = draw;
                                                    nm_dx = (_e3082 * _e3083.tint.xy);
                                                    let _e3088 = uv0_dy_quad;
                                                    let _e3089 = draw;
                                                    nm_dy = (_e3088 * _e3089.tint.xy);
                                                    let _e3095 = hex_global_nm;
                                                    if _e3095 {
                                                        {
                                                            let _e3096 = use_hex;
                                                            if _e3096 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3097 = hex_a;
                                                                            let _e3099 = hex_a;
                                                                            let _e3101 = hex_a;
                                                                            let _e3103 = nm_dx;
                                                                            let _e3104 = hex_rot_v(_e3101.cs1_, _e3103);
                                                                            let _e3105 = hex_a;
                                                                            let _e3107 = nm_dy;
                                                                            let _e3108 = hex_rot_v(_e3105.cs1_, _e3107);
                                                                            let _e3109 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3099.uv1_, _e3104, _e3108);
                                                                            let _e3116 = hex_rot_t(_e3097.cs1_, ((_e3109.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e3116;
                                                                            let _e3118 = hex_a;
                                                                            let _e3120 = hex_a;
                                                                            let _e3122 = hex_a;
                                                                            let _e3124 = nm_dx;
                                                                            let _e3125 = hex_rot_v(_e3122.cs2_, _e3124);
                                                                            let _e3126 = hex_a;
                                                                            let _e3128 = nm_dy;
                                                                            let _e3129 = hex_rot_v(_e3126.cs2_, _e3128);
                                                                            let _e3130 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3120.uv2_, _e3125, _e3129);
                                                                            let _e3137 = hex_rot_t(_e3118.cs2_, ((_e3130.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e3137;
                                                                            let _e3139 = hex_a;
                                                                            let _e3141 = hex_a;
                                                                            let _e3143 = hex_a;
                                                                            let _e3145 = nm_dx;
                                                                            let _e3146 = hex_rot_v(_e3143.cs3_, _e3145);
                                                                            let _e3147 = hex_a;
                                                                            let _e3149 = nm_dy;
                                                                            let _e3150 = hex_rot_v(_e3147.cs3_, _e3149);
                                                                            let _e3151 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3141.uv3_, _e3146, _e3150);
                                                                            let _e3158 = hex_rot_t(_e3139.cs3_, ((_e3151.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e3158;
                                                                            let _e3160 = _n1_;
                                                                            let _e3161 = hex_w_a;
                                                                            let _e3164 = _n2_;
                                                                            let _e3165 = hex_w_a;
                                                                            let _e3169 = _n3_;
                                                                            let _e3170 = hex_w_a;
                                                                            nm_dxy = (((_e3160 * _e3161.x) + (_e3164 * _e3165.y)) + (_e3169 * _e3170.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3176 = hex_blend;
                                                                    if (_e3176 < 0.999f) {
                                                                        {
                                                                            let _e3179 = nm_uv;
                                                                            let _e3180 = nm_dx;
                                                                            let _e3181 = nm_dy;
                                                                            let _e3182 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3179, _e3180, _e3181);
                                                                            let _e3189 = nm_dxy;
                                                                            let _e3190 = hex_blend;
                                                                            nm_dxy = mix(((_e3182.xy * 2f) - vec2(1f)), _e3189, vec2(_e3190));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3193 = nm_uv;
                                                                    let _e3194 = nm_dx;
                                                                    let _e3195 = nm_dy;
                                                                    let _e3196 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3193, _e3194, _e3195);
                                                                    nm_dxy = ((_e3196.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3203 = nm_uv;
                                                            let _e3204 = nm_dx;
                                                            let _e3205 = nm_dy;
                                                            let _e3206 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3203, _e3204, _e3205);
                                                            nm_dxy = ((_e3206.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3213 = n_geom;
                                                    let _e3214 = dp1_quad;
                                                    let _e3215 = dp2_quad;
                                                    let _e3216 = nm_dx;
                                                    let _e3217 = nm_dy;
                                                    let _e3218 = nm_dxy;
                                                    let _e3219 = perturb_normal_dxy_dp_duv(_e3213, _e3214, _e3215, _e3216, _e3217, _e3218);
                                                    np = _e3219;
                                                    let _e3223 = spec_slot_is_norm_b;
                                                    let _e3224 = layer_b_w;
                                                    if (_e3223 && (_e3224 > 0.01f)) {
                                                        {
                                                            let _e3228 = uv0_dx_quad;
                                                            let _e3229 = draw;
                                                            sb_dx = (_e3228 * _e3229.tint.zw);
                                                            let _e3234 = uv0_dy_quad;
                                                            let _e3235 = draw;
                                                            sb_dy = (_e3234 * _e3235.tint.zw);
                                                            let _e3241 = hex_global_nm;
                                                            let _e3242 = use_hex;
                                                            if (_e3241 && _e3242) {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e3244 = hex_b;
                                                                            let _e3246 = hex_b;
                                                                            let _e3248 = hex_b;
                                                                            let _e3250 = sb_dx;
                                                                            let _e3251 = hex_rot_v(_e3248.cs1_, _e3250);
                                                                            let _e3252 = hex_b;
                                                                            let _e3254 = sb_dy;
                                                                            let _e3255 = hex_rot_v(_e3252.cs1_, _e3254);
                                                                            let _e3256 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3246.uv1_, _e3251, _e3255);
                                                                            let _e3263 = hex_rot_t(_e3244.cs1_, ((_e3256.xy * 2f) - vec2(1f)));
                                                                            _n1_1 = _e3263;
                                                                            let _e3265 = hex_b;
                                                                            let _e3267 = hex_b;
                                                                            let _e3269 = hex_b;
                                                                            let _e3271 = sb_dx;
                                                                            let _e3272 = hex_rot_v(_e3269.cs2_, _e3271);
                                                                            let _e3273 = hex_b;
                                                                            let _e3275 = sb_dy;
                                                                            let _e3276 = hex_rot_v(_e3273.cs2_, _e3275);
                                                                            let _e3277 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3267.uv2_, _e3272, _e3276);
                                                                            let _e3284 = hex_rot_t(_e3265.cs2_, ((_e3277.xy * 2f) - vec2(1f)));
                                                                            _n2_1 = _e3284;
                                                                            let _e3286 = hex_b;
                                                                            let _e3288 = hex_b;
                                                                            let _e3290 = hex_b;
                                                                            let _e3292 = sb_dx;
                                                                            let _e3293 = hex_rot_v(_e3290.cs3_, _e3292);
                                                                            let _e3294 = hex_b;
                                                                            let _e3296 = sb_dy;
                                                                            let _e3297 = hex_rot_v(_e3294.cs3_, _e3296);
                                                                            let _e3298 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3288.uv3_, _e3293, _e3297);
                                                                            let _e3305 = hex_rot_t(_e3286.cs3_, ((_e3298.xy * 2f) - vec2(1f)));
                                                                            _n3_1 = _e3305;
                                                                            let _e3307 = _n1_1;
                                                                            let _e3308 = hex_w_b;
                                                                            let _e3311 = _n2_1;
                                                                            let _e3312 = hex_w_b;
                                                                            let _e3316 = _n3_1;
                                                                            let _e3317 = hex_w_b;
                                                                            nm_b_dxy = (((_e3307 * _e3308.x) + (_e3311 * _e3312.y)) + (_e3316 * _e3317.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                    let _e3323 = hex_blend;
                                                                    if (_e3323 < 0.999f) {
                                                                        {
                                                                            let _e3326 = uv_b_saved;
                                                                            let _e3327 = sb_dx;
                                                                            let _e3328 = sb_dy;
                                                                            let _e3329 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3326, _e3327, _e3328);
                                                                            let _e3336 = nm_b_dxy;
                                                                            let _e3337 = hex_blend;
                                                                            nm_b_dxy = mix(((_e3329.xy * 2f) - vec2(1f)), _e3336, vec2(_e3337));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3340 = uv_b_saved;
                                                                    let _e3341 = sb_dx;
                                                                    let _e3342 = sb_dy;
                                                                    let _e3343 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3340, _e3341, _e3342);
                                                                    nm_b_dxy = ((_e3343.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                            let _e3350 = n_geom;
                                                            let _e3351 = dp1_quad;
                                                            let _e3352 = dp2_quad;
                                                            let _e3353 = sb_dx;
                                                            let _e3354 = sb_dy;
                                                            let _e3355 = nm_b_dxy;
                                                            let _e3356 = perturb_normal_dxy_dp_duv(_e3350, _e3351, _e3352, _e3353, _e3354, _e3355);
                                                            np_b = _e3356;
                                                            let _e3358 = np;
                                                            np_h0_ = _e3358;
                                                            let _e3360 = np_b;
                                                            np_h1_ = _e3360;
                                                            let _e3362 = np_h0_;
                                                            let _e3363 = np_h1_;
                                                            let _e3364 = layer_b_w;
                                                            np_m = mix(_e3362, _e3363, vec3(_e3364));
                                                            let _e3368 = np_m;
                                                            let _e3369 = np_m;
                                                            np_l2_ = dot(_e3368, _e3369);
                                                            let _e3372 = np_l2_;
                                                            if (_e3372 > 0.000001f) {
                                                                let _e3375 = np_m;
                                                                let _e3376 = np_l2_;
                                                                local_52 = vec3<f32>((_e3375 * inverseSqrt(_e3376)));
                                                            } else {
                                                                let _e3380 = n_geom;
                                                                local_52 = _e3380;
                                                            }
                                                            let _e3382 = local_52;
                                                            np = _e3382;
                                                        }
                                                    }
                                                    let _e3383 = spec_slot_is_norm_b;
                                                    let _e3385 = flags;
                                                    let _e3390 = layer_b_w;
                                                    let _e3393 = layer_c_w;
                                                    if ((!(_e3383) && ((_e3385 & kFlagRoad) != 0u)) && ((_e3390 > 0.01f) || (_e3393 > 0.01f))) {
                                                        {
                                                            let _e3398 = nm_strength;
                                                            let _e3401 = layer_b_w;
                                                            let _e3405 = layer_c_w;
                                                            nm_strength = (_e3398 * (mix(1f, 0.58f, _e3401) * mix(1f, 0.45f, _e3405)));
                                                        }
                                                    }
                                                    let _e3409 = n_geom;
                                                    n_h0_ = _e3409;
                                                    let _e3411 = np;
                                                    n_h1_ = _e3411;
                                                    let _e3413 = n_h0_;
                                                    let _e3414 = n_h1_;
                                                    let _e3415 = fade_nm;
                                                    let _e3416 = nm_strength;
                                                    n_m = mix(_e3413, _e3414, vec3((_e3415 * _e3416)));
                                                    let _e3421 = n_m;
                                                    let _e3422 = n_m;
                                                    n_l2_ = dot(_e3421, _e3422);
                                                    let _e3425 = n_l2_;
                                                    if (_e3425 > 0.000001f) {
                                                        let _e3428 = n_m;
                                                        let _e3429 = n_l2_;
                                                        local_53 = vec3<f32>((_e3428 * inverseSqrt(_e3429)));
                                                    } else {
                                                        let _e3433 = n_geom;
                                                        local_53 = _e3433;
                                                    }
                                                    let _e3435 = local_53;
                                                    n_14 = _e3435;
                                                }
                                            }
                                        }
                                    }
                                    let _e3439 = flags;
                                    let _e3444 = spec_slot_is_norm_b;
                                    let _e3447 = flags;
                                    let _e3452 = flags;
                                    let _e3460 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3439 & kFlagSpecMap) != 0u)) && !(_e3444)) && ((_e3447 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3452 & 12u) != 0u)) && ((_e3460 & kFlagNormalMap) != 0u))));
                                    let _e3468 = has_real_spec;
                                    if _e3468 {
                                        {
                                            let _e3469 = v_uv0_1;
                                            let _e3470 = draw;
                                            sp_uv = (_e3469 * _e3470.tint.xy);
                                            let _e3475 = uv0_dx_quad;
                                            let _e3476 = draw;
                                            sp_dx = (_e3475 * _e3476.tint.xy);
                                            let _e3481 = uv0_dy_quad;
                                            let _e3482 = draw;
                                            sp_dy = (_e3481 * _e3482.tint.xy);
                                            let _e3490 = frame;
                                            let _e3496 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3490.shadow_bias.z > 0.5f)) && _e3496) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3498 = hex_a;
                                                            let _e3500 = hex_a;
                                                            let _e3502 = sp_dx;
                                                            let _e3503 = hex_rot_v(_e3500.cs1_, _e3502);
                                                            let _e3504 = hex_a;
                                                            let _e3506 = sp_dy;
                                                            let _e3507 = hex_rot_v(_e3504.cs1_, _e3506);
                                                            let _e3508 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3498.uv1_, _e3503, _e3507);
                                                            _s1_ = _e3508;
                                                            let _e3510 = hex_a;
                                                            let _e3512 = hex_a;
                                                            let _e3514 = sp_dx;
                                                            let _e3515 = hex_rot_v(_e3512.cs2_, _e3514);
                                                            let _e3516 = hex_a;
                                                            let _e3518 = sp_dy;
                                                            let _e3519 = hex_rot_v(_e3516.cs2_, _e3518);
                                                            let _e3520 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3510.uv2_, _e3515, _e3519);
                                                            _s2_ = _e3520;
                                                            let _e3522 = hex_a;
                                                            let _e3524 = hex_a;
                                                            let _e3526 = sp_dx;
                                                            let _e3527 = hex_rot_v(_e3524.cs3_, _e3526);
                                                            let _e3528 = hex_a;
                                                            let _e3530 = sp_dy;
                                                            let _e3531 = hex_rot_v(_e3528.cs3_, _e3530);
                                                            let _e3532 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3522.uv3_, _e3527, _e3531);
                                                            _s3_ = _e3532;
                                                            let _e3534 = _s1_;
                                                            let _e3535 = hex_w_a;
                                                            let _e3538 = _s2_;
                                                            let _e3539 = hex_w_a;
                                                            let _e3543 = _s3_;
                                                            let _e3544 = hex_w_a;
                                                            sp_sample = (((_e3534 * _e3535.x) + (_e3538 * _e3539.y)) + (_e3543 * _e3544.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                    let _e3550 = hex_blend;
                                                    if (_e3550 < 0.999f) {
                                                        {
                                                            let _e3553 = sp_uv;
                                                            let _e3554 = sp_dx;
                                                            let _e3555 = sp_dy;
                                                            let _e3556 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3553, _e3554, _e3555);
                                                            let _e3557 = sp_sample;
                                                            let _e3558 = hex_blend;
                                                            sp_sample = mix(_e3556, _e3557, vec4(_e3558));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3561 = sp_uv;
                                                    let _e3562 = sp_dx;
                                                    let _e3563 = sp_dy;
                                                    let _e3564 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3561, _e3562, _e3563);
                                                    sp_sample = _e3564;
                                                }
                                            }
                                            let _e3565 = sp_sample;
                                            spec_mask = dot(_e3565.xyz, vec3(0.3333f));
                                        }
                                    }
                                    let _e3576 = flags;
                                    if ((_e3576 & 1097776u) == 0u) {
                                        {
                                            let _e3589 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3589.params.w));
                                            let _e3595 = lmp;
                                            let _e3600 = lmp;
                                            if ((_e3595.y < -0.01f) && (_e3600.y >= -4.5f)) {
                                                {
                                                    let _e3606 = lmp;
                                                    refl_strength = -(_e3606.y);
                                                    let _e3609 = flags;
                                                    let _e3613 = lmp;
                                                    let _e3618 = lmp;
                                                    if ((((_e3609 & kFlagLightMap) != 0u) && (_e3613.x > 0.01f)) && (_e3618.x <= 6f)) {
                                                        let _e3623 = lmp;
                                                        lm_scale = _e3623.x;
                                                    }
                                                }
                                            } else {
                                                let _e3625 = flags;
                                                let _e3629 = lmp;
                                                let _e3634 = lmp;
                                                if ((((_e3625 & kFlagLightMap) != 0u) && (_e3629.x > 0.01f)) && (_e3634.x <= 6f)) {
                                                    {
                                                        let _e3639 = lmp;
                                                        lm_scale = _e3639.x;
                                                        let _e3641 = lmp;
                                                        let _e3645 = lmp;
                                                        if ((_e3641.y >= 0f) && (_e3645.y <= 0.5f)) {
                                                            let _e3650 = lmp;
                                                            ao_floor = _e3650.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3654 = flags;
                                    let _e3658 = flags;
                                    if (((_e3654 & kFlagAoMap) != 0u) && ((_e3658 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3663 = ao_floor;
                                            let _e3665 = ao_floor;
                                            let _e3667 = v_uv2_1;
                                            let _e3668 = textureSample(ao_map_tex, ao_map_smp, _e3667);
                                            ao = (_e3663 + ((1f - _e3665) * _e3668.y));
                                        }
                                    }
                                    let _e3672 = n_14;
                                    let _e3673 = sun_8;
                                    ndl = max(dot(_e3672, _e3673), 0f);
                                    let _e3680 = flags;
                                    is_bb_shadow = ((_e3680 & kFlagBillboard) != 0u);
                                    let _e3685 = shadow_scale;
                                    let _e3688 = is_bb_shadow;
                                    let _e3689 = ndl;
                                    if ((_e3685 > 0.001f) && (_e3688 || (_e3689 > 0f))) {
                                        {
                                            let _e3694 = v_position_1;
                                            let _e3695 = is_bb_shadow;
                                            if _e3695 {
                                                let _e3696 = up_10;
                                                local_54 = _e3696;
                                            } else {
                                                let _e3697 = n_geom;
                                                local_54 = _e3697;
                                            }
                                            let _e3699 = local_54;
                                            let _e3700 = is_bb_shadow;
                                            let _e3702 = blend_2;
                                            let _e3707 = blend_2;
                                            let _e3710 = is_bb_shadow;
                                            let _e3712 = eye_dist;
                                            let _e3717 = sun_shadow(_e3694, _e3699, (!(_e3700) && (_e3702 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3707 == kCoverage)) || _e3710) || (kMobileFast && (_e3712 > 32f))));
                                            s_val = _e3717;
                                            let _e3719 = is_bb_shadow;
                                            if _e3719 {
                                                let _e3722 = s_val;
                                                local_55 = mix(0.32f, 1f, _e3722);
                                            } else {
                                                let _e3724 = s_val;
                                                local_55 = _e3724;
                                            }
                                            let _e3726 = local_55;
                                            raw_shade = _e3726;
                                        }
                                    }
                                    let _e3728 = raw_shade;
                                    let _e3729 = shadow_scale;
                                    shade = mix(1f, _e3728, _e3729);
                                    let _e3732 = frame;
                                    if (_e3732.sun_color.w >= 0f) {
                                        let _e3737 = frame;
                                        local_56 = max(_e3737.car_light_top.w, 0.01f);
                                    } else {
                                        local_56 = 1f;
                                    }
                                    let _e3744 = local_56;
                                    ibl_amb = _e3744;
                                    let _e3746 = flags;
                                    let _e3755 = flags;
                                    is_prop_pix = (((_e3746 & 896u) != 0u) && ((_e3755 & kFlagBillboard) == 0u));
                                    let _e3761 = is_prop_pix;
                                    if _e3761 {
                                        let _e3763 = sky_col;
                                        let _e3766 = gnd_col;
                                        local_57 = ((0.7f * _e3763) + (0.3f * _e3766));
                                    } else {
                                        let _e3769 = gnd_col;
                                        let _e3770 = sky_col;
                                        let _e3773 = n_14;
                                        let _e3774 = up_10;
                                        local_57 = mix(_e3769, _e3770, vec3((0.5f + (0.5f * dot(_e3773, _e3774)))));
                                    }
                                    let _e3781 = local_57;
                                    hemi_amb = _e3781;
                                    let _e3783 = draw;
                                    let _e3786 = draw;
                                    emissive_force = clamp(((_e3783.params.z - floor((_e3786.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e3799 = flags;
                                    has_lm = ((_e3799 & kFlagLightMap) != 0u);
                                    let _e3804 = flags;
                                    has_em = ((_e3804 & kFlagEmissiveMap) != 0u);
                                    let _e3812 = has_lm;
                                    if _e3812 {
                                        {
                                            let _e3813 = frame;
                                            let _e3816 = emissive_force;
                                            lm_gain = max(_e3813.sky_color.w, _e3816);
                                            let _e3819 = lm_gain;
                                            if (_e3819 > 0.002f) {
                                                {
                                                    let _e3822 = v_uv2_1;
                                                    let _e3823 = sample_light_map_clamp(_e3822);
                                                    let _e3825 = lm_gain;
                                                    let _e3826 = lm_scale;
                                                    lm_irrad = (_e3823.xyz * (_e3825 * _e3826));
                                                }
                                            }
                                        }
                                    }
                                    let _e3829 = blend_2;
                                    let _e3831 = flags;
                                    let _e3841 = flags;
                                    is_terrain_or_road = (((_e3829 == kOpaque) && ((_e3831 & 1048588u) != 0u)) && ((_e3841 & 229424u) == 0u));
                                    let _e3856 = is_terrain_or_road;
                                    let _e3857 = v_colour_1;
                                    if (_e3856 && (_e3857.w < 0.995f)) {
                                        let _e3862 = v_colour_1;
                                        let _e3864 = v_colour_1;
                                        local_58 = (_e3862.w * _e3864.w);
                                    } else {
                                        local_58 = 1f;
                                    }
                                    let _e3869 = local_58;
                                    vcol_a_dark = _e3869;
                                    let _e3871 = t_1;
                                    let _e3873 = vcol_a_dark;
                                    albedo_shaded = (_e3871.xyz * _e3873);
                                    let _e3876 = sun_col;
                                    let _e3877 = ndl;
                                    let _e3879 = shade;
                                    let _e3881 = hemi_amb;
                                    let _e3883 = ao;
                                    let _e3885 = lm_irrad;
                                    light = (((((_e3876 * _e3877) * _e3879) + _e3881) * _e3883) + _e3885);
                                    let _e3888 = albedo_shaded;
                                    let _e3889 = light;
                                    let _e3891 = draw;
                                    colour_4 = ((_e3888 * _e3889) * _e3891.up.w);
                                    let _e3896 = flags;
                                    is_tree_foliage = ((_e3896 & 393216u) == 393216u);
                                    let _e3906 = flags;
                                    let _e3910 = is_tree_foliage;
                                    is_foliage_sss = (((_e3906 & kFlagBillboard) != 0u) || _e3910);
                                    let _e3913 = is_foliage_sss;
                                    if _e3913 {
                                        {
                                            let _e3914 = up_10;
                                            let _e3915 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3914, _e3915), 0f, 1f);
                                            let _e3923 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3923);
                                            let _e3926 = sss_vis;
                                            if (_e3926 > 0.001f) {
                                                {
                                                    let _e3929 = view;
                                                    let _e3930 = sun_8;
                                                    bs_d = clamp(dot(_e3929, -(_e3930)), 0f, 1f);
                                                    let _e3937 = bs_d;
                                                    let _e3938 = bs_d;
                                                    let _e3940 = bs_d;
                                                    back_scatter = ((_e3937 * _e3938) * _e3940);
                                                    let _e3943 = n_14;
                                                    let _e3945 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3943), _e3945) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3955 = flags;
                                                    if ((_e3955 & kFlagBillboard) != 0u) {
                                                        local_59 = 0.42f;
                                                    } else {
                                                        local_59 = 0.3f;
                                                    }
                                                    let _e3962 = local_59;
                                                    let _e3963 = sss_vis;
                                                    sss_gain = (_e3962 * _e3963);
                                                    let _e3966 = t_1;
                                                    let _e3973 = sun_col;
                                                    let _e3975 = back_scatter;
                                                    let _e3978 = rim_wrap;
                                                    let _e3985 = shade;
                                                    let _e3988 = sss_gain;
                                                    let _e3990 = ao;
                                                    fol_sss = ((((((_e3966.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3973) * ((_e3975 * 0.72f) + (_e3978 * 0.28f))) * mix(0.25f, 1f, _e3985)) * _e3988) * _e3990);
                                                    let _e3993 = colour_4;
                                                    let _e3994 = fol_sss;
                                                    let _e3995 = draw;
                                                    colour_4 = (_e3993 + (_e3994 * _e3995.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4008 = flags;
                                    let _e4013 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e4008 & kFlagRoad) != 0u)) && ((_e4013 & kFlagBillboard) == 0u));
                                    let _e4019 = is_road_pix;
                                    if _e4019 {
                                        {
                                            let _e4020 = t_1;
                                            let _e4022 = t_1;
                                            rb_ratio = (_e4020.x / max(_e4022.z, 0.02f));
                                            let _e4028 = t_1;
                                            let _e4030 = t_1;
                                            gb_ratio = (_e4028.y / max(_e4030.z, 0.02f));
                                            let _e4036 = t_1;
                                            let _e4038 = t_1;
                                            rg_ratio = (_e4036.x / max(_e4038.y, 0.02f));
                                            let _e4046 = rb_ratio;
                                            let _e4050 = gb_ratio;
                                            let _e4056 = rg_ratio;
                                            ochre_mask = ((smoothstep(1.35f, 1.9f, _e4046) * smoothstep(1.12f, 1.45f, _e4050)) * (1f - smoothstep(1.75f, 2.35f, _e4056)));
                                            let _e4061 = has_real_spec;
                                            if _e4061 {
                                                let _e4062 = ochre_mask;
                                                local_60 = (_e4062 * 0.35f);
                                            } else {
                                                let _e4065 = ochre_mask;
                                                local_60 = _e4065;
                                            }
                                            let _e4067 = local_60;
                                            dirt_road = _e4067;
                                            let _e4071 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e4071));
                                            let _e4077 = layer_b_w;
                                            let _e4081 = layer_c_w;
                                            let _e4084 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e4077) * mix(1f, 0.26f, _e4081)) * _e4084);
                                            let _e4088 = layer_b_w;
                                            let _e4092 = layer_c_w;
                                            let _e4097 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e4088) * mix(1f, 0.22f, _e4092)) * mix(1f, 0.35f, _e4097));
                                            if kEnableSsr {
                                                let _e4102 = spec_mask;
                                                let _e4105 = road_spec_mod;
                                                let _e4107 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e4102)) * _e4105) * _e4107), 0.02f, 0.44f);
                                            }
                                            let _e4115 = up_10;
                                            let _e4116 = sun_8;
                                            let _e4120 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e4115, _e4116)) * (1f - clamp(_e4120.sky_color.w, 0f, 1f)));
                                            let _e4129 = road_day;
                                            if (_e4129 > 0.001f) {
                                                {
                                                    let _e4132 = n_14;
                                                    let _e4133 = view;
                                                    nv_road = clamp(dot(_e4132, _e4133), 0f, 1f);
                                                    let _e4139 = view;
                                                    let _e4141 = n_14;
                                                    road_refl_dir = reflect(-(_e4139), _e4141);
                                                    let _e4144 = road_refl_dir;
                                                    let _e4145 = sun_8;
                                                    rs_dot = max(dot(_e4144, _e4145), 0f);
                                                    let _e4150 = rs_dot;
                                                    let _e4151 = rs_dot;
                                                    rs2_ = (_e4150 * _e4151);
                                                    if kMobileFast {
                                                        let _e4154 = rs2_;
                                                        let _e4155 = rs2_;
                                                        local_61 = (_e4154 * _e4155);
                                                    } else {
                                                        let _e4157 = rs_dot;
                                                        local_61 = pow(_e4157, 4.5f);
                                                    }
                                                    let _e4161 = local_61;
                                                    road_sun_align = _e4161;
                                                    let _e4163 = sky_col;
                                                    let _e4164 = ibl_amb;
                                                    let _e4168 = frame;
                                                    let _e4174 = frame;
                                                    let _e4179 = sun_col;
                                                    let _e4183 = road_sun_align;
                                                    road_env_col = mix((((_e4163 * _e4164) * 1.15f) + (_e4168.fog_color.xyz * 0.35f)), max((_e4174.fog_scatter.xyz * 1.45f), (_e4179 * 0.85f)), vec3(_e4183));
                                                    let _e4188 = nv_road;
                                                    omv_rd = (1f - _e4188);
                                                    let _e4191 = omv_rd;
                                                    let _e4192 = omv_rd;
                                                    omv_rd2_ = (_e4191 * _e4192);
                                                    let _e4197 = omv_rd2_;
                                                    let _e4198 = omv_rd2_;
                                                    let _e4202 = road_layer_spec;
                                                    let _e4204 = road_spec_mod;
                                                    let _e4208 = shade;
                                                    let _e4211 = ao;
                                                    let _e4213 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e4197 * _e4198))) * _e4202) * _e4204) * mix(0.45f, 1f, _e4208)) * _e4211) * _e4213);
                                                    let _e4216 = colour_4;
                                                    let _e4217 = road_env_col;
                                                    let _e4218 = road_env_fres;
                                                    let _e4220 = draw;
                                                    colour_4 = (_e4216 + ((_e4217 * _e4218) * _e4220.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4229 = refl_strength;
                                    let _e4233 = flags;
                                    if (((kWorldPassMode != 2i) && (_e4229 > 0.01f)) && ((_e4233 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4240 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e4240, 0f, 1f)));
                                            let _e4246 = is_road_pix;
                                            if (kEnableSsr && !(_e4246)) {
                                                let _e4251 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e4251)), 0.3f, 0.68f);
                                            }
                                            let _e4257 = n_14;
                                            let _e4258 = view;
                                            nv_r = clamp(dot(_e4257, _e4258), 0f, 1f);
                                            let _e4264 = view;
                                            let _e4266 = n_14;
                                            r_dir_1 = reflect(-(_e4264), _e4266);
                                            let _e4269 = r_dir_1;
                                            let _e4270 = up_10;
                                            r_up_1 = dot(_e4269, _e4270);
                                            let _e4273 = r_up_1;
                                            if (_e4273 < 0.04f) {
                                                let _e4276 = r_dir_1;
                                                let _e4277 = up_10;
                                                let _e4279 = r_up_1;
                                                r_dir_1 = normalize((_e4276 + (_e4277 * (0.04f - _e4279))));
                                            }
                                            let _e4286 = refl_strength;
                                            refl_mip = mix(2.5f, 1.2f, clamp((_e4286 * 0.45f), 0f, 1f));
                                            let _e4294 = frame;
                                            if (_e4294.shadow_far_bias.z > 0.5f) {
                                                let _e4299 = r_dir_1;
                                                let _e4300 = render_to_game_dir(_e4299);
                                                let _e4301 = refl_mip;
                                                let _e4302 = textureSampleLevel(environment_tex, environment_smp, _e4300, _e4301);
                                                let _e4305 = sanitize_hdr(_e4302.xyz, 32f);
                                                local_62 = _e4305;
                                            } else {
                                                let _e4306 = gnd_col;
                                                let _e4307 = sky_col;
                                                let _e4311 = r_dir_1;
                                                let _e4312 = up_10;
                                                let _e4317 = ibl_amb;
                                                local_62 = (mix(_e4306, _e4307, vec3(smoothstep(-0.08f, 0.35f, dot(_e4311, _e4312)))) * _e4317);
                                            }
                                            let _e4320 = local_62;
                                            env_refl = _e4320;
                                            let _e4322 = n_14;
                                            let _e4323 = up_10;
                                            up_fac = clamp(((dot(_e4322, _e4323) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4333 = gnd_col;
                                            let _e4334 = sky_col;
                                            let _e4337 = up_fac;
                                            let _e4342 = ibl_amb;
                                            bounce_floor = ((mix(_e4333, _e4334, vec3((0.25f + (0.55f * _e4337)))) * _e4342) * 0.72f);
                                            let _e4347 = env_refl;
                                            let _e4348 = bounce_floor;
                                            env_refl = max(_e4347, _e4348);
                                            let _e4351 = nv_r;
                                            omv_r = (1f - _e4351);
                                            let _e4356 = omv_r;
                                            let _e4357 = omv_r;
                                            let _e4359 = omv_r;
                                            let _e4363 = refl_mask;
                                            let _e4365 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4356 * _e4357) * _e4359))) * _e4363) * clamp((_e4365 * 0.42f), 0.18f, 0.88f));
                                            let _e4373 = hemi_amb;
                                            let _e4376 = up_fac;
                                            let _e4380 = refl_mask;
                                            satin_sheen = ((_e4373 * (0.07f + (0.08f * _e4376))) * _e4380);
                                            let _e4383 = colour_4;
                                            let _e4384 = env_refl;
                                            let _e4385 = fres_refl;
                                            let _e4389 = shade;
                                            let _e4392 = satin_sheen;
                                            let _e4394 = ao;
                                            let _e4396 = draw;
                                            colour_4 = (_e4383 + (((((_e4384 * _e4385) * mix(0.62f, 1f, _e4389)) + _e4392) * _e4394) * _e4396.up.w));
                                        }
                                    }
                                    let _e4401 = ndl;
                                    let _e4404 = flags;
                                    if ((_e4401 > 0f) && ((_e4404 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4409 = n_14;
                                            n_hp = _e4409;
                                            let _e4411 = view;
                                            v_hp = _e4411;
                                            let _e4413 = sun_8;
                                            s_hp = _e4413;
                                            let _e4415 = v_hp;
                                            let _e4416 = s_hp;
                                            let _e4417 = safe_half_vec(_e4415, _e4416);
                                            h_v = _e4417;
                                            let _e4419 = n_hp;
                                            let _e4420 = v_hp;
                                            nv_s = clamp(dot(_e4419, _e4420), 0f, 1f);
                                            let _e4427 = nv_s;
                                            omv_s = (1f - _e4427);
                                            let _e4430 = omv_s;
                                            let _e4431 = omv_s;
                                            omv_s2_ = (_e4430 * _e4431);
                                            let _e4434 = is_road_pix;
                                            if _e4434 {
                                                {
                                                    let _e4439 = flags;
                                                    if ((_e4439 & 16400u) == 0u) {
                                                        {
                                                            let _e4446 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4446.params.w));
                                                            let _e4452 = rp;
                                                            let _e4456 = rp;
                                                            let _e4461 = rp;
                                                            let _e4466 = rp;
                                                            if ((((_e4452.x > 0.01f) && (_e4456.x <= 4f)) && (_e4461.y >= 4f)) && (_e4466.y <= 256f)) {
                                                                {
                                                                    let _e4471 = rp;
                                                                    road_spec_scale = _e4471.x;
                                                                    let _e4473 = rp;
                                                                    road_gloss = _e4473.y;
                                                                }
                                                            }
                                                        }
                                                    }
                                                    if kMobileFast {
                                                        local_63 = 48f;
                                                    } else {
                                                        local_63 = 96f;
                                                    }
                                                    let _e4478 = local_63;
                                                    let _e4480 = eye_dist;
                                                    aa_gloss_cap = mix(_e4478, 18f, clamp((_e4480 / 90f), 0f, 1f));
                                                    let _e4488 = road_gloss;
                                                    let _e4489 = road_layer_gloss;
                                                    let _e4493 = aa_gloss_cap;
                                                    eff_gloss = min(max((_e4488 * _e4489), 6f), _e4493);
                                                    if kMobileFast {
                                                        let _e4498 = omv_s2_;
                                                        let _e4499 = omv_s2_;
                                                        local_64 = (_e4498 * _e4499);
                                                    } else {
                                                        let _e4501 = omv_s;
                                                        local_64 = pow(_e4501, 3.5f);
                                                    }
                                                    let _e4505 = local_64;
                                                    fres_r = (0.05f + (0.42f * _e4505));
                                                    let _e4509 = n_hp;
                                                    let _e4510 = h_v;
                                                    nh_r = clamp(dot(_e4509, _e4510), 0f, 1f);
                                                    let _e4518 = ndl;
                                                    let _e4522 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4518) * mix(0.55f, 1f, _e4522));
                                                    let _e4526 = nh_r;
                                                    let _e4527 = eff_gloss;
                                                    let _e4528 = safe_spec_pow(_e4526, _e4527);
                                                    let _e4531 = nh_r;
                                                    let _e4532 = eff_gloss;
                                                    let _e4537 = safe_spec_pow(_e4531, max((_e4532 * 0.18f), 3.5f));
                                                    let _e4541 = road_spec_scale;
                                                    let _e4545 = road_layer_spec;
                                                    let _e4547 = fres_r;
                                                    let _e4549 = spec_mask;
                                                    let _e4551 = road_spec_mod;
                                                    let _e4553 = road_sun_vis;
                                                    let _e4555 = shade;
                                                    spec_r = (((((((((_e4528 * 0.68f) + (_e4537 * 0.26f)) * (_e4541 / 0.72f)) * _e4545) * _e4547) * _e4549) * _e4551) * _e4553) * _e4555);
                                                    let _e4558 = spec_r;
                                                    if kMobileFast {
                                                        local_65 = 1.15f;
                                                    } else {
                                                        local_65 = 2.2f;
                                                    }
                                                    let _e4562 = local_65;
                                                    spec_r = min(_e4558, _e4562);
                                                    let _e4564 = colour_4;
                                                    let _e4565 = sun_col;
                                                    let _e4566 = spec_r;
                                                    let _e4569 = draw;
                                                    colour_4 = (_e4564 + ((_e4565 * f32(_e4566)) * _e4569.up.w));
                                                }
                                            } else {
                                                let _e4576 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4576 > 0.01f)) {
                                                    {
                                                        let _e4580 = n_hp;
                                                        let _e4581 = h_v;
                                                        nh_g = clamp(dot(_e4580, _e4581), 0f, 1f);
                                                        let _e4589 = omv_s2_;
                                                        let _e4590 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4589 * _e4590)));
                                                        let _e4595 = nh_g;
                                                        let _e4597 = safe_spec_pow(_e4595, 6.5f);
                                                        let _e4600 = nh_g;
                                                        let _e4602 = safe_spec_pow(_e4600, 36f);
                                                        let _e4606 = fres_g;
                                                        let _e4608 = refl_mask;
                                                        let _e4610 = ndl;
                                                        let _e4612 = shade;
                                                        spec_g = ((((((_e4597 * 0.42f) + (_e4602 * 0.48f)) * _e4606) * _e4608) * _e4610) * _e4612);
                                                        let _e4615 = colour_4;
                                                        let _e4616 = sun_col;
                                                        let _e4617 = spec_g;
                                                        let _e4620 = draw;
                                                        colour_4 = (_e4615 + ((_e4616 * f32(_e4617)) * _e4620.up.w));
                                                    }
                                                } else {
                                                    let _e4625 = has_real_spec;
                                                    if _e4625 {
                                                        {
                                                            let _e4628 = layer_b_w;
                                                            let _e4632 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4628) * mix(1f, 0.36f, _e4632));
                                                            let _e4638 = layer_b_w;
                                                            let _e4641 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4638 * 0.72f) + (_e4641 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4652 = spec_mask;
                                                                let _e4655 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4652)) * _e4655), 0f, 0.13f);
                                                            }
                                                            let _e4662 = omv_s2_;
                                                            let _e4663 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4662 * _e4663)));
                                                            let _e4668 = n_hp;
                                                            let _e4669 = h_v;
                                                            let _e4671 = terrain_layer_gloss;
                                                            let _e4672 = safe_spec_pow(dot(_e4668, _e4669), _e4671);
                                                            let _e4673 = fres;
                                                            let _e4675 = spec_mask;
                                                            let _e4677 = terrain_layer_spec;
                                                            let _e4679 = ndl;
                                                            let _e4681 = shade;
                                                            spec = ((((((_e4672 * _e4673) * _e4675) * _e4677) * _e4679) * _e4681) * 0.22f);
                                                            let _e4686 = colour_4;
                                                            let _e4687 = sun_col;
                                                            let _e4688 = spec;
                                                            let _e4691 = draw;
                                                            colour_4 = (_e4686 + ((_e4687 * f32(_e4688)) * _e4691.up.w));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if kMobileFast {
                                        if (kWorldPassMode == 2i) {
                                            local_66 = 2i;
                                        } else {
                                            local_66 = 4i;
                                        }
                                        let _e4701 = local_66;
                                        local_67 = _e4701;
                                    } else {
                                        local_67 = 24i;
                                    }
                                    let _e4704 = local_67;
                                    hl_cap = _e4704;
                                    let _e4706 = headlights;
                                    let _e4712 = hl_cap;
                                    hl_count = min(i32((_e4706.count_night.x + 0.5f)), _e4712);
                                    let _e4715 = headlights;
                                    hl_night = _e4715.count_night.y;
                                    if (kWorldPassMode == 2i) {
                                        local_68 = 42f;
                                    } else {
                                        local_68 = 75f;
                                    }
                                    let _e4724 = local_68;
                                    hl_max_dist = _e4724;
                                    let _e4727 = hl_count;
                                    let _e4731 = hl_night;
                                    if kMobileFast {
                                        local_69 = 0.02f;
                                    } else {
                                        local_69 = 0.004f;
                                    }
                                    let _e4735 = local_69;
                                    let _e4739 = eye_dist;
                                    let _e4740 = hl_max_dist;
                                    let _e4742 = flags;
                                    if (((!(kEnvProbe) && (_e4727 > 0i)) && (_e4731 > _e4735)) && (!(kMobileFast) || ((_e4739 < _e4740) && ((_e4742 & kFlagBillboard) == 0u)))) {
                                        {
                                            loop {
                                                let _e4754 = i_5;
                                                let _e4755 = hl_count;
                                                if !((_e4754 < _e4755)) {
                                                    break;
                                                }
                                                {
                                                    let _e4761 = i_5;
                                                    let _e4764 = headlights.beams[_e4761];
                                                    origin_1 = _e4764.origin_range.xyz;
                                                    let _e4768 = i_5;
                                                    let _e4771 = headlights.beams[_e4768];
                                                    range_1 = _e4771.origin_range.w;
                                                    let _e4775 = v_position_1;
                                                    let _e4776 = origin_1;
                                                    to_p_1 = (_e4775 - _e4776);
                                                    let _e4779 = to_p_1;
                                                    let _e4780 = to_p_1;
                                                    d2_1 = dot(_e4779, _e4780);
                                                    let _e4783 = d2_1;
                                                    let _e4784 = range_1;
                                                    let _e4785 = range_1;
                                                    let _e4788 = d2_1;
                                                    if ((_e4783 >= (_e4784 * _e4785)) || (_e4788 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4792 = i_5;
                                                    let _e4795 = headlights.beams[_e4792];
                                                    bdir_1 = _e4795.dir_power.xyz;
                                                    let _e4799 = to_p_1;
                                                    let _e4800 = bdir_1;
                                                    fwd_dot = dot(_e4799, _e4800);
                                                    let _e4803 = fwd_dot;
                                                    if (_e4803 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4806 = i_5;
                                                    let _e4809 = headlights.beams[_e4806];
                                                    let _e4811 = v_position_1;
                                                    c_15 = (_e4809.proj * vec4<f32>(_e4811.x, _e4811.y, _e4811.z, 1f));
                                                    let _e4819 = c_15;
                                                    if (_e4819.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4823 = c_15;
                                                    let _e4825 = c_15;
                                                    buv_1 = (((_e4823.xy / vec2(_e4825.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4835 = buv_1;
                                                    let _e4839 = buv_1;
                                                    let _e4844 = buv_1;
                                                    let _e4849 = buv_1;
                                                    if ((((_e4835.x <= 0f) || (_e4839.x >= 1f)) || (_e4844.y <= 0f)) || (_e4849.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4854 = buv_1;
                                                    let _e4855 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4854);
                                                    ck_1 = _e4855;
                                                    let _e4857 = ck_1;
                                                    let _e4859 = ck_1;
                                                    let _e4862 = ck_1;
                                                    let _e4865 = ck_1;
                                                    pattern_1 = (max(max(_e4857.x, _e4859.y), _e4862.z) * max(_e4865.w, 0.25f));
                                                    let _e4871 = d2_1;
                                                    dist_1 = sqrt(_e4871);
                                                    let _e4875 = dist_1;
                                                    let _e4876 = range_1;
                                                    att_1 = pow(clamp((1f - (_e4875 / _e4876)), 0f, 1f), 1.35f);
                                                    let _e4887 = buv_1;
                                                    let _e4893 = buv_1;
                                                    let _e4900 = buv_1;
                                                    let _e4907 = buv_1;
                                                    edge_1 = (((smoothstep(0f, 0.08f, _e4887.x) * (1f - smoothstep(0.92f, 1f, _e4893.x))) * smoothstep(0f, 0.08f, _e4900.y)) * (1f - smoothstep(0.92f, 1f, _e4907.y)));
                                                    let _e4913 = n_14;
                                                    let _e4914 = to_p_1;
                                                    let _e4916 = dist_1;
                                                    nl_hl_1 = dot(_e4913, vec3<f32>((-(_e4914) / vec3(_e4916))));
                                                    let _e4925 = nl_hl_1;
                                                    let _e4929 = nl_hl_1;
                                                    facing_1 = (smoothstep(-0.05f, 0.02f, _e4925) * mix(0.35f, 1f, clamp(_e4929, 0f, 1f)));
                                                    let _e4936 = hl_sum;
                                                    let _e4937 = i_5;
                                                    let _e4940 = headlights.beams[_e4937];
                                                    let _e4943 = pattern_1;
                                                    let _e4945 = att_1;
                                                    let _e4947 = edge_1;
                                                    let _e4949 = facing_1;
                                                    let _e4951 = i_5;
                                                    let _e4954 = headlights.beams[_e4951];
                                                    hl_sum = (_e4936 + (((((_e4940.color.xyz * _e4943) * _e4945) * _e4947) * _e4949) * _e4954.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4758 = i_5;
                                                    i_5 = (_e4758 + 1i);
                                                }
                                            }
                                            let _e4959 = colour_4;
                                            let _e4960 = albedo_shaded;
                                            let _e4961 = hl_sum;
                                            let _e4963 = hl_night;
                                            let _e4965 = draw;
                                            colour_4 = (_e4959 + (((_e4960 * _e4961) * _e4963) * _e4965.up.w));
                                        }
                                    }
                                    if kMobileFast {
                                        local_70 = 2i;
                                    } else {
                                        local_70 = 6i;
                                    }
                                    let _e4973 = local_70;
                                    dyn_cap = _e4973;
                                    let _e4975 = frame;
                                    let _e4982 = dyn_cap;
                                    dyn_count = clamp(i32((_e4975.dyn_light_meta.x + 0.5f)), 0i, _e4982);
                                    let _e4986 = dyn_count;
                                    let _e4990 = flags;
                                    if ((!(kEnvProbe) && (_e4986 > 0i)) && ((_e4990 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e5001 = is_road_pix;
                                            if _e5001 {
                                                local_71 = 24f;
                                            } else {
                                                local_71 = 14f;
                                            }
                                            let _e5005 = local_71;
                                            w_spec_pow = _e5005;
                                            let _e5007 = is_road_pix;
                                            if _e5007 {
                                                let _e5009 = road_layer_spec;
                                                let _e5011 = road_spec_mod;
                                                let _e5013 = spec_mask;
                                                local_74 = (((0.28f * _e5009) * _e5011) * _e5013);
                                            } else {
                                                let _e5015 = refl_strength;
                                                if (_e5015 > 0.01f) {
                                                    let _e5019 = refl_mask;
                                                    local_73 = (0.35f * _e5019);
                                                } else {
                                                    let _e5021 = has_real_spec;
                                                    if _e5021 {
                                                        let _e5023 = spec_mask;
                                                        local_72 = (0.12f * _e5023);
                                                    } else {
                                                        local_72 = 0f;
                                                    }
                                                    let _e5027 = local_72;
                                                    local_73 = _e5027;
                                                }
                                                let _e5029 = local_73;
                                                local_74 = _e5029;
                                            }
                                            let _e5031 = local_74;
                                            w_spec_gain = _e5031;
                                            loop {
                                                let _e5035 = i_6;
                                                let _e5036 = dyn_count;
                                                if !((_e5035 < _e5036)) {
                                                    break;
                                                }
                                                {
                                                    let _e5042 = i_6;
                                                    let _e5045 = frame.dyn_light_pos[_e5042];
                                                    lpos = _e5045.xyz;
                                                    let _e5048 = i_6;
                                                    let _e5051 = frame.dyn_light_pos[_e5048];
                                                    radius = max(_e5051.w, 0.5f);
                                                    let _e5056 = lpos;
                                                    let _e5057 = v_position_1;
                                                    to_l = (_e5056 - _e5057);
                                                    let _e5060 = to_l;
                                                    let _e5061 = to_l;
                                                    d2_2 = dot(_e5060, _e5061);
                                                    let _e5064 = radius;
                                                    let _e5065 = radius;
                                                    r2_ = (_e5064 * _e5065);
                                                    let _e5068 = d2_2;
                                                    let _e5069 = r2_;
                                                    let _e5071 = d2_2;
                                                    if ((_e5068 >= _e5069) || (_e5071 < 0.0001f)) {
                                                        continue;
                                                    }
                                                    let _e5075 = d2_2;
                                                    dist_2 = sqrt(_e5075);
                                                    let _e5078 = to_l;
                                                    let _e5079 = dist_2;
                                                    L = vec3<f32>((_e5078 / vec3(_e5079)));
                                                    let _e5084 = n_14;
                                                    let _e5085 = L;
                                                    ndl_l = max(dot(_e5084, _e5085), 0f);
                                                    let _e5090 = ndl_l;
                                                    if (_e5090 <= 0.001f) {
                                                        continue;
                                                    }
                                                    let _e5093 = d2_2;
                                                    let _e5094 = r2_;
                                                    ratio = f32((_e5093 / _e5094));
                                                    let _e5099 = ratio;
                                                    let _e5100 = ratio;
                                                    win = clamp((1f - (_e5099 * _e5100)), 0f, 1f);
                                                    let _e5107 = win;
                                                    let _e5108 = win;
                                                    let _e5112 = d2_2;
                                                    att_2 = ((_e5107 * _e5108) / f32((1f + (0.28f * _e5112))));
                                                    let _e5118 = i_6;
                                                    let _e5121 = frame.dyn_light_col[_e5118];
                                                    let _e5123 = att_2;
                                                    lcol = (_e5121.xyz * _e5123);
                                                    let _e5126 = dyn_diff;
                                                    let _e5127 = lcol;
                                                    let _e5128 = ndl_l;
                                                    dyn_diff = (_e5126 + (_e5127 * _e5128));
                                                    let _e5132 = w_spec_gain;
                                                    if (!(kMobileFast) && (_e5132 > 0.005f)) {
                                                        {
                                                            let _e5136 = L;
                                                            let _e5137 = view;
                                                            let _e5138 = safe_half_vec(_e5136, _e5137);
                                                            H_l = _e5138;
                                                            let _e5140 = n_14;
                                                            let _e5141 = H_l;
                                                            nh_l = clamp(dot(_e5140, _e5141), 0f, 1f);
                                                            let _e5147 = i_6;
                                                            let _e5150 = frame.dyn_light_col[_e5147];
                                                            spec_s = max(_e5150.w, 0f);
                                                            let _e5155 = dyn_spec;
                                                            let _e5156 = lcol;
                                                            let _e5157 = nh_l;
                                                            let _e5158 = w_spec_pow;
                                                            let _e5159 = safe_spec_pow(_e5157, _e5158);
                                                            let _e5162 = w_spec_gain;
                                                            let _e5163 = ndl_l;
                                                            let _e5165 = spec_s;
                                                            dyn_spec = (_e5155 + ((_e5156 * f32(_e5159)) * ((_e5162 * _e5163) * _e5165)));
                                                        }
                                                    }
                                                }
                                                continuing {
                                                    let _e5039 = i_6;
                                                    i_6 = (_e5039 + 1i);
                                                }
                                            }
                                            let _e5169 = colour_4;
                                            let _e5170 = albedo_shaded;
                                            let _e5171 = dyn_diff;
                                            let _e5173 = dyn_spec;
                                            let _e5175 = ao;
                                            let _e5177 = draw;
                                            colour_4 = (_e5169 + ((((_e5170 * _e5171) + _e5173) * _e5175) * _e5177.up.w));
                                        }
                                    }
                                    let _e5182 = has_em;
                                    if _e5182 {
                                        {
                                            let _e5183 = v_emissive_thresh_1;
                                            let _e5184 = frame;
                                            lit_flag = step(_e5183, _e5184.sky_color.w);
                                            let _e5189 = lit_flag;
                                            let _e5190 = emissive_force;
                                            em_gain = max(_e5189, _e5190);
                                            let _e5193 = em_gain;
                                            if (_e5193 > 0.002f) {
                                                {
                                                    let _e5196 = v_uv0_1;
                                                    let _e5197 = draw;
                                                    em_uv = (_e5196 * _e5197.tint.xy);
                                                    let _e5202 = has_lm;
                                                    if _e5202 {
                                                        let _e5203 = em_uv;
                                                        let _e5204 = textureSample(layer_c_tex, layer_c_smp, _e5203);
                                                        local_75 = _e5204.xyz;
                                                    } else {
                                                        let _e5206 = em_uv;
                                                        let _e5207 = textureSample(light_map_tex, light_map_smp, _e5206);
                                                        local_75 = _e5207.xyz;
                                                    }
                                                    let _e5210 = local_75;
                                                    em = _e5210;
                                                    let _e5212 = colour_4;
                                                    let _e5213 = em;
                                                    let _e5214 = em_gain;
                                                    let _e5218 = draw;
                                                    colour_4 = (_e5212 + (((_e5213 * _e5214) * 1.6f) * _e5218.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e5225 = frame;
                                    let _e5232 = has_lm;
                                    let _e5233 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e5225.ground_color.w < -0.5f)) && (_e5232 || _e5233)) {
                                        {
                                            let _e5236 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e5236.params.w));
                                            let _e5242 = frame;
                                            amb = _e5242.ambient_color.xyz;
                                            let _e5246 = has_lm;
                                            if _e5246 {
                                                {
                                                    let _e5247 = flags;
                                                    if ((_e5247 & kFlagAoMap) != 0u) {
                                                        let _e5251 = v_uv2_1;
                                                        let _e5252 = textureSample(ao_map_tex, ao_map_smp, _e5251);
                                                        local_76 = _e5252.y;
                                                    } else {
                                                        local_76 = 1f;
                                                    }
                                                    let _e5256 = local_76;
                                                    ao_i = _e5256;
                                                    let _e5258 = t_1;
                                                    let _e5260 = ip;
                                                    let _e5263 = v_uv2_1;
                                                    let _e5264 = sample_light_map_clamp(_e5263);
                                                    let _e5266 = ao_i;
                                                    let _e5269 = amb;
                                                    colour_4 = ((_e5258.xyz * _e5260.x) * (_e5264.xyz + ((_e5266 + 0.05f) * _e5269)));
                                                    let _e5273 = has_em;
                                                    if _e5273 {
                                                        let _e5274 = colour_4;
                                                        let _e5275 = v_uv0_1;
                                                        let _e5276 = draw;
                                                        let _e5280 = textureSample(layer_c_tex, layer_c_smp, (_e5275 * _e5276.tint.xy));
                                                        let _e5282 = ip;
                                                        colour_4 = (_e5274 + (_e5280.xyz * _e5282.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e5286 = t_1;
                                                    let _e5288 = ip;
                                                    let _e5291 = amb;
                                                    let _e5293 = v_uv0_1;
                                                    let _e5294 = draw;
                                                    let _e5298 = textureSample(light_map_tex, light_map_smp, (_e5293 * _e5294.tint.xy));
                                                    let _e5300 = ip;
                                                    colour_4 = (((_e5286.xyz * _e5288.x) * _e5291) + (_e5298.xyz * _e5300.x));
                                                }
                                            }
                                            let _e5304 = colour_4;
                                            let _e5305 = draw;
                                            colour_4 = (_e5304 * _e5305.up.w);
                                        }
                                    }
                                    let _e5309 = colour_4;
                                    let _e5310 = eye_dist;
                                    let _e5311 = view;
                                    let _e5313 = up_10;
                                    let _e5314 = sun_8;
                                    let _e5315 = apply_haze_dir(_e5309, _e5310, -(_e5311), _e5313, _e5314);
                                    colour_4 = _e5315;
                                    let _e5322 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e5322 == kCoverage))) {
                                        {
                                            let _e5326 = a2c_alpha;
                                            alpha = _e5326;
                                        }
                                    } else {
                                        let _e5329 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e5329 == kAlpha)) {
                                            {
                                                let _e5332 = flags;
                                                let _e5336 = flags;
                                                if (((_e5332 & kFlagVertexFade) != 0u) && ((_e5336 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e5341 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e5341.params.w));
                                                        let _e5347 = v_uv0_1;
                                                        let _e5348 = draw;
                                                        let _e5352 = textureSample(splat_map_tex, splat_map_smp, (_e5347 * _e5348.tint.zw));
                                                        mask_s = _e5352;
                                                        let _e5354 = c4_;
                                                        if (_e5354.y < 0f) {
                                                            {
                                                                let _e5358 = mask_s;
                                                                if (_e5358.w < 0.99f) {
                                                                    let _e5362 = mask_s;
                                                                    local_77 = _e5362.w;
                                                                } else {
                                                                    let _e5364 = mask_s;
                                                                    local_77 = dot(_e5364.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5370 = local_77;
                                                                mask_val = _e5370;
                                                                let _e5372 = t_1;
                                                                let _e5374 = mask_val;
                                                                let _e5378 = v_colour_1;
                                                                alpha = ((_e5372.w * _e5374) * smoothstep(0.02f, 0.98f, clamp(_e5378.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e5385 = mask_s;
                                                                if (_e5385.w < 0.99f) {
                                                                    let _e5389 = mask_s;
                                                                    local_78 = _e5389.w;
                                                                } else {
                                                                    let _e5391 = mask_s;
                                                                    local_78 = dot(_e5391.xyz, vec3(0.3333f));
                                                                }
                                                                let _e5397 = local_78;
                                                                noise_v = _e5397;
                                                                let _e5399 = c4_;
                                                                gain = min(abs(_e5399.x), 3.5f);
                                                                let _e5405 = c4_;
                                                                namp = min(abs(_e5405.y), 2.5f);
                                                                let _e5412 = gain;
                                                                let _e5413 = v_colour_1;
                                                                let _e5419 = namp;
                                                                let _e5420 = noise_v;
                                                                fade = clamp(((0.5f + (_e5412 * (_e5413.w - 0.5f))) - (_e5419 * (_e5420 - 0.5f))), 0f, 1f);
                                                                let _e5429 = t_1;
                                                                let _e5431 = fade;
                                                                alpha = (_e5429.w * _e5431);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e5433 = flags;
                                                    if ((_e5433 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e5438 = v_colour_1;
                                                            let _e5447 = eye_dist;
                                                            alpha = ((1f - clamp(_e5438.z, 0f, 1f)) * (1f - smoothstep(100f, 200f, f32(_e5447))));
                                                        }
                                                    } else {
                                                        let _e5452 = flags;
                                                        if ((_e5452 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e5456 = t_1;
                                                                alpha = clamp(_e5456.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e5461 = t_1;
                                                                let _e5463 = flags;
                                                                if ((_e5463 & kFlagVertexFade) != 0u) {
                                                                    let _e5467 = v_colour_1;
                                                                    local_79 = _e5467.x;
                                                                } else {
                                                                    let _e5469 = v_colour_1;
                                                                    local_79 = _e5469.w;
                                                                }
                                                                let _e5472 = local_79;
                                                                alpha = (_e5461.w * _e5472);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5474 = colour_4;
                                    let _e5475 = out_rgb(_e5474);
                                    encoded_2 = _e5475;
                                    let _e5477 = blend_2;
                                    if (_e5477 == kAlpha) {
                                        {
                                            let _e5479 = encoded_2;
                                            let _e5480 = alpha;
                                            let _e5481 = (_e5479 * _e5480);
                                            let _e5482 = alpha;
                                            out_color = vec4<f32>(_e5481.x, _e5481.y, _e5481.z, _e5482);
                                            return;
                                        }
                                    } else {
                                        let _e5487 = blend_2;
                                        if ((_e5487 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5490 = encoded_2;
                                                let _e5491 = surf_gloss;
                                                out_color = vec4<f32>(_e5490.x, _e5490.y, _e5490.z, _e5491);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5496 = encoded_2;
                                                let _e5497 = alpha;
                                                out_color = vec4<f32>(_e5496.x, _e5496.y, _e5496.z, _e5497);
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
