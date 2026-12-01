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
}

struct HeadlightBeam {
    proj: mat4x4<f32>,
    origin_range: vec4<f32>,
    dir_power: vec4<f32>,
    color: vec4<f32>,
}

struct Headlights {
    count_night: vec4<f32>,
    beams: array<HeadlightBeam, 16>,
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

fn dither_threshold() -> f32 {
    var k: vec2<f32> = vec2<f32>(0.06711056f, 0.00583715f);

    let _e157 = gl_FragCoord_1;
    let _e159 = k;
    return fract((52.982918f * fract(dot(_e157.xy, _e159))));
}

fn sky_hash(p: vec2<f32>) -> f32 {
    var p_1: vec2<f32>;
    var q: vec3<f32>;

    p_1 = p;
    let _e162 = p_1;
    q = fract((vec3<f32>(_e162.xyx) * 0.1031f));
    let _e169 = q;
    let _e170 = q;
    let _e171 = q;
    q = (_e169 + vec3(dot(_e170, (_e171.yzx + vec3(33.33f)))));
    let _e179 = q;
    let _e181 = q;
    let _e184 = q;
    return fract(((_e179.x + _e181.y) * _e184.z));
}

fn sky_noise(p_2: vec2<f32>) -> f32 {
    var p_3: vec2<f32>;
    var i: vec2<f32>;
    var f: vec2<f32>;

    p_3 = p_2;
    let _e162 = p_3;
    i = floor(_e162);
    let _e165 = p_3;
    f = fract(_e165);
    let _e168 = f;
    let _e169 = f;
    let _e173 = f;
    f = ((_e168 * _e169) * (vec2(3f) - (2f * _e173)));
    let _e178 = i;
    let _e179 = sky_hash(_e178);
    let _e180 = i;
    let _e187 = sky_hash((_e180 + vec2<f32>(1f, 0f)));
    let _e188 = f;
    let _e191 = i;
    let _e198 = sky_hash((_e191 + vec2<f32>(0f, 1f)));
    let _e199 = i;
    let _e206 = sky_hash((_e199 + vec2<f32>(1f, 1f)));
    let _e207 = f;
    let _e210 = f;
    return mix(mix(_e179, _e187, _e188.x), mix(_e198, _e206, _e207.x), _e210.y);
}

fn sky_fbm(p_4: vec2<f32>) -> f32 {
    var p_5: vec2<f32>;
    var v: f32 = 0f;
    var a: f32 = 0.5f;
    var i_1: i32 = 0i;

    p_5 = p_4;
    loop {
        let _e168 = i_1;
        if !((_e168 < 5i)) {
            break;
        }
        {
            let _e175 = v;
            let _e176 = a;
            let _e177 = p_5;
            let _e178 = sky_noise(_e177);
            v = (_e175 + (_e176 * _e178));
            let _e181 = p_5;
            p_5 = ((_e181 * 2.03f) + vec2<f32>(17.1f, 9.2f));
            let _e188 = a;
            a = (_e188 * 0.5f);
        }
        continuing {
            let _e172 = i_1;
            i_1 = (_e172 + 1i);
        }
    }
    let _e191 = v;
    return _e191;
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
    var uv: vec2<f32>;
    var c: f32;
    var cover: f32;
    var cloud_lit: vec3<f32>;
    var cloud: vec3<f32>;
    var local_1: f32;
    var sky_1: vec3<f32>;
    var local_2: vec3<f32>;
    var side_1: vec3<f32>;
    var fwd_1: vec3<f32>;
    var uv_1: vec2<f32>;
    var c_1: f32;
    var cover_1: f32;
    var cloud_1: vec3<f32>;
    var local_3: f32;

    dir_1 = dir;
    up_1 = up;
    sun_1 = sun;
    let _e166 = dir_1;
    let _e167 = up_1;
    h = dot(_e166, _e167);
    let _e170 = h;
    hc = clamp(_e170, 0f, 1f);
    let _e175 = dir_1;
    let _e176 = sun_1;
    toward = max(dot(_e175, _e176), 0f);
    let _e181 = frame;
    if (_e181.sun_color.w >= 0f) {
        {
            let _e186 = sun_1;
            let _e187 = up_1;
            sun_elev = dot(_e186, _e187);
            let _e193 = sun_elev;
            day_vis = smoothstep(-0.08f, 0.16f, _e193);
            let _e196 = frame;
            night_amt = clamp(_e196.sky_color.w, 0f, 1f);
            let _e203 = frame;
            let _e208 = frame;
            let _e213 = night_amt;
            tod_horizon = mix((_e203.fog_color.xyz * 1.45f), (_e208.sky_color.xyz * 0.72f), vec3((_e213 * 0.55f)));
            let _e219 = frame;
            let _e224 = night_amt;
            tod_zenith = (_e219.sky_color.xyz * mix(1.25f, 0.45f, _e224));
            let _e228 = tod_horizon;
            let _e229 = tod_zenith;
            let _e230 = hc;
            sky = mix(_e228, _e229, vec3(pow(_e230, 0.55f)));
            let _e236 = sky;
            let _e237 = frame;
            let _e240 = toward;
            let _e244 = hc;
            let _e249 = day_vis;
            sky = mix(_e236, _e237.fog_scatter.xyz, vec3((((pow(_e240, 6f) * (1f - _e244)) * 0.55f) * _e249)));
            let _e253 = sky;
            let _e254 = frame;
            let _e257 = toward;
            let _e262 = toward;
            let _e269 = day_vis;
            sky = (_e253 + ((_e254.sun_color.xyz * ((pow(_e257, 64f) * 0.55f) + (pow(_e262, 900f) * 5f))) * _e269));
            let _e272 = h;
            if (_e272 > 0.02f) {
                {
                    let _e275 = up_1;
                    if (abs(_e275.y) < 0.9f) {
                        let _e280 = up_1;
                        local = cross(_e280, vec3<f32>(0f, 1f, 0f));
                    } else {
                        let _e289 = up_1;
                        local = cross(_e289, vec3<f32>(1f, 0f, 0f));
                    }
                    let _e299 = local;
                    side = normalize(_e299);
                    let _e302 = side;
                    let _e303 = up_1;
                    fwd = cross(_e302, _e303);
                    let _e306 = dir_1;
                    let _e307 = side;
                    let _e309 = dir_1;
                    let _e310 = fwd;
                    let _e313 = h;
                    uv = (vec2<f32>(dot(_e306, _e307), dot(_e309, _e310)) / vec2((_e313 + 0.08f)));
                    let _e319 = uv;
                    uv = clamp(_e319, vec2(-40f), vec2(40f));
                    let _e326 = uv;
                    let _e329 = sky_fbm((_e326 * 1.6f));
                    c = _e329;
                    let _e333 = c;
                    let _e337 = h;
                    cover = (smoothstep(0.48f, 0.78f, _e333) * smoothstep(0.02f, 0.22f, _e337));
                    let _e341 = frame;
                    let _e346 = night_amt;
                    let _e349 = frame;
                    let _e353 = sun_elev;
                    let _e357 = day_vis;
                    cloud_lit = ((_e341.sky_color.xyz * mix(1.4f, 0.55f, _e346)) + (_e349.sun_color.xyz * ((0.65f * max(_e353, 0f)) * _e357)));
                    let _e362 = cloud_lit;
                    let _e365 = cloud_lit;
                    let _e370 = c;
                    cloud = mix((_e362 * 0.65f), (_e365 * 1.15f), vec3(smoothstep(0.5f, 0.9f, _e370)));
                    let _e375 = cloud;
                    let _e376 = frame;
                    let _e379 = toward;
                    let _e385 = day_vis;
                    cloud = (_e375 + (((_e376.sun_color.xyz * pow(_e379, 8f)) * 0.3f) * _e385));
                    let _e388 = sky;
                    let _e389 = cloud;
                    let _e390 = cover;
                    let _e393 = night_amt;
                    sky = mix(_e388, _e389, vec3((_e390 * mix(0.82f, 0.3f, _e393))));
                }
            }
            let _e398 = sky;
            let _e402 = h;
            if (_e402 < 0f) {
                local_1 = 0.65f;
            } else {
                local_1 = 1f;
            }
            let _e408 = local_1;
            return (max(_e398, vec3(0f)) * _e408);
        }
    }
    let _e410 = hc;
    sky_1 = mix(kSkyHorizon, kSkyZenith, vec3(pow(_e410, 0.55f)));
    let _e416 = sky_1;
    let _e421 = toward;
    let _e425 = hc;
    sky_1 = mix(_e416, vec3<f32>(0.8f, 0.7f, 0.55f), vec3(((pow(_e421, 6f) * (1f - _e425)) * 0.55f)));
    let _e432 = sky_1;
    let _e433 = toward;
    let _e438 = toward;
    sky_1 = (_e432 + (kSunColour * ((pow(_e433, 64f) * 0.6f) + (pow(_e438, 900f) * 6f))));
    let _e446 = h;
    if (_e446 > 0.02f) {
        {
            let _e449 = up_1;
            if (abs(_e449.y) < 0.9f) {
                let _e454 = up_1;
                local_2 = cross(_e454, vec3<f32>(0f, 1f, 0f));
            } else {
                let _e463 = up_1;
                local_2 = cross(_e463, vec3<f32>(1f, 0f, 0f));
            }
            let _e473 = local_2;
            side_1 = normalize(_e473);
            let _e476 = side_1;
            let _e477 = up_1;
            fwd_1 = cross(_e476, _e477);
            let _e480 = dir_1;
            let _e481 = side_1;
            let _e483 = dir_1;
            let _e484 = fwd_1;
            let _e487 = h;
            uv_1 = (vec2<f32>(dot(_e480, _e481), dot(_e483, _e484)) / vec2((_e487 + 0.08f)));
            let _e493 = uv_1;
            uv_1 = clamp(_e493, vec2(-40f), vec2(40f));
            let _e500 = uv_1;
            let _e503 = sky_fbm((_e500 * 1.6f));
            c_1 = _e503;
            let _e507 = c_1;
            let _e511 = h;
            cover_1 = (smoothstep(0.48f, 0.78f, _e507) * smoothstep(0.02f, 0.22f, _e511));
            let _e525 = c_1;
            cloud_1 = mix(vec3<f32>(0.62f, 0.65f, 0.7f), vec3<f32>(1.05f, 1f, 0.94f), vec3(smoothstep(0.5f, 0.9f, _e525)));
            let _e530 = cloud_1;
            let _e531 = toward;
            cloud_1 = (_e530 + ((kSunColour * pow(_e531, 8f)) * 0.35f));
            let _e538 = sky_1;
            let _e539 = cloud_1;
            let _e540 = cover_1;
            sky_1 = mix(_e538, _e539, vec3((_e540 * 0.85f)));
        }
    }
    let _e545 = sky_1;
    let _e546 = h;
    if (_e546 < 0f) {
        local_3 = 0.85f;
    } else {
        local_3 = 1f;
    }
    let _e552 = local_3;
    return (_e545 * _e552);
}

fn sky_grade(c_2: vec3<f32>) -> vec3<f32> {
    var c_3: vec3<f32>;
    var local_4: vec3<f32>;

    c_3 = c_2;
    if kLinearOut {
        let _e171 = c_3;
        local_4 = (_e171 / kPostGrade);
    } else {
        let _e173 = c_3;
        local_4 = _e173;
    }
    let _e175 = local_4;
    return _e175;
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
    let _e175 = dir_3;
    let _e176 = up_3;
    hc_1 = clamp(dot(_e175, _e176), 0f, 1f);
    let _e182 = hc_1;
    c_4 = mix(kSkyHorizon, kSkyZenith, vec3(pow(_e182, 0.55f)));
    let _e188 = dir_3;
    let _e189 = sun_3;
    toward_1 = max(dot(_e188, _e189), 0f);
    let _e194 = c_4;
    let _e199 = toward_1;
    let _e203 = hc_1;
    let _e210 = sky_grade(mix(_e194, vec3<f32>(0.8f, 0.7f, 0.55f), vec3(((pow(_e199, 6f) * (1f - _e203)) * 0.55f))));
    return _e210;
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
    var far_edge: f32;
    var f_1: f32;

    position_1 = position;
    up_5 = up_4;
    let _e173 = position_1;
    let _e174 = frame;
    to = (_e173 - _e174.eye.xyz);
    let _e179 = to;
    d = length(_e179);
    let _e182 = frame;
    if (_e182.sun_color.w >= 0f) {
        {
            let _e187 = frame;
            fog_start = _e187.fog_color.w;
            let _e191 = frame;
            fog_dens = max(_e191.fog_params.x, 0f);
            let _e197 = d;
            let _e198 = fog_start;
            let _e203 = fog_dens;
            t_dist = exp2((-(max((_e197 - _e198), 0f)) * _e203));
            let _e208 = t_dist;
            fog_dist = (1f - _e208);
            let _e211 = to;
            let _e212 = up_5;
            let _e215 = frame;
            world_y = (dot(_e211, vec3<f32>(_e212)) + _e215.car_light_bot.w);
            let _e220 = frame;
            let _e223 = frame;
            h_span = max((_e220.fog_params.z - _e223.fog_params.y), 1f);
            let _e230 = world_y;
            let _e231 = frame;
            let _e235 = h_span;
            h_u = clamp(((_e230 - _e231.fog_params.y) / _e235), 0f, 1f);
            let _e241 = h_u;
            let _e242 = h_u;
            let _e246 = h_u;
            h_smooth = ((_e241 * _e242) * (3f - (2f * _e246)));
            let _e251 = fog_dist;
            let _e253 = h_smooth;
            let _e254 = frame;
            fog_amt = clamp((_e251 * (1f - (_e253 * _e254.fog_params.w))), 0f, 1f);
            let _e266 = d;
            far_edge = smoothstep(6500f, 11500f, _e266);
            let _e270 = fog_amt;
            let _e271 = far_edge;
            return (1f - max(_e270, _e271));
        }
    }
    let _e275 = d;
    f_1 = (kFogMax * (1f - exp((-(max((_e275 - kFogNear), 0f)) / 1786f))));
    let _e291 = f_1;
    return (1f - _e291);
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
    var far_edge_1: f32;
    var sc_dist: f32;
    var sc_ang: f32;
    var fog_col: vec3<f32>;
    var f_2: f32;

    colour_1 = colour;
    d_2 = d_1;
    view_dir_1 = view_dir;
    up_7 = up_6;
    sun_5 = sun_4;
    let _e179 = frame;
    if (_e179.sun_color.w >= 0f) {
        {
            let _e184 = frame;
            fog_start_1 = _e184.fog_color.w;
            let _e188 = frame;
            fog_dens_1 = max(_e188.fog_params.x, 0f);
            let _e194 = d_2;
            let _e195 = fog_start_1;
            let _e200 = fog_dens_1;
            t_dist_1 = exp2((-(max((_e194 - _e195), 0f)) * _e200));
            let _e205 = t_dist_1;
            fog_dist_1 = (1f - _e205);
            let _e208 = d_2;
            let _e209 = view_dir_1;
            let _e210 = up_7;
            let _e213 = frame;
            world_y_1 = ((_e208 * dot(_e209, _e210)) + _e213.car_light_bot.w);
            let _e218 = frame;
            let _e221 = frame;
            h_span_1 = max((_e218.fog_params.z - _e221.fog_params.y), 1f);
            let _e228 = world_y_1;
            let _e229 = frame;
            let _e233 = h_span_1;
            h_u_1 = clamp(((_e228 - _e229.fog_params.y) / _e233), 0f, 1f);
            let _e239 = h_u_1;
            let _e240 = h_u_1;
            let _e244 = h_u_1;
            h_smooth_1 = ((_e239 * _e240) * (3f - (2f * _e244)));
            let _e249 = fog_dist_1;
            let _e251 = h_smooth_1;
            let _e252 = frame;
            fog_amt_1 = clamp((_e249 * (1f - (_e251 * _e252.fog_params.w))), 0f, 1f);
            let _e264 = d_2;
            far_edge_1 = smoothstep(6500f, 11500f, _e264);
            let _e267 = fog_amt_1;
            let _e268 = far_edge_1;
            fog_amt_1 = max(_e267, _e268);
            let _e270 = d_2;
            sc_dist = clamp((_e270 / 6000f), 0f, 1f);
            let _e277 = view_dir_1;
            let _e278 = sun_5;
            let _e283 = frame;
            sc_ang = pow(clamp(dot(_e277, _e278), 0f, 1f), max(_e283.fog_scatter.w, 1f));
            let _e290 = frame;
            let _e293 = frame;
            let _e296 = sc_dist;
            let _e297 = sc_ang;
            fog_col = mix(_e290.fog_color.xyz, _e293.fog_scatter.xyz, vec3((_e296 * _e297)));
            let _e302 = colour_1;
            let _e304 = fog_amt_1;
            let _e307 = fog_amt_1;
            let _e308 = fog_col;
            return ((_e302 * (1f - _e304)) + (_e307 * _e308));
        }
    }
    let _e312 = d_2;
    f_2 = (kFogMax * (1f - exp((-(max((_e312 - kFogNear), 0f)) / 1786f))));
    let _e327 = colour_1;
    let _e328 = view_dir_1;
    let _e329 = up_7;
    let _e330 = sun_5;
    let _e331 = haze_colour(_e328, _e329, _e330);
    let _e332 = f_2;
    return mix(_e327, _e331, vec3(_e332));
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
    let _e177 = position_3;
    let _e178 = frame;
    to_1 = (_e177 - _e178.eye.xyz);
    let _e183 = to_1;
    d_3 = length(_e183);
    let _e186 = to_1;
    let _e187 = d_3;
    view_dir_2 = vec3<f32>((_e186 / vec3(max(_e187, 0.001f))));
    let _e194 = colour_3;
    let _e195 = d_3;
    let _e196 = view_dir_2;
    let _e197 = up_9;
    let _e198 = sun_7;
    let _e199 = apply_haze_dir(_e194, _e195, _e196, _e197, _e198);
    return _e199;
}

fn encode_srgb(c_5: vec3<f32>) -> vec3<f32> {
    var c_6: vec3<f32>;

    c_6 = c_5;
    let _e171 = c_6;
    c_6 = max(_e171, vec3(0f));
    let _e175 = c_6;
    let _e179 = c_6;
    let _e191 = c_6;
    return mix((_e175 * 12.92f), ((1.055f * pow(_e179, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e191));
}

fn out_rgb(c_7: vec3<f32>) -> vec3<f32> {
    var c_8: vec3<f32>;
    var local_5: vec3<f32>;

    c_8 = c_7;
    if kLinearOut {
        let _e171 = c_8;
        local_5 = min(max(_e171, vec3(0f)), vec3(64f));
    } else {
        let _e178 = c_8;
        let _e179 = encode_srgb(_e178);
        local_5 = _e179;
    }
    let _e181 = local_5;
    return _e181;
}

fn sample_cascade_pcf(s: vec4<f32>, x_off: f32, inv_cascades: f32, is_far: bool) -> f32 {
    var s_1: vec4<f32>;
    var x_off_1: f32;
    var inv_cascades_1: f32;
    var is_far_1: bool;
    var uv_2: vec2<f32>;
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
    let _e177 = s_1;
    let _e183 = inv_cascades_1;
    let _e185 = x_off_1;
    let _e187 = s_1;
    uv_2 = vec2<f32>(((((_e177.x * 0.5f) + 0.5f) * _e183) + _e185), ((_e187.y * 0.5f) + 0.5f));
    let _e195 = x_off_1;
    let _e196 = frame;
    let _e199 = inv_cascades_1;
    u_lo = (_e195 + (_e196.shadow.y * _e199));
    let _e203 = x_off_1;
    let _e204 = inv_cascades_1;
    let _e206 = frame;
    let _e209 = inv_cascades_1;
    u_hi = ((_e203 + _e204) - (_e206.shadow.y * _e209));
    let _e213 = is_far_1;
    let _e215 = frame;
    if (!(_e213) && (_e215.shadow.w > 1.5f)) {
        {
            let _e221 = frame;
            let _e224 = inv_cascades_1;
            tx = ((_e221.shadow.y * _e224) * 0.72f);
            let _e229 = frame;
            ty = (_e229.shadow.y * 0.72f);
            let _e235 = uv_2;
            let _e237 = tx;
            let _e239 = u_lo;
            let _e240 = u_hi;
            let _e242 = uv_2;
            let _e245 = ty;
            uv0_ = vec2<f32>(clamp((_e235.x - _e237), _e239, _e240), clamp((_e242.y - (0.5f * _e245)), 0.0005f, 0.9995f));
            let _e253 = uv_2;
            let _e256 = tx;
            let _e259 = u_lo;
            let _e260 = u_hi;
            let _e262 = uv_2;
            let _e264 = ty;
            uv1_ = vec2<f32>(clamp((_e253.x + (0.5f * _e256)), _e259, _e260), clamp((_e262.y - _e264), 0.0005f, 0.9995f));
            let _e271 = uv_2;
            let _e273 = tx;
            let _e275 = u_lo;
            let _e276 = u_hi;
            let _e278 = uv_2;
            let _e281 = ty;
            uv2_ = vec2<f32>(clamp((_e271.x + _e273), _e275, _e276), clamp((_e278.y + (0.5f * _e281)), 0.0005f, 0.9995f));
            let _e289 = uv_2;
            let _e292 = tx;
            let _e295 = u_lo;
            let _e296 = u_hi;
            let _e298 = uv_2;
            let _e300 = ty;
            uv3_ = vec2<f32>(clamp((_e289.x - (0.5f * _e292)), _e295, _e296), clamp((_e298.y + _e300), 0.0005f, 0.9995f));
            let _e307 = uv0_;
            let _e308 = s_1;
            let _e312 = vec3<f32>(_e307.x, _e307.y, _e308.z);
            let _e315 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e312.xy, _e312.z);
            acc = _e315;
            let _e317 = acc;
            let _e318 = uv1_;
            let _e319 = s_1;
            let _e323 = vec3<f32>(_e318.x, _e318.y, _e319.z);
            let _e326 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e323.xy, _e323.z);
            acc = (_e317 + _e326);
            let _e328 = acc;
            let _e329 = uv2_;
            let _e330 = s_1;
            let _e334 = vec3<f32>(_e329.x, _e329.y, _e330.z);
            let _e337 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e334.xy, _e334.z);
            acc = (_e328 + _e337);
            let _e339 = acc;
            let _e340 = uv3_;
            let _e341 = s_1;
            let _e345 = vec3<f32>(_e340.x, _e340.y, _e341.z);
            let _e348 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e345.xy, _e345.z);
            acc = (_e339 + _e348);
            let _e350 = acc;
            return (_e350 * 0.25f);
        }
    }
    let _e353 = uv_2;
    let _e355 = u_lo;
    let _e356 = u_hi;
    let _e358 = uv_2;
    uvc = vec2<f32>(clamp(_e353.x, _e355, _e356), clamp(_e358.y, 0.0005f, 0.9995f));
    let _e365 = uvc;
    let _e366 = s_1;
    let _e370 = vec3<f32>(_e365.x, _e365.y, _e366.z);
    let _e373 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e370.xy, _e370.z);
    return _e373;
}

fn sample_cascade_pcss(s_2: vec4<f32>, x_off_2: f32, inv_cascades_2: f32, pcss_mode: f32, cascade_scale: f32, is_far_2: bool) -> f32 {
    var s_3: vec4<f32>;
    var x_off_3: f32;
    var inv_cascades_3: f32;
    var pcss_mode_1: f32;
    var cascade_scale_1: f32;
    var is_far_3: bool;
    var uv_3: vec2<f32>;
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
    var blocker_dist_m: f32;
    var local_8: f32;
    var max_r: f32;
    var penumbra: f32;
    var filter_uv: vec2<f32>;
    var local_9: i32;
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
    let _e183 = pcss_mode_1;
    if ((!(kEnablePcss) || kMobileFast) || (_e183 < 0.5f)) {
        let _e187 = s_3;
        let _e188 = x_off_3;
        let _e189 = inv_cascades_3;
        let _e190 = is_far_3;
        let _e191 = sample_cascade_pcf(_e187, _e188, _e189, _e190);
        return _e191;
    }
    let _e192 = s_3;
    let _e198 = inv_cascades_3;
    let _e200 = x_off_3;
    let _e202 = s_3;
    uv_3 = vec2<f32>(((((_e192.x * 0.5f) + 0.5f) * _e198) + _e200), ((_e202.y * 0.5f) + 0.5f));
    let _e210 = frame;
    let _e213 = inv_cascades_3;
    texel_x = (_e210.shadow.y * _e213);
    let _e216 = frame;
    texel_y = _e216.shadow.y;
    let _e220 = x_off_3;
    let _e221 = texel_x;
    u_lo_1 = (_e220 + _e221);
    let _e224 = x_off_3;
    let _e225 = inv_cascades_3;
    let _e227 = texel_x;
    u_hi_1 = ((_e224 + _e225) - _e227);
    let _e230 = frame;
    if (_e230.phase_b_params.z > 0.0001f) {
        let _e236 = dither_threshold();
        let _e237 = frame;
        local_6 = (6.2831855f * fract((_e236 + (_e237.phase_b_params.z * 0.618034f))));
    } else {
        local_6 = 0.7853982f;
    }
    let _e247 = local_6;
    ang = _e247;
    let _e249 = pcss_mode_1;
    if (_e249 > 1.5f) {
        local_7 = 6.5f;
    } else {
        local_7 = 5f;
    }
    let _e255 = local_7;
    let _e256 = cascade_scale_1;
    search_r = (_e255 * _e256);
    let _e259 = texel_x;
    let _e260 = texel_y;
    let _e262 = search_r;
    search_uv = (vec2<f32>(_e259, _e260) * _e262);
    let _e269 = uv_3;
    let _e271 = u_lo_1;
    let _e272 = u_hi_1;
    let _e274 = uv_3;
    let _e280 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, vec2<f32>(clamp(_e269.x, _e271, _e272), clamp(_e274.y, 0.0005f, 0.9995f)));
    d_center = _e280.x;
    let _e283 = d_center;
    let _e284 = s_3;
    if (_e283 < (_e284.z - 0.0002f)) {
        {
            let _e289 = blocker_sum;
            let _e290 = d_center;
            blocker_sum = (_e289 + _e290);
            let _e292 = blockers;
            blockers = (_e292 + 1i);
        }
    }
    loop {
        let _e297 = i_2;
        if !((_e297 < 8i)) {
            break;
        }
        {
            let _e304 = i_2;
            r = sqrt(((f32(_e304) + 0.5f) * 0.125f));
            let _e312 = i_2;
            let _e316 = ang;
            th = ((f32(_e312) * 2.3999631f) + _e316);
            let _e319 = th;
            let _e321 = th;
            let _e324 = r;
            let _e325 = search_uv;
            o = (vec2<f32>(cos(_e319), sin(_e321)) * (_e324 * _e325));
            let _e329 = uv_3;
            let _e331 = o;
            let _e334 = u_lo_1;
            let _e335 = u_hi_1;
            let _e337 = uv_3;
            let _e339 = o;
            suv = vec2<f32>(clamp((_e329.x + _e331.x), _e334, _e335), clamp((_e337.y + _e339.y), 0.0005f, 0.9995f));
            let _e347 = suv;
            let _e348 = textureSample(shadow_depth_raw_tex, shadow_depth_raw_smp, _e347);
            d_4 = _e348.x;
            let _e351 = d_4;
            let _e352 = s_3;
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
            let _e301 = i_2;
            i_2 = (_e301 + 1i);
        }
    }
    let _e363 = blockers;
    if (_e363 == 0i) {
        {
            let _e366 = uv_3;
            let _e368 = u_lo_1;
            let _e369 = u_hi_1;
            let _e371 = uv_3;
            let _e376 = vec2<f32>(clamp(_e366.x, _e368, _e369), clamp(_e371.y, 0.0005f, 0.9995f));
            let _e377 = s_3;
            let _e381 = vec3<f32>(_e376.x, _e376.y, _e377.z);
            let _e384 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e381.xy, _e381.z);
            return _e384;
        }
    }
    let _e385 = blocker_sum;
    let _e386 = blockers;
    avg_blocker = (_e385 / f32(_e386));
    let _e390 = s_3;
    let _e392 = avg_blocker;
    blocker_dist_m = (max((_e390.z - _e392), 0f) * 720f);
    let _e399 = pcss_mode_1;
    if (_e399 > 1.5f) {
        local_8 = 8.5f;
    } else {
        local_8 = 6f;
    }
    let _e405 = local_8;
    max_r = _e405;
    let _e407 = blocker_dist_m;
    let _e410 = cascade_scale_1;
    let _e413 = max_r;
    penumbra = clamp(((_e407 * 0.62f) * _e410), 0.85f, _e413);
    let _e416 = texel_x;
    let _e417 = texel_y;
    let _e419 = penumbra;
    filter_uv = (vec2<f32>(_e416, _e417) * _e419);
    let _e422 = pcss_mode_1;
    if (_e422 > 1.5f) {
        local_9 = 16i;
    } else {
        local_9 = 12i;
    }
    let _e428 = local_9;
    taps = _e428;
    let _e431 = taps;
    inv_taps = (1f / f32(_e431));
    loop {
        let _e439 = i_3;
        let _e440 = taps;
        if !((_e439 < _e440)) {
            break;
        }
        {
            let _e446 = i_3;
            let _e450 = inv_taps;
            r_1 = sqrt(((f32(_e446) + 0.5f) * _e450));
            let _e454 = i_3;
            let _e458 = ang;
            th_1 = ((f32(_e454) * 2.3999631f) + _e458);
            let _e461 = th_1;
            let _e463 = th_1;
            let _e466 = r_1;
            let _e467 = filter_uv;
            o_1 = (vec2<f32>(cos(_e461), sin(_e463)) * (_e466 * _e467));
            let _e471 = uv_3;
            let _e473 = o_1;
            let _e476 = u_lo_1;
            let _e477 = u_hi_1;
            let _e479 = uv_3;
            let _e481 = o_1;
            suv_1 = vec2<f32>(clamp((_e471.x + _e473.x), _e476, _e477), clamp((_e479.y + _e481.y), 0.0005f, 0.9995f));
            let _e489 = lit;
            let _e490 = suv_1;
            let _e491 = s_3;
            let _e495 = vec3<f32>(_e490.x, _e490.y, _e491.z);
            let _e498 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e495.xy, _e495.z);
            lit = (_e489 + _e498);
        }
        continuing {
            let _e443 = i_3;
            i_3 = (_e443 + 1i);
        }
    }
    let _e500 = lit;
    let _e501 = inv_taps;
    return (_e500 * _e501);
}

fn decode_shadow_color() -> vec3<f32> {
    var bits: u32;

    let _e169 = frame;
    bits = bitcast<u32>(_e169.shadow_bias.w);
    let _e174 = bits;
    if ((_e174 >> 24u) != 63u) {
        return vec3(1f);
    }
    let _e181 = bits;
    let _e185 = bits;
    let _e191 = bits;
    return (vec3<f32>(f32((_e181 & 255u)), f32(((_e185 >> 8u) & 255u)), f32(((_e191 >> 16u) & 255u))) * 0.003921569f);
}

fn shadow_ambient_tint(occluded: f32) -> vec3<f32> {
    var occluded_1: f32;
    var sc: vec3<f32>;
    var luma: f32;
    var local_10: vec3<f32>;
    var chroma: vec3<f32>;
    var depth: f32;

    occluded_1 = occluded;
    let _e171 = occluded_1;
    if (_e171 <= 0.001f) {
        return vec3(1f);
    }
    let _e176 = decode_shadow_color();
    sc = _e176;
    let _e178 = sc;
    luma = dot(_e178, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e185 = luma;
    if (_e185 > 0.01f) {
        let _e188 = sc;
        let _e189 = luma;
        local_10 = clamp((_e188 / vec3(_e189)), vec3(0.65f), vec3(1.35f));
    } else {
        local_10 = vec3(1f);
    }
    let _e200 = local_10;
    chroma = _e200;
    let _e204 = luma;
    depth = mix(0.76f, 1f, clamp(_e204, 0f, 1f));
    let _e212 = chroma;
    let _e213 = depth;
    let _e215 = occluded_1;
    return mix(vec3(1f), (_e212 * _e213), vec3(clamp(_e215, 0f, 1f)));
}

fn select_sun_cascade(p_6: vec3<f32>, n: vec3<f32>, out_sc: ptr<function, vec4<f32>>, out_x_off: ptr<function, f32>, out_inv_c: ptr<function, f32>, out_c_scale: ptr<function, f32>, out_fade: ptr<function, f32>, out_use_pcss: ptr<function, bool>, out_sc2_: ptr<function, vec4<f32>>, out_x_off2_: ptr<function, f32>, out_blend: ptr<function, f32>) -> bool {
    var p_7: vec3<f32>;
    var n_1: vec3<f32>;
    var three_c: bool;
    var local_11: f32;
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
    let _e193 = frame;
    if (_e193.shadow.x < 0.5f) {
        return false;
    }
    let _e199 = frame;
    three_c = (kThreeCascades && (_e199.shadow_mid_bias.y > 0.5f));
    let _e206 = three_c;
    if _e206 {
        local_11 = 0.33333334f;
    } else {
        local_11 = 0.5f;
    }
    let _e212 = local_11;
    inv_c = _e212;
    let _e214 = inv_c;
    (*out_inv_c) = _e214;
    let _e215 = n_1;
    nh = vec3<f32>(_e215);
    let _e218 = frame;
    let _e220 = p_7;
    let _e221 = nh;
    let _e222 = frame;
    let _e226 = (_e220 + (_e221 * _e222.shadow_bias.x));
    sn = (_e218.shadow_matrix * vec4<f32>(_e226.x, _e226.y, _e226.z, 1f));
    let _e234 = sn;
    let _e237 = sn;
    edge_n = max(abs(_e234.x), abs(_e237.y));
    let _e242 = edge_n;
    let _e245 = sn;
    let _e250 = sn;
    near_ok = (((_e242 < 1f) && (_e245.z > 0f)) && (_e250.z < 1f));
    let _e256 = three_c;
    if _e256 {
        {
            let _e257 = near_ok;
            if _e257 {
                {
                    let _e258 = sn;
                    (*out_sc) = _e258;
                    let _e259 = edge_n;
                    if (_e259 >= 0.8f) {
                        {
                            let _e262 = frame;
                            let _e264 = p_7;
                            let _e265 = nh;
                            let _e266 = frame;
                            let _e270 = (_e264 + (_e265 * _e266.shadow_mid_bias.x));
                            sm = (_e262.shadow_matrix_mid * vec4<f32>(_e270.x, _e270.y, _e270.z, 1f));
                            let _e278 = sm;
                            let _e281 = sm;
                            edge_m = max(abs(_e278.x), abs(_e281.y));
                            let _e286 = edge_m;
                            let _e289 = sm;
                            let _e294 = sm;
                            if (((_e286 < 1f) && (_e289.z > 0f)) && (_e294.z < 1f)) {
                                {
                                    let _e299 = sm;
                                    (*out_sc2_) = _e299;
                                    let _e300 = inv_c;
                                    (*out_x_off2_) = _e300;
                                    let _e303 = edge_n;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e303);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e306 = frame;
            let _e308 = p_7;
            let _e309 = nh;
            let _e310 = frame;
            let _e314 = (_e308 + (_e309 * _e310.shadow_mid_bias.x));
            sm_1 = (_e306.shadow_matrix_mid * vec4<f32>(_e314.x, _e314.y, _e314.z, 1f));
            let _e322 = sm_1;
            let _e325 = sm_1;
            edge_m_1 = max(abs(_e322.x), abs(_e325.y));
            let _e330 = edge_m_1;
            let _e333 = sm_1;
            let _e338 = sm_1;
            mid_ok = (((_e330 < 1f) && (_e333.z > 0f)) && (_e338.z < 1f));
            let _e344 = mid_ok;
            if _e344 {
                {
                    let _e345 = sm_1;
                    (*out_sc) = _e345;
                    let _e346 = inv_c;
                    (*out_x_off) = _e346;
                    (*out_c_scale) = 0.35f;
                    let _e348 = edge_m_1;
                    if (_e348 >= 0.8f) {
                        {
                            let _e351 = frame;
                            let _e353 = p_7;
                            let _e354 = nh;
                            let _e355 = frame;
                            let _e359 = (_e353 + (_e354 * _e355.shadow_far_bias.x));
                            sf = (_e351.shadow_matrix_far * vec4<f32>(_e359.x, _e359.y, _e359.z, 1f));
                            let _e367 = sf;
                            let _e370 = sf;
                            edge_f = max(abs(_e367.x), abs(_e370.y));
                            let _e375 = edge_f;
                            let _e378 = sf;
                            let _e383 = sf;
                            if (((_e375 < 1f) && (_e378.z > 0f)) && (_e383.z < 1f)) {
                                {
                                    let _e388 = sf;
                                    (*out_sc2_) = _e388;
                                    let _e390 = inv_c;
                                    (*out_x_off2_) = (2f * _e390);
                                    let _e394 = edge_m_1;
                                    (*out_blend) = smoothstep(0.8f, 0.98f, _e394);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e397 = frame;
            let _e399 = p_7;
            let _e400 = nh;
            let _e401 = frame;
            let _e405 = (_e399 + (_e400 * _e401.shadow_far_bias.x));
            sf_1 = (_e397.shadow_matrix_far * vec4<f32>(_e405.x, _e405.y, _e405.z, 1f));
            let _e413 = sf_1;
            let _e416 = sf_1;
            edge_f_1 = max(abs(_e413.x), abs(_e416.y));
            let _e421 = edge_f_1;
            let _e424 = sf_1;
            let _e429 = sf_1;
            if (((_e421 < 1f) && (_e424.z > 0f)) && (_e429.z < 1f)) {
                {
                    let _e434 = sf_1;
                    (*out_sc) = _e434;
                    let _e436 = inv_c;
                    (*out_x_off) = (2f * _e436);
                    let _e440 = edge_f_1;
                    (*out_fade) = smoothstep(0.84f, 1f, _e440);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e445 = frame;
    if (_e445.shadow_far_bias.y > 0.5f) {
        {
            let _e450 = near_ok;
            if _e450 {
                {
                    let _e451 = sn;
                    (*out_sc) = _e451;
                    let _e452 = edge_n;
                    if (_e452 >= 0.78f) {
                        {
                            let _e455 = frame;
                            let _e457 = p_7;
                            let _e458 = nh;
                            let _e459 = frame;
                            let _e463 = (_e457 + (_e458 * _e459.shadow_far_bias.x));
                            sf_2 = (_e455.shadow_matrix_far * vec4<f32>(_e463.x, _e463.y, _e463.z, 1f));
                            let _e471 = sf_2;
                            let _e474 = sf_2;
                            edge_f_2 = max(abs(_e471.x), abs(_e474.y));
                            let _e479 = edge_f_2;
                            let _e482 = sf_2;
                            let _e487 = sf_2;
                            if (((_e479 < 1f) && (_e482.z > 0f)) && (_e487.z < 1f)) {
                                {
                                    let _e492 = sf_2;
                                    (*out_sc2_) = _e492;
                                    (*out_x_off2_) = 0.5f;
                                    let _e496 = edge_n;
                                    (*out_blend) = smoothstep(0.78f, 0.98f, _e496);
                                }
                            }
                        }
                    }
                    return true;
                }
            }
            let _e499 = frame;
            let _e501 = p_7;
            let _e502 = nh;
            let _e503 = frame;
            let _e507 = (_e501 + (_e502 * _e503.shadow_far_bias.x));
            sf_3 = (_e499.shadow_matrix_far * vec4<f32>(_e507.x, _e507.y, _e507.z, 1f));
            let _e515 = sf_3;
            let _e518 = sf_3;
            edge_f_3 = max(abs(_e515.x), abs(_e518.y));
            let _e523 = edge_f_3;
            let _e526 = sf_3;
            let _e531 = sf_3;
            if (((_e523 < 1f) && (_e526.z > 0f)) && (_e531.z < 1f)) {
                {
                    let _e536 = sf_3;
                    (*out_sc) = _e536;
                    (*out_x_off) = 0.5f;
                    (*out_inv_c) = 0.5f;
                    let _e541 = edge_f_3;
                    (*out_fade) = smoothstep(0.82f, 1f, _e541);
                    (*out_use_pcss) = false;
                    return true;
                }
            }
            return false;
        }
    }
    let _e546 = near_ok;
    if !(_e546) {
        return false;
    }
    let _e549 = sn;
    (*out_sc) = _e549;
    let _e552 = edge_n;
    (*out_fade) = smoothstep(0.8f, 1f, _e552);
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
    var local_12: f32;
    var pcss_mode_2: f32;
    var lit_1: f32;

    p_9 = p_8;
    n_3 = n_2;
    allow_pcss_1 = allow_pcss;
    fast_1tap_1 = fast_1tap;
    let _e186 = p_9;
    let _e187 = n_3;
    let _e206 = select_sun_cascade(_e186, _e187, (&sc_1), (&x_off_4), (&inv_c_1), (&c_scale), (&fade_out), (&use_pcss), (&sc2_), (&x_off2_), (&blend));
    if !(_e206) {
        return 1f;
    }
    let _e209 = allow_pcss_1;
    let _e210 = use_pcss;
    if (_e209 && _e210) {
        let _e212 = frame;
        local_12 = _e212.shadow_mid_bias.z;
    } else {
        local_12 = 0f;
    }
    let _e217 = local_12;
    pcss_mode_2 = _e217;
    let _e219 = sc_1;
    let _e220 = x_off_4;
    let _e221 = inv_c_1;
    let _e222 = pcss_mode_2;
    let _e223 = c_scale;
    let _e224 = fast_1tap_1;
    let _e225 = use_pcss;
    let _e228 = sample_cascade_pcss(_e219, _e220, _e221, _e222, _e223, (_e224 || !(_e225)));
    lit_1 = _e228;
    let _e230 = fast_1tap_1;
    let _e232 = blend;
    if (!(_e230) && (_e232 > 0.001f)) {
        {
            let _e236 = lit_1;
            let _e237 = sc2_;
            let _e238 = x_off2_;
            let _e239 = inv_c_1;
            let _e241 = sample_cascade_pcf(_e237, _e238, _e239, true);
            let _e242 = blend;
            lit_1 = mix(_e236, _e241, _e242);
        }
    }
    let _e244 = lit_1;
    let _e246 = fade_out;
    return clamp(mix(_e244, 1f, _e246), 0f, 1f);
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
    let _e182 = p_11;
    let _e183 = n_5;
    let _e202 = select_sun_cascade(_e182, _e183, (&sc_2), (&x_off_5), (&inv_c_2), (&c_scale_1), (&fade_out_1), (&use_pcss_1), (&sc2_1), (&x_off2_1), (&blend_1));
    if !(_e202) {
        return 1f;
    }
    let _e205 = sc_2;
    let _e206 = x_off_5;
    let _e207 = inv_c_2;
    let _e208 = use_pcss_1;
    let _e210 = sample_cascade_pcf(_e205, _e206, _e207, !(_e208));
    lit_2 = _e210;
    let _e212 = blend_1;
    if (_e212 > 0.001f) {
        {
            let _e215 = lit_2;
            let _e216 = sc2_1;
            let _e217 = x_off2_1;
            let _e218 = inv_c_2;
            let _e220 = sample_cascade_pcf(_e216, _e217, _e218, true);
            let _e221 = blend_1;
            lit_2 = mix(_e215, _e220, _e221);
        }
    }
    let _e223 = lit_2;
    let _e225 = fade_out_1;
    return clamp(mix(_e223, 1f, _e225), 0f, 1f);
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
    let _e182 = dxy_1;
    let _e183 = dxy_1;
    nz = sqrt(max((1f - dot(_e182, _e183)), 0.01f));
    let _e190 = n_7;
    nh_1 = vec3<f32>(_e190);
    let _e193 = dp2_1;
    let _e194 = nh_1;
    dp2perp = cross(_e193, _e194);
    let _e197 = nh_1;
    let _e198 = dp1_1;
    dp1perp = cross(_e197, _e198);
    let _e201 = dp2perp;
    let _e202 = duv1_1;
    let _e205 = dp1perp;
    let _e206 = duv2_1;
    T = ((_e201 * _e202.x) + (_e205 * _e206.x));
    let _e211 = dp2perp;
    let _e212 = duv1_1;
    let _e215 = dp1perp;
    let _e216 = duv2_1;
    B = ((_e211 * _e212.y) + (_e215 * _e216.y));
    let _e221 = T;
    let _e222 = T;
    let _e224 = B;
    let _e225 = B;
    invmax = inverseSqrt((max(dot(_e221, _e222), dot(_e224, _e225)) + 0.00000001f));
    let _e232 = invmax;
    if (_e232 > 1000f) {
        let _e235 = n_7;
        return _e235;
    }
    let _e236 = dxy_1;
    let _e238 = invmax;
    sx = (_e236.x * _e238);
    let _e241 = dxy_1;
    let _e243 = invmax;
    sy = (_e241.y * _e243);
    let _e246 = T;
    let _e247 = sx;
    let _e249 = B;
    let _e250 = sy;
    let _e254 = n_7;
    let _e255 = nz;
    return normalize((vec3<f32>(((_e246 * _e247) + (_e249 * _e250))) + (_e254 * _e255)));
}

fn perturb_normal_dxy_dp(n_8: vec3<f32>, dp1_2: vec3<f32>, dp2_2: vec3<f32>, uv_4: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var dp1_3: vec3<f32>;
    var dp2_3: vec3<f32>;
    var uv_5: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_9 = n_8;
    dp1_3 = dp1_2;
    dp2_3 = dp2_2;
    uv_5 = uv_4;
    dxy_3 = dxy_2;
    let _e179 = n_9;
    let _e180 = dp1_3;
    let _e181 = dp2_3;
    let _e182 = uv_5;
    let _e183 = dpdx(_e182);
    let _e184 = uv_5;
    let _e185 = dpdy(_e184);
    let _e186 = dxy_3;
    let _e187 = perturb_normal_dxy_dp_duv(_e179, _e180, _e181, _e183, _e185, _e186);
    return _e187;
}

fn perturb_normal_dxy(n_10: vec3<f32>, pos: vec3<f32>, uv_6: vec2<f32>, dxy_4: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_7: vec2<f32>;
    var dxy_5: vec2<f32>;

    n_11 = n_10;
    pos_1 = pos;
    uv_7 = uv_6;
    dxy_5 = dxy_4;
    let _e177 = n_11;
    let _e178 = pos_1;
    let _e179 = dpdx(_e178);
    let _e180 = pos_1;
    let _e181 = dpdy(_e180);
    let _e182 = uv_7;
    let _e183 = dxy_5;
    let _e184 = perturb_normal_dxy_dp(_e177, _e179, _e181, _e182, _e183);
    return _e184;
}

fn perturb_normal(n_12: vec3<f32>, pos_2: vec3<f32>, uv_8: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_13: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_9: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_13 = n_12;
    pos_3 = pos_2;
    uv_9 = uv_8;
    nm_xy_1 = nm_xy;
    let _e177 = n_13;
    let _e178 = pos_3;
    let _e179 = uv_9;
    let _e180 = nm_xy_1;
    let _e186 = perturb_normal_dxy(_e177, _e178, _e179, ((_e180 * 2f) - vec2(1f)));
    return _e186;
}

fn render_to_game_dir(d_5: vec3<f32>) -> vec3<f32> {
    var d_6: vec3<f32>;

    d_6 = d_5;
    let _e171 = d_6;
    let _e172 = frame;
    let _e176 = d_6;
    let _e177 = frame;
    let _e181 = d_6;
    let _e182 = frame;
    return normalize(vec3<f32>(dot(_e171, _e172.env_basis_x.xyz), dot(_e176, _e177.env_basis_y.xyz), dot(_e181, _e182.env_basis_z.xyz)));
}

fn hex_hash22_(p_12: vec2<f32>) -> vec2<f32> {
    var p_13: vec2<f32>;
    var p3_: vec3<f32>;

    p_13 = p_12;
    let _e171 = p_13;
    p3_ = fract((vec3<f32>(_e171.xyx) * vec3<f32>(0.1031f, 0.103f, 0.0973f)));
    let _e181 = p3_;
    let _e182 = p3_;
    let _e183 = p3_;
    p3_ = (_e181 + vec3(dot(_e182, (_e183.yzx + vec3(33.33f)))));
    let _e191 = p3_;
    let _e193 = p3_;
    let _e196 = p3_;
    return fract(((_e191.xx + _e193.yz) * _e196.zy));
}

fn hex_rot_v(cs: vec2<f32>, v_1: vec2<f32>) -> vec2<f32> {
    var cs_1: vec2<f32>;
    var v_2: vec2<f32>;

    cs_1 = cs;
    v_2 = v_1;
    let _e173 = cs_1;
    let _e175 = v_2;
    let _e178 = cs_1;
    let _e180 = v_2;
    let _e184 = cs_1;
    let _e187 = v_2;
    let _e190 = cs_1;
    let _e192 = v_2;
    return vec2<f32>(((_e173.x * _e175.x) + (_e178.y * _e180.y)), ((-(_e184.y) * _e187.x) + (_e190.x * _e192.y)));
}

fn hex_rot_t(cs_2: vec2<f32>, v_3: vec2<f32>) -> vec2<f32> {
    var cs_3: vec2<f32>;
    var v_4: vec2<f32>;

    cs_3 = cs_2;
    v_4 = v_3;
    let _e173 = cs_3;
    let _e175 = v_4;
    let _e178 = cs_3;
    let _e180 = v_4;
    let _e184 = cs_3;
    let _e186 = v_4;
    let _e189 = cs_3;
    let _e191 = v_4;
    return vec2<f32>(((_e173.x * _e175.x) - (_e178.y * _e180.y)), ((_e184.y * _e186.x) + (_e189.x * _e191.y)));
}

fn hex_tile_setup(uv_10: vec2<f32>, base_w: ptr<function, vec3<f32>>) -> HexTileSample {
    var uv_11: vec2<f32>;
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

    uv_11 = uv_10;
    let _e174 = uv_11;
    let _e175 = kScale;
    st = (_e174 * _e175);
    let _e187 = to_grid;
    let _e188 = st;
    g = (_e187 * _e188);
    let _e191 = g;
    gi = floor(_e191);
    let _e194 = g;
    gf = fract(_e194);
    let _e203 = gf;
    let _e205 = gf;
    if (_e203.x > _e205.y) {
        {
            let _e208 = gi;
            v1_ = _e208;
            let _e209 = gi;
            v2_ = (_e209 + vec2<f32>(1f, 0f));
            let _e214 = gi;
            v3_ = (_e214 + vec2<f32>(1f, 1f));
            let _e220 = gf;
            w1_ = f32((1f - _e220.x));
            let _e224 = gf;
            let _e226 = gf;
            w2_ = f32((_e224.x - _e226.y));
            let _e230 = gf;
            w3_ = f32(_e230.y);
        }
    } else {
        {
            let _e233 = gi;
            v1_ = _e233;
            let _e234 = gi;
            v2_ = (_e234 + vec2<f32>(0f, 1f));
            let _e239 = gi;
            v3_ = (_e239 + vec2<f32>(1f, 1f));
            let _e245 = gf;
            w1_ = f32((1f - _e245.y));
            let _e249 = gf;
            let _e251 = gf;
            w2_ = f32((_e249.y - _e251.x));
            let _e255 = gf;
            w3_ = f32(_e255.x);
        }
    }
    let _e258 = v1_;
    let _e259 = hex_hash22_(_e258);
    h1_ = _e259;
    let _e261 = v2_;
    let _e262 = hex_hash22_(_e261);
    h2_ = _e262;
    let _e264 = v3_;
    let _e265 = hex_hash22_(_e264);
    h3_ = _e265;
    let _e267 = h1_;
    a1_ = (_e267.x * 6.2831855f);
    let _e272 = h2_;
    a2_ = (_e272.x * 6.2831855f);
    let _e277 = h3_;
    a3_ = (_e277.x * 6.2831855f);
    let _e284 = a1_;
    let _e286 = a1_;
    s_4.cs1_ = vec2<f32>(cos(_e284), sin(_e286));
    let _e290 = a2_;
    let _e292 = a2_;
    s_4.cs2_ = vec2<f32>(cos(_e290), sin(_e292));
    let _e296 = a3_;
    let _e298 = a3_;
    s_4.cs3_ = vec2<f32>(cos(_e296), sin(_e298));
    let _e302 = s_4;
    let _e304 = uv_11;
    let _e305 = hex_rot_v(_e302.cs1_, _e304);
    let _e306 = h1_;
    s_4.uv1_ = (_e305 + _e306);
    let _e309 = s_4;
    let _e311 = uv_11;
    let _e312 = hex_rot_v(_e309.cs2_, _e311);
    let _e313 = h2_;
    s_4.uv2_ = (_e312 + _e313);
    let _e316 = s_4;
    let _e318 = uv_11;
    let _e319 = hex_rot_v(_e316.cs3_, _e318);
    let _e320 = h3_;
    s_4.uv3_ = (_e319 + _e320);
    let _e322 = w1_;
    let _e323 = w2_;
    let _e324 = w3_;
    (*base_w) = pow(max(vec3<f32>(_e322, _e323, _e324), vec3(0f)), vec3(5f));
    let _e332 = s_4;
    return _e332;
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
    let _e177 = c1_1;
    let _e184 = c2_1;
    let _e191 = c3_1;
    lum = vec3<f32>(dot(_e177.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e184.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)), dot(_e191.xyz, vec3<f32>(0.299f, 0.587f, 0.114f)));
    let _e200 = base_w_2;
    let _e201 = lum;
    w = (_e200 * exp2((_e201 * 0.5f)));
    let _e207 = w;
    let _e208 = w;
    let _e210 = w;
    let _e213 = w;
    return (_e207 / vec3(max(((_e208.x + _e210.y) + _e213.z), 0.00001f)));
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
    var local_13: bool;
    var s_5: f32;
    var e: f32;
    var local_14: bool;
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
    var local_15: f32;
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
    var local_16: vec3<f32>;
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
    var local_17: vec3<f32>;
    var local_18: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_19: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_20: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_21: f32;
    var shadow_scale: f32;
    var t_sec: f32;
    var wind: f32;
    var wp: vec2<f32>;
    var t_x: vec3<f32>;
    var t_z: vec3<f32>;
    var dist_atten: f32;
    var micro_atten: f32;
    var meander: f32;
    var f_ang: f32;
    var flow_a: vec2<f32>;
    var flow_b: vec2<f32>;
    var grad: vec2<f32> = vec2(0f);
    var crest: f32 = 0f;
    var wuv_a: vec2<f32>;
    var wp_rot: vec2<f32>;
    var wuv_b: vec2<f32>;
    var nm_a: vec2<f32>;
    var local_22: vec2<f32>;
    var nm_b: vec2<f32>;
    var k0_: vec2<f32>;
    var k1_: vec2<f32>;
    var s0_: f32;
    var s1_: f32;
    var m1_k: vec2<f32>;
    var m2_k: vec2<f32>;
    var p1_: f32;
    var p2_: f32;
    var nw: vec3<f32>;
    var nw_fres: vec3<f32>;
    var nv: f32;
    var fresnel: f32;
    var nw_refl: vec3<f32>;
    var r_dir: vec3<f32>;
    var r_up: f32;
    var refl_mip: f32;
    var refl: vec3<f32>;
    var env_c: vec3<f32>;
    var sky_r: vec3<f32>;
    var hor_lift: f32;
    var shore_a: f32;
    var depth_m: f32;
    var extinction: vec3<f32> = vec3<f32>(0.42f, 0.14f, 0.095f);
    var transmittance: vec3<f32>;
    var sun_elev_1: f32;
    var sun_above: f32;
    var water_illum: vec3<f32>;
    var shallow_tint: vec3<f32>;
    var deep_tint: vec3<f32>;
    var body_col: vec3<f32>;
    var sss_ang: f32;
    var crest_mask: f32;
    var h_w: vec3<f32>;
    var nh_2: f32;
    var nl_w: f32;
    var a1_1: f32 = 0.000576f;
    var d_g1_: f32;
    var ggx_glint: f32;
    var a2_1: f32 = 0.0225f;
    var d_g2_: f32;
    var ggx_sheen: f32;
    var local_23: f32;
    var shade_w: f32;
    var spec_col: vec3<f32>;
    var w_col: vec3<f32>;
    var shore_zone: f32;
    var rapids_slope: f32;
    var foam_drive: f32;
    var foam_band: f32 = 0f;
    var flow_uv: vec2<f32>;
    var lap: f32;
    var foam_a: f32;
    var foam_b: f32;
    var foam_tex: f32;
    var foam_col: vec3<f32>;
    var w_enc: vec3<f32>;
    var depth_opac: f32;
    var local_24: f32;
    var edge_feather: f32;
    var wa: f32;
    var local_25: vec4<f32>;
    var t: vec4<f32>;
    var use_hex: bool = false;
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
    var hex_eligible: bool;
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
    var c_10: vec4<f32>;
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
    var c_11: vec4<f32>;
    var raw_c: f32;
    var edge_mask_c: f32;
    var local_26: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var add_col: vec4<f32>;
    var t_sec_1: f32;
    var base_uv: vec2<f32>;
    var f1_: vec4<f32>;
    var f2_: vec4<f32>;
    var op: vec4<f32>;
    var local_27: f32;
    var sun_above_a: f32;
    var foam_lit: vec3<f32>;
    var add_lin: vec3<f32>;
    var a_fw: f32;
    var local_28: f32;
    var n_14: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var local_29: f32;
    var local_30: f32;
    var local_31: f32;
    var nm_near: f32;
    var local_32: f32;
    var local_33: f32;
    var local_34: f32;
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
    var sp_b_probe: vec4<f32>;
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
    var ao_s: vec3<f32>;
    var ndl: f32;
    var raw_shade: f32 = 1f;
    var is_bb_shadow: bool;
    var local_35: vec3<f32>;
    var s_val: f32;
    var local_36: f32;
    var shade: f32;
    var local_37: f32;
    var ibl_amb: f32;
    var hemi_amb: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
    var is_foliage_sss: bool;
    var sun_elev_fol: f32;
    var sss_vis: f32;
    var bs_d: f32;
    var back_scatter: f32;
    var rim_wrap: f32;
    var local_38: f32;
    var sss_gain: f32;
    var fol_sss: vec3<f32>;
    var surf_gloss: f32 = 0f;
    var road_layer_spec: f32 = 0f;
    var road_layer_gloss: f32 = 1f;
    var is_road_pix: bool;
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
    var r_dir_1: vec3<f32>;
    var r_up_1: f32;
    var refl_mip_1: f32;
    var local_40: vec3<f32>;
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
    var local_41: f32;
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
    var local_42: i32;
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
    var c_12: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pattern: f32;
    var dist: f32;
    var att: f32;
    var edge: f32;
    var nl_hl: f32;
    var facing: f32;
    var emissive_force: f32;
    var has_lm: bool;
    var has_em: bool;
    var lm_gain: f32;
    var lm: vec3<f32>;
    var lit_flag: f32;
    var em_gain: f32;
    var em_uv: vec2<f32>;
    var local_43: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_44: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var c4_: vec2<f32>;
    var mask_s: vec4<f32>;
    var local_45: f32;
    var mask_val: f32;
    var local_46: f32;
    var noise_v: f32;
    var gain: f32;
    var namp: f32;
    var fade: f32;
    var raw_a: f32;
    var local_47: f32;
    var rn: f32;
    var mid_mask: f32;
    var local_48: f32;
    var encoded_2: vec3<f32>;

    let _e169 = draw;
    blend_2 = u32((_e169.params.x + 0.5f));
    let _e176 = draw;
    flags = u32(round(_e176.params.y));
    let _e182 = v_position_1;
    let _e183 = dpdx(_e182);
    dp1_quad = _e183;
    let _e185 = v_position_1;
    let _e186 = dpdy(_e185);
    dp2_quad = _e186;
    let _e188 = v_uv0_1;
    let _e189 = dpdx(_e188);
    uv0_dx_quad = _e189;
    let _e191 = v_uv0_1;
    let _e192 = dpdy(_e191);
    uv0_dy_quad = _e192;
    let _e196 = flags;
    if ((kWorldPassMode != 2i) && ((_e196 & kFlagSky) != 0u)) {
        {
            let _e201 = v_position_1;
            let _e203 = draw;
            let _e207 = draw;
            let _e211 = sky_colour(normalize(_e201), normalize(_e203.up.xyz), normalize(_e207.sun.xyz));
            let _e212 = sky_grade(_e211);
            let _e213 = out_rgb(_e212);
            out_color = vec4<f32>(_e213.x, _e213.y, _e213.z, 1f);
            return;
        }
    } else {
        {
            let _e219 = dither_threshold();
            door = _e219;
            let _e221 = draw;
            swap = _e221.sun.w;
            let _e225 = swap;
            if (_e225 < 1.5f) {
                let _e228 = door;
                let _e229 = swap;
                local_13 = (_e228 >= _e229);
            } else {
                let _e231 = swap;
                let _e234 = door;
                let _e235 = swap;
                local_13 = ((_e231 > 2.5f) && (_e234 < (_e235 - 3f)));
            }
            let _e241 = local_13;
            if _e241 {
                discard;
            }
            let _e242 = flags;
            let _e246 = frame;
            if (((_e242 & kFlagBillboard) != 0u) && (_e246.world_fade.y > 0f)) {
                {
                    let _e252 = door;
                    let _e253 = v_fade_1;
                    let _e256 = door;
                    let _e257 = v_fade_1;
                    if ((_e252 >= _e253.x) || (_e256 < _e257.y)) {
                        discard;
                    }
                }
            } else {
                let _e261 = flags;
                let _e270 = frame;
                if (((_e261 & 896u) != 0u) && (_e270.world_fade.y > 0f)) {
                    {
                        let _e276 = v_fade_1;
                        s_5 = _e276.x;
                        let _e279 = v_fade_1;
                        e = _e279.y;
                        let _e282 = flags;
                        if ((_e282 & kFlagLodNear) != 0u) {
                            let _e286 = door;
                            let _e287 = s_5;
                            local_14 = (_e286 < _e287);
                        } else {
                            let _e289 = door;
                            let _e290 = e;
                            let _e292 = flags;
                            let _e296 = door;
                            let _e297 = s_5;
                            local_14 = ((_e289 < _e290) || (((_e292 & kFlagLodFar) != 0u) && (_e296 >= _e297)));
                        }
                        let _e302 = local_14;
                        if _e302 {
                            discard;
                        }
                    }
                }
            }
            let _e305 = flags;
            if ((kWorldPassMode != 2i) && ((_e305 & kFlagUnlitVertexColor) != 0u)) {
                {
                    let _e310 = flags;
                    if ((_e310 & kFlagTextured) != 0u) {
                        {
                            let _e314 = draw;
                            up_led = normalize(_e314.up.xyz);
                            let _e319 = draw;
                            sun_led = normalize(_e319.sun.xyz);
                            let _e324 = frame;
                            t_led = max(_e324.env_basis_x.w, 0f);
                            let _e330 = draw;
                            mask_rep = clamp(_e330.tint.z, 4f, 128f);
                            let _e337 = v_uv0_1;
                            anim_uv = _e337;
                            let _e341 = draw;
                            if (_e341.tint.w < 1.5f) {
                                {
                                    let _e350 = t_led;
                                    if (_e350 < 1.5f) {
                                        {
                                            row_idx = 0i;
                                            let _e356 = t_led;
                                            beat = (1f + (0.3f * exp((-(fract((_e356 / 1.5f))) * 4f))));
                                        }
                                    } else {
                                        let _e366 = t_led;
                                        if (_e366 < 3f) {
                                            {
                                                row_idx = 1i;
                                                let _e372 = t_led;
                                                beat = (1f + (0.3f * exp((-(fract(((_e372 - 1.5f) / 1.5f))) * 4f))));
                                            }
                                        } else {
                                            let _e384 = t_led;
                                            if (_e384 < 4f) {
                                                {
                                                    row_idx = 2i;
                                                    let _e390 = t_led;
                                                    beat = (1.05f + (0.38f * exp((-(fract(_e390)) * 4.5f))));
                                                }
                                            } else {
                                                let _e398 = t_led;
                                                if (_e398 < 5f) {
                                                    {
                                                        row_idx = 3i;
                                                        let _e404 = t_led;
                                                        beat = (1.1f + (0.42f * exp((-(fract(_e404)) * 4.5f))));
                                                    }
                                                } else {
                                                    let _e412 = t_led;
                                                    if (_e412 < 6f) {
                                                        {
                                                            row_idx = 4i;
                                                            let _e418 = t_led;
                                                            beat = (1.15f + (0.48f * exp((-(fract(_e418)) * 4.5f))));
                                                        }
                                                    } else {
                                                        let _e426 = t_led;
                                                        if (_e426 < 10.5f) {
                                                            {
                                                                let _e430 = t_led;
                                                                row_idx = (5i + i32(floor((fract((_e430 * 2.5f)) * 2f))));
                                                                let _e441 = t_led;
                                                                beat = (1.25f + (0.3f * sin((_e441 * 15.707963f))));
                                                            }
                                                        } else {
                                                            {
                                                                row_idx = 7i;
                                                                let _e450 = t_led;
                                                                beat = (0.95f + (0.08f * sin((_e450 * 2.2f))));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e456 = v_uv0_1;
                                    let _e458 = v_uv0_1;
                                    let _e460 = row_idx;
                                    anim_uv = vec2<f32>(_e456.x, fract((_e458.y + (f32(_e460) * 0.125f))));
                                    let _e468 = beat;
                                    emissive_boost = (1.55f * _e468);
                                }
                            } else {
                                {
                                    let _e470 = t_led;
                                    let _e473 = floor((_e470 * 0.75f));
                                    frame_idx = i32((_e473 - (floor((_e473 / 16f)) * 16f)));
                                    let _e481 = frame_idx;
                                    col_i = (_e481 % 8i);
                                    let _e485 = frame_idx;
                                    row_i = (_e485 / 8i);
                                    let _e489 = v_uv0_1;
                                    let _e491 = col_i;
                                    let _e497 = v_uv0_1;
                                    let _e499 = row_i;
                                    anim_uv = vec2<f32>(fract((_e489.x + (f32(_e491) * 0.125f))), fract((_e497.y + (f32(_e499) * 0.5f))));
                                    emissive_boost = 1.3f;
                                }
                            }
                            let _e507 = anim_uv;
                            let _e508 = textureSample(albedo_tex, albedo_smp, _e507);
                            led_rgb = _e508.xyz;
                            let _e511 = flags;
                            if ((_e511 & kFlagVertexBlend) != 0u) {
                                {
                                    let _e515 = v_uv0_1;
                                    let _e516 = mask_rep;
                                    let _e518 = textureSample(layer_b_tex, layer_b_smp, (_e515 * _e516));
                                    mask_rgb = _e518.xyz;
                                    let _e521 = mask_rgb;
                                    mask_luma = clamp(dot(_e521, vec3(0.3333f)), 0f, 1f);
                                    let _e529 = led_rgb;
                                    let _e532 = mask_luma;
                                    led_rgb = (_e529 * mix(0.62f, 1.18f, _e532));
                                }
                            }
                            let _e535 = led_rgb;
                            let _e536 = emissive_boost;
                            let _e538 = draw;
                            led_col = ((_e535 * _e536) * _e538.up.w);
                            let _e543 = led_col;
                            let _e544 = v_position_1;
                            let _e545 = up_led;
                            let _e546 = sun_led;
                            let _e547 = apply_haze(_e543, _e544, _e545, _e546);
                            led_col = _e547;
                            let _e548 = led_col;
                            let _e549 = out_rgb(_e548);
                            if kLinearOut {
                                local_15 = 0f;
                            } else {
                                local_15 = 1f;
                            }
                            let _e553 = local_15;
                            out_color = vec4<f32>(_e549.x, _e549.y, _e549.z, _e553);
                            return;
                        }
                    } else {
                        let _e558 = draw;
                        if (_e558.params.w > 1.5f) {
                            {
                                let _e563 = v_colour_1;
                                t_lo = clamp(((_e563.x - 0.17255f) / 0.58039f), 0f, 1f);
                                let _e577 = t_lo;
                                g_expected = (0.57647f + (0.06667f * _e577));
                                let _e581 = g_expected;
                                let _e582 = v_colour_1;
                                t_hi = clamp(((_e581 - _e582.y) / 0.4902f), 0f, 1f);
                                let _e594 = t_lo;
                                let _e595 = t_hi;
                                u_heat = (0.5f * (_e594 + _e595));
                                let _e619 = srgb_green;
                                let _e620 = srgb_yellow;
                                let _e623 = u_heat;
                                srgb_col = mix(_e619, _e620, vec3(smoothstep(0f, 0.48f, _e623)));
                                let _e628 = srgb_col;
                                let _e629 = srgb_orange;
                                let _e632 = u_heat;
                                srgb_col = mix(_e628, _e629, vec3(smoothstep(0.46f, 0.76f, _e632)));
                                let _e636 = srgb_col;
                                let _e637 = srgb_red;
                                let _e640 = u_heat;
                                srgb_col = mix(_e636, _e637, vec3(smoothstep(0.72f, 1f, _e640)));
                                let _e648 = v_uv0_1;
                                au = abs(_e648.x);
                                let _e652 = v_uv0_1;
                                let _e654 = au;
                                let _e655 = kChevronSweep;
                                chev_s = (_e652.y + (_e654 * _e655));
                                let _e659 = chev_s;
                                let _e660 = kChevronPitch;
                                cell_u = (_e659 / _e660);
                                let _e663 = cell_u;
                                phase = f32(fract(_e663));
                                let _e667 = cell_u;
                                let _e668 = fwidth(_e667);
                                aa_s = max(_e668, 0.012f);
                                let _e672 = v_uv0_1;
                                let _e674 = fwidth(_e672.x);
                                aa_u = f32(max(_e674, 0.014f));
                                let _e681 = aa_u;
                                let _e684 = aa_u;
                                let _e686 = au;
                                lat_ribbon = (1f - smoothstep((0.6f - _e681), (0.96f + _e684), _e686));
                                let _e693 = au;
                                spine_soft = (1f - smoothstep(0f, 0.72f, _e693));
                                let _e698 = aa_u;
                                let _e701 = au;
                                let _e706 = aa_u;
                                let _e708 = au;
                                edge_frame = (smoothstep((0.76f - _e698), 0.88f, _e701) * (1f - smoothstep(0.9f, (0.98f + _e706), _e708)));
                                let _e713 = au;
                                wing_taper = (_e713 * 0.055f);
                                let _e718 = wing_taper;
                                let _e720 = aa_s;
                                let _e725 = wing_taper;
                                let _e727 = aa_s;
                                let _e731 = phase;
                                back_edge = smoothstep(((0.46f + _e718) - (_e720 * 0.85f)), ((0.51f + _e725) + (_e727 * 0.85f)), _e731);
                                let _e736 = aa_s;
                                let _e741 = aa_s;
                                let _e745 = phase;
                                front_edge = (1f - smoothstep((0.84f - (_e736 * 0.85f)), (0.89f + (_e741 * 0.85f)), _e745));
                                let _e749 = back_edge;
                                let _e750 = front_edge;
                                chev_raw = (_e749 * _e750);
                                let _e755 = aa_s;
                                far_filter = smoothstep(0.18f, 0.48f, _e755);
                                let _e758 = chev_raw;
                                let _e760 = far_filter;
                                chev_mask = mix(_e758, 0.38f, _e760);
                                let _e765 = aa_u;
                                let _e768 = aa_u;
                                let _e770 = au;
                                chev_lat = (1f - smoothstep((0.74f - _e765), (0.94f + _e768), _e770));
                                let _e774 = chev_mask;
                                let _e775 = chev_lat;
                                chev = (_e774 * _e775);
                                let _e780 = phase;
                                let _e782 = front_edge;
                                let _e785 = far_filter;
                                let _e788 = chev_lat;
                                lead_rim = (((smoothstep(0.68f, 0.85f, _e780) * _e782) * (1f - _e785)) * _e788);
                                let _e791 = lead_rim;
                                let _e794 = chev;
                                let _e798 = spine_soft;
                                highlight = clamp((((_e791 * 0.42f) + (_e794 * 0.18f)) + (_e798 * 0.1f)), 0f, 0.55f);
                                let _e806 = srgb_col;
                                let _e807 = srgb_col;
                                let _e816 = highlight;
                                srgb_lit = mix(_e806, min((_e807 + vec3<f32>(0.18f, 0.18f, 0.16f)), vec3(1f)), vec3(_e816));
                                let _e820 = srgb_lit;
                                let _e823 = edge_frame;
                                srgb_lit = (_e820 * (1f - (0.35f * _e823)));
                                let _e827 = srgb_lit;
                                lin_col = pow(max(_e827, vec3(0f)), vec3(2.2f));
                                let _e835 = frame;
                                night_k = clamp(_e835.sky_color.w, 0f, 1f);
                                let _e844 = night_k;
                                tod_gain = mix(2.15f, 0.92f, _e844);
                                let _e851 = u_heat;
                                brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e851));
                                let _e855 = lat_ribbon;
                                let _e858 = spine_soft;
                                let _e862 = edge_frame;
                                ribbon_a = ((_e855 * (0.34f + (0.12f * _e858))) + (_e862 * 0.22f));
                                let _e867 = chev;
                                chev_a = (_e867 * 0.56f);
                                let _e871 = ribbon_a;
                                let _e872 = chev_a;
                                let _e874 = brake_presence;
                                shape_a = clamp(((_e871 + _e872) * _e874), 0f, 0.9f);
                                let _e880 = shape_a;
                                let _e881 = v_colour_1;
                                a_1 = (_e880 * _e881.w);
                                let _e885 = a_1;
                                if (_e885 > 0.004f) {
                                    let _e888 = lin_col;
                                    let _e889 = draw;
                                    let _e893 = tod_gain;
                                    let _e895 = out_rgb(((_e888 * _e889.up.w) * _e893));
                                    local_16 = _e895;
                                } else {
                                    local_16 = vec3(0f);
                                }
                                let _e899 = local_16;
                                encoded = _e899;
                                let _e901 = encoded;
                                let _e902 = a_1;
                                let _e903 = (_e901 * _e902);
                                let _e904 = a_1;
                                out_color = vec4<f32>(_e903.x, _e903.y, _e903.z, _e904);
                                return;
                            }
                        } else {
                            {
                                let _e909 = v_colour_1;
                                c_9 = pow(_e909.xyz, vec3(2.2f));
                                let _e915 = c_9;
                                let _e916 = draw;
                                let _e920 = out_rgb((_e915 * _e916.up.w));
                                encoded_1 = _e920;
                                let _e922 = v_colour_1;
                                a_2 = _e922.w;
                                let _e925 = encoded_1;
                                let _e926 = a_2;
                                let _e927 = (_e925 * _e926);
                                let _e928 = a_2;
                                out_color = vec4<f32>(_e927.x, _e927.y, _e927.z, _e928);
                                return;
                            }
                        }
                    }
                }
            } else {
                {
                    let _e933 = draw;
                    up_10 = normalize(_e933.up.xyz);
                    let _e938 = draw;
                    sun_8 = normalize(_e938.sun.xyz);
                    let _e943 = frame;
                    let _e946 = v_position_1;
                    to_eye = (_e943.eye.xyz - _e946);
                    let _e949 = to_eye;
                    eye_dist = length(_e949);
                    let _e952 = to_eye;
                    let _e953 = eye_dist;
                    view = vec3<f32>((_e952 / vec3(max(_e953, 0.0001f))));
                    let _e961 = v_normal_1;
                    let _e962 = v_normal_1;
                    if (dot(_e961, _e962) > 0.000001f) {
                        {
                            let _e966 = v_normal_1;
                            n_geom = normalize(_e966);
                        }
                    } else {
                        {
                            let _e968 = dp1_quad;
                            let _e969 = dp2_quad;
                            fn_ = cross(_e968, _e969);
                            let _e972 = fn_;
                            let _e973 = fn_;
                            if (dot(_e972, _e973) > 0.0000000001f) {
                                let _e977 = fn_;
                                local_17 = vec3<f32>(normalize(_e977));
                            } else {
                                let _e980 = up_10;
                                local_17 = _e980;
                            }
                            let _e982 = local_17;
                            n_geom = _e982;
                        }
                    }
                    let _e983 = blend_2;
                    let _e985 = flags;
                    let _e990 = flags;
                    let _e995 = n_geom;
                    let _e996 = view;
                    if ((((_e983 == kCoverage) || ((_e985 & kFlagAnimFlag) != 0u)) && ((_e990 & kFlagBillboard) == 0u)) && (dot(_e995, _e996) < 0f)) {
                        {
                            let _e1001 = n_geom;
                            n_geom = -(_e1001);
                        }
                    }
                    let _e1003 = frame;
                    if (_e1003.sun_color.w >= 0f) {
                        let _e1008 = frame;
                        local_18 = _e1008.sun_color.xyz;
                    } else {
                        local_18 = kSunColour;
                    }
                    let _e1012 = local_18;
                    sun_col = _e1012;
                    let _e1014 = frame;
                    if (_e1014.sun_color.w >= 0f) {
                        let _e1019 = frame;
                        local_19 = _e1019.sky_color.xyz;
                    } else {
                        local_19 = kSkyColour;
                    }
                    let _e1023 = local_19;
                    sky_col = _e1023;
                    let _e1025 = frame;
                    if (_e1025.sun_color.w >= 0f) {
                        let _e1030 = frame;
                        local_20 = _e1030.ground_color.xyz;
                    } else {
                        local_20 = kGroundColour;
                    }
                    let _e1034 = local_20;
                    gnd_col = _e1034;
                    let _e1036 = frame;
                    if (_e1036.sun_color.w >= 0f) {
                        let _e1041 = frame;
                        local_21 = clamp(_e1041.sun_color.w, 0f, 1f);
                    } else {
                        let _e1047 = frame;
                        local_21 = clamp(_e1047.shadow.z, 0f, 1f);
                    }
                    let _e1054 = local_21;
                    shadow_scale = _e1054;
                    let _e1058 = flags;
                    if ((kWorldPassMode == 3i) && ((_e1058 & kFlagWater) != 0u)) {
                        {
                            let _e1063 = frame;
                            t_sec = _e1063.env_basis_x.w;
                            let _e1067 = frame;
                            wind = clamp(max(_e1067.env_basis_y.w, 0.85f), 0.65f, 2.2f);
                            let _e1076 = v_uv1_1;
                            wp = _e1076;
                            let _e1078 = frame;
                            t_x = normalize(_e1078.env_basis_x.xyz);
                            let _e1083 = frame;
                            t_z = normalize(_e1083.env_basis_z.xyz);
                            let _e1090 = eye_dist;
                            dist_atten = (1f / (1f + (_e1090 * 0.01f)));
                            let _e1098 = eye_dist;
                            micro_atten = (1f / (1f + (_e1098 * 0.048f)));
                            let _e1105 = wp;
                            let _e1109 = wp;
                            meander = (0.24f * sin(((_e1105.x * 0.014f) + (_e1109.y * 0.011f))));
                            let _e1118 = meander;
                            f_ang = (0.6f + _e1118);
                            let _e1121 = f_ang;
                            let _e1123 = f_ang;
                            flow_a = vec2<f32>(cos(_e1121), sin(_e1123));
                            let _e1127 = flow_a;
                            let _e1130 = flow_a;
                            flow_b = vec2<f32>(-(_e1127.y), _e1130.x);
                            let _e1139 = flags;
                            if ((_e1139 & kFlagNormalMap) != 0u) {
                                {
                                    let _e1143 = wp;
                                    let _e1146 = flow_a;
                                    let _e1147 = t_sec;
                                    let _e1150 = wind;
                                    wuv_a = ((_e1143 * 0.145f) + (_e1146 * ((_e1147 * 0.044f) * _e1150)));
                                    let _e1163 = wp;
                                    wp_rot = (mat2x2<f32>(vec2<f32>(0.8f, -0.6f), vec2<f32>(0.6f, 0.8f)) * _e1163);
                                    let _e1166 = wp_rot;
                                    let _e1169 = flow_a;
                                    let _e1172 = flow_b;
                                    let _e1176 = t_sec;
                                    let _e1179 = wind;
                                    wuv_b = ((_e1166 * 0.225f) + (((_e1169 * 0.42f) + (_e1172 * 0.78f)) * ((_e1176 * 0.036f) * _e1179)));
                                    let _e1184 = wuv_a;
                                    let _e1185 = textureSample(normal_map_tex, normal_map_smp, _e1184);
                                    nm_a = ((_e1185.xy * 2f) - vec2(1f));
                                    let _e1193 = flags;
                                    if ((_e1193 & kFlagWaterNormalB) != 0u) {
                                        let _e1197 = wuv_b;
                                        let _e1198 = textureSample(layer_b_tex, layer_b_smp, _e1197);
                                        local_22 = ((_e1198.xy * 2f) - vec2(1f));
                                    } else {
                                        let _e1205 = wuv_b;
                                        let _e1206 = textureSample(normal_map_tex, normal_map_smp, _e1205);
                                        local_22 = ((_e1206.xy * 2f) - vec2(1f));
                                    }
                                    let _e1214 = local_22;
                                    nm_b = _e1214;
                                    let _e1216 = grad;
                                    let _e1217 = nm_a;
                                    let _e1220 = nm_b;
                                    let _e1224 = dist_atten;
                                    grad = (_e1216 + (((_e1217 * 0.36f) + (_e1220 * 0.28f)) * _e1224));
                                    let _e1227 = crest;
                                    let _e1228 = nm_a;
                                    let _e1233 = nm_b;
                                    crest = (_e1227 + (clamp((dot(_e1228, vec2<f32>(0.62f, 0.78f)) + dot(_e1233, vec2<f32>(-0.52f, 0.74f))), -1f, 1f) * 0.72f));
                                }
                            } else {
                                {
                                    let _e1247 = flow_a;
                                    let _e1250 = flow_b;
                                    k0_ = ((_e1247 * 0.82f) + (_e1250 * 0.28f));
                                    let _e1255 = flow_b;
                                    let _e1258 = flow_a;
                                    k1_ = ((_e1255 * 1.18f) - (_e1258 * 0.44f));
                                    let _e1263 = wp;
                                    let _e1264 = k0_;
                                    let _e1266 = t_sec;
                                    let _e1269 = wind;
                                    s0_ = (dot(_e1263, _e1264) - ((_e1266 * 1.35f) * _e1269));
                                    let _e1273 = wp;
                                    let _e1274 = k1_;
                                    let _e1276 = t_sec;
                                    let _e1279 = wind;
                                    s1_ = (dot(_e1273, _e1274) - ((_e1276 * 1.78f) * _e1279));
                                    let _e1283 = grad;
                                    let _e1284 = k0_;
                                    let _e1285 = s0_;
                                    let _e1290 = k1_;
                                    let _e1291 = s1_;
                                    let _e1298 = dist_atten;
                                    grad = (_e1283 + (vec2<f32>((((_e1284 * cos(_e1285)) * 0.11f) + ((_e1290 * cos(_e1291)) * 0.088f))) * _e1298));
                                    let _e1301 = crest;
                                    let _e1302 = s0_;
                                    let _e1306 = s1_;
                                    crest = (_e1301 + f32(((sin(_e1302) * 0.45f) + (sin(_e1306) * 0.32f))));
                                }
                            }
                            let _e1313 = flow_a;
                            let _e1316 = flow_b;
                            m1_k = ((_e1313 * 4.8f) + (_e1316 * 2.1f));
                            let _e1321 = flow_b;
                            let _e1324 = flow_a;
                            m2_k = ((_e1321 * 11.5f) - (_e1324 * 6.4f));
                            let _e1329 = wp;
                            let _e1330 = m1_k;
                            let _e1332 = t_sec;
                            let _e1334 = wind;
                            p1_ = (dot(_e1329, _e1330) - (_e1332 * (2.65f * _e1334)));
                            let _e1339 = wp;
                            let _e1340 = m2_k;
                            let _e1342 = t_sec;
                            let _e1344 = wind;
                            p2_ = (dot(_e1339, _e1340) + (_e1342 * (3.85f * _e1344)));
                            let _e1349 = grad;
                            let _e1350 = m1_k;
                            let _e1351 = p1_;
                            let _e1356 = m2_k;
                            let _e1357 = p2_;
                            let _e1364 = micro_atten;
                            grad = (_e1349 + (vec2<f32>(((_e1350 * (cos(_e1351) * 0.013f)) + (_e1356 * (cos(_e1357) * 0.0068f)))) * _e1364));
                            let _e1367 = crest;
                            let _e1368 = p1_;
                            let _e1372 = p2_;
                            crest = (_e1367 + f32(((sin(_e1368) * 0.28f) + (sin(_e1372) * 0.18f))));
                            let _e1379 = n_geom;
                            let _e1380 = t_x;
                            let _e1381 = grad;
                            let _e1384 = t_z;
                            let _e1385 = grad;
                            nw = normalize((_e1379 + ((_e1380 * _e1381.x) + (_e1384 * _e1385.y))));
                            let _e1392 = n_geom;
                            let _e1393 = nw;
                            nw_fres = normalize(mix(_e1392, _e1393, vec3(0.72f)));
                            let _e1399 = nw_fres;
                            let _e1400 = view;
                            nv = clamp(dot(_e1399, _e1400), 0.001f, 1f);
                            let _e1409 = nv;
                            fresnel = (0.02f + (0.98f * pow((1f - _e1409), 5f)));
                            let _e1416 = n_geom;
                            let _e1417 = nw;
                            nw_refl = normalize(mix(_e1416, _e1417, vec3(0.88f)));
                            let _e1423 = view;
                            let _e1425 = nw_refl;
                            r_dir = reflect(-(_e1423), _e1425);
                            let _e1428 = r_dir;
                            let _e1429 = up_10;
                            r_up = dot(_e1428, _e1429);
                            let _e1432 = r_up;
                            if (_e1432 < 0.06f) {
                                {
                                    let _e1435 = r_dir;
                                    let _e1436 = up_10;
                                    let _e1438 = r_up;
                                    r_dir = normalize((_e1435 + (_e1436 * (0.06f - _e1438))));
                                }
                            }
                            let _e1447 = eye_dist;
                            refl_mip = mix(0.15f, 1.1f, smoothstep(14f, 220f, _e1447));
                            let _e1452 = frame;
                            if (_e1452.shadow_far_bias.z > 0.5f) {
                                {
                                    let _e1457 = r_dir;
                                    let _e1458 = render_to_game_dir(_e1457);
                                    let _e1459 = refl_mip;
                                    let _e1460 = textureSampleLevel(environment_tex, environment_smp, _e1458, _e1459);
                                    env_c = _e1460.xyz;
                                    let _e1463 = r_dir;
                                    let _e1464 = up_10;
                                    let _e1465 = sun_8;
                                    let _e1466 = sky_colour(_e1463, _e1464, _e1465);
                                    sky_r = _e1466;
                                    let _e1470 = r_dir;
                                    let _e1471 = up_10;
                                    hor_lift = smoothstep(0.05f, 0.22f, dot(_e1470, _e1471));
                                    let _e1475 = sky_r;
                                    let _e1478 = env_c;
                                    let _e1482 = env_c;
                                    let _e1483 = hor_lift;
                                    refl = mix(mix((_e1475 * 0.72f), _e1478, vec3(0.68f)), _e1482, vec3(_e1483));
                                }
                            } else {
                                {
                                    let _e1486 = r_dir;
                                    let _e1487 = up_10;
                                    let _e1488 = sun_8;
                                    let _e1489 = sky_colour(_e1486, _e1487, _e1488);
                                    refl = _e1489;
                                }
                            }
                            let _e1490 = v_colour_1;
                            shore_a = clamp(_e1490.w, 0f, 1f);
                            let _e1500 = shore_a;
                            let _e1503 = nv;
                            depth_m = (mix(0.22f, 6.2f, smoothstep(0.02f, 0.85f, _e1500)) / max(_e1503, 0.24f));
                            let _e1513 = depth_m;
                            let _e1515 = extinction;
                            transmittance = exp((-(_e1513) * _e1515));
                            let _e1519 = up_10;
                            let _e1520 = sun_8;
                            sun_elev_1 = dot(_e1519, _e1520);
                            let _e1526 = sun_elev_1;
                            sun_above = smoothstep(-0.04f, 0.14f, _e1526);
                            let _e1529 = sun_col;
                            let _e1530 = sun_elev_1;
                            let _e1533 = sun_above;
                            let _e1538 = sky_col;
                            water_illum = max(((_e1529 * ((max(_e1530, 0f) * _e1533) * 0.85f)) + (_e1538 * 1.45f)), vec3(0.0015f));
                            let _e1550 = water_illum;
                            let _e1552 = gnd_col;
                            shallow_tint = ((vec3<f32>(0.065f, 0.215f, 0.195f) * _e1550) + (_e1552 * 0.1f));
                            let _e1561 = water_illum;
                            let _e1563 = sky_col;
                            deep_tint = ((vec3<f32>(0.015f, 0.088f, 0.135f) * _e1561) + (_e1563 * 0.12f));
                            let _e1568 = deep_tint;
                            let _e1569 = shallow_tint;
                            let _e1570 = transmittance;
                            body_col = mix(_e1568, _e1569, _e1570);
                            let _e1573 = view;
                            let _e1574 = sun_8;
                            let _e1576 = nw;
                            sss_ang = pow(clamp(dot(_e1573, (-(_e1574) + (_e1576 * 0.35f))), 0f, 1f), 3.2f);
                            let _e1587 = crest;
                            crest_mask = clamp(((_e1587 * 0.5f) + 0.5f), 0f, 1f);
                            let _e1596 = body_col;
                            let _e1601 = sun_col;
                            let _e1603 = sss_ang;
                            let _e1604 = crest_mask;
                            let _e1608 = sun_above;
                            body_col = (_e1596 + ((vec3<f32>(0.024f, 0.115f, 0.112f) * _e1601) * (((_e1603 * _e1604) * 0.42f) * _e1608)));
                            let _e1612 = view;
                            let _e1613 = sun_8;
                            h_w = normalize((_e1612 + _e1613));
                            let _e1617 = nw;
                            let _e1618 = h_w;
                            nh_2 = max(dot(_e1617, _e1618), 0f);
                            let _e1623 = nw;
                            let _e1624 = sun_8;
                            nl_w = max(dot(_e1623, _e1624), 0f);
                            let _e1633 = nh_2;
                            let _e1634 = nh_2;
                            let _e1636 = a1_1;
                            d_g1_ = (((_e1633 * _e1634) * (_e1636 - 1f)) + 1f);
                            let _e1643 = a1_1;
                            let _e1645 = d_g1_;
                            let _e1647 = d_g1_;
                            ggx_glint = f32(((_e1643 / max(((3.1415927f * _e1645) * _e1647), 0.00001f)) * 0.135f));
                            let _e1660 = nh_2;
                            let _e1661 = nh_2;
                            let _e1663 = a2_1;
                            d_g2_ = (((_e1660 * _e1661) * (_e1663 - 1f)) + 1f);
                            let _e1670 = a2_1;
                            let _e1672 = d_g2_;
                            let _e1674 = d_g2_;
                            ggx_sheen = f32(((_e1670 / max(((3.1415927f * _e1672) * _e1674), 0.00001f)) * 0.055f));
                            let _e1683 = shadow_scale;
                            if (_e1683 > 0.001f) {
                                let _e1687 = v_position_1;
                                let _e1688 = n_geom;
                                let _e1689 = sun_shadow_pcf(_e1687, _e1688);
                                let _e1690 = shadow_scale;
                                local_23 = mix(1f, _e1689, _e1690);
                            } else {
                                local_23 = 1f;
                            }
                            let _e1694 = local_23;
                            shade_w = _e1694;
                            let _e1696 = sun_col;
                            let _e1697 = ggx_glint;
                            let _e1698 = ggx_sheen;
                            let _e1701 = nl_w;
                            let _e1703 = shade_w;
                            let _e1705 = sun_above;
                            spec_col = ((((_e1696 * (_e1697 + _e1698)) * _e1701) * _e1703) * _e1705);
                            let _e1708 = body_col;
                            let _e1709 = refl;
                            let _e1710 = fresnel;
                            let _e1720 = spec_col;
                            w_col = (mix(_e1708, _e1709, vec3(clamp(((_e1710 * 0.78f) + 0.06f), 0.06f, 0.84f))) + _e1720);
                            let _e1726 = shore_a;
                            let _e1731 = shore_a;
                            shore_zone = ((1f - smoothstep(0.05f, 0.58f, _e1726)) * smoothstep(0f, 0.04f, _e1731));
                            let _e1738 = n_geom;
                            let _e1739 = up_10;
                            rapids_slope = (1f - smoothstep(0.945f, 0.992f, abs(dot(_e1738, _e1739))));
                            let _e1745 = shore_zone;
                            let _e1746 = rapids_slope;
                            foam_drive = max(_e1745, (_e1746 * 0.95f));
                            let _e1753 = foam_drive;
                            if (_e1753 > 0.005f) {
                                {
                                    let _e1756 = wp;
                                    let _e1759 = flow_a;
                                    let _e1760 = t_sec;
                                    flow_uv = ((_e1756 * 0.45f) + (_e1759 * (_e1760 * 1.15f)));
                                    let _e1768 = t_sec;
                                    let _e1771 = shore_a;
                                    let _e1775 = wp;
                                    let _e1776 = flow_a;
                                    lap = f32((0.5f + (0.5f * sin((((_e1768 * 2.4f) - (_e1771 * 14f)) + (dot(_e1775, _e1776) * 0.85f))))));
                                    let _e1786 = flow_uv;
                                    let _e1789 = sky_noise((_e1786 * 4.5f));
                                    foam_a = _e1789;
                                    let _e1791 = wp;
                                    let _e1794 = flow_a;
                                    let _e1795 = t_sec;
                                    let _e1804 = sky_noise((((_e1791 * 1.65f) + (_e1794 * (_e1795 * 1.85f))) + vec2<f32>(3.1f, 7.4f)));
                                    foam_b = _e1804;
                                    let _e1806 = foam_a;
                                    let _e1809 = foam_b;
                                    foam_tex = ((_e1806 * 0.58f) + (_e1809 * 0.42f));
                                    let _e1816 = foam_tex;
                                    let _e1819 = lap;
                                    let _e1823 = foam_drive;
                                    let _e1827 = crest;
                                    let _e1832 = foam_drive;
                                    foam_band = (smoothstep(0.4f, 0.74f, ((((_e1816 * 0.66f) + (_e1819 * 0.22f)) + (_e1823 * 0.36f)) + (_e1827 * 0.12f))) * _e1832);
                                    let _e1834 = sky_col;
                                    let _e1837 = sun_col;
                                    let _e1839 = shade_w;
                                    let _e1841 = sun_above;
                                    foam_col = (((_e1834 * 0.9f) + (_e1837 * ((0.48f * _e1839) * _e1841))) * 1.15f);
                                    let _e1848 = w_col;
                                    let _e1849 = foam_col;
                                    let _e1850 = foam_band;
                                    w_col = mix(_e1848, _e1849, vec3(clamp((_e1850 * 0.72f), 0f, 0.82f)));
                                }
                            }
                            let _e1858 = w_col;
                            let _e1859 = draw;
                            w_col = (_e1858 * _e1859.up.w);
                            let _e1863 = w_col;
                            let _e1864 = v_position_1;
                            let _e1865 = up_10;
                            let _e1866 = sun_8;
                            let _e1867 = apply_haze(_e1863, _e1864, _e1865, _e1866);
                            w_col = _e1867;
                            let _e1868 = w_col;
                            let _e1869 = out_rgb(_e1868);
                            w_enc = _e1869;
                            let _e1872 = transmittance;
                            depth_opac = (1f - _e1872.x);
                            let _e1876 = shore_a;
                            if (_e1876 < 0.985f) {
                                let _e1881 = shore_a;
                                local_24 = smoothstep(0f, 0.18f, _e1881);
                            } else {
                                local_24 = 1f;
                            }
                            let _e1885 = local_24;
                            edge_feather = _e1885;
                            let _e1887 = shore_a;
                            let _e1891 = fresnel;
                            let _e1894 = depth_opac;
                            let _e1898 = foam_band;
                            let _e1906 = edge_feather;
                            wa = clamp((mix((_e1887 * 0.72f), 0.94f, clamp((((_e1891 * 0.55f) + (_e1894 * 0.65f)) + (_e1898 * 0.45f)), 0f, 1f)) * _e1906), 0f, 0.96f);
                            let _e1912 = blend_2;
                            let _e1914 = wa;
                            if ((_e1912 == kAlpha) && (_e1914 < 0.02f)) {
                                discard;
                            }
                            let _e1918 = blend_2;
                            if (_e1918 == kAlpha) {
                                let _e1920 = w_enc;
                                let _e1921 = wa;
                                let _e1922 = (_e1920 * _e1921);
                                let _e1923 = wa;
                                local_25 = vec4<f32>(_e1922.x, _e1922.y, _e1922.z, _e1923);
                            } else {
                                let _e1928 = w_enc;
                                local_25 = vec4<f32>(_e1928.x, _e1928.y, _e1928.z, 1f);
                            }
                            let _e1935 = local_25;
                            out_color = _e1935;
                            return;
                        }
                    } else {
                        {
                            let _e1951 = v_uv0_1;
                            let _e1952 = draw;
                            uv_b_saved = (_e1951 * _e1952.tint.zw);
                            let _e1968 = flags;
                            if ((_e1968 & kFlagTextured) != 0u) {
                                {
                                    let _e1979 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e1979.shadow_bias.z > 0.5f));
                                    let _e1986 = hex_global;
                                    let _e1987 = flags;
                                    let _e1995 = flags;
                                    let _e2003 = n_geom;
                                    let _e2004 = up_10;
                                    hex_eligible = (((_e1986 && ((_e1987 & 12u) != 0u)) && ((_e1995 & 1048608u) == 0u)) && (abs(dot(_e2003, _e2004)) > 0.78f));
                                    let _e2011 = hex_eligible;
                                    let _e2012 = eye_dist;
                                    use_hex = (_e2011 && (_e2012 < 220f));
                                    let _e2016 = v_uv0_1;
                                    let _e2017 = draw;
                                    uv_a = (_e2016 * _e2017.tint.xy);
                                    let _e2022 = hex_global;
                                    if _e2022 {
                                        {
                                            let _e2023 = uv0_dx_quad;
                                            let _e2024 = draw;
                                            uv_a_dx = (_e2023 * _e2024.tint.xy);
                                            let _e2029 = uv0_dy_quad;
                                            let _e2030 = draw;
                                            uv_a_dy = (_e2029 * _e2030.tint.xy);
                                            let _e2035 = use_hex;
                                            if _e2035 {
                                                {
                                                    loop {
                                                        {
                                                            let _e2037 = uv_a;
                                                            let _e2040 = hex_tile_setup(_e2037, (&_bw));
                                                            hex_a = _e2040;
                                                            let _e2041 = hex_a;
                                                            let _e2043 = hex_a;
                                                            let _e2045 = uv_a_dx;
                                                            let _e2046 = hex_rot_v(_e2043.cs1_, _e2045);
                                                            let _e2047 = hex_a;
                                                            let _e2049 = uv_a_dy;
                                                            let _e2050 = hex_rot_v(_e2047.cs1_, _e2049);
                                                            let _e2051 = textureSampleGrad(albedo_tex, albedo_smp, _e2041.uv1_, _e2046, _e2050);
                                                            _c1_ = _e2051;
                                                            let _e2053 = hex_a;
                                                            let _e2055 = hex_a;
                                                            let _e2057 = uv_a_dx;
                                                            let _e2058 = hex_rot_v(_e2055.cs2_, _e2057);
                                                            let _e2059 = hex_a;
                                                            let _e2061 = uv_a_dy;
                                                            let _e2062 = hex_rot_v(_e2059.cs2_, _e2061);
                                                            let _e2063 = textureSampleGrad(albedo_tex, albedo_smp, _e2053.uv2_, _e2058, _e2062);
                                                            _c2_ = _e2063;
                                                            let _e2065 = hex_a;
                                                            let _e2067 = hex_a;
                                                            let _e2069 = uv_a_dx;
                                                            let _e2070 = hex_rot_v(_e2067.cs3_, _e2069);
                                                            let _e2071 = hex_a;
                                                            let _e2073 = uv_a_dy;
                                                            let _e2074 = hex_rot_v(_e2071.cs3_, _e2073);
                                                            let _e2075 = textureSampleGrad(albedo_tex, albedo_smp, _e2065.uv3_, _e2070, _e2074);
                                                            _c3_ = _e2075;
                                                            let _e2077 = _c1_;
                                                            let _e2078 = _c2_;
                                                            let _e2079 = _c3_;
                                                            let _e2080 = _bw;
                                                            let _e2081 = hex_tile_weights(_e2077, _e2078, _e2079, _e2080);
                                                            hex_w_a = _e2081;
                                                            let _e2082 = _c1_;
                                                            let _e2083 = hex_w_a;
                                                            let _e2086 = _c2_;
                                                            let _e2087 = hex_w_a;
                                                            let _e2091 = _c3_;
                                                            let _e2092 = hex_w_a;
                                                            t = (((_e2082 * _e2083.x) + (_e2086 * _e2087.y)) + (_e2091 * _e2092.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2098 = uv_a;
                                                    let _e2099 = uv_a_dx;
                                                    let _e2100 = uv_a_dy;
                                                    let _e2101 = textureSampleGrad(albedo_tex, albedo_smp, _e2098, _e2099, _e2100);
                                                    t = _e2101;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e2102 = uv_a;
                                            let _e2103 = textureSample(albedo_tex, albedo_smp, _e2102);
                                            t = _e2103;
                                        }
                                    }
                                    let _e2106 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e2106 & 12u) != 0u)) {
                                        {
                                            let _e2114 = v_uv0_1;
                                            let _e2115 = draw;
                                            uv_b = (_e2114 * _e2115.tint.zw);
                                            let _e2120 = uv_b;
                                            uv_b_saved = _e2120;
                                            let _e2122 = hex_global;
                                            if _e2122 {
                                                {
                                                    let _e2123 = uv0_dx_quad;
                                                    let _e2124 = draw;
                                                    uv_b_dx = (_e2123 * _e2124.tint.zw);
                                                    let _e2129 = uv0_dy_quad;
                                                    let _e2130 = draw;
                                                    uv_b_dy = (_e2129 * _e2130.tint.zw);
                                                    let _e2135 = use_hex;
                                                    if _e2135 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2137 = uv_b;
                                                                    let _e2140 = hex_tile_setup(_e2137, (&_bw_1));
                                                                    hex_b = _e2140;
                                                                    let _e2141 = hex_b;
                                                                    let _e2143 = hex_b;
                                                                    let _e2145 = uv_b_dx;
                                                                    let _e2146 = hex_rot_v(_e2143.cs1_, _e2145);
                                                                    let _e2147 = hex_b;
                                                                    let _e2149 = uv_b_dy;
                                                                    let _e2150 = hex_rot_v(_e2147.cs1_, _e2149);
                                                                    let _e2151 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2141.uv1_, _e2146, _e2150);
                                                                    _c1_1 = _e2151;
                                                                    let _e2153 = hex_b;
                                                                    let _e2155 = hex_b;
                                                                    let _e2157 = uv_b_dx;
                                                                    let _e2158 = hex_rot_v(_e2155.cs2_, _e2157);
                                                                    let _e2159 = hex_b;
                                                                    let _e2161 = uv_b_dy;
                                                                    let _e2162 = hex_rot_v(_e2159.cs2_, _e2161);
                                                                    let _e2163 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2153.uv2_, _e2158, _e2162);
                                                                    _c2_1 = _e2163;
                                                                    let _e2165 = hex_b;
                                                                    let _e2167 = hex_b;
                                                                    let _e2169 = uv_b_dx;
                                                                    let _e2170 = hex_rot_v(_e2167.cs3_, _e2169);
                                                                    let _e2171 = hex_b;
                                                                    let _e2173 = uv_b_dy;
                                                                    let _e2174 = hex_rot_v(_e2171.cs3_, _e2173);
                                                                    let _e2175 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2165.uv3_, _e2170, _e2174);
                                                                    _c3_1 = _e2175;
                                                                    let _e2177 = _c1_1;
                                                                    let _e2178 = _c2_1;
                                                                    let _e2179 = _c3_1;
                                                                    let _e2180 = _bw_1;
                                                                    let _e2181 = hex_tile_weights(_e2177, _e2178, _e2179, _e2180);
                                                                    hex_w_b = _e2181;
                                                                    let _e2182 = _c1_1;
                                                                    let _e2183 = hex_w_b;
                                                                    let _e2186 = _c2_1;
                                                                    let _e2187 = hex_w_b;
                                                                    let _e2191 = _c3_1;
                                                                    let _e2192 = hex_w_b;
                                                                    b = (((_e2182 * _e2183.x) + (_e2186 * _e2187.y)) + (_e2191 * _e2192.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2198 = uv_b;
                                                            let _e2199 = uv_b_dx;
                                                            let _e2200 = uv_b_dy;
                                                            let _e2201 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2198, _e2199, _e2200);
                                                            b = _e2201;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2202 = uv_b;
                                                    let _e2203 = textureSample(layer_b_tex, layer_b_smp, _e2202);
                                                    b = _e2203;
                                                }
                                            }
                                            let _e2204 = flags;
                                            if ((_e2204 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2208 = v_uv1_1;
                                                    let _e2209 = textureSample(splat_map_tex, splat_map_smp, _e2208);
                                                    sp = _e2209;
                                                    let _e2211 = sp;
                                                    layer_b_w = clamp(_e2211.x, 0f, 1f);
                                                    let _e2216 = t;
                                                    let _e2217 = b;
                                                    let _e2218 = layer_b_w;
                                                    t = mix(_e2216, _e2217, vec4(_e2218));
                                                    let _e2221 = flags;
                                                    if ((_e2221 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2225 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2225.params.w));
                                                            let _e2231 = tc;
                                                            if (abs(_e2231.x) < 0.0001f) {
                                                                let _e2237 = draw;
                                                                tc.x = _e2237.tint.z;
                                                            }
                                                            let _e2240 = tc;
                                                            if (abs(_e2240.y) < 0.0001f) {
                                                                let _e2246 = draw;
                                                                tc.y = _e2246.tint.w;
                                                            }
                                                            let _e2249 = v_uv0_1;
                                                            let _e2250 = tc;
                                                            uv_c = (_e2249 * _e2250);
                                                            let _e2254 = hex_global;
                                                            if _e2254 {
                                                                {
                                                                    let _e2255 = uv0_dx_quad;
                                                                    let _e2256 = tc;
                                                                    uv_c_dx = (_e2255 * _e2256);
                                                                    let _e2259 = uv0_dy_quad;
                                                                    let _e2260 = tc;
                                                                    uv_c_dy = (_e2259 * _e2260);
                                                                    let _e2263 = use_hex;
                                                                    if _e2263 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2267 = uv_c;
                                                                                            let _e2270 = hex_tile_setup(_e2267, (&_bw_2));
                                                                                            _hs = _e2270;
                                                                                            let _e2271 = _hs;
                                                                                            let _e2273 = _hs;
                                                                                            let _e2275 = uv_c_dx;
                                                                                            let _e2276 = hex_rot_v(_e2273.cs1_, _e2275);
                                                                                            let _e2277 = _hs;
                                                                                            let _e2279 = uv_c_dy;
                                                                                            let _e2280 = hex_rot_v(_e2277.cs1_, _e2279);
                                                                                            let _e2281 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2271.uv1_, _e2276, _e2280);
                                                                                            _c1_2 = _e2281;
                                                                                            let _e2283 = _hs;
                                                                                            let _e2285 = _hs;
                                                                                            let _e2287 = uv_c_dx;
                                                                                            let _e2288 = hex_rot_v(_e2285.cs2_, _e2287);
                                                                                            let _e2289 = _hs;
                                                                                            let _e2291 = uv_c_dy;
                                                                                            let _e2292 = hex_rot_v(_e2289.cs2_, _e2291);
                                                                                            let _e2293 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2283.uv2_, _e2288, _e2292);
                                                                                            _c2_2 = _e2293;
                                                                                            let _e2295 = _hs;
                                                                                            let _e2297 = _hs;
                                                                                            let _e2299 = uv_c_dx;
                                                                                            let _e2300 = hex_rot_v(_e2297.cs3_, _e2299);
                                                                                            let _e2301 = _hs;
                                                                                            let _e2303 = uv_c_dy;
                                                                                            let _e2304 = hex_rot_v(_e2301.cs3_, _e2303);
                                                                                            let _e2305 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2295.uv3_, _e2300, _e2304);
                                                                                            _c3_2 = _e2305;
                                                                                            let _e2307 = _c1_2;
                                                                                            let _e2308 = _c2_2;
                                                                                            let _e2309 = _c3_2;
                                                                                            let _e2310 = _bw_2;
                                                                                            let _e2311 = hex_tile_weights(_e2307, _e2308, _e2309, _e2310);
                                                                                            _hw = _e2311;
                                                                                            let _e2312 = _c1_2;
                                                                                            let _e2313 = _hw;
                                                                                            let _e2316 = _c2_2;
                                                                                            let _e2317 = _hw;
                                                                                            let _e2321 = _c3_2;
                                                                                            let _e2322 = _hw;
                                                                                            c_10 = (((_e2312 * _e2313.x) + (_e2316 * _e2317.y)) + (_e2321 * _e2322.z));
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
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2330 = uv_c;
                                                                            let _e2331 = uv_c_dx;
                                                                            let _e2332 = uv_c_dy;
                                                                            let _e2333 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2330, _e2331, _e2332);
                                                                            c_10 = _e2333;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2334 = uv_c;
                                                                    let _e2335 = textureSample(layer_c_tex, layer_c_smp, _e2334);
                                                                    c_10 = _e2335;
                                                                }
                                                            }
                                                            let _e2336 = sp;
                                                            let _e2340 = c_10;
                                                            wc = clamp((_e2336.y * mix(0.45f, 1f, _e2340.w)), 0f, 1f);
                                                            let _e2348 = wc;
                                                            layer_c_w = _e2348;
                                                            let _e2349 = t;
                                                            let _e2350 = c_10;
                                                            let _e2351 = wc;
                                                            t = mix(_e2349, _e2350, vec4(_e2351));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2358 = eye_dist;
                                                    let _e2363 = flags;
                                                    let _e2368 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2358 < 50f))) && ((_e2363 & kFlagRoad) != 0u)) && ((_e2368 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2373 = v_uv0_1;
                                                            let _e2376 = textureSample(splat_map_tex, splat_map_smp, (_e2373 * 0.5f));
                                                            road_noise_luma = dot(_e2376.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2383 = road_noise_luma;
                                                            noise_edge = ((_e2383 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2388 = v_colour_1;
                                                    raw_b = clamp(_e2388.x, 0f, 1f);
                                                    let _e2396 = raw_b;
                                                    let _e2401 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2396) * (1f - smoothstep(0.88f, 1f, _e2401)));
                                                    let _e2406 = raw_b;
                                                    let _e2407 = noise_edge;
                                                    let _e2408 = edge_mask_b;
                                                    layer_b_w = clamp((_e2406 + (_e2407 * _e2408)), 0f, 1f);
                                                    let _e2414 = t;
                                                    let _e2415 = b;
                                                    let _e2416 = layer_b_w;
                                                    t = mix(_e2414, _e2415, vec4(_e2416));
                                                    let _e2419 = flags;
                                                    let _e2423 = flags;
                                                    if (((_e2419 & kFlagRoad) != 0u) && ((_e2423 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2428 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2428.params.w));
                                                            let _e2434 = tc_1;
                                                            if (abs(_e2434.x) < 0.0001f) {
                                                                let _e2440 = draw;
                                                                tc_1.x = _e2440.tint.z;
                                                            }
                                                            let _e2443 = tc_1;
                                                            if (abs(_e2443.y) < 0.0001f) {
                                                                let _e2449 = draw;
                                                                tc_1.y = _e2449.tint.w;
                                                            }
                                                            let _e2452 = v_uv0_1;
                                                            let _e2453 = tc_1;
                                                            let _e2455 = textureSample(layer_c_tex, layer_c_smp, (_e2452 * _e2453));
                                                            c_11 = _e2455;
                                                            let _e2457 = v_colour_1;
                                                            raw_c = clamp(_e2457.y, 0f, 1f);
                                                            let _e2465 = raw_c;
                                                            let _e2470 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2465) * (1f - smoothstep(0.88f, 1f, _e2470)));
                                                            let _e2475 = raw_c;
                                                            let _e2476 = noise_edge;
                                                            let _e2477 = edge_mask_c;
                                                            layer_c_w = clamp((_e2475 + (_e2476 * _e2477)), 0f, 1f);
                                                            let _e2483 = t;
                                                            let _e2484 = c_11;
                                                            let _e2485 = layer_c_w;
                                                            t = mix(_e2483, _e2484, vec4(_e2485));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2492 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2492 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2497 = flags;
                                            let _e2502 = eye_dist;
                                            if (((_e2497 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2502 < 50f))) {
                                                {
                                                    let _e2507 = road_noise_luma;
                                                    if (_e2507 >= 0f) {
                                                        let _e2510 = road_noise_luma;
                                                        local_26 = _e2510;
                                                    } else {
                                                        let _e2511 = v_uv0_1;
                                                        let _e2514 = textureSample(splat_map_tex, splat_map_smp, (_e2511 * 0.5f));
                                                        local_26 = dot(_e2514.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2522 = local_26;
                                                    rn_spec = _e2522;
                                                    let _e2524 = road_spec_mod;
                                                    let _e2527 = rn_spec;
                                                    road_spec_mod = (_e2524 * mix(0.88f, 1.12f, _e2527));
                                                }
                                            }
                                            let _e2530 = flags;
                                            let _e2535 = eye_dist;
                                            if (((_e2530 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2535 < 85f))) {
                                                {
                                                    let _e2540 = v_uv1_1;
                                                    let _e2541 = textureSample(spec_map_tex, spec_map_smp, _e2540);
                                                    r_mod = _e2541.xyz;
                                                    let _e2544 = t;
                                                    let _e2546 = t;
                                                    let _e2552 = r_mod;
                                                    let _e2559 = (_e2546.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2552), vec3(0.75f), vec3(1.22f)));
                                                    t.x = _e2559.x;
                                                    t.y = _e2559.y;
                                                    t.z = _e2559.z;
                                                    let _e2566 = road_spec_mod;
                                                    let _e2569 = r_mod;
                                                    road_spec_mod = (_e2566 * mix(0.86f, 1.14f, dot(_e2569, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                let _e2575 = flags;
                                if ((_e2575 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2579 = v_colour_1;
                                        let _e2584 = draw;
                                        let _e2587 = (pow(_e2579.xyz, vec3(2.2f)) * _e2584.tint.xyz);
                                        let _e2588 = v_colour_1;
                                        t = vec4<f32>(_e2587.x, _e2587.y, _e2587.z, _e2588.w);
                                    }
                                } else {
                                    {
                                        let _e2594 = draw;
                                        let _e2596 = _e2594.tint.xyz;
                                        t = vec4<f32>(_e2596.x, _e2596.y, _e2596.z, 1f);
                                    }
                                }
                            }
                            let _e2604 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2604 == kAdditive)) {
                                {
                                    let _e2607 = t;
                                    add_col = _e2607;
                                    let _e2609 = flags;
                                    let _e2613 = flags;
                                    let _e2618 = flags;
                                    if ((((_e2609 & kFlagTextured) != 0u) && ((_e2613 & kFlagVertexBlend) != 0u)) && ((_e2618 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2623 = frame;
                                            t_sec_1 = _e2623.env_basis_x.w;
                                            let _e2627 = v_uv0_1;
                                            let _e2628 = draw;
                                            base_uv = (_e2627 * _e2628.tint.xy);
                                            let _e2633 = base_uv;
                                            let _e2635 = t_sec_1;
                                            let _e2641 = textureSample(albedo_tex, albedo_smp, (_e2633 + vec2<f32>(0f, (-(_e2635) * 0.78f))));
                                            f1_ = _e2641;
                                            let _e2643 = base_uv;
                                            let _e2649 = t_sec_1;
                                            let _e2655 = textureSample(albedo_tex, albedo_smp, ((_e2643 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2649) * 1.24f))));
                                            f2_ = _e2655;
                                            let _e2657 = f1_;
                                            let _e2659 = f2_;
                                            let _e2663 = mix(_e2657.xyz, _e2659.xyz, vec3(0.42f));
                                            let _e2664 = f1_;
                                            let _e2666 = f2_;
                                            add_col = vec4<f32>(_e2663.x, _e2663.y, _e2663.z, clamp(max(_e2664.w, (_e2666.w * 0.85f)), 0f, 1f));
                                            let _e2678 = v_uv0_1;
                                            let _e2679 = draw;
                                            let _e2684 = t_sec_1;
                                            let _e2690 = textureSample(layer_b_tex, layer_b_smp, ((_e2678 * _e2679.tint.zw) + vec2<f32>(0f, (-(_e2684) * 0.45f))));
                                            op = _e2690;
                                            let _e2693 = add_col;
                                            let _e2695 = op;
                                            if (_e2695.w < 0.99f) {
                                                let _e2699 = op;
                                                local_27 = _e2699.w;
                                            } else {
                                                let _e2701 = op;
                                                local_27 = dot(_e2701.xyz, vec3(0.3333f));
                                            }
                                            let _e2707 = local_27;
                                            add_col.w = (_e2693.w * clamp(_e2707, 0f, 1f));
                                            let _e2715 = up_10;
                                            let _e2716 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2715, _e2716));
                                            let _e2720 = sky_col;
                                            let _e2723 = sun_col;
                                            let _e2725 = sun_above_a;
                                            foam_lit = ((_e2720 * 0.78f) + (_e2723 * (0.48f * _e2725)));
                                            let _e2730 = add_col;
                                            let _e2732 = add_col;
                                            let _e2734 = foam_lit;
                                            let _e2740 = (_e2732.xyz * clamp(_e2734, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2740.x;
                                            add_col.y = _e2740.y;
                                            add_col.z = _e2740.z;
                                        }
                                    }
                                    let _e2747 = add_col;
                                    let _e2749 = add_col;
                                    let _e2752 = v_colour_1;
                                    let _e2755 = draw;
                                    let _e2759 = v_position_1;
                                    let _e2760 = up_10;
                                    let _e2761 = haze_transmittance(_e2759, _e2760);
                                    add_lin = ((((_e2747.xyz * _e2749.w) * _e2752.w) * _e2755.up.w) * _e2761);
                                    let _e2764 = add_lin;
                                    let _e2765 = out_rgb(_e2764);
                                    out_color = vec4<f32>(_e2765.x, _e2765.y, _e2765.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2776 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2776 == kCoverage)) {
                                        {
                                            let _e2779 = t;
                                            let _e2781 = fwidth(_e2779.w);
                                            a_fw = clamp(max(_e2781, 0.0001f), 0.015f, 0.16f);
                                            let _e2788 = t;
                                            if (_e2788.w >= 0.85f) {
                                                local_28 = 1f;
                                            } else {
                                                let _e2793 = t;
                                                let _e2797 = a_fw;
                                                local_28 = clamp((((_e2793.w - 0.42f) / _e2797) + 0.5f), 0f, 1f);
                                            }
                                            let _e2805 = local_28;
                                            a2c_alpha = _e2805;
                                            let _e2806 = flags;
                                            let _e2810 = t;
                                            let _e2815 = a2c_alpha;
                                            if ((((_e2806 & kFlagAlphaTest) != 0u) && (_e2810.w < 0.42f)) || (_e2815 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e2819 = flags;
                                    if ((_e2819 & kFlagBillboard) != 0u) {
                                        let _e2823 = t;
                                        let _e2825 = t;
                                        let _e2828 = v_colour_1;
                                        let _e2837 = (_e2825.xyz * (1.85f * pow(max(_e2828.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e2837.x;
                                        t.y = _e2837.y;
                                        t.z = _e2837.z;
                                    }
                                    let _e2844 = n_geom;
                                    n_14 = _e2844;
                                    let _e2849 = flags;
                                    let _e2854 = flags;
                                    let _e2859 = draw;
                                    if (((!(kEnvProbe) && ((_e2849 & kFlagNormalMap) != 0u)) && ((_e2854 & kFlagBillboard) == 0u)) && (_e2859.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e2865 = flags;
                                                if ((_e2865 & kFlagRoad) != 0u) {
                                                    local_29 = 55f;
                                                } else {
                                                    local_29 = 45f;
                                                }
                                                let _e2872 = local_29;
                                                local_31 = _e2872;
                                            } else {
                                                let _e2873 = flags;
                                                if ((_e2873 & kFlagRoad) != 0u) {
                                                    local_30 = 95f;
                                                } else {
                                                    local_30 = 75f;
                                                }
                                                let _e2880 = local_30;
                                                local_31 = _e2880;
                                            }
                                            let _e2882 = local_31;
                                            nm_near = _e2882;
                                            if kMobileFast {
                                                let _e2884 = flags;
                                                if ((_e2884 & kFlagRoad) != 0u) {
                                                    local_32 = 95f;
                                                } else {
                                                    local_32 = 80f;
                                                }
                                                let _e2891 = local_32;
                                                local_34 = _e2891;
                                            } else {
                                                let _e2892 = flags;
                                                if ((_e2892 & kFlagRoad) != 0u) {
                                                    local_33 = 165f;
                                                } else {
                                                    local_33 = 130f;
                                                }
                                                let _e2899 = local_33;
                                                local_34 = _e2899;
                                            }
                                            let _e2901 = local_34;
                                            nm_far = _e2901;
                                            let _e2904 = nm_near;
                                            let _e2905 = nm_far;
                                            let _e2906 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e2904, _e2905, _e2906));
                                            let _e2910 = fade_nm;
                                            if (_e2910 > 0.001f) {
                                                {
                                                    let _e2918 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e2918.shadow_bias.z > 0.5f));
                                                    let _e2925 = v_uv0_1;
                                                    let _e2926 = draw;
                                                    nm_uv = (_e2925 * _e2926.tint.xy);
                                                    let _e2931 = uv0_dx_quad;
                                                    let _e2932 = draw;
                                                    nm_dx = (_e2931 * _e2932.tint.xy);
                                                    let _e2937 = uv0_dy_quad;
                                                    let _e2938 = draw;
                                                    nm_dy = (_e2937 * _e2938.tint.xy);
                                                    let _e2944 = hex_global_nm;
                                                    if _e2944 {
                                                        {
                                                            let _e2945 = use_hex;
                                                            if _e2945 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e2946 = hex_a;
                                                                            let _e2948 = hex_a;
                                                                            let _e2950 = hex_a;
                                                                            let _e2952 = nm_dx;
                                                                            let _e2953 = hex_rot_v(_e2950.cs1_, _e2952);
                                                                            let _e2954 = hex_a;
                                                                            let _e2956 = nm_dy;
                                                                            let _e2957 = hex_rot_v(_e2954.cs1_, _e2956);
                                                                            let _e2958 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2948.uv1_, _e2953, _e2957);
                                                                            let _e2965 = hex_rot_t(_e2946.cs1_, ((_e2958.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e2965;
                                                                            let _e2967 = hex_a;
                                                                            let _e2969 = hex_a;
                                                                            let _e2971 = hex_a;
                                                                            let _e2973 = nm_dx;
                                                                            let _e2974 = hex_rot_v(_e2971.cs2_, _e2973);
                                                                            let _e2975 = hex_a;
                                                                            let _e2977 = nm_dy;
                                                                            let _e2978 = hex_rot_v(_e2975.cs2_, _e2977);
                                                                            let _e2979 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2969.uv2_, _e2974, _e2978);
                                                                            let _e2986 = hex_rot_t(_e2967.cs2_, ((_e2979.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e2986;
                                                                            let _e2988 = hex_a;
                                                                            let _e2990 = hex_a;
                                                                            let _e2992 = hex_a;
                                                                            let _e2994 = nm_dx;
                                                                            let _e2995 = hex_rot_v(_e2992.cs3_, _e2994);
                                                                            let _e2996 = hex_a;
                                                                            let _e2998 = nm_dy;
                                                                            let _e2999 = hex_rot_v(_e2996.cs3_, _e2998);
                                                                            let _e3000 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2990.uv3_, _e2995, _e2999);
                                                                            let _e3007 = hex_rot_t(_e2988.cs3_, ((_e3000.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e3007;
                                                                            let _e3009 = _n1_;
                                                                            let _e3010 = hex_w_a;
                                                                            let _e3013 = _n2_;
                                                                            let _e3014 = hex_w_a;
                                                                            let _e3018 = _n3_;
                                                                            let _e3019 = hex_w_a;
                                                                            nm_dxy = (((_e3009 * _e3010.x) + (_e3013 * _e3014.y)) + (_e3018 * _e3019.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3025 = nm_uv;
                                                                    let _e3026 = nm_dx;
                                                                    let _e3027 = nm_dy;
                                                                    let _e3028 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3025, _e3026, _e3027);
                                                                    nm_dxy = ((_e3028.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3035 = nm_uv;
                                                            let _e3036 = nm_dx;
                                                            let _e3037 = nm_dy;
                                                            let _e3038 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3035, _e3036, _e3037);
                                                            nm_dxy = ((_e3038.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3045 = n_geom;
                                                    let _e3046 = dp1_quad;
                                                    let _e3047 = dp2_quad;
                                                    let _e3048 = nm_dx;
                                                    let _e3049 = nm_dy;
                                                    let _e3050 = nm_dxy;
                                                    let _e3051 = perturb_normal_dxy_dp_duv(_e3045, _e3046, _e3047, _e3048, _e3049, _e3050);
                                                    np = _e3051;
                                                    let _e3056 = flags;
                                                    let _e3061 = flags;
                                                    let _e3069 = layer_b_w;
                                                    if (((!(kMobileFast) && ((_e3056 & kFlagSpecMap) != 0u)) && ((_e3061 & 12u) != 0u)) && (_e3069 > 0.01f)) {
                                                        {
                                                            let _e3073 = uv0_dx_quad;
                                                            let _e3074 = draw;
                                                            sb_dx = (_e3073 * _e3074.tint.zw);
                                                            let _e3079 = uv0_dy_quad;
                                                            let _e3080 = draw;
                                                            sb_dy = (_e3079 * _e3080.tint.zw);
                                                            let _e3085 = uv_b_saved;
                                                            let _e3086 = sb_dx;
                                                            let _e3087 = sb_dy;
                                                            let _e3088 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3085, _e3086, _e3087);
                                                            sp_b_probe = _e3088;
                                                            let _e3090 = sp_b_probe;
                                                            let _e3094 = sp_b_probe;
                                                            let _e3096 = sp_b_probe;
                                                            if ((_e3090.z < 0.002f) && (max(_e3094.x, _e3096.y) > 0.004f)) {
                                                                {
                                                                    spec_slot_is_norm_b = true;
                                                                    let _e3104 = hex_global_nm;
                                                                    let _e3105 = use_hex;
                                                                    if (_e3104 && _e3105) {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    let _e3107 = hex_b;
                                                                                    let _e3109 = hex_b;
                                                                                    let _e3111 = hex_b;
                                                                                    let _e3113 = sb_dx;
                                                                                    let _e3114 = hex_rot_v(_e3111.cs1_, _e3113);
                                                                                    let _e3115 = hex_b;
                                                                                    let _e3117 = sb_dy;
                                                                                    let _e3118 = hex_rot_v(_e3115.cs1_, _e3117);
                                                                                    let _e3119 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3109.uv1_, _e3114, _e3118);
                                                                                    let _e3126 = hex_rot_t(_e3107.cs1_, ((_e3119.xy * 2f) - vec2(1f)));
                                                                                    _n1_1 = _e3126;
                                                                                    let _e3128 = hex_b;
                                                                                    let _e3130 = hex_b;
                                                                                    let _e3132 = hex_b;
                                                                                    let _e3134 = sb_dx;
                                                                                    let _e3135 = hex_rot_v(_e3132.cs2_, _e3134);
                                                                                    let _e3136 = hex_b;
                                                                                    let _e3138 = sb_dy;
                                                                                    let _e3139 = hex_rot_v(_e3136.cs2_, _e3138);
                                                                                    let _e3140 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3130.uv2_, _e3135, _e3139);
                                                                                    let _e3147 = hex_rot_t(_e3128.cs2_, ((_e3140.xy * 2f) - vec2(1f)));
                                                                                    _n2_1 = _e3147;
                                                                                    let _e3149 = hex_b;
                                                                                    let _e3151 = hex_b;
                                                                                    let _e3153 = hex_b;
                                                                                    let _e3155 = sb_dx;
                                                                                    let _e3156 = hex_rot_v(_e3153.cs3_, _e3155);
                                                                                    let _e3157 = hex_b;
                                                                                    let _e3159 = sb_dy;
                                                                                    let _e3160 = hex_rot_v(_e3157.cs3_, _e3159);
                                                                                    let _e3161 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3151.uv3_, _e3156, _e3160);
                                                                                    let _e3168 = hex_rot_t(_e3149.cs3_, ((_e3161.xy * 2f) - vec2(1f)));
                                                                                    _n3_1 = _e3168;
                                                                                    let _e3170 = _n1_1;
                                                                                    let _e3171 = hex_w_b;
                                                                                    let _e3174 = _n2_1;
                                                                                    let _e3175 = hex_w_b;
                                                                                    let _e3179 = _n3_1;
                                                                                    let _e3180 = hex_w_b;
                                                                                    nm_b_dxy = (((_e3170 * _e3171.x) + (_e3174 * _e3175.y)) + (_e3179 * _e3180.z));
                                                                                }
                                                                                if true {
                                                                                    break;
                                                                                }
                                                                            }
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e3186 = sp_b_probe;
                                                                            nm_b_dxy = ((_e3186.xy * 2f) - vec2(1f));
                                                                        }
                                                                    }
                                                                    let _e3193 = n_geom;
                                                                    let _e3194 = dp1_quad;
                                                                    let _e3195 = dp2_quad;
                                                                    let _e3196 = sb_dx;
                                                                    let _e3197 = sb_dy;
                                                                    let _e3198 = nm_b_dxy;
                                                                    let _e3199 = perturb_normal_dxy_dp_duv(_e3193, _e3194, _e3195, _e3196, _e3197, _e3198);
                                                                    np_b = _e3199;
                                                                    let _e3201 = np;
                                                                    let _e3202 = np_b;
                                                                    let _e3203 = layer_b_w;
                                                                    np = normalize(mix(_e3201, _e3202, vec3(_e3203)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e3207 = spec_slot_is_norm_b;
                                                    let _e3209 = flags;
                                                    let _e3214 = layer_b_w;
                                                    let _e3217 = layer_c_w;
                                                    if ((!(_e3207) && ((_e3209 & kFlagRoad) != 0u)) && ((_e3214 > 0.01f) || (_e3217 > 0.01f))) {
                                                        {
                                                            let _e3222 = nm_strength;
                                                            let _e3225 = layer_b_w;
                                                            let _e3229 = layer_c_w;
                                                            nm_strength = (_e3222 * (mix(1f, 0.58f, _e3225) * mix(1f, 0.45f, _e3229)));
                                                        }
                                                    }
                                                    let _e3233 = n_geom;
                                                    let _e3234 = np;
                                                    let _e3235 = fade_nm;
                                                    let _e3236 = nm_strength;
                                                    n_14 = normalize(mix(_e3233, _e3234, vec3((_e3235 * _e3236))));
                                                }
                                            }
                                        }
                                    }
                                    let _e3244 = flags;
                                    let _e3249 = spec_slot_is_norm_b;
                                    let _e3252 = flags;
                                    let _e3257 = flags;
                                    let _e3265 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3244 & kFlagSpecMap) != 0u)) && !(_e3249)) && ((_e3252 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3257 & 12u) != 0u)) && ((_e3265 & kFlagNormalMap) != 0u))));
                                    let _e3273 = has_real_spec;
                                    if _e3273 {
                                        {
                                            let _e3274 = v_uv0_1;
                                            let _e3275 = draw;
                                            sp_uv = (_e3274 * _e3275.tint.xy);
                                            let _e3280 = uv0_dx_quad;
                                            let _e3281 = draw;
                                            sp_dx = (_e3280 * _e3281.tint.xy);
                                            let _e3286 = uv0_dy_quad;
                                            let _e3287 = draw;
                                            sp_dy = (_e3286 * _e3287.tint.xy);
                                            let _e3295 = frame;
                                            let _e3301 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3295.shadow_bias.z > 0.5f)) && _e3301) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3303 = hex_a;
                                                            let _e3305 = hex_a;
                                                            let _e3307 = sp_dx;
                                                            let _e3308 = hex_rot_v(_e3305.cs1_, _e3307);
                                                            let _e3309 = hex_a;
                                                            let _e3311 = sp_dy;
                                                            let _e3312 = hex_rot_v(_e3309.cs1_, _e3311);
                                                            let _e3313 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3303.uv1_, _e3308, _e3312);
                                                            _s1_ = _e3313;
                                                            let _e3315 = hex_a;
                                                            let _e3317 = hex_a;
                                                            let _e3319 = sp_dx;
                                                            let _e3320 = hex_rot_v(_e3317.cs2_, _e3319);
                                                            let _e3321 = hex_a;
                                                            let _e3323 = sp_dy;
                                                            let _e3324 = hex_rot_v(_e3321.cs2_, _e3323);
                                                            let _e3325 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3315.uv2_, _e3320, _e3324);
                                                            _s2_ = _e3325;
                                                            let _e3327 = hex_a;
                                                            let _e3329 = hex_a;
                                                            let _e3331 = sp_dx;
                                                            let _e3332 = hex_rot_v(_e3329.cs3_, _e3331);
                                                            let _e3333 = hex_a;
                                                            let _e3335 = sp_dy;
                                                            let _e3336 = hex_rot_v(_e3333.cs3_, _e3335);
                                                            let _e3337 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3327.uv3_, _e3332, _e3336);
                                                            _s3_ = _e3337;
                                                            let _e3339 = _s1_;
                                                            let _e3340 = hex_w_a;
                                                            let _e3343 = _s2_;
                                                            let _e3344 = hex_w_a;
                                                            let _e3348 = _s3_;
                                                            let _e3349 = hex_w_a;
                                                            sp_sample = (((_e3339 * _e3340.x) + (_e3343 * _e3344.y)) + (_e3348 * _e3349.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3355 = sp_uv;
                                                    let _e3356 = sp_dx;
                                                    let _e3357 = sp_dy;
                                                    let _e3358 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3355, _e3356, _e3357);
                                                    sp_sample = _e3358;
                                                }
                                            }
                                            let _e3359 = flags;
                                            let _e3366 = flags;
                                            let _e3371 = sp_sample;
                                            let _e3376 = sp_sample;
                                            let _e3378 = sp_sample;
                                            if (((((_e3359 & 12u) != 0u) && ((_e3366 & kFlagNormalMap) != 0u)) && (_e3371.z < 0.002f)) && (max(_e3376.x, _e3378.y) > 0.004f)) {
                                                {
                                                    has_real_spec = false;
                                                }
                                            } else {
                                                {
                                                    let _e3385 = sp_sample;
                                                    spec_mask = dot(_e3385.xyz, vec3(0.3333f));
                                                }
                                            }
                                        }
                                    }
                                    let _e3396 = flags;
                                    if ((_e3396 & 1097776u) == 0u) {
                                        {
                                            let _e3409 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3409.params.w));
                                            let _e3415 = lmp;
                                            let _e3420 = lmp;
                                            if ((_e3415.y < -0.01f) && (_e3420.y >= -4.5f)) {
                                                {
                                                    let _e3426 = lmp;
                                                    refl_strength = -(_e3426.y);
                                                    let _e3429 = flags;
                                                    let _e3433 = lmp;
                                                    let _e3438 = lmp;
                                                    if ((((_e3429 & kFlagLightMap) != 0u) && (_e3433.x > 0.01f)) && (_e3438.x <= 6f)) {
                                                        let _e3443 = lmp;
                                                        lm_scale = _e3443.x;
                                                    }
                                                }
                                            } else {
                                                let _e3445 = flags;
                                                let _e3449 = lmp;
                                                let _e3454 = lmp;
                                                if ((((_e3445 & kFlagLightMap) != 0u) && (_e3449.x > 0.01f)) && (_e3454.x <= 6f)) {
                                                    {
                                                        let _e3459 = lmp;
                                                        lm_scale = _e3459.x;
                                                        let _e3461 = lmp;
                                                        let _e3465 = lmp;
                                                        if ((_e3461.y >= 0f) && (_e3465.y <= 0.5f)) {
                                                            let _e3470 = lmp;
                                                            ao_floor = _e3470.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3474 = flags;
                                    let _e3478 = flags;
                                    if (((_e3474 & kFlagAoMap) != 0u) && ((_e3478 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3483 = v_uv2_1;
                                            let _e3484 = textureSample(ao_map_tex, ao_map_smp, _e3483);
                                            ao_s = _e3484.xyz;
                                            let _e3487 = ao_floor;
                                            let _e3489 = ao_floor;
                                            let _e3491 = ao_s;
                                            ao = (_e3487 + ((1f - _e3489) * dot(_e3491, vec3(0.3333f))));
                                        }
                                    }
                                    let _e3497 = n_14;
                                    let _e3498 = sun_8;
                                    ndl = max(dot(_e3497, _e3498), 0f);
                                    let _e3505 = flags;
                                    is_bb_shadow = ((_e3505 & kFlagBillboard) != 0u);
                                    let _e3510 = shadow_scale;
                                    let _e3513 = is_bb_shadow;
                                    let _e3514 = ndl;
                                    if ((_e3510 > 0.001f) && (_e3513 || (_e3514 > 0f))) {
                                        {
                                            let _e3519 = v_position_1;
                                            let _e3520 = is_bb_shadow;
                                            if _e3520 {
                                                let _e3521 = up_10;
                                                local_35 = _e3521;
                                            } else {
                                                let _e3522 = n_geom;
                                                local_35 = _e3522;
                                            }
                                            let _e3524 = local_35;
                                            let _e3525 = is_bb_shadow;
                                            let _e3527 = blend_2;
                                            let _e3532 = blend_2;
                                            let _e3535 = is_bb_shadow;
                                            let _e3537 = eye_dist;
                                            let _e3542 = sun_shadow(_e3519, _e3524, (!(_e3525) && (_e3527 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3532 == kCoverage)) || _e3535) || (kMobileFast && (_e3537 > 45f))));
                                            s_val = _e3542;
                                            let _e3544 = is_bb_shadow;
                                            if _e3544 {
                                                let _e3547 = s_val;
                                                local_36 = mix(0.32f, 1f, _e3547);
                                            } else {
                                                let _e3549 = s_val;
                                                local_36 = _e3549;
                                            }
                                            let _e3551 = local_36;
                                            raw_shade = _e3551;
                                        }
                                    }
                                    let _e3553 = raw_shade;
                                    let _e3554 = shadow_scale;
                                    shade = mix(1f, _e3553, _e3554);
                                    let _e3557 = frame;
                                    if (_e3557.sun_color.w >= 0f) {
                                        let _e3562 = frame;
                                        local_37 = max(_e3562.car_light_top.w, 0.01f);
                                    } else {
                                        local_37 = 1f;
                                    }
                                    let _e3569 = local_37;
                                    ibl_amb = _e3569;
                                    let _e3571 = gnd_col;
                                    let _e3572 = sky_col;
                                    let _e3575 = n_14;
                                    let _e3576 = up_10;
                                    let _e3582 = ibl_amb;
                                    hemi_amb = (mix(_e3571, _e3572, vec3((0.5f + (0.5f * dot(_e3575, _e3576))))) * _e3582);
                                    let _e3585 = frame;
                                    if (_e3585.sun_color.w >= 0f) {
                                        {
                                            let _e3590 = flags;
                                            let _e3599 = flags;
                                            if (((_e3590 & 896u) != 0u) && ((_e3599 & kFlagBillboard) == 0u)) {
                                                {
                                                    let _e3604 = hemi_amb;
                                                    let _e3605 = frame;
                                                    let _e3610 = ibl_amb;
                                                    hemi_amb = (_e3604 + ((_e3605.ambient_color.xyz * 0.35f) * _e3610));
                                                }
                                            } else {
                                                let _e3613 = flags;
                                                if ((_e3613 & 1048578u) == 0u) {
                                                    {
                                                        let _e3620 = hemi_amb;
                                                        let _e3621 = frame;
                                                        let _e3626 = ibl_amb;
                                                        hemi_amb = (_e3620 + ((_e3621.ambient_color.xyz * 0.26f) * _e3626));
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3629 = hemi_amb;
                                    let _e3631 = shade;
                                    let _e3633 = shadow_scale;
                                    let _e3635 = shadow_ambient_tint(((1f - _e3631) * _e3633));
                                    hemi_amb = (_e3629 * _e3635);
                                    let _e3637 = sun_col;
                                    let _e3638 = ndl;
                                    let _e3640 = shade;
                                    let _e3642 = hemi_amb;
                                    let _e3644 = ao;
                                    light = ((((_e3637 * _e3638) * _e3640) + _e3642) * _e3644);
                                    let _e3647 = t;
                                    let _e3649 = light;
                                    let _e3651 = draw;
                                    colour_4 = ((_e3647.xyz * _e3649) * _e3651.up.w);
                                    let _e3656 = flags;
                                    let _e3660 = blend_2;
                                    let _e3662 = flags;
                                    let _e3672 = flags;
                                    is_foliage_sss = (((_e3656 & kFlagBillboard) != 0u) || (((_e3660 == kCoverage) && ((_e3662 & 896u) != 0u)) && ((_e3672 & kFlagAnimFlag) == 0u)));
                                    let _e3679 = is_foliage_sss;
                                    if _e3679 {
                                        {
                                            let _e3680 = up_10;
                                            let _e3681 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3680, _e3681), 0f, 1f);
                                            let _e3689 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3689);
                                            let _e3692 = sss_vis;
                                            if (_e3692 > 0.001f) {
                                                {
                                                    let _e3695 = view;
                                                    let _e3696 = sun_8;
                                                    bs_d = clamp(dot(_e3695, -(_e3696)), 0f, 1f);
                                                    let _e3703 = bs_d;
                                                    let _e3704 = bs_d;
                                                    let _e3706 = bs_d;
                                                    back_scatter = ((_e3703 * _e3704) * _e3706);
                                                    let _e3709 = n_14;
                                                    let _e3711 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3709), _e3711) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3721 = flags;
                                                    if ((_e3721 & kFlagBillboard) != 0u) {
                                                        local_38 = 0.42f;
                                                    } else {
                                                        local_38 = 0.3f;
                                                    }
                                                    let _e3728 = local_38;
                                                    let _e3729 = sss_vis;
                                                    sss_gain = (_e3728 * _e3729);
                                                    let _e3732 = t;
                                                    let _e3739 = sun_col;
                                                    let _e3741 = back_scatter;
                                                    let _e3744 = rim_wrap;
                                                    let _e3751 = shade;
                                                    let _e3754 = sss_gain;
                                                    let _e3756 = ao;
                                                    fol_sss = ((((((_e3732.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3739) * ((_e3741 * 0.72f) + (_e3744 * 0.28f))) * mix(0.25f, 1f, _e3751)) * _e3754) * _e3756);
                                                    let _e3759 = colour_4;
                                                    let _e3760 = fol_sss;
                                                    let _e3761 = draw;
                                                    colour_4 = (_e3759 + (_e3760 * _e3761.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3774 = flags;
                                    let _e3779 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e3774 & kFlagRoad) != 0u)) && ((_e3779 & kFlagBillboard) == 0u));
                                    let _e3785 = is_road_pix;
                                    if _e3785 {
                                        {
                                            let _e3788 = t;
                                            let _e3790 = t;
                                            dirt_road = smoothstep(1.35f, 1.85f, (_e3788.x / max(_e3790.z, 0.02f)));
                                            let _e3799 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e3799));
                                            let _e3805 = layer_b_w;
                                            let _e3809 = layer_c_w;
                                            let _e3812 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e3805) * mix(1f, 0.26f, _e3809)) * _e3812);
                                            let _e3816 = layer_b_w;
                                            let _e3820 = layer_c_w;
                                            let _e3825 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e3816) * mix(1f, 0.22f, _e3820)) * mix(1f, 0.35f, _e3825));
                                            if kEnableSsr {
                                                let _e3830 = spec_mask;
                                                let _e3833 = road_spec_mod;
                                                let _e3835 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e3830)) * _e3833) * _e3835), 0.02f, 0.44f);
                                            }
                                            let _e3843 = up_10;
                                            let _e3844 = sun_8;
                                            let _e3848 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e3843, _e3844)) * (1f - clamp(_e3848.sky_color.w, 0f, 1f)));
                                            let _e3857 = road_day;
                                            if (_e3857 > 0.001f) {
                                                {
                                                    let _e3860 = n_14;
                                                    let _e3861 = view;
                                                    nv_road = clamp(dot(_e3860, _e3861), 0f, 1f);
                                                    let _e3867 = view;
                                                    let _e3869 = n_14;
                                                    road_refl_dir = reflect(-(_e3867), _e3869);
                                                    let _e3872 = road_refl_dir;
                                                    let _e3873 = sun_8;
                                                    rs_dot = max(dot(_e3872, _e3873), 0f);
                                                    let _e3878 = rs_dot;
                                                    let _e3879 = rs_dot;
                                                    rs2_ = (_e3878 * _e3879);
                                                    if kMobileFast {
                                                        let _e3882 = rs2_;
                                                        let _e3883 = rs2_;
                                                        local_39 = (_e3882 * _e3883);
                                                    } else {
                                                        let _e3885 = rs_dot;
                                                        local_39 = pow(_e3885, 4.5f);
                                                    }
                                                    let _e3889 = local_39;
                                                    road_sun_align = _e3889;
                                                    let _e3891 = sky_col;
                                                    let _e3892 = ibl_amb;
                                                    let _e3896 = frame;
                                                    let _e3902 = frame;
                                                    let _e3907 = sun_col;
                                                    let _e3911 = road_sun_align;
                                                    road_env_col = mix((((_e3891 * _e3892) * 1.15f) + (_e3896.fog_color.xyz * 0.35f)), max((_e3902.fog_scatter.xyz * 1.45f), (_e3907 * 0.85f)), vec3(_e3911));
                                                    let _e3916 = nv_road;
                                                    omv_rd = (1f - _e3916);
                                                    let _e3919 = omv_rd;
                                                    let _e3920 = omv_rd;
                                                    omv_rd2_ = (_e3919 * _e3920);
                                                    let _e3925 = omv_rd2_;
                                                    let _e3926 = omv_rd2_;
                                                    let _e3930 = road_layer_spec;
                                                    let _e3932 = road_spec_mod;
                                                    let _e3936 = shade;
                                                    let _e3939 = ao;
                                                    let _e3941 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e3925 * _e3926))) * _e3930) * _e3932) * mix(0.45f, 1f, _e3936)) * _e3939) * _e3941);
                                                    let _e3944 = colour_4;
                                                    let _e3945 = road_env_col;
                                                    let _e3946 = road_env_fres;
                                                    let _e3948 = draw;
                                                    colour_4 = (_e3944 + ((_e3945 * _e3946) * _e3948.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3957 = refl_strength;
                                    let _e3961 = flags;
                                    if (((kWorldPassMode != 2i) && (_e3957 > 0.01f)) && ((_e3961 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3968 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e3968, 0f, 1f)));
                                            let _e3974 = is_road_pix;
                                            if (kEnableSsr && !(_e3974)) {
                                                let _e3979 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e3979)), 0.3f, 0.68f);
                                            }
                                            let _e3985 = n_14;
                                            let _e3986 = view;
                                            nv_r = clamp(dot(_e3985, _e3986), 0f, 1f);
                                            let _e3992 = view;
                                            let _e3994 = n_14;
                                            r_dir_1 = reflect(-(_e3992), _e3994);
                                            let _e3997 = r_dir_1;
                                            let _e3998 = up_10;
                                            r_up_1 = dot(_e3997, _e3998);
                                            let _e4001 = r_up_1;
                                            if (_e4001 < 0.04f) {
                                                let _e4004 = r_dir_1;
                                                let _e4005 = up_10;
                                                let _e4007 = r_up_1;
                                                r_dir_1 = normalize((_e4004 + (_e4005 * (0.04f - _e4007))));
                                            }
                                            let _e4014 = refl_strength;
                                            refl_mip_1 = mix(2.5f, 1.2f, clamp((_e4014 * 0.45f), 0f, 1f));
                                            let _e4022 = frame;
                                            if (_e4022.shadow_far_bias.z > 0.5f) {
                                                let _e4027 = r_dir_1;
                                                let _e4028 = render_to_game_dir(_e4027);
                                                let _e4029 = refl_mip_1;
                                                let _e4030 = textureSampleLevel(environment_tex, environment_smp, _e4028, _e4029);
                                                local_40 = _e4030.xyz;
                                            } else {
                                                let _e4032 = gnd_col;
                                                let _e4033 = sky_col;
                                                let _e4037 = r_dir_1;
                                                let _e4038 = up_10;
                                                let _e4043 = ibl_amb;
                                                local_40 = (mix(_e4032, _e4033, vec3(smoothstep(-0.08f, 0.35f, dot(_e4037, _e4038)))) * _e4043);
                                            }
                                            let _e4046 = local_40;
                                            env_refl = _e4046;
                                            let _e4048 = n_14;
                                            let _e4049 = up_10;
                                            up_fac = clamp(((dot(_e4048, _e4049) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4059 = gnd_col;
                                            let _e4060 = sky_col;
                                            let _e4063 = up_fac;
                                            let _e4068 = ibl_amb;
                                            bounce_floor = ((mix(_e4059, _e4060, vec3((0.25f + (0.55f * _e4063)))) * _e4068) * 0.72f);
                                            let _e4073 = env_refl;
                                            let _e4074 = bounce_floor;
                                            env_refl = max(_e4073, _e4074);
                                            let _e4077 = nv_r;
                                            omv_r = (1f - _e4077);
                                            let _e4082 = omv_r;
                                            let _e4083 = omv_r;
                                            let _e4085 = omv_r;
                                            let _e4089 = refl_mask;
                                            let _e4091 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4082 * _e4083) * _e4085))) * _e4089) * clamp((_e4091 * 0.42f), 0.18f, 0.88f));
                                            let _e4099 = hemi_amb;
                                            let _e4102 = up_fac;
                                            let _e4106 = refl_mask;
                                            satin_sheen = ((_e4099 * (0.07f + (0.08f * _e4102))) * _e4106);
                                            let _e4109 = colour_4;
                                            let _e4110 = env_refl;
                                            let _e4111 = fres_refl;
                                            let _e4115 = shade;
                                            let _e4118 = satin_sheen;
                                            let _e4120 = ao;
                                            let _e4122 = draw;
                                            colour_4 = (_e4109 + (((((_e4110 * _e4111) * mix(0.62f, 1f, _e4115)) + _e4118) * _e4120) * _e4122.up.w));
                                        }
                                    }
                                    let _e4127 = ndl;
                                    let _e4130 = flags;
                                    if ((_e4127 > 0f) && ((_e4130 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4135 = view;
                                            let _e4136 = sun_8;
                                            h_v = normalize((_e4135 + _e4136));
                                            let _e4140 = n_14;
                                            let _e4141 = view;
                                            nv_s = clamp(dot(_e4140, _e4141), 0f, 1f);
                                            let _e4148 = nv_s;
                                            omv_s = (1f - _e4148);
                                            let _e4151 = omv_s;
                                            let _e4152 = omv_s;
                                            omv_s2_ = (_e4151 * _e4152);
                                            let _e4155 = is_road_pix;
                                            if _e4155 {
                                                {
                                                    let _e4160 = flags;
                                                    if ((_e4160 & kFlagLayerC) == 0u) {
                                                        {
                                                            let _e4164 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4164.params.w));
                                                            let _e4170 = rp;
                                                            let _e4174 = rp;
                                                            if ((_e4170.x > 0.01f) && (_e4174.x <= 4f)) {
                                                                let _e4179 = rp;
                                                                road_spec_scale = _e4179.x;
                                                            }
                                                            let _e4181 = rp;
                                                            let _e4185 = rp;
                                                            if ((_e4181.y >= 4f) && (_e4185.y <= 256f)) {
                                                                let _e4190 = rp;
                                                                road_gloss = _e4190.y;
                                                            }
                                                        }
                                                    }
                                                    let _e4192 = road_gloss;
                                                    let _e4193 = road_layer_gloss;
                                                    eff_gloss = max((_e4192 * _e4193), 6f);
                                                    if kMobileFast {
                                                        let _e4200 = omv_s2_;
                                                        let _e4201 = omv_s2_;
                                                        local_41 = (_e4200 * _e4201);
                                                    } else {
                                                        let _e4203 = omv_s;
                                                        local_41 = pow(_e4203, 3.5f);
                                                    }
                                                    let _e4207 = local_41;
                                                    fres_r = (0.05f + (0.42f * _e4207));
                                                    let _e4211 = n_14;
                                                    let _e4212 = h_v;
                                                    nh_r = max(dot(_e4211, _e4212), 0f);
                                                    let _e4219 = ndl;
                                                    let _e4223 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4219) * mix(0.55f, 1f, _e4223));
                                                    let _e4227 = nh_r;
                                                    let _e4228 = eff_gloss;
                                                    let _e4232 = nh_r;
                                                    let _e4233 = eff_gloss;
                                                    let _e4242 = road_spec_scale;
                                                    let _e4246 = road_layer_spec;
                                                    let _e4248 = fres_r;
                                                    let _e4250 = spec_mask;
                                                    let _e4252 = road_spec_mod;
                                                    let _e4254 = road_sun_vis;
                                                    let _e4256 = shade;
                                                    let _e4258 = ao;
                                                    spec_r = ((((((((((pow(_e4227, _e4228) * 0.68f) + (pow(_e4232, max((_e4233 * 0.18f), 3.5f)) * 0.26f)) * (_e4242 / 0.72f)) * _e4246) * _e4248) * _e4250) * _e4252) * _e4254) * _e4256) * _e4258);
                                                    let _e4261 = colour_4;
                                                    let _e4262 = sun_col;
                                                    let _e4263 = spec_r;
                                                    let _e4265 = draw;
                                                    colour_4 = (_e4261 + ((_e4262 * _e4263) * _e4265.up.w));
                                                }
                                            } else {
                                                let _e4272 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4272 > 0.01f)) {
                                                    {
                                                        let _e4276 = n_14;
                                                        let _e4277 = h_v;
                                                        nh_g = max(dot(_e4276, _e4277), 0f);
                                                        let _e4284 = omv_s2_;
                                                        let _e4285 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4284 * _e4285)));
                                                        let _e4290 = nh_g;
                                                        let _e4295 = nh_g;
                                                        let _e4301 = fres_g;
                                                        let _e4303 = refl_mask;
                                                        let _e4305 = ndl;
                                                        let _e4307 = shade;
                                                        let _e4309 = ao;
                                                        spec_g = (((((((pow(_e4290, 6.5f) * 0.42f) + (pow(_e4295, 36f) * 0.48f)) * _e4301) * _e4303) * _e4305) * _e4307) * _e4309);
                                                        let _e4312 = colour_4;
                                                        let _e4313 = sun_col;
                                                        let _e4314 = spec_g;
                                                        let _e4316 = draw;
                                                        colour_4 = (_e4312 + ((_e4313 * _e4314) * _e4316.up.w));
                                                    }
                                                } else {
                                                    let _e4321 = has_real_spec;
                                                    if _e4321 {
                                                        {
                                                            let _e4324 = layer_b_w;
                                                            let _e4328 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4324) * mix(1f, 0.36f, _e4328));
                                                            let _e4334 = layer_b_w;
                                                            let _e4337 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4334 * 0.72f) + (_e4337 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4348 = spec_mask;
                                                                let _e4351 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4348)) * _e4351), 0f, 0.13f);
                                                            }
                                                            let _e4358 = omv_s2_;
                                                            let _e4359 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4358 * _e4359)));
                                                            let _e4364 = n_14;
                                                            let _e4365 = h_v;
                                                            let _e4369 = terrain_layer_gloss;
                                                            let _e4371 = fres;
                                                            let _e4373 = spec_mask;
                                                            let _e4375 = terrain_layer_spec;
                                                            let _e4377 = ndl;
                                                            let _e4379 = shade;
                                                            let _e4381 = ao;
                                                            spec = (((((((pow(max(dot(_e4364, _e4365), 0f), _e4369) * _e4371) * _e4373) * _e4375) * _e4377) * _e4379) * _e4381) * 0.22f);
                                                            let _e4386 = colour_4;
                                                            let _e4387 = sun_col;
                                                            let _e4388 = spec;
                                                            let _e4390 = draw;
                                                            colour_4 = (_e4386 + ((_e4387 * _e4388) * _e4390.up.w));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if kMobileFast {
                                        local_42 = 6i;
                                    } else {
                                        local_42 = 16i;
                                    }
                                    let _e4398 = local_42;
                                    hl_cap = _e4398;
                                    let _e4400 = headlights;
                                    let _e4406 = hl_cap;
                                    hl_count = min(i32((_e4400.count_night.x + 0.5f)), _e4406);
                                    let _e4409 = headlights;
                                    hl_night = _e4409.count_night.y;
                                    let _e4414 = hl_count;
                                    let _e4418 = hl_night;
                                    if ((!(kEnvProbe) && (_e4414 > 0i)) && (_e4418 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4427 = i_4;
                                                let _e4428 = hl_count;
                                                if !((_e4427 < _e4428)) {
                                                    break;
                                                }
                                                {
                                                    let _e4434 = i_4;
                                                    let _e4437 = headlights.beams[_e4434];
                                                    origin = _e4437.origin_range.xyz;
                                                    let _e4441 = i_4;
                                                    let _e4444 = headlights.beams[_e4441];
                                                    range = _e4444.origin_range.w;
                                                    let _e4448 = v_position_1;
                                                    let _e4449 = origin;
                                                    to_p = (_e4448 - _e4449);
                                                    let _e4452 = to_p;
                                                    let _e4453 = to_p;
                                                    d2_ = dot(_e4452, _e4453);
                                                    let _e4456 = d2_;
                                                    let _e4457 = range;
                                                    let _e4458 = range;
                                                    let _e4461 = d2_;
                                                    if ((_e4456 >= (_e4457 * _e4458)) || (_e4461 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4465 = i_4;
                                                    let _e4468 = headlights.beams[_e4465];
                                                    bdir = _e4468.dir_power.xyz;
                                                    let _e4472 = to_p;
                                                    let _e4473 = bdir;
                                                    fwd_dot = dot(_e4472, _e4473);
                                                    let _e4476 = fwd_dot;
                                                    if (_e4476 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4479 = i_4;
                                                    let _e4482 = headlights.beams[_e4479];
                                                    let _e4484 = v_position_1;
                                                    c_12 = (_e4482.proj * vec4<f32>(_e4484.x, _e4484.y, _e4484.z, 1f));
                                                    let _e4492 = c_12;
                                                    if (_e4492.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4496 = c_12;
                                                    let _e4498 = c_12;
                                                    buv = (((_e4496.xy / vec2(_e4498.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4508 = buv;
                                                    let _e4512 = buv;
                                                    let _e4517 = buv;
                                                    let _e4522 = buv;
                                                    if ((((_e4508.x <= 0f) || (_e4512.x >= 1f)) || (_e4517.y <= 0f)) || (_e4522.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4527 = buv;
                                                    let _e4528 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4527);
                                                    ck = _e4528;
                                                    let _e4530 = ck;
                                                    let _e4532 = ck;
                                                    let _e4535 = ck;
                                                    let _e4538 = ck;
                                                    pattern = (max(max(_e4530.x, _e4532.y), _e4535.z) * max(_e4538.w, 0.25f));
                                                    let _e4544 = d2_;
                                                    dist = sqrt(_e4544);
                                                    let _e4548 = dist;
                                                    let _e4549 = range;
                                                    att = pow(clamp((1f - (_e4548 / _e4549)), 0f, 1f), 1.35f);
                                                    let _e4560 = buv;
                                                    let _e4566 = buv;
                                                    let _e4573 = buv;
                                                    let _e4580 = buv;
                                                    edge = (((smoothstep(0f, 0.08f, _e4560.x) * (1f - smoothstep(0.92f, 1f, _e4566.x))) * smoothstep(0f, 0.08f, _e4573.y)) * (1f - smoothstep(0.92f, 1f, _e4580.y)));
                                                    let _e4586 = n_14;
                                                    let _e4587 = to_p;
                                                    let _e4589 = dist;
                                                    nl_hl = dot(_e4586, vec3<f32>((-(_e4587) / vec3(_e4589))));
                                                    let _e4598 = nl_hl;
                                                    let _e4602 = nl_hl;
                                                    facing = (smoothstep(-0.05f, 0.02f, _e4598) * mix(0.35f, 1f, clamp(_e4602, 0f, 1f)));
                                                    let _e4609 = hl_sum;
                                                    let _e4610 = i_4;
                                                    let _e4613 = headlights.beams[_e4610];
                                                    let _e4616 = pattern;
                                                    let _e4618 = att;
                                                    let _e4620 = edge;
                                                    let _e4622 = facing;
                                                    let _e4624 = i_4;
                                                    let _e4627 = headlights.beams[_e4624];
                                                    hl_sum = (_e4609 + (((((_e4613.color.xyz * _e4616) * _e4618) * _e4620) * _e4622) * _e4627.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4431 = i_4;
                                                    i_4 = (_e4431 + 1i);
                                                }
                                            }
                                            let _e4632 = colour_4;
                                            let _e4633 = t;
                                            let _e4635 = hl_sum;
                                            let _e4637 = hl_night;
                                            let _e4639 = draw;
                                            colour_4 = (_e4632 + (((_e4633.xyz * _e4635) * _e4637) * _e4639.up.w));
                                        }
                                    }
                                    let _e4644 = draw;
                                    let _e4647 = draw;
                                    emissive_force = clamp(((_e4644.params.z - floor((_e4647.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e4660 = flags;
                                    has_lm = ((_e4660 & kFlagLightMap) != 0u);
                                    let _e4665 = flags;
                                    has_em = ((_e4665 & kFlagEmissiveMap) != 0u);
                                    let _e4670 = has_lm;
                                    if _e4670 {
                                        {
                                            let _e4671 = frame;
                                            let _e4674 = emissive_force;
                                            lm_gain = max(_e4671.sky_color.w, _e4674);
                                            let _e4677 = lm_gain;
                                            if (_e4677 > 0.002f) {
                                                {
                                                    let _e4680 = v_uv2_1;
                                                    let _e4681 = textureSample(light_map_tex, light_map_smp, _e4680);
                                                    lm = _e4681.xyz;
                                                    let _e4684 = colour_4;
                                                    let _e4685 = t;
                                                    let _e4687 = lm;
                                                    let _e4689 = lm_gain;
                                                    let _e4691 = lm_scale;
                                                    let _e4693 = draw;
                                                    colour_4 = (_e4684 + ((((_e4685.xyz * _e4687) * _e4689) * _e4691) * _e4693.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4698 = has_em;
                                    if _e4698 {
                                        {
                                            let _e4699 = v_emissive_thresh_1;
                                            let _e4700 = frame;
                                            lit_flag = step(_e4699, _e4700.sky_color.w);
                                            let _e4705 = lit_flag;
                                            let _e4706 = frame;
                                            let _e4710 = emissive_force;
                                            em_gain = max((_e4705 * _e4706.sky_color.w), _e4710);
                                            let _e4713 = em_gain;
                                            if (_e4713 > 0.002f) {
                                                {
                                                    let _e4716 = v_uv0_1;
                                                    let _e4717 = draw;
                                                    em_uv = (_e4716 * _e4717.tint.xy);
                                                    let _e4722 = has_lm;
                                                    if _e4722 {
                                                        let _e4723 = em_uv;
                                                        let _e4724 = textureSample(layer_c_tex, layer_c_smp, _e4723);
                                                        local_43 = _e4724.xyz;
                                                    } else {
                                                        let _e4726 = em_uv;
                                                        let _e4727 = textureSample(light_map_tex, light_map_smp, _e4726);
                                                        local_43 = _e4727.xyz;
                                                    }
                                                    let _e4730 = local_43;
                                                    em = _e4730;
                                                    let _e4732 = colour_4;
                                                    let _e4733 = em;
                                                    let _e4734 = em_gain;
                                                    let _e4738 = draw;
                                                    colour_4 = (_e4732 + (((_e4733 * _e4734) * 1.6f) * _e4738.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4745 = frame;
                                    let _e4752 = has_lm;
                                    let _e4753 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e4745.ground_color.w < -0.5f)) && (_e4752 || _e4753)) {
                                        {
                                            let _e4756 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e4756.params.w));
                                            let _e4762 = frame;
                                            amb = _e4762.ambient_color.xyz;
                                            let _e4766 = has_lm;
                                            if _e4766 {
                                                {
                                                    let _e4767 = flags;
                                                    if ((_e4767 & kFlagAoMap) != 0u) {
                                                        let _e4771 = v_uv2_1;
                                                        let _e4772 = textureSample(ao_map_tex, ao_map_smp, _e4771);
                                                        local_44 = _e4772.y;
                                                    } else {
                                                        local_44 = 1f;
                                                    }
                                                    let _e4776 = local_44;
                                                    ao_i = _e4776;
                                                    let _e4778 = t;
                                                    let _e4780 = ip;
                                                    let _e4783 = v_uv2_1;
                                                    let _e4784 = textureSample(light_map_tex, light_map_smp, _e4783);
                                                    let _e4786 = ao_i;
                                                    let _e4789 = amb;
                                                    colour_4 = ((_e4778.xyz * _e4780.x) * (_e4784.xyz + ((_e4786 + 0.05f) * _e4789)));
                                                    let _e4793 = has_em;
                                                    if _e4793 {
                                                        let _e4794 = colour_4;
                                                        let _e4795 = v_uv0_1;
                                                        let _e4796 = draw;
                                                        let _e4800 = textureSample(layer_c_tex, layer_c_smp, (_e4795 * _e4796.tint.xy));
                                                        let _e4802 = ip;
                                                        colour_4 = (_e4794 + (_e4800.xyz * _e4802.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e4806 = t;
                                                    let _e4808 = ip;
                                                    let _e4811 = amb;
                                                    let _e4813 = v_uv0_1;
                                                    let _e4814 = draw;
                                                    let _e4818 = textureSample(light_map_tex, light_map_smp, (_e4813 * _e4814.tint.xy));
                                                    let _e4820 = ip;
                                                    colour_4 = (((_e4806.xyz * _e4808.x) * _e4811) + (_e4818.xyz * _e4820.x));
                                                }
                                            }
                                            let _e4824 = colour_4;
                                            let _e4825 = draw;
                                            colour_4 = (_e4824 * _e4825.up.w);
                                        }
                                    }
                                    let _e4829 = colour_4;
                                    let _e4830 = eye_dist;
                                    let _e4831 = view;
                                    let _e4833 = up_10;
                                    let _e4834 = sun_8;
                                    let _e4835 = apply_haze_dir(_e4829, _e4830, -(_e4831), _e4833, _e4834);
                                    colour_4 = _e4835;
                                    let _e4842 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e4842 == kCoverage))) {
                                        {
                                            let _e4846 = a2c_alpha;
                                            alpha = _e4846;
                                        }
                                    } else {
                                        let _e4849 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e4849 == kAlpha)) {
                                            {
                                                let _e4852 = flags;
                                                let _e4856 = flags;
                                                if (((_e4852 & kFlagVertexFade) != 0u) && ((_e4856 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e4861 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e4861.params.w));
                                                        let _e4867 = v_uv0_1;
                                                        let _e4868 = draw;
                                                        let _e4872 = textureSample(splat_map_tex, splat_map_smp, (_e4867 * _e4868.tint.zw));
                                                        mask_s = _e4872;
                                                        let _e4874 = c4_;
                                                        if (_e4874.y < 0f) {
                                                            {
                                                                let _e4878 = mask_s;
                                                                if (_e4878.w < 0.99f) {
                                                                    let _e4882 = mask_s;
                                                                    local_45 = _e4882.w;
                                                                } else {
                                                                    let _e4884 = mask_s;
                                                                    local_45 = dot(_e4884.xyz, vec3(0.3333f));
                                                                }
                                                                let _e4890 = local_45;
                                                                mask_val = _e4890;
                                                                let _e4892 = t;
                                                                let _e4894 = mask_val;
                                                                let _e4898 = v_colour_1;
                                                                alpha = ((_e4892.w * _e4894) * smoothstep(0.02f, 0.98f, clamp(_e4898.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e4905 = mask_s;
                                                                if (_e4905.w < 0.99f) {
                                                                    let _e4909 = mask_s;
                                                                    local_46 = _e4909.w;
                                                                } else {
                                                                    let _e4911 = mask_s;
                                                                    local_46 = dot(_e4911.xyz, vec3(0.3333f));
                                                                }
                                                                let _e4917 = local_46;
                                                                noise_v = _e4917;
                                                                let _e4919 = c4_;
                                                                gain = min(abs(_e4919.x), 3.5f);
                                                                let _e4925 = c4_;
                                                                namp = min(abs(_e4925.y), 2.5f);
                                                                let _e4932 = gain;
                                                                let _e4933 = v_colour_1;
                                                                let _e4939 = namp;
                                                                let _e4940 = noise_v;
                                                                fade = clamp(((0.5f + (_e4932 * (_e4933.w - 0.5f))) - (_e4939 * (_e4940 - 0.5f))), 0f, 1f);
                                                                let _e4949 = t;
                                                                let _e4951 = fade;
                                                                alpha = (_e4949.w * _e4951);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e4953 = flags;
                                                    if ((_e4953 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e4957 = v_colour_1;
                                                            raw_a = clamp(_e4957.z, 0f, 1f);
                                                            let _e4963 = flags;
                                                            if ((_e4963 & kFlagRoadNoise) != 0u) {
                                                                {
                                                                    let _e4967 = road_noise_luma;
                                                                    if (_e4967 >= 0f) {
                                                                        let _e4970 = road_noise_luma;
                                                                        local_47 = _e4970;
                                                                    } else {
                                                                        let _e4971 = v_uv0_1;
                                                                        let _e4974 = textureSample(splat_map_tex, splat_map_smp, (_e4971 * 0.5f));
                                                                        local_47 = dot(_e4974.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                    }
                                                                    let _e4982 = local_47;
                                                                    rn = _e4982;
                                                                    let _e4986 = raw_a;
                                                                    let _e4991 = raw_a;
                                                                    mid_mask = (smoothstep(0f, 0.18f, _e4986) * (1f - smoothstep(0.82f, 1f, _e4991)));
                                                                    let _e4996 = raw_a;
                                                                    let _e4997 = rn;
                                                                    let _e5002 = mid_mask;
                                                                    raw_a = clamp((_e4996 + (((_e4997 - 0.5f) * 0.38f) * _e5002)), 0f, 1f);
                                                                }
                                                            }
                                                            let _e5010 = raw_a;
                                                            alpha = smoothstep(0.02f, 0.98f, _e5010);
                                                        }
                                                    } else {
                                                        let _e5012 = flags;
                                                        if ((_e5012 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e5016 = t;
                                                                alpha = clamp(_e5016.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e5021 = t;
                                                                let _e5023 = flags;
                                                                if ((_e5023 & kFlagVertexFade) != 0u) {
                                                                    let _e5027 = v_colour_1;
                                                                    local_48 = _e5027.x;
                                                                } else {
                                                                    let _e5029 = v_colour_1;
                                                                    local_48 = _e5029.w;
                                                                }
                                                                let _e5032 = local_48;
                                                                alpha = (_e5021.w * _e5032);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5034 = colour_4;
                                    let _e5035 = out_rgb(_e5034);
                                    encoded_2 = _e5035;
                                    let _e5037 = blend_2;
                                    if (_e5037 == kAlpha) {
                                        {
                                            let _e5039 = encoded_2;
                                            let _e5040 = alpha;
                                            let _e5041 = (_e5039 * _e5040);
                                            let _e5042 = alpha;
                                            out_color = vec4<f32>(_e5041.x, _e5041.y, _e5041.z, _e5042);
                                            return;
                                        }
                                    } else {
                                        let _e5047 = blend_2;
                                        if ((_e5047 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5050 = encoded_2;
                                                let _e5051 = surf_gloss;
                                                out_color = vec4<f32>(_e5050.x, _e5050.y, _e5050.z, _e5051);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5056 = encoded_2;
                                                let _e5057 = alpha;
                                                out_color = vec4<f32>(_e5056.x, _e5056.y, _e5056.z, _e5057);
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
    let _e266 = out_color;
    return FragmentOutput(_e266);
}
