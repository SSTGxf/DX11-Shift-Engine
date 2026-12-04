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
    var local_17: vec3<f32>;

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
        local_17 = vec3<f32>((_e301 * inverseSqrt(_e302)));
    } else {
        let _e306 = n_5;
        local_17 = _e306;
    }
    let _e308 = local_17;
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
    var n_12: vec3<f32>;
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
    var local_36: vec3<f32>;
    var n_h0_: vec3<f32>;
    var n_h1_: vec3<f32>;
    var n_m: vec3<f32>;
    var n_l2_: f32;
    var local_37: vec3<f32>;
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
    var local_38: vec3<f32>;
    var s_val: f32;
    var local_39: f32;
    var shade: f32;
    var local_40: f32;
    var ibl_amb: f32;
    var is_prop_pix: bool;
    var local_41: vec3<f32>;
    var hemi_amb: vec3<f32>;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_irrad: vec3<f32> = vec3(0f);
    var lm_gain: f32;
    var is_terrain_or_road: bool;
    var local_42: f32;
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
    var local_43: f32;
    var dirt_road: f32;
    var road_asphalt_w: f32;
    var road_day: f32;
    var nv_road: f32;
    var road_refl_dir: vec3<f32>;
    var rs_dot: f32;
    var rs2_: f32;
    var local_44: f32;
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
    var local_45: vec3<f32>;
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
    var local_46: f32;
    var aa_gloss_cap: f32;
    var eff_gloss: f32;
    var local_47: f32;
    var fres_r: f32;
    var nh_r: f32;
    var road_sun_vis: f32;
    var spec_r: f32;
    var local_48: f32;
    var nh_g: f32;
    var fres_g: f32;
    var spec_g: f32;
    var terrain_layer_spec: f32;
    var terrain_layer_gloss: f32;
    var fres: f32;
    var spec: f32;
    var local_49: i32;
    var local_50: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_51: f32;
    var hl_max_dist: f32;
    var local_52: f32;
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
    var local_53: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var dyn_spec: vec3<f32> = vec3(0f);
    var local_54: f32;
    var w_spec_pow: f32;
    var local_55: f32;
    var local_56: f32;
    var local_57: f32;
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
    var local_58: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_59: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var encoded: vec3<f32>;

    let _e198 = draw;
    blend_1 = u32((_e198.params.x + 0.5f));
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
    let _e268 = draw;
    up_10 = normalize(_e268.up.xyz);
    let _e273 = draw;
    sun_8 = normalize(_e273.sun.xyz);
    let _e278 = frame;
    let _e281 = v_position_1;
    to_eye = (_e278.eye.xyz - _e281);
    let _e284 = to_eye;
    eye_dist = length(_e284);
    let _e287 = to_eye;
    let _e288 = eye_dist;
    view = vec3<f32>((_e287 / vec3(max(_e288, 0.0001f))));
    let _e296 = v_normal_1;
    let _e297 = v_normal_1;
    if (dot(_e296, _e297) > 0.00000001f) {
        {
            let _e301 = v_normal_1;
            n_geom = normalize(_e301);
        }
    } else {
        {
            let _e303 = dp1_quad;
            let _e304 = dp2_quad;
            fn_ = cross(_e303, _e304);
            let _e307 = fn_;
            let _e308 = fn_;
            if (dot(_e307, _e308) > 0.0000000001f) {
                let _e312 = fn_;
                local_22 = vec3<f32>(normalize(_e312));
            } else {
                let _e315 = up_10;
                local_22 = _e315;
            }
            let _e317 = local_22;
            n_geom = _e317;
        }
    }
    let _e318 = blend_1;
    let _e320 = flags;
    let _e325 = flags;
    let _e330 = n_geom;
    let _e331 = view;
    if ((((_e318 == kCoverage) || ((_e320 & kFlagAnimFlag) != 0u)) && ((_e325 & kFlagBillboard) == 0u)) && (dot(_e330, _e331) < 0f)) {
        {
            let _e336 = n_geom;
            n_geom = -(_e336);
        }
    }
    let _e338 = frame;
    if (_e338.sun_color.w >= 0f) {
        let _e343 = frame;
        local_23 = _e343.sun_color.xyz;
    } else {
        local_23 = kSunColour;
    }
    let _e347 = local_23;
    sun_col = _e347;
    let _e349 = frame;
    if (_e349.sun_color.w >= 0f) {
        let _e354 = frame;
        local_24 = _e354.sky_color.xyz;
    } else {
        local_24 = kSkyColour;
    }
    let _e358 = local_24;
    sky_col = _e358;
    let _e360 = frame;
    if (_e360.sun_color.w >= 0f) {
        let _e365 = frame;
        local_25 = _e365.ground_color.xyz;
    } else {
        local_25 = kGroundColour;
    }
    let _e369 = local_25;
    gnd_col = _e369;
    let _e371 = frame;
    if (_e371.sun_color.w >= 0f) {
        let _e376 = frame;
        local_26 = clamp(_e376.sun_color.w, 0f, 1f);
    } else {
        let _e382 = frame;
        local_26 = clamp(_e382.shadow.z, 0f, 1f);
    }
    let _e389 = local_26;
    shadow_scale = _e389;
    let _e408 = v_uv0_1;
    let _e409 = draw;
    uv_b_saved = (_e408 * _e409.tint.zw);
    let _e425 = flags;
    if ((_e425 & kFlagTextured) != 0u) {
        {
            let _e436 = frame;
            hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e436.shadow_bias.z > 0.5f));
            let _e443 = hex_global;
            let _e444 = flags;
            let _e452 = flags;
            if ((_e443 && ((_e444 & 12u) != 0u)) && ((_e452 & 1048608u) == 0u)) {
                {
                    let _e462 = n_geom;
                    let _e463 = up_10;
                    ny_w = smoothstep(0.72f, 0.84f, abs(dot(_e462, _e463)));
                    let _e471 = eye_dist;
                    dist_w = (1f - smoothstep(180f, 220f, f32(_e471)));
                    let _e476 = ny_w;
                    let _e477 = dist_w;
                    hex_blend = (_e476 * _e477);
                }
            }
            let _e479 = hex_blend;
            use_hex = (_e479 > 0.001f);
            let _e482 = v_uv0_1;
            let _e483 = draw;
            uv_a = (_e482 * _e483.tint.xy);
            let _e488 = hex_global;
            if _e488 {
                {
                    let _e489 = uv0_dx_quad;
                    let _e490 = draw;
                    uv_a_dx = (_e489 * _e490.tint.xy);
                    let _e495 = uv0_dy_quad;
                    let _e496 = draw;
                    uv_a_dy = (_e495 * _e496.tint.xy);
                    let _e501 = use_hex;
                    if _e501 {
                        {
                            loop {
                                {
                                    let _e503 = uv_a;
                                    let _e506 = hex_tile_setup(_e503, (&_bw));
                                    hex_a = _e506;
                                    let _e507 = hex_a;
                                    let _e509 = hex_a;
                                    let _e511 = uv_a_dx;
                                    let _e512 = hex_rot_v(_e509.cs1_, _e511);
                                    let _e513 = hex_a;
                                    let _e515 = uv_a_dy;
                                    let _e516 = hex_rot_v(_e513.cs1_, _e515);
                                    let _e517 = textureSampleGrad(albedo_tex, albedo_smp, _e507.uv1_, _e512, _e516);
                                    _c1_ = _e517;
                                    let _e519 = hex_a;
                                    let _e521 = hex_a;
                                    let _e523 = uv_a_dx;
                                    let _e524 = hex_rot_v(_e521.cs2_, _e523);
                                    let _e525 = hex_a;
                                    let _e527 = uv_a_dy;
                                    let _e528 = hex_rot_v(_e525.cs2_, _e527);
                                    let _e529 = textureSampleGrad(albedo_tex, albedo_smp, _e519.uv2_, _e524, _e528);
                                    _c2_ = _e529;
                                    let _e531 = hex_a;
                                    let _e533 = hex_a;
                                    let _e535 = uv_a_dx;
                                    let _e536 = hex_rot_v(_e533.cs3_, _e535);
                                    let _e537 = hex_a;
                                    let _e539 = uv_a_dy;
                                    let _e540 = hex_rot_v(_e537.cs3_, _e539);
                                    let _e541 = textureSampleGrad(albedo_tex, albedo_smp, _e531.uv3_, _e536, _e540);
                                    _c3_ = _e541;
                                    let _e543 = _c1_;
                                    let _e544 = _c2_;
                                    let _e545 = _c3_;
                                    let _e546 = _bw;
                                    let _e547 = hex_tile_weights(_e543, _e544, _e545, _e546);
                                    hex_w_a = _e547;
                                    let _e548 = _c1_;
                                    let _e549 = hex_w_a;
                                    let _e552 = _c2_;
                                    let _e553 = hex_w_a;
                                    let _e557 = _c3_;
                                    let _e558 = hex_w_a;
                                    t_1 = (((_e548 * _e549.x) + (_e552 * _e553.y)) + (_e557 * _e558.z));
                                }
                                if true {
                                    break;
                                }
                            }
                            let _e564 = hex_blend;
                            if (_e564 < 0.999f) {
                                {
                                    let _e567 = uv_a;
                                    let _e568 = uv_a_dx;
                                    let _e569 = uv_a_dy;
                                    let _e570 = textureSampleGrad(albedo_tex, albedo_smp, _e567, _e568, _e569);
                                    let _e571 = t_1;
                                    let _e572 = hex_blend;
                                    t_1 = mix(_e570, _e571, vec4(_e572));
                                }
                            }
                        }
                    } else {
                        {
                            let _e575 = uv_a;
                            let _e576 = uv_a_dx;
                            let _e577 = uv_a_dy;
                            let _e578 = textureSampleGrad(albedo_tex, albedo_smp, _e575, _e576, _e577);
                            t_1 = _e578;
                        }
                    }
                }
            } else {
                {
                    let _e579 = uv_a;
                    let _e580 = textureSample(albedo_tex, albedo_smp, _e579);
                    t_1 = _e580;
                }
            }
            let _e583 = flags;
            if ((kWorldPassMode != 2i) && ((_e583 & 12u) != 0u)) {
                {
                    let _e591 = v_uv0_1;
                    let _e592 = draw;
                    uv_b = (_e591 * _e592.tint.zw);
                    let _e597 = uv_b;
                    uv_b_saved = _e597;
                    let _e599 = hex_global;
                    if _e599 {
                        {
                            let _e600 = uv0_dx_quad;
                            let _e601 = draw;
                            uv_b_dx = (_e600 * _e601.tint.zw);
                            let _e606 = uv0_dy_quad;
                            let _e607 = draw;
                            uv_b_dy = (_e606 * _e607.tint.zw);
                            let _e612 = use_hex;
                            if _e612 {
                                {
                                    loop {
                                        {
                                            let _e614 = uv_b;
                                            let _e617 = hex_tile_setup(_e614, (&_bw_1));
                                            hex_b = _e617;
                                            let _e618 = hex_b;
                                            let _e620 = hex_b;
                                            let _e622 = uv_b_dx;
                                            let _e623 = hex_rot_v(_e620.cs1_, _e622);
                                            let _e624 = hex_b;
                                            let _e626 = uv_b_dy;
                                            let _e627 = hex_rot_v(_e624.cs1_, _e626);
                                            let _e628 = textureSampleGrad(layer_b_tex, layer_b_smp, _e618.uv1_, _e623, _e627);
                                            _c1_1 = _e628;
                                            let _e630 = hex_b;
                                            let _e632 = hex_b;
                                            let _e634 = uv_b_dx;
                                            let _e635 = hex_rot_v(_e632.cs2_, _e634);
                                            let _e636 = hex_b;
                                            let _e638 = uv_b_dy;
                                            let _e639 = hex_rot_v(_e636.cs2_, _e638);
                                            let _e640 = textureSampleGrad(layer_b_tex, layer_b_smp, _e630.uv2_, _e635, _e639);
                                            _c2_1 = _e640;
                                            let _e642 = hex_b;
                                            let _e644 = hex_b;
                                            let _e646 = uv_b_dx;
                                            let _e647 = hex_rot_v(_e644.cs3_, _e646);
                                            let _e648 = hex_b;
                                            let _e650 = uv_b_dy;
                                            let _e651 = hex_rot_v(_e648.cs3_, _e650);
                                            let _e652 = textureSampleGrad(layer_b_tex, layer_b_smp, _e642.uv3_, _e647, _e651);
                                            _c3_1 = _e652;
                                            let _e654 = _c1_1;
                                            let _e655 = _c2_1;
                                            let _e656 = _c3_1;
                                            let _e657 = _bw_1;
                                            let _e658 = hex_tile_weights(_e654, _e655, _e656, _e657);
                                            hex_w_b = _e658;
                                            let _e659 = _c1_1;
                                            let _e660 = hex_w_b;
                                            let _e663 = _c2_1;
                                            let _e664 = hex_w_b;
                                            let _e668 = _c3_1;
                                            let _e669 = hex_w_b;
                                            b_2 = (((_e659 * _e660.x) + (_e663 * _e664.y)) + (_e668 * _e669.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e675 = hex_blend;
                                    if (_e675 < 0.999f) {
                                        {
                                            let _e678 = uv_b;
                                            let _e679 = uv_b_dx;
                                            let _e680 = uv_b_dy;
                                            let _e681 = textureSampleGrad(layer_b_tex, layer_b_smp, _e678, _e679, _e680);
                                            let _e682 = b_2;
                                            let _e683 = hex_blend;
                                            b_2 = mix(_e681, _e682, vec4(_e683));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e686 = uv_b;
                                    let _e687 = uv_b_dx;
                                    let _e688 = uv_b_dy;
                                    let _e689 = textureSampleGrad(layer_b_tex, layer_b_smp, _e686, _e687, _e688);
                                    b_2 = _e689;
                                }
                            }
                        }
                    } else {
                        {
                            let _e690 = uv_b;
                            let _e691 = textureSample(layer_b_tex, layer_b_smp, _e690);
                            b_2 = _e691;
                        }
                    }
                    let _e692 = flags;
                    if ((_e692 & kFlagSplat) != 0u) {
                        {
                            let _e696 = v_uv1_1;
                            let _e697 = textureSample(splat_map_tex, splat_map_smp, _e696);
                            sp = _e697;
                            let _e699 = sp;
                            layer_b_w = clamp(_e699.x, 0f, 1f);
                            let _e704 = t_1;
                            let _e705 = b_2;
                            let _e706 = layer_b_w;
                            t_1 = mix(_e704, _e705, vec4(_e706));
                            let _e709 = flags;
                            if ((_e709 & kFlagLayerC) != 0u) {
                                {
                                    let _e713 = draw;
                                    tc = unpack2x16float(bitcast<u32>(_e713.params.w));
                                    let _e719 = tc;
                                    if (abs(_e719.x) < 0.0001f) {
                                        let _e725 = draw;
                                        tc.x = _e725.tint.z;
                                    }
                                    let _e728 = tc;
                                    if (abs(_e728.y) < 0.0001f) {
                                        let _e734 = draw;
                                        tc.y = _e734.tint.w;
                                    }
                                    let _e737 = v_uv0_1;
                                    let _e738 = tc;
                                    uv_c = (_e737 * _e738);
                                    let _e742 = hex_global;
                                    if _e742 {
                                        {
                                            let _e743 = uv0_dx_quad;
                                            let _e744 = tc;
                                            uv_c_dx = (_e743 * _e744);
                                            let _e747 = uv0_dy_quad;
                                            let _e748 = tc;
                                            uv_c_dy = (_e747 * _e748);
                                            let _e751 = use_hex;
                                            if _e751 {
                                                {
                                                    loop {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e755 = uv_c;
                                                                    let _e758 = hex_tile_setup(_e755, (&_bw_2));
                                                                    _hs = _e758;
                                                                    let _e759 = _hs;
                                                                    let _e761 = _hs;
                                                                    let _e763 = uv_c_dx;
                                                                    let _e764 = hex_rot_v(_e761.cs1_, _e763);
                                                                    let _e765 = _hs;
                                                                    let _e767 = uv_c_dy;
                                                                    let _e768 = hex_rot_v(_e765.cs1_, _e767);
                                                                    let _e769 = textureSampleGrad(layer_c_tex, layer_c_smp, _e759.uv1_, _e764, _e768);
                                                                    _c1_2 = _e769;
                                                                    let _e771 = _hs;
                                                                    let _e773 = _hs;
                                                                    let _e775 = uv_c_dx;
                                                                    let _e776 = hex_rot_v(_e773.cs2_, _e775);
                                                                    let _e777 = _hs;
                                                                    let _e779 = uv_c_dy;
                                                                    let _e780 = hex_rot_v(_e777.cs2_, _e779);
                                                                    let _e781 = textureSampleGrad(layer_c_tex, layer_c_smp, _e771.uv2_, _e776, _e780);
                                                                    _c2_2 = _e781;
                                                                    let _e783 = _hs;
                                                                    let _e785 = _hs;
                                                                    let _e787 = uv_c_dx;
                                                                    let _e788 = hex_rot_v(_e785.cs3_, _e787);
                                                                    let _e789 = _hs;
                                                                    let _e791 = uv_c_dy;
                                                                    let _e792 = hex_rot_v(_e789.cs3_, _e791);
                                                                    let _e793 = textureSampleGrad(layer_c_tex, layer_c_smp, _e783.uv3_, _e788, _e792);
                                                                    _c3_2 = _e793;
                                                                    let _e795 = _c1_2;
                                                                    let _e796 = _c2_2;
                                                                    let _e797 = _c3_2;
                                                                    let _e798 = _bw_2;
                                                                    let _e799 = hex_tile_weights(_e795, _e796, _e797, _e798);
                                                                    _hw = _e799;
                                                                    let _e800 = _c1_2;
                                                                    let _e801 = _hw;
                                                                    let _e804 = _c2_2;
                                                                    let _e805 = _hw;
                                                                    let _e809 = _c3_2;
                                                                    let _e810 = _hw;
                                                                    c_11 = (((_e800 * _e801.x) + (_e804 * _e805.y)) + (_e809 * _e810.z));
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
                                                    let _e818 = hex_blend;
                                                    if (_e818 < 0.999f) {
                                                        {
                                                            let _e821 = uv_c;
                                                            let _e822 = uv_c_dx;
                                                            let _e823 = uv_c_dy;
                                                            let _e824 = textureSampleGrad(layer_c_tex, layer_c_smp, _e821, _e822, _e823);
                                                            let _e825 = c_11;
                                                            let _e826 = hex_blend;
                                                            c_11 = mix(_e824, _e825, vec4(_e826));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e829 = uv_c;
                                                    let _e830 = uv_c_dx;
                                                    let _e831 = uv_c_dy;
                                                    let _e832 = textureSampleGrad(layer_c_tex, layer_c_smp, _e829, _e830, _e831);
                                                    c_11 = _e832;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e833 = uv_c;
                                            let _e834 = textureSample(layer_c_tex, layer_c_smp, _e833);
                                            c_11 = _e834;
                                        }
                                    }
                                    let _e835 = sp;
                                    let _e837 = c_11;
                                    wc = clamp((_e835.y * _e837.w), 0f, 1f);
                                    let _e844 = wc;
                                    layer_c_w = _e844;
                                    let _e845 = t_1;
                                    let _e846 = c_11;
                                    let _e847 = wc;
                                    t_1 = mix(_e845, _e846, vec4(_e847));
                                }
                            }
                        }
                    } else {
                        {
                            let _e854 = eye_dist;
                            let _e859 = flags;
                            let _e864 = flags;
                            if (((!(kEnvProbe) && (!(kMobileFast) || (_e854 < 50f))) && ((_e859 & kFlagRoad) != 0u)) && ((_e864 & kFlagRoadNoise) != 0u)) {
                                {
                                    let _e869 = v_uv0_1;
                                    let _e872 = textureSample(splat_map_tex, splat_map_smp, (_e869 * 0.5f));
                                    road_noise_luma = dot(_e872.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                    let _e879 = road_noise_luma;
                                    noise_edge = ((_e879 - 0.5f) * 0.3f);
                                }
                            }
                            let _e884 = v_colour_1;
                            raw_b = clamp(_e884.x, 0f, 1f);
                            let _e892 = raw_b;
                            let _e897 = raw_b;
                            edge_mask_b = (smoothstep(0f, 0.12f, _e892) * (1f - smoothstep(0.88f, 1f, _e897)));
                            let _e902 = raw_b;
                            let _e903 = noise_edge;
                            let _e904 = edge_mask_b;
                            layer_b_w = clamp((_e902 + (_e903 * _e904)), 0f, 1f);
                            let _e910 = t_1;
                            let _e911 = b_2;
                            let _e912 = layer_b_w;
                            t_1 = mix(_e910, _e911, vec4(_e912));
                            let _e915 = flags;
                            let _e919 = flags;
                            if (((_e915 & kFlagRoad) != 0u) && ((_e919 & kFlagLayerC) != 0u)) {
                                {
                                    let _e924 = draw;
                                    tc_1 = unpack2x16float(bitcast<u32>(_e924.params.w));
                                    let _e930 = tc_1;
                                    if (abs(_e930.x) < 0.0001f) {
                                        let _e936 = draw;
                                        tc_1.x = _e936.tint.z;
                                    }
                                    let _e939 = tc_1;
                                    if (abs(_e939.y) < 0.0001f) {
                                        let _e945 = draw;
                                        tc_1.y = _e945.tint.w;
                                    }
                                    let _e948 = v_uv0_1;
                                    let _e949 = tc_1;
                                    let _e951 = textureSample(layer_c_tex, layer_c_smp, (_e948 * _e949));
                                    c_12 = _e951;
                                    let _e953 = v_colour_1;
                                    raw_c = clamp(_e953.y, 0f, 1f);
                                    let _e961 = raw_c;
                                    let _e966 = raw_c;
                                    edge_mask_c = (smoothstep(0f, 0.12f, _e961) * (1f - smoothstep(0.88f, 1f, _e966)));
                                    let _e971 = raw_c;
                                    let _e972 = noise_edge;
                                    let _e973 = edge_mask_c;
                                    layer_c_w = clamp((_e971 + (_e972 * _e973)), 0f, 1f);
                                    let _e979 = t_1;
                                    let _e980 = c_12;
                                    let _e981 = layer_c_w;
                                    t_1 = mix(_e979, _e980, vec4(_e981));
                                }
                            }
                        }
                    }
                }
            }
            let _e988 = flags;
            if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e988 & kFlagRoad) != 0u)) {
                {
                    let _e993 = flags;
                    let _e998 = eye_dist;
                    if (((_e993 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e998 < 50f))) {
                        {
                            let _e1003 = road_noise_luma;
                            if (_e1003 >= 0f) {
                                let _e1006 = road_noise_luma;
                                local_27 = _e1006;
                            } else {
                                let _e1007 = v_uv0_1;
                                let _e1010 = textureSample(splat_map_tex, splat_map_smp, (_e1007 * 0.5f));
                                local_27 = dot(_e1010.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                            }
                            let _e1018 = local_27;
                            rn_spec = _e1018;
                            let _e1020 = road_spec_mod;
                            let _e1023 = rn_spec;
                            road_spec_mod = (_e1020 * mix(0.88f, 1.12f, _e1023));
                        }
                    }
                    let _e1026 = flags;
                    let _e1031 = eye_dist;
                    if (((_e1026 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e1031 < 85f))) {
                        {
                            let _e1036 = v_uv1_1;
                            let _e1037 = textureSample(spec_map_tex, spec_map_smp, _e1036);
                            r_mod = _e1037.xyz;
                            let _e1040 = t_1;
                            let _e1042 = t_1;
                            let _e1048 = r_mod;
                            let _e1055 = (_e1042.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e1048), vec3(0.75f), vec3(1.22f)));
                            t_1.x = _e1055.x;
                            t_1.y = _e1055.y;
                            t_1.z = _e1055.z;
                            let _e1062 = road_spec_mod;
                            let _e1065 = r_mod;
                            road_spec_mod = (_e1062 * mix(0.86f, 1.14f, dot(_e1065, vec3(0.3333f))));
                        }
                    }
                }
            }
            let _e1071 = flags;
            if ((_e1071 & kFlagVertexLit) != 0u) {
                {
                    let _e1075 = v_colour_1;
                    vc = max(_e1075.xyz, vec3(0f));
                    let _e1081 = t_1;
                    let _e1083 = t_1;
                    if kMobileFast {
                        let _e1085 = vc;
                        let _e1086 = vc;
                        local_28 = (_e1085 * _e1086);
                    } else {
                        let _e1088 = vc;
                        local_28 = pow(_e1088, vec3(2.2f));
                    }
                    let _e1093 = local_28;
                    let _e1094 = (_e1083.xyz * _e1093);
                    t_1.x = _e1094.x;
                    t_1.y = _e1094.y;
                    t_1.z = _e1094.z;
                }
            }
        }
    } else {
        let _e1101 = flags;
        if ((_e1101 & kFlagVertexLit) != 0u) {
            {
                let _e1105 = v_colour_1;
                vc_1 = max(_e1105.xyz, vec3(0f));
                if kMobileFast {
                    let _e1111 = vc_1;
                    let _e1112 = vc_1;
                    local_29 = (_e1111 * _e1112);
                } else {
                    let _e1114 = vc_1;
                    local_29 = pow(_e1114, vec3(2.2f));
                }
                let _e1119 = local_29;
                let _e1120 = draw;
                let _e1123 = (_e1119 * _e1120.tint.xyz);
                let _e1124 = v_colour_1;
                t_1 = vec4<f32>(_e1123.x, _e1123.y, _e1123.z, _e1124.w);
            }
        } else {
            {
                let _e1130 = draw;
                let _e1132 = _e1130.tint.xyz;
                t_1 = vec4<f32>(_e1132.x, _e1132.y, _e1132.z, 1f);
            }
        }
    }
    let _e1138 = n_geom;
    n_12 = _e1138;
    let _e1145 = flags;
    let _e1150 = flags;
    let _e1155 = flags;
    let _e1163 = flags;
    if (((((!(kEnvProbe) && !(kMobileFast)) && ((_e1145 & kFlagNormalMap) != 0u)) && ((_e1150 & kFlagBillboard) == 0u)) && ((_e1155 & 12u) != 0u)) && ((_e1163 & kFlagRoadModulate) == 0u)) {
        {
            let _e1168 = flags;
            let _e1175 = flags;
            explicit_norm_b = (((_e1168 & 1081344u) == 0u) && ((_e1175 & kFlagWaterNormalB) != 0u));
            let _e1181 = explicit_norm_b;
            if _e1181 {
                {
                    spec_slot_is_norm_b = true;
                }
            } else {
                let _e1183 = flags;
                if ((_e1183 & kFlagSpecMap) != 0u) {
                    {
                        let _e1190 = textureSampleLevel(spec_map_tex, spec_map_smp, vec2(0.5f), 10f);
                        sp_avg = _e1190;
                        let _e1192 = sp_avg;
                        let _e1196 = sp_avg;
                        let _e1201 = sp_avg;
                        let _e1209 = sp_avg;
                        if ((((_e1192.z < 0.001f) && (_e1196.w > 0.995f)) && (abs((_e1201.x - 0.5f)) < 0.2f)) && (abs((_e1209.y - 0.5f)) < 0.2f)) {
                            {
                                spec_slot_is_norm_b = true;
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1219 = flags;
    let _e1224 = flags;
    let _e1229 = draw;
    if (((!(kEnvProbe) && ((_e1219 & kFlagNormalMap) != 0u)) && ((_e1224 & kFlagBillboard) == 0u)) && (_e1229.params.z < 0.5f)) {
        {
            if kMobileFast {
                let _e1235 = flags;
                if ((_e1235 & kFlagRoad) != 0u) {
                    local_30 = 36f;
                } else {
                    local_30 = 32f;
                }
                let _e1242 = local_30;
                local_32 = _e1242;
            } else {
                let _e1243 = flags;
                if ((_e1243 & kFlagRoad) != 0u) {
                    local_31 = 95f;
                } else {
                    local_31 = 75f;
                }
                let _e1250 = local_31;
                local_32 = _e1250;
            }
            let _e1252 = local_32;
            nm_near = _e1252;
            if kMobileFast {
                let _e1254 = flags;
                if ((_e1254 & kFlagRoad) != 0u) {
                    local_33 = 64f;
                } else {
                    local_33 = 56f;
                }
                let _e1261 = local_33;
                local_35 = _e1261;
            } else {
                let _e1262 = flags;
                if ((_e1262 & kFlagRoad) != 0u) {
                    local_34 = 165f;
                } else {
                    local_34 = 130f;
                }
                let _e1269 = local_34;
                local_35 = _e1269;
            }
            let _e1271 = local_35;
            nm_far = _e1271;
            let _e1274 = nm_near;
            let _e1275 = nm_far;
            let _e1276 = eye_dist;
            fade_nm = (1f - smoothstep(_e1274, _e1275, _e1276));
            let _e1280 = fade_nm;
            if (_e1280 > 0.001f) {
                {
                    let _e1288 = frame;
                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e1288.shadow_bias.z > 0.5f));
                    let _e1295 = v_uv0_1;
                    let _e1296 = draw;
                    nm_uv = (_e1295 * _e1296.tint.xy);
                    let _e1301 = uv0_dx_quad;
                    let _e1302 = draw;
                    nm_dx = (_e1301 * _e1302.tint.xy);
                    let _e1307 = uv0_dy_quad;
                    let _e1308 = draw;
                    nm_dy = (_e1307 * _e1308.tint.xy);
                    let _e1314 = hex_global_nm;
                    if _e1314 {
                        {
                            let _e1315 = use_hex;
                            if _e1315 {
                                {
                                    loop {
                                        {
                                            let _e1316 = hex_a;
                                            let _e1318 = hex_a;
                                            let _e1320 = hex_a;
                                            let _e1322 = nm_dx;
                                            let _e1323 = hex_rot_v(_e1320.cs1_, _e1322);
                                            let _e1324 = hex_a;
                                            let _e1326 = nm_dy;
                                            let _e1327 = hex_rot_v(_e1324.cs1_, _e1326);
                                            let _e1328 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1318.uv1_, _e1323, _e1327);
                                            let _e1335 = hex_rot_t(_e1316.cs1_, ((_e1328.xy * 2f) - vec2(1f)));
                                            _n1_ = _e1335;
                                            let _e1337 = hex_a;
                                            let _e1339 = hex_a;
                                            let _e1341 = hex_a;
                                            let _e1343 = nm_dx;
                                            let _e1344 = hex_rot_v(_e1341.cs2_, _e1343);
                                            let _e1345 = hex_a;
                                            let _e1347 = nm_dy;
                                            let _e1348 = hex_rot_v(_e1345.cs2_, _e1347);
                                            let _e1349 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1339.uv2_, _e1344, _e1348);
                                            let _e1356 = hex_rot_t(_e1337.cs2_, ((_e1349.xy * 2f) - vec2(1f)));
                                            _n2_ = _e1356;
                                            let _e1358 = hex_a;
                                            let _e1360 = hex_a;
                                            let _e1362 = hex_a;
                                            let _e1364 = nm_dx;
                                            let _e1365 = hex_rot_v(_e1362.cs3_, _e1364);
                                            let _e1366 = hex_a;
                                            let _e1368 = nm_dy;
                                            let _e1369 = hex_rot_v(_e1366.cs3_, _e1368);
                                            let _e1370 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1360.uv3_, _e1365, _e1369);
                                            let _e1377 = hex_rot_t(_e1358.cs3_, ((_e1370.xy * 2f) - vec2(1f)));
                                            _n3_ = _e1377;
                                            let _e1379 = _n1_;
                                            let _e1380 = hex_w_a;
                                            let _e1383 = _n2_;
                                            let _e1384 = hex_w_a;
                                            let _e1388 = _n3_;
                                            let _e1389 = hex_w_a;
                                            nm_dxy = (((_e1379 * _e1380.x) + (_e1383 * _e1384.y)) + (_e1388 * _e1389.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1395 = hex_blend;
                                    if (_e1395 < 0.999f) {
                                        {
                                            let _e1398 = nm_uv;
                                            let _e1399 = nm_dx;
                                            let _e1400 = nm_dy;
                                            let _e1401 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1398, _e1399, _e1400);
                                            let _e1408 = nm_dxy;
                                            let _e1409 = hex_blend;
                                            nm_dxy = mix(((_e1401.xy * 2f) - vec2(1f)), _e1408, vec2(_e1409));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1412 = nm_uv;
                                    let _e1413 = nm_dx;
                                    let _e1414 = nm_dy;
                                    let _e1415 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1412, _e1413, _e1414);
                                    nm_dxy = ((_e1415.xy * 2f) - vec2(1f));
                                }
                            }
                        }
                    } else {
                        {
                            let _e1422 = nm_uv;
                            let _e1423 = nm_dx;
                            let _e1424 = nm_dy;
                            let _e1425 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1422, _e1423, _e1424);
                            nm_dxy = ((_e1425.xy * 2f) - vec2(1f));
                        }
                    }
                    let _e1432 = n_geom;
                    let _e1433 = dp1_quad;
                    let _e1434 = dp2_quad;
                    let _e1435 = nm_dx;
                    let _e1436 = nm_dy;
                    let _e1437 = nm_dxy;
                    let _e1438 = perturb_normal_dxy_dp_duv(_e1432, _e1433, _e1434, _e1435, _e1436, _e1437);
                    np = _e1438;
                    let _e1442 = spec_slot_is_norm_b;
                    let _e1443 = layer_b_w;
                    if (_e1442 && (_e1443 > 0.01f)) {
                        {
                            let _e1447 = uv0_dx_quad;
                            let _e1448 = draw;
                            sb_dx = (_e1447 * _e1448.tint.zw);
                            let _e1453 = uv0_dy_quad;
                            let _e1454 = draw;
                            sb_dy = (_e1453 * _e1454.tint.zw);
                            let _e1460 = hex_global_nm;
                            let _e1461 = use_hex;
                            if (_e1460 && _e1461) {
                                {
                                    loop {
                                        {
                                            let _e1463 = hex_b;
                                            let _e1465 = hex_b;
                                            let _e1467 = hex_b;
                                            let _e1469 = sb_dx;
                                            let _e1470 = hex_rot_v(_e1467.cs1_, _e1469);
                                            let _e1471 = hex_b;
                                            let _e1473 = sb_dy;
                                            let _e1474 = hex_rot_v(_e1471.cs1_, _e1473);
                                            let _e1475 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1465.uv1_, _e1470, _e1474);
                                            let _e1482 = hex_rot_t(_e1463.cs1_, ((_e1475.xy * 2f) - vec2(1f)));
                                            _n1_1 = _e1482;
                                            let _e1484 = hex_b;
                                            let _e1486 = hex_b;
                                            let _e1488 = hex_b;
                                            let _e1490 = sb_dx;
                                            let _e1491 = hex_rot_v(_e1488.cs2_, _e1490);
                                            let _e1492 = hex_b;
                                            let _e1494 = sb_dy;
                                            let _e1495 = hex_rot_v(_e1492.cs2_, _e1494);
                                            let _e1496 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1486.uv2_, _e1491, _e1495);
                                            let _e1503 = hex_rot_t(_e1484.cs2_, ((_e1496.xy * 2f) - vec2(1f)));
                                            _n2_1 = _e1503;
                                            let _e1505 = hex_b;
                                            let _e1507 = hex_b;
                                            let _e1509 = hex_b;
                                            let _e1511 = sb_dx;
                                            let _e1512 = hex_rot_v(_e1509.cs3_, _e1511);
                                            let _e1513 = hex_b;
                                            let _e1515 = sb_dy;
                                            let _e1516 = hex_rot_v(_e1513.cs3_, _e1515);
                                            let _e1517 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1507.uv3_, _e1512, _e1516);
                                            let _e1524 = hex_rot_t(_e1505.cs3_, ((_e1517.xy * 2f) - vec2(1f)));
                                            _n3_1 = _e1524;
                                            let _e1526 = _n1_1;
                                            let _e1527 = hex_w_b;
                                            let _e1530 = _n2_1;
                                            let _e1531 = hex_w_b;
                                            let _e1535 = _n3_1;
                                            let _e1536 = hex_w_b;
                                            nm_b_dxy = (((_e1526 * _e1527.x) + (_e1530 * _e1531.y)) + (_e1535 * _e1536.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                    let _e1542 = hex_blend;
                                    if (_e1542 < 0.999f) {
                                        {
                                            let _e1545 = uv_b_saved;
                                            let _e1546 = sb_dx;
                                            let _e1547 = sb_dy;
                                            let _e1548 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1545, _e1546, _e1547);
                                            let _e1555 = nm_b_dxy;
                                            let _e1556 = hex_blend;
                                            nm_b_dxy = mix(((_e1548.xy * 2f) - vec2(1f)), _e1555, vec2(_e1556));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1559 = uv_b_saved;
                                    let _e1560 = sb_dx;
                                    let _e1561 = sb_dy;
                                    let _e1562 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1559, _e1560, _e1561);
                                    nm_b_dxy = ((_e1562.xy * 2f) - vec2(1f));
                                }
                            }
                            let _e1569 = n_geom;
                            let _e1570 = dp1_quad;
                            let _e1571 = dp2_quad;
                            let _e1572 = sb_dx;
                            let _e1573 = sb_dy;
                            let _e1574 = nm_b_dxy;
                            let _e1575 = perturb_normal_dxy_dp_duv(_e1569, _e1570, _e1571, _e1572, _e1573, _e1574);
                            np_b = _e1575;
                            let _e1577 = np;
                            np_h0_ = _e1577;
                            let _e1579 = np_b;
                            np_h1_ = _e1579;
                            let _e1581 = np_h0_;
                            let _e1582 = np_h1_;
                            let _e1583 = layer_b_w;
                            np_m = mix(_e1581, _e1582, vec3(_e1583));
                            let _e1587 = np_m;
                            let _e1588 = np_m;
                            np_l2_ = dot(_e1587, _e1588);
                            let _e1591 = np_l2_;
                            if (_e1591 > 0.000001f) {
                                let _e1594 = np_m;
                                let _e1595 = np_l2_;
                                local_36 = vec3<f32>((_e1594 * inverseSqrt(_e1595)));
                            } else {
                                let _e1599 = n_geom;
                                local_36 = _e1599;
                            }
                            let _e1601 = local_36;
                            np = _e1601;
                        }
                    }
                    let _e1602 = spec_slot_is_norm_b;
                    let _e1604 = flags;
                    let _e1609 = layer_b_w;
                    let _e1612 = layer_c_w;
                    if ((!(_e1602) && ((_e1604 & kFlagRoad) != 0u)) && ((_e1609 > 0.01f) || (_e1612 > 0.01f))) {
                        {
                            let _e1617 = nm_strength;
                            let _e1620 = layer_b_w;
                            let _e1624 = layer_c_w;
                            nm_strength = (_e1617 * (mix(1f, 0.58f, _e1620) * mix(1f, 0.45f, _e1624)));
                        }
                    }
                    let _e1628 = n_geom;
                    n_h0_ = _e1628;
                    let _e1630 = np;
                    n_h1_ = _e1630;
                    let _e1632 = n_h0_;
                    let _e1633 = n_h1_;
                    let _e1634 = fade_nm;
                    let _e1635 = nm_strength;
                    n_m = mix(_e1632, _e1633, vec3((_e1634 * _e1635)));
                    let _e1640 = n_m;
                    let _e1641 = n_m;
                    n_l2_ = dot(_e1640, _e1641);
                    let _e1644 = n_l2_;
                    if (_e1644 > 0.000001f) {
                        let _e1647 = n_m;
                        let _e1648 = n_l2_;
                        local_37 = vec3<f32>((_e1647 * inverseSqrt(_e1648)));
                    } else {
                        let _e1652 = n_geom;
                        local_37 = _e1652;
                    }
                    let _e1654 = local_37;
                    n_12 = _e1654;
                }
            }
        }
    }
    let _e1658 = flags;
    let _e1663 = spec_slot_is_norm_b;
    let _e1666 = flags;
    let _e1671 = flags;
    let _e1679 = flags;
    has_real_spec = ((((!(kEnvProbe) && ((_e1658 & kFlagSpecMap) != 0u)) && !(_e1663)) && ((_e1666 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e1671 & 12u) != 0u)) && ((_e1679 & kFlagNormalMap) != 0u))));
    let _e1687 = has_real_spec;
    if _e1687 {
        {
            let _e1688 = v_uv0_1;
            let _e1689 = draw;
            sp_uv = (_e1688 * _e1689.tint.xy);
            let _e1694 = uv0_dx_quad;
            let _e1695 = draw;
            sp_dx = (_e1694 * _e1695.tint.xy);
            let _e1700 = uv0_dy_quad;
            let _e1701 = draw;
            sp_dy = (_e1700 * _e1701.tint.xy);
            let _e1709 = frame;
            let _e1715 = use_hex;
            if (((kEnableHexTiling && !(kMobileFast)) && (_e1709.shadow_bias.z > 0.5f)) && _e1715) {
                {
                    loop {
                        {
                            let _e1717 = hex_a;
                            let _e1719 = hex_a;
                            let _e1721 = sp_dx;
                            let _e1722 = hex_rot_v(_e1719.cs1_, _e1721);
                            let _e1723 = hex_a;
                            let _e1725 = sp_dy;
                            let _e1726 = hex_rot_v(_e1723.cs1_, _e1725);
                            let _e1727 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1717.uv1_, _e1722, _e1726);
                            _s1_ = _e1727;
                            let _e1729 = hex_a;
                            let _e1731 = hex_a;
                            let _e1733 = sp_dx;
                            let _e1734 = hex_rot_v(_e1731.cs2_, _e1733);
                            let _e1735 = hex_a;
                            let _e1737 = sp_dy;
                            let _e1738 = hex_rot_v(_e1735.cs2_, _e1737);
                            let _e1739 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1729.uv2_, _e1734, _e1738);
                            _s2_ = _e1739;
                            let _e1741 = hex_a;
                            let _e1743 = hex_a;
                            let _e1745 = sp_dx;
                            let _e1746 = hex_rot_v(_e1743.cs3_, _e1745);
                            let _e1747 = hex_a;
                            let _e1749 = sp_dy;
                            let _e1750 = hex_rot_v(_e1747.cs3_, _e1749);
                            let _e1751 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1741.uv3_, _e1746, _e1750);
                            _s3_ = _e1751;
                            let _e1753 = _s1_;
                            let _e1754 = hex_w_a;
                            let _e1757 = _s2_;
                            let _e1758 = hex_w_a;
                            let _e1762 = _s3_;
                            let _e1763 = hex_w_a;
                            sp_sample = (((_e1753 * _e1754.x) + (_e1757 * _e1758.y)) + (_e1762 * _e1763.z));
                        }
                        if true {
                            break;
                        }
                    }
                    let _e1769 = hex_blend;
                    if (_e1769 < 0.999f) {
                        {
                            let _e1772 = sp_uv;
                            let _e1773 = sp_dx;
                            let _e1774 = sp_dy;
                            let _e1775 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1772, _e1773, _e1774);
                            let _e1776 = sp_sample;
                            let _e1777 = hex_blend;
                            sp_sample = mix(_e1775, _e1776, vec4(_e1777));
                        }
                    }
                }
            } else {
                {
                    let _e1780 = sp_uv;
                    let _e1781 = sp_dx;
                    let _e1782 = sp_dy;
                    let _e1783 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1780, _e1781, _e1782);
                    sp_sample = _e1783;
                }
            }
            let _e1784 = sp_sample;
            spec_mask = dot(_e1784.xyz, vec3(0.3333f));
        }
    }
    let _e1795 = flags;
    if ((_e1795 & 1097776u) == 0u) {
        {
            let _e1808 = draw;
            lmp = unpack2x16float(bitcast<u32>(_e1808.params.w));
            let _e1814 = lmp;
            let _e1819 = lmp;
            if ((_e1814.y < -0.01f) && (_e1819.y >= -4.5f)) {
                {
                    let _e1825 = lmp;
                    refl_strength = -(_e1825.y);
                    let _e1828 = flags;
                    let _e1832 = lmp;
                    let _e1837 = lmp;
                    if ((((_e1828 & kFlagLightMap) != 0u) && (_e1832.x > 0.01f)) && (_e1837.x <= 6f)) {
                        let _e1842 = lmp;
                        lm_scale = _e1842.x;
                    }
                }
            } else {
                let _e1844 = flags;
                let _e1848 = lmp;
                let _e1853 = lmp;
                if ((((_e1844 & kFlagLightMap) != 0u) && (_e1848.x > 0.01f)) && (_e1853.x <= 6f)) {
                    {
                        let _e1858 = lmp;
                        lm_scale = _e1858.x;
                        let _e1860 = lmp;
                        let _e1864 = lmp;
                        if ((_e1860.y >= 0f) && (_e1864.y <= 0.5f)) {
                            let _e1869 = lmp;
                            ao_floor = _e1869.y;
                        }
                    }
                }
            }
        }
    }
    let _e1873 = flags;
    let _e1877 = flags;
    if (((_e1873 & kFlagAoMap) != 0u) && ((_e1877 & kFlagBillboard) == 0u)) {
        {
            let _e1882 = ao_floor;
            let _e1884 = ao_floor;
            let _e1886 = v_uv2_1;
            let _e1887 = textureSample(ao_map_tex, ao_map_smp, _e1886);
            ao = (_e1882 + ((1f - _e1884) * _e1887.y));
        }
    }
    let _e1891 = n_12;
    let _e1892 = sun_8;
    ndl = max(dot(_e1891, _e1892), 0f);
    let _e1899 = flags;
    is_bb_shadow = ((_e1899 & kFlagBillboard) != 0u);
    let _e1904 = shadow_scale;
    let _e1907 = is_bb_shadow;
    let _e1908 = ndl;
    if ((_e1904 > 0.001f) && (_e1907 || (_e1908 > 0f))) {
        {
            let _e1913 = v_position_1;
            let _e1914 = is_bb_shadow;
            if _e1914 {
                let _e1915 = up_10;
                local_38 = _e1915;
            } else {
                let _e1916 = n_geom;
                local_38 = _e1916;
            }
            let _e1918 = local_38;
            let _e1919 = is_bb_shadow;
            let _e1921 = blend_1;
            let _e1926 = blend_1;
            let _e1929 = is_bb_shadow;
            let _e1931 = eye_dist;
            let _e1936 = sun_shadow(_e1913, _e1918, (!(_e1919) && (_e1921 != kCoverage)), ((((kWorldPassMode == 2i) || (_e1926 == kCoverage)) || _e1929) || (kMobileFast && (_e1931 > 32f))));
            s_val = _e1936;
            let _e1938 = is_bb_shadow;
            if _e1938 {
                let _e1941 = s_val;
                local_39 = mix(0.32f, 1f, _e1941);
            } else {
                let _e1943 = s_val;
                local_39 = _e1943;
            }
            let _e1945 = local_39;
            raw_shade = _e1945;
        }
    }
    let _e1947 = raw_shade;
    let _e1948 = shadow_scale;
    shade = mix(1f, _e1947, _e1948);
    let _e1951 = frame;
    if (_e1951.sun_color.w >= 0f) {
        let _e1956 = frame;
        local_40 = max(_e1956.car_light_top.w, 0.01f);
    } else {
        local_40 = 1f;
    }
    let _e1963 = local_40;
    ibl_amb = _e1963;
    let _e1965 = flags;
    let _e1974 = flags;
    is_prop_pix = (((_e1965 & 896u) != 0u) && ((_e1974 & kFlagBillboard) == 0u));
    let _e1980 = is_prop_pix;
    if _e1980 {
        let _e1982 = sky_col;
        let _e1985 = gnd_col;
        local_41 = ((0.7f * _e1982) + (0.3f * _e1985));
    } else {
        let _e1988 = gnd_col;
        let _e1989 = sky_col;
        let _e1992 = n_12;
        let _e1993 = up_10;
        local_41 = mix(_e1988, _e1989, vec3((0.5f + (0.5f * dot(_e1992, _e1993)))));
    }
    let _e2000 = local_41;
    hemi_amb = _e2000;
    let _e2002 = draw;
    let _e2005 = draw;
    emissive_force = clamp(((_e2002.params.z - floor((_e2005.params.z + 0.01f))) / 0.45f), 0f, 1f);
    let _e2018 = flags;
    has_lm = ((_e2018 & kFlagLightMap) != 0u);
    let _e2023 = flags;
    has_em = ((_e2023 & kFlagEmissiveMap) != 0u);
    let _e2031 = has_lm;
    if _e2031 {
        {
            let _e2032 = frame;
            let _e2035 = emissive_force;
            lm_gain = max(_e2032.sky_color.w, _e2035);
            let _e2038 = lm_gain;
            if (_e2038 > 0.002f) {
                {
                    let _e2041 = v_uv2_1;
                    let _e2042 = sample_light_map_clamp(_e2041);
                    let _e2044 = lm_gain;
                    let _e2045 = lm_scale;
                    lm_irrad = (_e2042.xyz * (_e2044 * _e2045));
                }
            }
        }
    }
    let _e2048 = blend_1;
    let _e2050 = flags;
    let _e2060 = flags;
    is_terrain_or_road = (((_e2048 == kOpaque) && ((_e2050 & 1048588u) != 0u)) && ((_e2060 & 229424u) == 0u));
    let _e2075 = is_terrain_or_road;
    let _e2076 = v_colour_1;
    if (_e2075 && (_e2076.w < 0.995f)) {
        let _e2081 = v_colour_1;
        let _e2083 = v_colour_1;
        local_42 = (_e2081.w * _e2083.w);
    } else {
        local_42 = 1f;
    }
    let _e2088 = local_42;
    vcol_a_dark = _e2088;
    let _e2090 = t_1;
    let _e2092 = vcol_a_dark;
    albedo_shaded = (_e2090.xyz * _e2092);
    let _e2095 = sun_col;
    let _e2096 = ndl;
    let _e2098 = shade;
    let _e2100 = hemi_amb;
    let _e2102 = ao;
    let _e2104 = lm_irrad;
    light = (((((_e2095 * _e2096) * _e2098) + _e2100) * _e2102) + _e2104);
    let _e2107 = albedo_shaded;
    let _e2108 = light;
    let _e2110 = draw;
    colour_4 = ((_e2107 * _e2108) * _e2110.up.w);
    let _e2123 = flags;
    let _e2128 = flags;
    is_road_pix = (((kWorldPassMode != 2i) && ((_e2123 & kFlagRoad) != 0u)) && ((_e2128 & kFlagBillboard) == 0u));
    let _e2134 = is_road_pix;
    if _e2134 {
        {
            let _e2135 = t_1;
            let _e2137 = t_1;
            rb_ratio = (_e2135.x / max(_e2137.z, 0.02f));
            let _e2143 = t_1;
            let _e2145 = t_1;
            gb_ratio = (_e2143.y / max(_e2145.z, 0.02f));
            let _e2151 = t_1;
            let _e2153 = t_1;
            rg_ratio = (_e2151.x / max(_e2153.y, 0.02f));
            let _e2161 = rb_ratio;
            let _e2165 = gb_ratio;
            let _e2171 = rg_ratio;
            ochre_mask = ((smoothstep(1.35f, 1.9f, _e2161) * smoothstep(1.12f, 1.45f, _e2165)) * (1f - smoothstep(1.75f, 2.35f, _e2171)));
            let _e2176 = has_real_spec;
            if _e2176 {
                let _e2177 = ochre_mask;
                local_43 = (_e2177 * 0.35f);
            } else {
                let _e2180 = ochre_mask;
                local_43 = _e2180;
            }
            let _e2182 = local_43;
            dirt_road = _e2182;
            let _e2186 = dirt_road;
            road_asphalt_w = (1f - (0.85f * _e2186));
            let _e2192 = layer_b_w;
            let _e2196 = layer_c_w;
            let _e2199 = road_asphalt_w;
            road_layer_spec = ((mix(1f, 0.4f, _e2192) * mix(1f, 0.26f, _e2196)) * _e2199);
            let _e2203 = layer_b_w;
            let _e2207 = layer_c_w;
            let _e2212 = dirt_road;
            road_layer_gloss = ((mix(1f, 0.34f, _e2203) * mix(1f, 0.22f, _e2207)) * mix(1f, 0.35f, _e2212));
            if kEnableSsr {
                let _e2217 = spec_mask;
                let _e2220 = road_spec_mod;
                let _e2222 = road_layer_spec;
                surf_gloss = clamp((((0.18f + (0.24f * _e2217)) * _e2220) * _e2222), 0.02f, 0.44f);
            }
            let _e2230 = up_10;
            let _e2231 = sun_8;
            let _e2235 = frame;
            road_day = (smoothstep(-0.04f, 0.16f, dot(_e2230, _e2231)) * (1f - clamp(_e2235.sky_color.w, 0f, 1f)));
            let _e2244 = road_day;
            if (_e2244 > 0.001f) {
                {
                    let _e2247 = n_12;
                    let _e2248 = view;
                    nv_road = clamp(dot(_e2247, _e2248), 0f, 1f);
                    let _e2254 = view;
                    let _e2256 = n_12;
                    road_refl_dir = reflect(-(_e2254), _e2256);
                    let _e2259 = road_refl_dir;
                    let _e2260 = sun_8;
                    rs_dot = max(dot(_e2259, _e2260), 0f);
                    let _e2265 = rs_dot;
                    let _e2266 = rs_dot;
                    rs2_ = (_e2265 * _e2266);
                    if kMobileFast {
                        let _e2269 = rs2_;
                        let _e2270 = rs2_;
                        local_44 = (_e2269 * _e2270);
                    } else {
                        let _e2272 = rs_dot;
                        local_44 = pow(_e2272, 4.5f);
                    }
                    let _e2276 = local_44;
                    road_sun_align = _e2276;
                    let _e2278 = sky_col;
                    let _e2279 = ibl_amb;
                    let _e2283 = frame;
                    let _e2289 = frame;
                    let _e2294 = sun_col;
                    let _e2298 = road_sun_align;
                    road_env_col = mix((((_e2278 * _e2279) * 1.15f) + (_e2283.fog_color.xyz * 0.35f)), max((_e2289.fog_scatter.xyz * 1.45f), (_e2294 * 0.85f)), vec3(_e2298));
                    let _e2303 = nv_road;
                    omv_rd = (1f - _e2303);
                    let _e2306 = omv_rd;
                    let _e2307 = omv_rd;
                    omv_rd2_ = (_e2306 * _e2307);
                    let _e2312 = omv_rd2_;
                    let _e2313 = omv_rd2_;
                    let _e2317 = road_layer_spec;
                    let _e2319 = road_spec_mod;
                    let _e2323 = shade;
                    let _e2326 = ao;
                    let _e2328 = road_day;
                    road_env_fres = ((((((0.04f + (0.28f * (_e2312 * _e2313))) * _e2317) * _e2319) * mix(0.45f, 1f, _e2323)) * _e2326) * _e2328);
                    let _e2331 = colour_4;
                    let _e2332 = road_env_col;
                    let _e2333 = road_env_fres;
                    let _e2335 = draw;
                    colour_4 = (_e2331 + ((_e2332 * _e2333) * _e2335.up.w));
                }
            }
        }
    }
    let _e2344 = refl_strength;
    let _e2348 = flags;
    if (((kWorldPassMode != 2i) && (_e2344 > 0.01f)) && ((_e2348 & kFlagBillboard) == 0u)) {
        {
            let _e2355 = spec_mask;
            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e2355, 0f, 1f)));
            let _e2361 = is_road_pix;
            if (kEnableSsr && !(_e2361)) {
                let _e2366 = refl_mask;
                surf_gloss = clamp((0.32f + (0.36f * _e2366)), 0.3f, 0.68f);
            }
            let _e2372 = n_12;
            let _e2373 = view;
            nv_r = clamp(dot(_e2372, _e2373), 0f, 1f);
            let _e2379 = view;
            let _e2381 = n_12;
            r_dir = reflect(-(_e2379), _e2381);
            let _e2384 = r_dir;
            let _e2385 = up_10;
            r_up = dot(_e2384, _e2385);
            let _e2388 = r_up;
            if (_e2388 < 0.04f) {
                let _e2391 = r_dir;
                let _e2392 = up_10;
                let _e2394 = r_up;
                r_dir = normalize((_e2391 + (_e2392 * (0.04f - _e2394))));
            }
            let _e2401 = refl_strength;
            refl_mip = mix(2.5f, 1.2f, clamp((_e2401 * 0.45f), 0f, 1f));
            let _e2409 = frame;
            if (_e2409.shadow_far_bias.z > 0.5f) {
                let _e2414 = r_dir;
                let _e2415 = render_to_game_dir(_e2414);
                let _e2416 = refl_mip;
                let _e2417 = textureSampleLevel(environment_tex, environment_smp, _e2415, _e2416);
                let _e2420 = sanitize_hdr(_e2417.xyz, 32f);
                local_45 = _e2420;
            } else {
                let _e2421 = gnd_col;
                let _e2422 = sky_col;
                let _e2426 = r_dir;
                let _e2427 = up_10;
                let _e2432 = ibl_amb;
                local_45 = (mix(_e2421, _e2422, vec3(smoothstep(-0.08f, 0.35f, dot(_e2426, _e2427)))) * _e2432);
            }
            let _e2435 = local_45;
            env_refl = _e2435;
            let _e2437 = n_12;
            let _e2438 = up_10;
            up_fac = clamp(((dot(_e2437, _e2438) * 0.5f) + 0.5f), 0f, 1f);
            let _e2448 = gnd_col;
            let _e2449 = sky_col;
            let _e2452 = up_fac;
            let _e2457 = ibl_amb;
            bounce_floor = ((mix(_e2448, _e2449, vec3((0.25f + (0.55f * _e2452)))) * _e2457) * 0.72f);
            let _e2462 = env_refl;
            let _e2463 = bounce_floor;
            env_refl = max(_e2462, _e2463);
            let _e2466 = nv_r;
            omv_r = (1f - _e2466);
            let _e2471 = omv_r;
            let _e2472 = omv_r;
            let _e2474 = omv_r;
            let _e2478 = refl_mask;
            let _e2480 = refl_strength;
            fres_refl = (((0.15f + (0.65f * ((_e2471 * _e2472) * _e2474))) * _e2478) * clamp((_e2480 * 0.42f), 0.18f, 0.88f));
            let _e2488 = hemi_amb;
            let _e2491 = up_fac;
            let _e2495 = refl_mask;
            satin_sheen = ((_e2488 * (0.07f + (0.08f * _e2491))) * _e2495);
            let _e2498 = colour_4;
            let _e2499 = env_refl;
            let _e2500 = fres_refl;
            let _e2504 = shade;
            let _e2507 = satin_sheen;
            let _e2509 = ao;
            let _e2511 = draw;
            colour_4 = (_e2498 + (((((_e2499 * _e2500) * mix(0.62f, 1f, _e2504)) + _e2507) * _e2509) * _e2511.up.w));
        }
    }
    let _e2516 = ndl;
    let _e2519 = flags;
    if ((_e2516 > 0f) && ((_e2519 & kFlagBillboard) == 0u)) {
        {
            let _e2524 = n_12;
            n_hp = _e2524;
            let _e2526 = view;
            v_hp = _e2526;
            let _e2528 = sun_8;
            s_hp = _e2528;
            let _e2530 = v_hp;
            let _e2531 = s_hp;
            let _e2532 = safe_half_vec(_e2530, _e2531);
            h_v = _e2532;
            let _e2534 = n_hp;
            let _e2535 = v_hp;
            nv_s = clamp(dot(_e2534, _e2535), 0f, 1f);
            let _e2542 = nv_s;
            omv_s = (1f - _e2542);
            let _e2545 = omv_s;
            let _e2546 = omv_s;
            omv_s2_ = (_e2545 * _e2546);
            let _e2549 = is_road_pix;
            if _e2549 {
                {
                    let _e2554 = flags;
                    if ((_e2554 & 16400u) == 0u) {
                        {
                            let _e2561 = draw;
                            rp = unpack2x16float(bitcast<u32>(_e2561.params.w));
                            let _e2567 = rp;
                            let _e2571 = rp;
                            let _e2576 = rp;
                            let _e2581 = rp;
                            if ((((_e2567.x > 0.01f) && (_e2571.x <= 4f)) && (_e2576.y >= 4f)) && (_e2581.y <= 256f)) {
                                {
                                    let _e2586 = rp;
                                    road_spec_scale = _e2586.x;
                                    let _e2588 = rp;
                                    road_gloss = _e2588.y;
                                }
                            }
                        }
                    }
                    if kMobileFast {
                        local_46 = 48f;
                    } else {
                        local_46 = 96f;
                    }
                    let _e2593 = local_46;
                    let _e2595 = eye_dist;
                    aa_gloss_cap = mix(_e2593, 18f, clamp((_e2595 / 90f), 0f, 1f));
                    let _e2603 = road_gloss;
                    let _e2604 = road_layer_gloss;
                    let _e2608 = aa_gloss_cap;
                    eff_gloss = min(max((_e2603 * _e2604), 6f), _e2608);
                    if kMobileFast {
                        let _e2613 = omv_s2_;
                        let _e2614 = omv_s2_;
                        local_47 = (_e2613 * _e2614);
                    } else {
                        let _e2616 = omv_s;
                        local_47 = pow(_e2616, 3.5f);
                    }
                    let _e2620 = local_47;
                    fres_r = (0.05f + (0.42f * _e2620));
                    let _e2624 = n_hp;
                    let _e2625 = h_v;
                    nh_r = clamp(dot(_e2624, _e2625), 0f, 1f);
                    let _e2633 = ndl;
                    let _e2637 = ndl;
                    road_sun_vis = (smoothstep(0f, 0.14f, _e2633) * mix(0.55f, 1f, _e2637));
                    let _e2641 = nh_r;
                    let _e2642 = eff_gloss;
                    let _e2643 = safe_spec_pow(_e2641, _e2642);
                    let _e2646 = nh_r;
                    let _e2647 = eff_gloss;
                    let _e2652 = safe_spec_pow(_e2646, max((_e2647 * 0.18f), 3.5f));
                    let _e2656 = road_spec_scale;
                    let _e2660 = road_layer_spec;
                    let _e2662 = fres_r;
                    let _e2664 = spec_mask;
                    let _e2666 = road_spec_mod;
                    let _e2668 = road_sun_vis;
                    let _e2670 = shade;
                    spec_r = (((((((((_e2643 * 0.68f) + (_e2652 * 0.26f)) * (_e2656 / 0.72f)) * _e2660) * _e2662) * _e2664) * _e2666) * _e2668) * _e2670);
                    let _e2673 = spec_r;
                    if kMobileFast {
                        local_48 = 1.15f;
                    } else {
                        local_48 = 2.2f;
                    }
                    let _e2677 = local_48;
                    spec_r = min(_e2673, _e2677);
                    let _e2679 = colour_4;
                    let _e2680 = sun_col;
                    let _e2681 = spec_r;
                    let _e2684 = draw;
                    colour_4 = (_e2679 + ((_e2680 * f32(_e2681)) * _e2684.up.w));
                }
            } else {
                let _e2691 = refl_strength;
                if ((kWorldPassMode != 2i) && (_e2691 > 0.01f)) {
                    {
                        let _e2695 = n_hp;
                        let _e2696 = h_v;
                        nh_g = clamp(dot(_e2695, _e2696), 0f, 1f);
                        let _e2704 = omv_s2_;
                        let _e2705 = omv_s;
                        fres_g = (0.14f + (0.48f * (_e2704 * _e2705)));
                        let _e2710 = nh_g;
                        let _e2712 = safe_spec_pow(_e2710, 6.5f);
                        let _e2715 = nh_g;
                        let _e2717 = safe_spec_pow(_e2715, 36f);
                        let _e2721 = fres_g;
                        let _e2723 = refl_mask;
                        let _e2725 = ndl;
                        let _e2727 = shade;
                        spec_g = ((((((_e2712 * 0.42f) + (_e2717 * 0.48f)) * _e2721) * _e2723) * _e2725) * _e2727);
                        let _e2730 = colour_4;
                        let _e2731 = sun_col;
                        let _e2732 = spec_g;
                        let _e2735 = draw;
                        colour_4 = (_e2730 + ((_e2731 * f32(_e2732)) * _e2735.up.w));
                    }
                } else {
                    let _e2740 = has_real_spec;
                    if _e2740 {
                        {
                            let _e2743 = layer_b_w;
                            let _e2747 = layer_c_w;
                            terrain_layer_spec = (mix(1f, 0.5f, _e2743) * mix(1f, 0.36f, _e2747));
                            let _e2753 = layer_b_w;
                            let _e2756 = layer_c_w;
                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e2753 * 0.72f) + (_e2756 * 0.88f)), 0f, 1f));
                            if kEnableSsr {
                                let _e2767 = spec_mask;
                                let _e2770 = terrain_layer_spec;
                                surf_gloss = clamp(((0.05f + (0.08f * _e2767)) * _e2770), 0f, 0.13f);
                            }
                            let _e2777 = omv_s2_;
                            let _e2778 = omv_s2_;
                            fres = (0.03f + (0.12f * (_e2777 * _e2778)));
                            let _e2783 = n_hp;
                            let _e2784 = h_v;
                            let _e2786 = terrain_layer_gloss;
                            let _e2787 = safe_spec_pow(dot(_e2783, _e2784), _e2786);
                            let _e2788 = fres;
                            let _e2790 = spec_mask;
                            let _e2792 = terrain_layer_spec;
                            let _e2794 = ndl;
                            let _e2796 = shade;
                            spec = ((((((_e2787 * _e2788) * _e2790) * _e2792) * _e2794) * _e2796) * 0.22f);
                            let _e2801 = colour_4;
                            let _e2802 = sun_col;
                            let _e2803 = spec;
                            let _e2806 = draw;
                            colour_4 = (_e2801 + ((_e2802 * f32(_e2803)) * _e2806.up.w));
                        }
                    }
                }
            }
        }
    }
    if kMobileFast {
        if (kWorldPassMode == 2i) {
            local_49 = 2i;
        } else {
            local_49 = 4i;
        }
        let _e2816 = local_49;
        local_50 = _e2816;
    } else {
        local_50 = 24i;
    }
    let _e2819 = local_50;
    hl_cap = _e2819;
    let _e2821 = headlights;
    let _e2827 = hl_cap;
    hl_count = min(i32((_e2821.count_night.x + 0.5f)), _e2827);
    let _e2830 = headlights;
    hl_night = _e2830.count_night.y;
    if (kWorldPassMode == 2i) {
        local_51 = 42f;
    } else {
        local_51 = 75f;
    }
    let _e2839 = local_51;
    hl_max_dist = _e2839;
    let _e2842 = hl_count;
    let _e2846 = hl_night;
    if kMobileFast {
        local_52 = 0.02f;
    } else {
        local_52 = 0.004f;
    }
    let _e2850 = local_52;
    let _e2854 = eye_dist;
    let _e2855 = hl_max_dist;
    let _e2857 = flags;
    if (((!(kEnvProbe) && (_e2842 > 0i)) && (_e2846 > _e2850)) && (!(kMobileFast) || ((_e2854 < _e2855) && ((_e2857 & kFlagBillboard) == 0u)))) {
        {
            loop {
                let _e2869 = i_4;
                let _e2870 = hl_count;
                if !((_e2869 < _e2870)) {
                    break;
                }
                {
                    let _e2876 = i_4;
                    let _e2879 = headlights.beams[_e2876];
                    origin = _e2879.origin_range.xyz;
                    let _e2883 = i_4;
                    let _e2886 = headlights.beams[_e2883];
                    range = _e2886.origin_range.w;
                    let _e2890 = v_position_1;
                    let _e2891 = origin;
                    to_p = (_e2890 - _e2891);
                    let _e2894 = to_p;
                    let _e2895 = to_p;
                    d2_ = dot(_e2894, _e2895);
                    let _e2898 = d2_;
                    let _e2899 = range;
                    let _e2900 = range;
                    let _e2903 = d2_;
                    if ((_e2898 >= (_e2899 * _e2900)) || (_e2903 < 0.04f)) {
                        continue;
                    }
                    let _e2907 = i_4;
                    let _e2910 = headlights.beams[_e2907];
                    bdir = _e2910.dir_power.xyz;
                    let _e2914 = to_p;
                    let _e2915 = bdir;
                    fwd_dot = dot(_e2914, _e2915);
                    let _e2918 = fwd_dot;
                    if (_e2918 <= 0.15f) {
                        continue;
                    }
                    let _e2921 = i_4;
                    let _e2924 = headlights.beams[_e2921];
                    let _e2926 = v_position_1;
                    c_13 = (_e2924.proj * vec4<f32>(_e2926.x, _e2926.y, _e2926.z, 1f));
                    let _e2934 = c_13;
                    if (_e2934.w <= 0.05f) {
                        continue;
                    }
                    let _e2938 = c_13;
                    let _e2940 = c_13;
                    buv = (((_e2938.xy / vec2(_e2940.w)) * 0.5f) + vec2(0.5f));
                    let _e2950 = buv;
                    let _e2954 = buv;
                    let _e2959 = buv;
                    let _e2964 = buv;
                    if ((((_e2950.x <= 0f) || (_e2954.x >= 1f)) || (_e2959.y <= 0f)) || (_e2964.y >= 1f)) {
                        continue;
                    }
                    let _e2969 = buv;
                    let _e2970 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2969);
                    ck = _e2970;
                    let _e2972 = ck;
                    let _e2974 = ck;
                    let _e2977 = ck;
                    let _e2980 = ck;
                    pattern = (max(max(_e2972.x, _e2974.y), _e2977.z) * max(_e2980.w, 0.25f));
                    let _e2986 = d2_;
                    dist = sqrt(_e2986);
                    let _e2990 = dist;
                    let _e2991 = range;
                    att = pow(clamp((1f - (_e2990 / _e2991)), 0f, 1f), 1.35f);
                    let _e3002 = buv;
                    let _e3008 = buv;
                    let _e3015 = buv;
                    let _e3022 = buv;
                    edge = (((smoothstep(0f, 0.08f, _e3002.x) * (1f - smoothstep(0.92f, 1f, _e3008.x))) * smoothstep(0f, 0.08f, _e3015.y)) * (1f - smoothstep(0.92f, 1f, _e3022.y)));
                    let _e3028 = n_12;
                    let _e3029 = to_p;
                    let _e3031 = dist;
                    nl_hl = dot(_e3028, vec3<f32>((-(_e3029) / vec3(_e3031))));
                    let _e3040 = nl_hl;
                    let _e3044 = nl_hl;
                    facing = (smoothstep(-0.05f, 0.02f, _e3040) * mix(0.35f, 1f, clamp(_e3044, 0f, 1f)));
                    let _e3051 = hl_sum;
                    let _e3052 = i_4;
                    let _e3055 = headlights.beams[_e3052];
                    let _e3058 = pattern;
                    let _e3060 = att;
                    let _e3062 = edge;
                    let _e3064 = facing;
                    let _e3066 = i_4;
                    let _e3069 = headlights.beams[_e3066];
                    hl_sum = (_e3051 + (((((_e3055.color.xyz * _e3058) * _e3060) * _e3062) * _e3064) * _e3069.dir_power.w));
                }
                continuing {
                    let _e2873 = i_4;
                    i_4 = (_e2873 + 1i);
                }
            }
            let _e3074 = colour_4;
            let _e3075 = albedo_shaded;
            let _e3076 = hl_sum;
            let _e3078 = hl_night;
            let _e3080 = draw;
            colour_4 = (_e3074 + (((_e3075 * _e3076) * _e3078) * _e3080.up.w));
        }
    }
    if kMobileFast {
        local_53 = 2i;
    } else {
        local_53 = 6i;
    }
    let _e3088 = local_53;
    dyn_cap = _e3088;
    let _e3090 = frame;
    let _e3097 = dyn_cap;
    dyn_count = clamp(i32((_e3090.dyn_light_meta.x + 0.5f)), 0i, _e3097);
    let _e3101 = dyn_count;
    let _e3105 = flags;
    if ((!(kEnvProbe) && (_e3101 > 0i)) && ((_e3105 & kFlagBillboard) == 0u)) {
        {
            let _e3116 = is_road_pix;
            if _e3116 {
                local_54 = 24f;
            } else {
                local_54 = 14f;
            }
            let _e3120 = local_54;
            w_spec_pow = _e3120;
            let _e3122 = is_road_pix;
            if _e3122 {
                let _e3124 = road_layer_spec;
                let _e3126 = road_spec_mod;
                let _e3128 = spec_mask;
                local_57 = (((0.28f * _e3124) * _e3126) * _e3128);
            } else {
                let _e3130 = refl_strength;
                if (_e3130 > 0.01f) {
                    let _e3134 = refl_mask;
                    local_56 = (0.35f * _e3134);
                } else {
                    let _e3136 = has_real_spec;
                    if _e3136 {
                        let _e3138 = spec_mask;
                        local_55 = (0.12f * _e3138);
                    } else {
                        local_55 = 0f;
                    }
                    let _e3142 = local_55;
                    local_56 = _e3142;
                }
                let _e3144 = local_56;
                local_57 = _e3144;
            }
            let _e3146 = local_57;
            w_spec_gain = _e3146;
            loop {
                let _e3150 = i_5;
                let _e3151 = dyn_count;
                if !((_e3150 < _e3151)) {
                    break;
                }
                {
                    let _e3157 = i_5;
                    let _e3160 = frame.dyn_light_pos[_e3157];
                    lpos = _e3160.xyz;
                    let _e3163 = i_5;
                    let _e3166 = frame.dyn_light_pos[_e3163];
                    radius = max(_e3166.w, 0.5f);
                    let _e3171 = lpos;
                    let _e3172 = v_position_1;
                    to_l = (_e3171 - _e3172);
                    let _e3175 = to_l;
                    let _e3176 = to_l;
                    d2_1 = dot(_e3175, _e3176);
                    let _e3179 = radius;
                    let _e3180 = radius;
                    r2_ = (_e3179 * _e3180);
                    let _e3183 = d2_1;
                    let _e3184 = r2_;
                    let _e3186 = d2_1;
                    if ((_e3183 >= _e3184) || (_e3186 < 0.0001f)) {
                        continue;
                    }
                    let _e3190 = d2_1;
                    dist_1 = sqrt(_e3190);
                    let _e3193 = to_l;
                    let _e3194 = dist_1;
                    L = vec3<f32>((_e3193 / vec3(_e3194)));
                    let _e3199 = n_12;
                    let _e3200 = L;
                    ndl_l = max(dot(_e3199, _e3200), 0f);
                    let _e3205 = ndl_l;
                    if (_e3205 <= 0.001f) {
                        continue;
                    }
                    let _e3208 = d2_1;
                    let _e3209 = r2_;
                    ratio = f32((_e3208 / _e3209));
                    let _e3214 = ratio;
                    let _e3215 = ratio;
                    win = clamp((1f - (_e3214 * _e3215)), 0f, 1f);
                    let _e3222 = win;
                    let _e3223 = win;
                    let _e3227 = d2_1;
                    att_1 = ((_e3222 * _e3223) / f32((1f + (0.28f * _e3227))));
                    let _e3233 = i_5;
                    let _e3236 = frame.dyn_light_col[_e3233];
                    let _e3238 = att_1;
                    lcol = (_e3236.xyz * _e3238);
                    let _e3241 = dyn_diff;
                    let _e3242 = lcol;
                    let _e3243 = ndl_l;
                    dyn_diff = (_e3241 + (_e3242 * _e3243));
                    let _e3247 = w_spec_gain;
                    if (!(kMobileFast) && (_e3247 > 0.005f)) {
                        {
                            let _e3251 = L;
                            let _e3252 = view;
                            let _e3253 = safe_half_vec(_e3251, _e3252);
                            H_l = _e3253;
                            let _e3255 = n_12;
                            let _e3256 = H_l;
                            nh_l = clamp(dot(_e3255, _e3256), 0f, 1f);
                            let _e3262 = i_5;
                            let _e3265 = frame.dyn_light_col[_e3262];
                            spec_s = max(_e3265.w, 0f);
                            let _e3270 = dyn_spec;
                            let _e3271 = lcol;
                            let _e3272 = nh_l;
                            let _e3273 = w_spec_pow;
                            let _e3274 = safe_spec_pow(_e3272, _e3273);
                            let _e3277 = w_spec_gain;
                            let _e3278 = ndl_l;
                            let _e3280 = spec_s;
                            dyn_spec = (_e3270 + ((_e3271 * f32(_e3274)) * ((_e3277 * _e3278) * _e3280)));
                        }
                    }
                }
                continuing {
                    let _e3154 = i_5;
                    i_5 = (_e3154 + 1i);
                }
            }
            let _e3284 = colour_4;
            let _e3285 = albedo_shaded;
            let _e3286 = dyn_diff;
            let _e3288 = dyn_spec;
            let _e3290 = ao;
            let _e3292 = draw;
            colour_4 = (_e3284 + ((((_e3285 * _e3286) + _e3288) * _e3290) * _e3292.up.w));
        }
    }
    let _e3297 = has_em;
    if _e3297 {
        {
            let _e3298 = v_emissive_thresh_1;
            let _e3299 = frame;
            lit_flag = step(_e3298, _e3299.sky_color.w);
            let _e3304 = lit_flag;
            let _e3305 = emissive_force;
            em_gain = max(_e3304, _e3305);
            let _e3308 = em_gain;
            if (_e3308 > 0.002f) {
                {
                    let _e3311 = v_uv0_1;
                    let _e3312 = draw;
                    em_uv = (_e3311 * _e3312.tint.xy);
                    let _e3317 = has_lm;
                    if _e3317 {
                        let _e3318 = em_uv;
                        let _e3319 = textureSample(layer_c_tex, layer_c_smp, _e3318);
                        local_58 = _e3319.xyz;
                    } else {
                        let _e3321 = em_uv;
                        let _e3322 = textureSample(light_map_tex, light_map_smp, _e3321);
                        local_58 = _e3322.xyz;
                    }
                    let _e3325 = local_58;
                    em = _e3325;
                    let _e3327 = colour_4;
                    let _e3328 = em;
                    let _e3329 = em_gain;
                    let _e3333 = draw;
                    colour_4 = (_e3327 + (((_e3328 * _e3329) * 1.6f) * _e3333.up.w));
                }
            }
        }
    }
    let _e3340 = frame;
    let _e3347 = has_lm;
    let _e3348 = has_em;
    if (((kWorldPassMode != 2i) && (_e3340.ground_color.w < -0.5f)) && (_e3347 || _e3348)) {
        {
            let _e3351 = draw;
            ip = unpack2x16float(bitcast<u32>(_e3351.params.w));
            let _e3357 = frame;
            amb = _e3357.ambient_color.xyz;
            let _e3361 = has_lm;
            if _e3361 {
                {
                    let _e3362 = flags;
                    if ((_e3362 & kFlagAoMap) != 0u) {
                        let _e3366 = v_uv2_1;
                        let _e3367 = textureSample(ao_map_tex, ao_map_smp, _e3366);
                        local_59 = _e3367.y;
                    } else {
                        local_59 = 1f;
                    }
                    let _e3371 = local_59;
                    ao_i = _e3371;
                    let _e3373 = t_1;
                    let _e3375 = ip;
                    let _e3378 = v_uv2_1;
                    let _e3379 = sample_light_map_clamp(_e3378);
                    let _e3381 = ao_i;
                    let _e3384 = amb;
                    colour_4 = ((_e3373.xyz * _e3375.x) * (_e3379.xyz + ((_e3381 + 0.05f) * _e3384)));
                    let _e3388 = has_em;
                    if _e3388 {
                        let _e3389 = colour_4;
                        let _e3390 = v_uv0_1;
                        let _e3391 = draw;
                        let _e3395 = textureSample(layer_c_tex, layer_c_smp, (_e3390 * _e3391.tint.xy));
                        let _e3397 = ip;
                        colour_4 = (_e3389 + (_e3395.xyz * _e3397.x));
                    }
                }
            } else {
                {
                    let _e3401 = t_1;
                    let _e3403 = ip;
                    let _e3406 = amb;
                    let _e3408 = v_uv0_1;
                    let _e3409 = draw;
                    let _e3413 = textureSample(light_map_tex, light_map_smp, (_e3408 * _e3409.tint.xy));
                    let _e3415 = ip;
                    colour_4 = (((_e3401.xyz * _e3403.x) * _e3406) + (_e3413.xyz * _e3415.x));
                }
            }
            let _e3419 = colour_4;
            let _e3420 = draw;
            colour_4 = (_e3419 * _e3420.up.w);
        }
    }
    let _e3424 = colour_4;
    let _e3425 = eye_dist;
    let _e3426 = view;
    let _e3428 = up_10;
    let _e3429 = sun_8;
    let _e3430 = apply_haze_dir(_e3424, _e3425, -(_e3426), _e3428, _e3429);
    colour_4 = _e3430;
    let _e3433 = colour_4;
    let _e3434 = out_rgb(_e3433);
    encoded = _e3434;
    let _e3436 = blend_1;
    if (_e3436 == kAlpha) {
        {
            let _e3438 = encoded;
            let _e3439 = alpha;
            let _e3440 = (_e3438 * _e3439);
            let _e3441 = alpha;
            out_color = vec4<f32>(_e3440.x, _e3440.y, _e3440.z, _e3441);
            return;
        }
    } else {
        let _e3446 = blend_1;
        if ((_e3446 == kOpaque) && kLinearOut) {
            {
                let _e3449 = encoded;
                let _e3450 = surf_gloss;
                out_color = vec4<f32>(_e3449.x, _e3449.y, _e3449.z, _e3450);
                return;
            }
        } else {
            {
                let _e3455 = encoded;
                let _e3456 = alpha;
                out_color = vec4<f32>(_e3455.x, _e3455.y, _e3455.z, _e3456);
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
