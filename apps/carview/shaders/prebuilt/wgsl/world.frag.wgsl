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
    var srgb_green: vec3<f32> = vec3<f32>(0.16f, 0.74f, 0.42f);
    var srgb_yellow: vec3<f32> = vec3<f32>(0.95f, 0.8f, 0.18f);
    var srgb_orange: vec3<f32> = vec3<f32>(0.97f, 0.45f, 0.1f);
    var srgb_red: vec3<f32> = vec3<f32>(0.92f, 0.13f, 0.15f);
    var srgb_col: vec3<f32>;
    var kChevronPitch: f32 = 2.6f;
    var kChevronSweep: f32 = 0.78f;
    var au: f32;
    var chev_s: f32;
    var cell_u: f32;
    var phase: f32;
    var aa_s: f32;
    var aa_u: f32;
    var lat_ribbon: f32;
    var spine_soft: f32;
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
                                lat_ribbon = (1f - smoothstep((0.48f - _e681), (0.94f + _e684), _e686));
                                let _e693 = au;
                                spine_soft = (1f - smoothstep(0f, 0.65f, _e693));
                                let _e697 = au;
                                wing_taper = (_e697 * 0.065f);
                                let _e702 = wing_taper;
                                let _e704 = aa_s;
                                let _e709 = wing_taper;
                                let _e711 = aa_s;
                                let _e715 = phase;
                                back_edge = smoothstep(((0.54f + _e702) - (_e704 * 0.85f)), ((0.59f + _e709) + (_e711 * 0.85f)), _e715);
                                let _e720 = aa_s;
                                let _e725 = aa_s;
                                let _e729 = phase;
                                front_edge = (1f - smoothstep((0.82f - (_e720 * 0.85f)), (0.87f + (_e725 * 0.85f)), _e729));
                                let _e733 = back_edge;
                                let _e734 = front_edge;
                                chev_raw = (_e733 * _e734);
                                let _e739 = aa_s;
                                far_filter = smoothstep(0.18f, 0.48f, _e739);
                                let _e742 = chev_raw;
                                let _e744 = far_filter;
                                chev_mask = mix(_e742, 0.28f, _e744);
                                let _e749 = aa_u;
                                let _e752 = aa_u;
                                let _e754 = au;
                                chev_lat = (1f - smoothstep((0.62f - _e749), (0.9f + _e752), _e754));
                                let _e758 = chev_mask;
                                let _e759 = chev_lat;
                                chev = (_e758 * _e759);
                                let _e764 = phase;
                                let _e766 = front_edge;
                                let _e769 = far_filter;
                                let _e772 = chev_lat;
                                lead_rim = (((smoothstep(0.68f, 0.83f, _e764) * _e766) * (1f - _e769)) * _e772);
                                let _e775 = lead_rim;
                                let _e778 = chev;
                                let _e782 = spine_soft;
                                highlight = clamp((((_e775 * 0.34f) + (_e778 * 0.14f)) + (_e782 * 0.08f)), 0f, 0.45f);
                                let _e790 = srgb_col;
                                let _e791 = srgb_col;
                                let _e800 = highlight;
                                srgb_lit = mix(_e790, min((_e791 + vec3<f32>(0.15f, 0.15f, 0.13f)), vec3(1f)), vec3(_e800));
                                let _e804 = srgb_lit;
                                lin_col = pow(max(_e804, vec3(0f)), vec3(2.2f));
                                let _e814 = frame;
                                tod_gain = mix(1f, 0.74f, clamp(_e814.sky_color.w, 0f, 1f));
                                let _e826 = u_heat;
                                brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e826));
                                let _e830 = lat_ribbon;
                                let _e833 = spine_soft;
                                ribbon_a = (_e830 * (0.26f + (0.08f * _e833)));
                                let _e838 = chev;
                                chev_a = (_e838 * 0.38f);
                                let _e842 = ribbon_a;
                                let _e843 = chev_a;
                                let _e845 = brake_presence;
                                shape_a = clamp(((_e842 + _e843) * _e845), 0f, 0.78f);
                                let _e851 = shape_a;
                                let _e852 = v_colour_1;
                                a_1 = (_e851 * _e852.w);
                                let _e856 = a_1;
                                if (_e856 > 0.004f) {
                                    let _e859 = lin_col;
                                    let _e860 = draw;
                                    let _e864 = tod_gain;
                                    let _e866 = out_rgb(((_e859 * _e860.up.w) * _e864));
                                    local_16 = _e866;
                                } else {
                                    local_16 = vec3(0f);
                                }
                                let _e870 = local_16;
                                encoded = _e870;
                                let _e872 = encoded;
                                let _e873 = a_1;
                                let _e874 = (_e872 * _e873);
                                let _e875 = a_1;
                                out_color = vec4<f32>(_e874.x, _e874.y, _e874.z, _e875);
                                return;
                            }
                        } else {
                            {
                                let _e880 = v_colour_1;
                                c_9 = pow(_e880.xyz, vec3(2.2f));
                                let _e886 = c_9;
                                let _e887 = draw;
                                let _e891 = out_rgb((_e886 * _e887.up.w));
                                encoded_1 = _e891;
                                let _e893 = v_colour_1;
                                a_2 = _e893.w;
                                let _e896 = encoded_1;
                                let _e897 = a_2;
                                let _e898 = (_e896 * _e897);
                                let _e899 = a_2;
                                out_color = vec4<f32>(_e898.x, _e898.y, _e898.z, _e899);
                                return;
                            }
                        }
                    }
                }
            } else {
                {
                    let _e904 = draw;
                    up_10 = normalize(_e904.up.xyz);
                    let _e909 = draw;
                    sun_8 = normalize(_e909.sun.xyz);
                    let _e914 = frame;
                    let _e917 = v_position_1;
                    to_eye = (_e914.eye.xyz - _e917);
                    let _e920 = to_eye;
                    eye_dist = length(_e920);
                    let _e923 = to_eye;
                    let _e924 = eye_dist;
                    view = vec3<f32>((_e923 / vec3(max(_e924, 0.0001f))));
                    let _e932 = v_normal_1;
                    let _e933 = v_normal_1;
                    if (dot(_e932, _e933) > 0.000001f) {
                        {
                            let _e937 = v_normal_1;
                            n_geom = normalize(_e937);
                        }
                    } else {
                        {
                            let _e939 = dp1_quad;
                            let _e940 = dp2_quad;
                            fn_ = cross(_e939, _e940);
                            let _e943 = fn_;
                            let _e944 = fn_;
                            if (dot(_e943, _e944) > 0.0000000001f) {
                                let _e948 = fn_;
                                local_17 = vec3<f32>(normalize(_e948));
                            } else {
                                let _e951 = up_10;
                                local_17 = _e951;
                            }
                            let _e953 = local_17;
                            n_geom = _e953;
                        }
                    }
                    let _e954 = blend_2;
                    let _e956 = flags;
                    let _e961 = flags;
                    let _e966 = n_geom;
                    let _e967 = view;
                    if ((((_e954 == kCoverage) || ((_e956 & kFlagAnimFlag) != 0u)) && ((_e961 & kFlagBillboard) == 0u)) && (dot(_e966, _e967) < 0f)) {
                        {
                            let _e972 = n_geom;
                            n_geom = -(_e972);
                        }
                    }
                    let _e974 = frame;
                    if (_e974.sun_color.w >= 0f) {
                        let _e979 = frame;
                        local_18 = _e979.sun_color.xyz;
                    } else {
                        local_18 = kSunColour;
                    }
                    let _e983 = local_18;
                    sun_col = _e983;
                    let _e985 = frame;
                    if (_e985.sun_color.w >= 0f) {
                        let _e990 = frame;
                        local_19 = _e990.sky_color.xyz;
                    } else {
                        local_19 = kSkyColour;
                    }
                    let _e994 = local_19;
                    sky_col = _e994;
                    let _e996 = frame;
                    if (_e996.sun_color.w >= 0f) {
                        let _e1001 = frame;
                        local_20 = _e1001.ground_color.xyz;
                    } else {
                        local_20 = kGroundColour;
                    }
                    let _e1005 = local_20;
                    gnd_col = _e1005;
                    let _e1007 = frame;
                    if (_e1007.sun_color.w >= 0f) {
                        let _e1012 = frame;
                        local_21 = clamp(_e1012.sun_color.w, 0f, 1f);
                    } else {
                        let _e1018 = frame;
                        local_21 = clamp(_e1018.shadow.z, 0f, 1f);
                    }
                    let _e1025 = local_21;
                    shadow_scale = _e1025;
                    let _e1029 = flags;
                    if ((kWorldPassMode == 3i) && ((_e1029 & kFlagWater) != 0u)) {
                        {
                            let _e1034 = frame;
                            t_sec = _e1034.env_basis_x.w;
                            let _e1038 = frame;
                            wind = clamp(max(_e1038.env_basis_y.w, 0.85f), 0.65f, 2.2f);
                            let _e1047 = v_uv1_1;
                            wp = _e1047;
                            let _e1049 = frame;
                            t_x = normalize(_e1049.env_basis_x.xyz);
                            let _e1054 = frame;
                            t_z = normalize(_e1054.env_basis_z.xyz);
                            let _e1061 = eye_dist;
                            dist_atten = (1f / (1f + (_e1061 * 0.01f)));
                            let _e1069 = eye_dist;
                            micro_atten = (1f / (1f + (_e1069 * 0.048f)));
                            let _e1076 = wp;
                            let _e1080 = wp;
                            meander = (0.24f * sin(((_e1076.x * 0.014f) + (_e1080.y * 0.011f))));
                            let _e1089 = meander;
                            f_ang = (0.6f + _e1089);
                            let _e1092 = f_ang;
                            let _e1094 = f_ang;
                            flow_a = vec2<f32>(cos(_e1092), sin(_e1094));
                            let _e1098 = flow_a;
                            let _e1101 = flow_a;
                            flow_b = vec2<f32>(-(_e1098.y), _e1101.x);
                            let _e1110 = flags;
                            if ((_e1110 & kFlagNormalMap) != 0u) {
                                {
                                    let _e1114 = wp;
                                    let _e1117 = flow_a;
                                    let _e1118 = t_sec;
                                    let _e1121 = wind;
                                    wuv_a = ((_e1114 * 0.145f) + (_e1117 * ((_e1118 * 0.044f) * _e1121)));
                                    let _e1134 = wp;
                                    wp_rot = (mat2x2<f32>(vec2<f32>(0.8f, -0.6f), vec2<f32>(0.6f, 0.8f)) * _e1134);
                                    let _e1137 = wp_rot;
                                    let _e1140 = flow_a;
                                    let _e1143 = flow_b;
                                    let _e1147 = t_sec;
                                    let _e1150 = wind;
                                    wuv_b = ((_e1137 * 0.225f) + (((_e1140 * 0.42f) + (_e1143 * 0.78f)) * ((_e1147 * 0.036f) * _e1150)));
                                    let _e1155 = wuv_a;
                                    let _e1156 = textureSample(normal_map_tex, normal_map_smp, _e1155);
                                    nm_a = ((_e1156.xy * 2f) - vec2(1f));
                                    let _e1164 = flags;
                                    if ((_e1164 & kFlagWaterNormalB) != 0u) {
                                        let _e1168 = wuv_b;
                                        let _e1169 = textureSample(layer_b_tex, layer_b_smp, _e1168);
                                        local_22 = ((_e1169.xy * 2f) - vec2(1f));
                                    } else {
                                        let _e1176 = wuv_b;
                                        let _e1177 = textureSample(normal_map_tex, normal_map_smp, _e1176);
                                        local_22 = ((_e1177.xy * 2f) - vec2(1f));
                                    }
                                    let _e1185 = local_22;
                                    nm_b = _e1185;
                                    let _e1187 = grad;
                                    let _e1188 = nm_a;
                                    let _e1191 = nm_b;
                                    let _e1195 = dist_atten;
                                    grad = (_e1187 + (((_e1188 * 0.36f) + (_e1191 * 0.28f)) * _e1195));
                                    let _e1198 = crest;
                                    let _e1199 = nm_a;
                                    let _e1204 = nm_b;
                                    crest = (_e1198 + (clamp((dot(_e1199, vec2<f32>(0.62f, 0.78f)) + dot(_e1204, vec2<f32>(-0.52f, 0.74f))), -1f, 1f) * 0.72f));
                                }
                            } else {
                                {
                                    let _e1218 = flow_a;
                                    let _e1221 = flow_b;
                                    k0_ = ((_e1218 * 0.82f) + (_e1221 * 0.28f));
                                    let _e1226 = flow_b;
                                    let _e1229 = flow_a;
                                    k1_ = ((_e1226 * 1.18f) - (_e1229 * 0.44f));
                                    let _e1234 = wp;
                                    let _e1235 = k0_;
                                    let _e1237 = t_sec;
                                    let _e1240 = wind;
                                    s0_ = (dot(_e1234, _e1235) - ((_e1237 * 1.35f) * _e1240));
                                    let _e1244 = wp;
                                    let _e1245 = k1_;
                                    let _e1247 = t_sec;
                                    let _e1250 = wind;
                                    s1_ = (dot(_e1244, _e1245) - ((_e1247 * 1.78f) * _e1250));
                                    let _e1254 = grad;
                                    let _e1255 = k0_;
                                    let _e1256 = s0_;
                                    let _e1261 = k1_;
                                    let _e1262 = s1_;
                                    let _e1269 = dist_atten;
                                    grad = (_e1254 + (vec2<f32>((((_e1255 * cos(_e1256)) * 0.11f) + ((_e1261 * cos(_e1262)) * 0.088f))) * _e1269));
                                    let _e1272 = crest;
                                    let _e1273 = s0_;
                                    let _e1277 = s1_;
                                    crest = (_e1272 + f32(((sin(_e1273) * 0.45f) + (sin(_e1277) * 0.32f))));
                                }
                            }
                            let _e1284 = flow_a;
                            let _e1287 = flow_b;
                            m1_k = ((_e1284 * 4.8f) + (_e1287 * 2.1f));
                            let _e1292 = flow_b;
                            let _e1295 = flow_a;
                            m2_k = ((_e1292 * 11.5f) - (_e1295 * 6.4f));
                            let _e1300 = wp;
                            let _e1301 = m1_k;
                            let _e1303 = t_sec;
                            let _e1305 = wind;
                            p1_ = (dot(_e1300, _e1301) - (_e1303 * (2.65f * _e1305)));
                            let _e1310 = wp;
                            let _e1311 = m2_k;
                            let _e1313 = t_sec;
                            let _e1315 = wind;
                            p2_ = (dot(_e1310, _e1311) + (_e1313 * (3.85f * _e1315)));
                            let _e1320 = grad;
                            let _e1321 = m1_k;
                            let _e1322 = p1_;
                            let _e1327 = m2_k;
                            let _e1328 = p2_;
                            let _e1335 = micro_atten;
                            grad = (_e1320 + (vec2<f32>(((_e1321 * (cos(_e1322) * 0.013f)) + (_e1327 * (cos(_e1328) * 0.0068f)))) * _e1335));
                            let _e1338 = crest;
                            let _e1339 = p1_;
                            let _e1343 = p2_;
                            crest = (_e1338 + f32(((sin(_e1339) * 0.28f) + (sin(_e1343) * 0.18f))));
                            let _e1350 = n_geom;
                            let _e1351 = t_x;
                            let _e1352 = grad;
                            let _e1355 = t_z;
                            let _e1356 = grad;
                            nw = normalize((_e1350 + ((_e1351 * _e1352.x) + (_e1355 * _e1356.y))));
                            let _e1363 = n_geom;
                            let _e1364 = nw;
                            nw_fres = normalize(mix(_e1363, _e1364, vec3(0.72f)));
                            let _e1370 = nw_fres;
                            let _e1371 = view;
                            nv = clamp(dot(_e1370, _e1371), 0.001f, 1f);
                            let _e1380 = nv;
                            fresnel = (0.02f + (0.98f * pow((1f - _e1380), 5f)));
                            let _e1387 = n_geom;
                            let _e1388 = nw;
                            nw_refl = normalize(mix(_e1387, _e1388, vec3(0.88f)));
                            let _e1394 = view;
                            let _e1396 = nw_refl;
                            r_dir = reflect(-(_e1394), _e1396);
                            let _e1399 = r_dir;
                            let _e1400 = up_10;
                            r_up = dot(_e1399, _e1400);
                            let _e1403 = r_up;
                            if (_e1403 < 0.06f) {
                                {
                                    let _e1406 = r_dir;
                                    let _e1407 = up_10;
                                    let _e1409 = r_up;
                                    r_dir = normalize((_e1406 + (_e1407 * (0.06f - _e1409))));
                                }
                            }
                            let _e1418 = eye_dist;
                            refl_mip = mix(0.15f, 1.1f, smoothstep(14f, 220f, _e1418));
                            let _e1423 = frame;
                            if (_e1423.shadow_far_bias.z > 0.5f) {
                                {
                                    let _e1428 = r_dir;
                                    let _e1429 = render_to_game_dir(_e1428);
                                    let _e1430 = refl_mip;
                                    let _e1431 = textureSampleLevel(environment_tex, environment_smp, _e1429, _e1430);
                                    env_c = _e1431.xyz;
                                    let _e1434 = r_dir;
                                    let _e1435 = up_10;
                                    let _e1436 = sun_8;
                                    let _e1437 = sky_colour(_e1434, _e1435, _e1436);
                                    sky_r = _e1437;
                                    let _e1441 = r_dir;
                                    let _e1442 = up_10;
                                    hor_lift = smoothstep(0.05f, 0.22f, dot(_e1441, _e1442));
                                    let _e1446 = sky_r;
                                    let _e1449 = env_c;
                                    let _e1453 = env_c;
                                    let _e1454 = hor_lift;
                                    refl = mix(mix((_e1446 * 0.72f), _e1449, vec3(0.68f)), _e1453, vec3(_e1454));
                                }
                            } else {
                                {
                                    let _e1457 = r_dir;
                                    let _e1458 = up_10;
                                    let _e1459 = sun_8;
                                    let _e1460 = sky_colour(_e1457, _e1458, _e1459);
                                    refl = _e1460;
                                }
                            }
                            let _e1461 = v_colour_1;
                            shore_a = clamp(_e1461.w, 0f, 1f);
                            let _e1471 = shore_a;
                            let _e1474 = nv;
                            depth_m = (mix(0.22f, 6.2f, smoothstep(0.02f, 0.85f, _e1471)) / max(_e1474, 0.24f));
                            let _e1484 = depth_m;
                            let _e1486 = extinction;
                            transmittance = exp((-(_e1484) * _e1486));
                            let _e1490 = up_10;
                            let _e1491 = sun_8;
                            sun_elev_1 = dot(_e1490, _e1491);
                            let _e1497 = sun_elev_1;
                            sun_above = smoothstep(-0.04f, 0.14f, _e1497);
                            let _e1500 = sun_col;
                            let _e1501 = sun_elev_1;
                            let _e1504 = sun_above;
                            let _e1509 = sky_col;
                            water_illum = max(((_e1500 * ((max(_e1501, 0f) * _e1504) * 0.85f)) + (_e1509 * 1.45f)), vec3(0.0015f));
                            let _e1521 = water_illum;
                            let _e1523 = gnd_col;
                            shallow_tint = ((vec3<f32>(0.065f, 0.215f, 0.195f) * _e1521) + (_e1523 * 0.1f));
                            let _e1532 = water_illum;
                            let _e1534 = sky_col;
                            deep_tint = ((vec3<f32>(0.015f, 0.088f, 0.135f) * _e1532) + (_e1534 * 0.12f));
                            let _e1539 = deep_tint;
                            let _e1540 = shallow_tint;
                            let _e1541 = transmittance;
                            body_col = mix(_e1539, _e1540, _e1541);
                            let _e1544 = view;
                            let _e1545 = sun_8;
                            let _e1547 = nw;
                            sss_ang = pow(clamp(dot(_e1544, (-(_e1545) + (_e1547 * 0.35f))), 0f, 1f), 3.2f);
                            let _e1558 = crest;
                            crest_mask = clamp(((_e1558 * 0.5f) + 0.5f), 0f, 1f);
                            let _e1567 = body_col;
                            let _e1572 = sun_col;
                            let _e1574 = sss_ang;
                            let _e1575 = crest_mask;
                            let _e1579 = sun_above;
                            body_col = (_e1567 + ((vec3<f32>(0.024f, 0.115f, 0.112f) * _e1572) * (((_e1574 * _e1575) * 0.42f) * _e1579)));
                            let _e1583 = view;
                            let _e1584 = sun_8;
                            h_w = normalize((_e1583 + _e1584));
                            let _e1588 = nw;
                            let _e1589 = h_w;
                            nh_2 = max(dot(_e1588, _e1589), 0f);
                            let _e1594 = nw;
                            let _e1595 = sun_8;
                            nl_w = max(dot(_e1594, _e1595), 0f);
                            let _e1604 = nh_2;
                            let _e1605 = nh_2;
                            let _e1607 = a1_1;
                            d_g1_ = (((_e1604 * _e1605) * (_e1607 - 1f)) + 1f);
                            let _e1614 = a1_1;
                            let _e1616 = d_g1_;
                            let _e1618 = d_g1_;
                            ggx_glint = f32(((_e1614 / max(((3.1415927f * _e1616) * _e1618), 0.00001f)) * 0.135f));
                            let _e1631 = nh_2;
                            let _e1632 = nh_2;
                            let _e1634 = a2_1;
                            d_g2_ = (((_e1631 * _e1632) * (_e1634 - 1f)) + 1f);
                            let _e1641 = a2_1;
                            let _e1643 = d_g2_;
                            let _e1645 = d_g2_;
                            ggx_sheen = f32(((_e1641 / max(((3.1415927f * _e1643) * _e1645), 0.00001f)) * 0.055f));
                            let _e1654 = shadow_scale;
                            if (_e1654 > 0.001f) {
                                let _e1658 = v_position_1;
                                let _e1659 = n_geom;
                                let _e1660 = sun_shadow_pcf(_e1658, _e1659);
                                let _e1661 = shadow_scale;
                                local_23 = mix(1f, _e1660, _e1661);
                            } else {
                                local_23 = 1f;
                            }
                            let _e1665 = local_23;
                            shade_w = _e1665;
                            let _e1667 = sun_col;
                            let _e1668 = ggx_glint;
                            let _e1669 = ggx_sheen;
                            let _e1672 = nl_w;
                            let _e1674 = shade_w;
                            let _e1676 = sun_above;
                            spec_col = ((((_e1667 * (_e1668 + _e1669)) * _e1672) * _e1674) * _e1676);
                            let _e1679 = body_col;
                            let _e1680 = refl;
                            let _e1681 = fresnel;
                            let _e1691 = spec_col;
                            w_col = (mix(_e1679, _e1680, vec3(clamp(((_e1681 * 0.78f) + 0.06f), 0.06f, 0.84f))) + _e1691);
                            let _e1697 = shore_a;
                            let _e1702 = shore_a;
                            shore_zone = ((1f - smoothstep(0.05f, 0.58f, _e1697)) * smoothstep(0f, 0.04f, _e1702));
                            let _e1709 = n_geom;
                            let _e1710 = up_10;
                            rapids_slope = (1f - smoothstep(0.945f, 0.992f, abs(dot(_e1709, _e1710))));
                            let _e1716 = shore_zone;
                            let _e1717 = rapids_slope;
                            foam_drive = max(_e1716, (_e1717 * 0.95f));
                            let _e1724 = foam_drive;
                            if (_e1724 > 0.005f) {
                                {
                                    let _e1727 = wp;
                                    let _e1730 = flow_a;
                                    let _e1731 = t_sec;
                                    flow_uv = ((_e1727 * 0.45f) + (_e1730 * (_e1731 * 1.15f)));
                                    let _e1739 = t_sec;
                                    let _e1742 = shore_a;
                                    let _e1746 = wp;
                                    let _e1747 = flow_a;
                                    lap = f32((0.5f + (0.5f * sin((((_e1739 * 2.4f) - (_e1742 * 14f)) + (dot(_e1746, _e1747) * 0.85f))))));
                                    let _e1757 = flow_uv;
                                    let _e1760 = sky_noise((_e1757 * 4.5f));
                                    foam_a = _e1760;
                                    let _e1762 = wp;
                                    let _e1765 = flow_a;
                                    let _e1766 = t_sec;
                                    let _e1775 = sky_noise((((_e1762 * 1.65f) + (_e1765 * (_e1766 * 1.85f))) + vec2<f32>(3.1f, 7.4f)));
                                    foam_b = _e1775;
                                    let _e1777 = foam_a;
                                    let _e1780 = foam_b;
                                    foam_tex = ((_e1777 * 0.58f) + (_e1780 * 0.42f));
                                    let _e1787 = foam_tex;
                                    let _e1790 = lap;
                                    let _e1794 = foam_drive;
                                    let _e1798 = crest;
                                    let _e1803 = foam_drive;
                                    foam_band = (smoothstep(0.4f, 0.74f, ((((_e1787 * 0.66f) + (_e1790 * 0.22f)) + (_e1794 * 0.36f)) + (_e1798 * 0.12f))) * _e1803);
                                    let _e1805 = sky_col;
                                    let _e1808 = sun_col;
                                    let _e1810 = shade_w;
                                    let _e1812 = sun_above;
                                    foam_col = (((_e1805 * 0.9f) + (_e1808 * ((0.48f * _e1810) * _e1812))) * 1.15f);
                                    let _e1819 = w_col;
                                    let _e1820 = foam_col;
                                    let _e1821 = foam_band;
                                    w_col = mix(_e1819, _e1820, vec3(clamp((_e1821 * 0.72f), 0f, 0.82f)));
                                }
                            }
                            let _e1829 = w_col;
                            let _e1830 = draw;
                            w_col = (_e1829 * _e1830.up.w);
                            let _e1834 = w_col;
                            let _e1835 = v_position_1;
                            let _e1836 = up_10;
                            let _e1837 = sun_8;
                            let _e1838 = apply_haze(_e1834, _e1835, _e1836, _e1837);
                            w_col = _e1838;
                            let _e1839 = w_col;
                            let _e1840 = out_rgb(_e1839);
                            w_enc = _e1840;
                            let _e1843 = transmittance;
                            depth_opac = (1f - _e1843.x);
                            let _e1847 = shore_a;
                            if (_e1847 < 0.985f) {
                                let _e1852 = shore_a;
                                local_24 = smoothstep(0f, 0.18f, _e1852);
                            } else {
                                local_24 = 1f;
                            }
                            let _e1856 = local_24;
                            edge_feather = _e1856;
                            let _e1858 = shore_a;
                            let _e1862 = fresnel;
                            let _e1865 = depth_opac;
                            let _e1869 = foam_band;
                            let _e1877 = edge_feather;
                            wa = clamp((mix((_e1858 * 0.72f), 0.94f, clamp((((_e1862 * 0.55f) + (_e1865 * 0.65f)) + (_e1869 * 0.45f)), 0f, 1f)) * _e1877), 0f, 0.96f);
                            let _e1883 = blend_2;
                            let _e1885 = wa;
                            if ((_e1883 == kAlpha) && (_e1885 < 0.02f)) {
                                discard;
                            }
                            let _e1889 = blend_2;
                            if (_e1889 == kAlpha) {
                                let _e1891 = w_enc;
                                let _e1892 = wa;
                                let _e1893 = (_e1891 * _e1892);
                                let _e1894 = wa;
                                local_25 = vec4<f32>(_e1893.x, _e1893.y, _e1893.z, _e1894);
                            } else {
                                let _e1899 = w_enc;
                                local_25 = vec4<f32>(_e1899.x, _e1899.y, _e1899.z, 1f);
                            }
                            let _e1906 = local_25;
                            out_color = _e1906;
                            return;
                        }
                    } else {
                        {
                            let _e1922 = v_uv0_1;
                            let _e1923 = draw;
                            uv_b_saved = (_e1922 * _e1923.tint.zw);
                            let _e1939 = flags;
                            if ((_e1939 & kFlagTextured) != 0u) {
                                {
                                    let _e1950 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e1950.shadow_bias.z > 0.5f));
                                    let _e1957 = hex_global;
                                    let _e1958 = flags;
                                    let _e1966 = flags;
                                    let _e1974 = n_geom;
                                    let _e1975 = up_10;
                                    hex_eligible = (((_e1957 && ((_e1958 & 12u) != 0u)) && ((_e1966 & 1048608u) == 0u)) && (abs(dot(_e1974, _e1975)) > 0.78f));
                                    let _e1982 = hex_eligible;
                                    let _e1983 = eye_dist;
                                    use_hex = (_e1982 && (_e1983 < 220f));
                                    let _e1987 = v_uv0_1;
                                    let _e1988 = draw;
                                    uv_a = (_e1987 * _e1988.tint.xy);
                                    let _e1993 = hex_global;
                                    if _e1993 {
                                        {
                                            let _e1994 = uv0_dx_quad;
                                            let _e1995 = draw;
                                            uv_a_dx = (_e1994 * _e1995.tint.xy);
                                            let _e2000 = uv0_dy_quad;
                                            let _e2001 = draw;
                                            uv_a_dy = (_e2000 * _e2001.tint.xy);
                                            let _e2006 = use_hex;
                                            if _e2006 {
                                                {
                                                    loop {
                                                        {
                                                            let _e2008 = uv_a;
                                                            let _e2011 = hex_tile_setup(_e2008, (&_bw));
                                                            hex_a = _e2011;
                                                            let _e2012 = hex_a;
                                                            let _e2014 = hex_a;
                                                            let _e2016 = uv_a_dx;
                                                            let _e2017 = hex_rot_v(_e2014.cs1_, _e2016);
                                                            let _e2018 = hex_a;
                                                            let _e2020 = uv_a_dy;
                                                            let _e2021 = hex_rot_v(_e2018.cs1_, _e2020);
                                                            let _e2022 = textureSampleGrad(albedo_tex, albedo_smp, _e2012.uv1_, _e2017, _e2021);
                                                            _c1_ = _e2022;
                                                            let _e2024 = hex_a;
                                                            let _e2026 = hex_a;
                                                            let _e2028 = uv_a_dx;
                                                            let _e2029 = hex_rot_v(_e2026.cs2_, _e2028);
                                                            let _e2030 = hex_a;
                                                            let _e2032 = uv_a_dy;
                                                            let _e2033 = hex_rot_v(_e2030.cs2_, _e2032);
                                                            let _e2034 = textureSampleGrad(albedo_tex, albedo_smp, _e2024.uv2_, _e2029, _e2033);
                                                            _c2_ = _e2034;
                                                            let _e2036 = hex_a;
                                                            let _e2038 = hex_a;
                                                            let _e2040 = uv_a_dx;
                                                            let _e2041 = hex_rot_v(_e2038.cs3_, _e2040);
                                                            let _e2042 = hex_a;
                                                            let _e2044 = uv_a_dy;
                                                            let _e2045 = hex_rot_v(_e2042.cs3_, _e2044);
                                                            let _e2046 = textureSampleGrad(albedo_tex, albedo_smp, _e2036.uv3_, _e2041, _e2045);
                                                            _c3_ = _e2046;
                                                            let _e2048 = _c1_;
                                                            let _e2049 = _c2_;
                                                            let _e2050 = _c3_;
                                                            let _e2051 = _bw;
                                                            let _e2052 = hex_tile_weights(_e2048, _e2049, _e2050, _e2051);
                                                            hex_w_a = _e2052;
                                                            let _e2053 = _c1_;
                                                            let _e2054 = hex_w_a;
                                                            let _e2057 = _c2_;
                                                            let _e2058 = hex_w_a;
                                                            let _e2062 = _c3_;
                                                            let _e2063 = hex_w_a;
                                                            t = (((_e2053 * _e2054.x) + (_e2057 * _e2058.y)) + (_e2062 * _e2063.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2069 = uv_a;
                                                    let _e2070 = uv_a_dx;
                                                    let _e2071 = uv_a_dy;
                                                    let _e2072 = textureSampleGrad(albedo_tex, albedo_smp, _e2069, _e2070, _e2071);
                                                    t = _e2072;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e2073 = uv_a;
                                            let _e2074 = textureSample(albedo_tex, albedo_smp, _e2073);
                                            t = _e2074;
                                        }
                                    }
                                    let _e2077 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e2077 & 12u) != 0u)) {
                                        {
                                            let _e2085 = v_uv0_1;
                                            let _e2086 = draw;
                                            uv_b = (_e2085 * _e2086.tint.zw);
                                            let _e2091 = uv_b;
                                            uv_b_saved = _e2091;
                                            let _e2093 = hex_global;
                                            if _e2093 {
                                                {
                                                    let _e2094 = uv0_dx_quad;
                                                    let _e2095 = draw;
                                                    uv_b_dx = (_e2094 * _e2095.tint.zw);
                                                    let _e2100 = uv0_dy_quad;
                                                    let _e2101 = draw;
                                                    uv_b_dy = (_e2100 * _e2101.tint.zw);
                                                    let _e2106 = use_hex;
                                                    if _e2106 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2108 = uv_b;
                                                                    let _e2111 = hex_tile_setup(_e2108, (&_bw_1));
                                                                    hex_b = _e2111;
                                                                    let _e2112 = hex_b;
                                                                    let _e2114 = hex_b;
                                                                    let _e2116 = uv_b_dx;
                                                                    let _e2117 = hex_rot_v(_e2114.cs1_, _e2116);
                                                                    let _e2118 = hex_b;
                                                                    let _e2120 = uv_b_dy;
                                                                    let _e2121 = hex_rot_v(_e2118.cs1_, _e2120);
                                                                    let _e2122 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2112.uv1_, _e2117, _e2121);
                                                                    _c1_1 = _e2122;
                                                                    let _e2124 = hex_b;
                                                                    let _e2126 = hex_b;
                                                                    let _e2128 = uv_b_dx;
                                                                    let _e2129 = hex_rot_v(_e2126.cs2_, _e2128);
                                                                    let _e2130 = hex_b;
                                                                    let _e2132 = uv_b_dy;
                                                                    let _e2133 = hex_rot_v(_e2130.cs2_, _e2132);
                                                                    let _e2134 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2124.uv2_, _e2129, _e2133);
                                                                    _c2_1 = _e2134;
                                                                    let _e2136 = hex_b;
                                                                    let _e2138 = hex_b;
                                                                    let _e2140 = uv_b_dx;
                                                                    let _e2141 = hex_rot_v(_e2138.cs3_, _e2140);
                                                                    let _e2142 = hex_b;
                                                                    let _e2144 = uv_b_dy;
                                                                    let _e2145 = hex_rot_v(_e2142.cs3_, _e2144);
                                                                    let _e2146 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2136.uv3_, _e2141, _e2145);
                                                                    _c3_1 = _e2146;
                                                                    let _e2148 = _c1_1;
                                                                    let _e2149 = _c2_1;
                                                                    let _e2150 = _c3_1;
                                                                    let _e2151 = _bw_1;
                                                                    let _e2152 = hex_tile_weights(_e2148, _e2149, _e2150, _e2151);
                                                                    hex_w_b = _e2152;
                                                                    let _e2153 = _c1_1;
                                                                    let _e2154 = hex_w_b;
                                                                    let _e2157 = _c2_1;
                                                                    let _e2158 = hex_w_b;
                                                                    let _e2162 = _c3_1;
                                                                    let _e2163 = hex_w_b;
                                                                    b = (((_e2153 * _e2154.x) + (_e2157 * _e2158.y)) + (_e2162 * _e2163.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2169 = uv_b;
                                                            let _e2170 = uv_b_dx;
                                                            let _e2171 = uv_b_dy;
                                                            let _e2172 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2169, _e2170, _e2171);
                                                            b = _e2172;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2173 = uv_b;
                                                    let _e2174 = textureSample(layer_b_tex, layer_b_smp, _e2173);
                                                    b = _e2174;
                                                }
                                            }
                                            let _e2175 = flags;
                                            if ((_e2175 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2179 = v_uv1_1;
                                                    let _e2180 = textureSample(splat_map_tex, splat_map_smp, _e2179);
                                                    sp = _e2180;
                                                    let _e2182 = sp;
                                                    layer_b_w = clamp(_e2182.x, 0f, 1f);
                                                    let _e2187 = t;
                                                    let _e2188 = b;
                                                    let _e2189 = layer_b_w;
                                                    t = mix(_e2187, _e2188, vec4(_e2189));
                                                    let _e2192 = flags;
                                                    if ((_e2192 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2196 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2196.params.w));
                                                            let _e2202 = tc;
                                                            if (abs(_e2202.x) < 0.0001f) {
                                                                let _e2208 = draw;
                                                                tc.x = _e2208.tint.z;
                                                            }
                                                            let _e2211 = tc;
                                                            if (abs(_e2211.y) < 0.0001f) {
                                                                let _e2217 = draw;
                                                                tc.y = _e2217.tint.w;
                                                            }
                                                            let _e2220 = v_uv0_1;
                                                            let _e2221 = tc;
                                                            uv_c = (_e2220 * _e2221);
                                                            let _e2225 = hex_global;
                                                            if _e2225 {
                                                                {
                                                                    let _e2226 = uv0_dx_quad;
                                                                    let _e2227 = tc;
                                                                    uv_c_dx = (_e2226 * _e2227);
                                                                    let _e2230 = uv0_dy_quad;
                                                                    let _e2231 = tc;
                                                                    uv_c_dy = (_e2230 * _e2231);
                                                                    let _e2234 = use_hex;
                                                                    if _e2234 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2238 = uv_c;
                                                                                            let _e2241 = hex_tile_setup(_e2238, (&_bw_2));
                                                                                            _hs = _e2241;
                                                                                            let _e2242 = _hs;
                                                                                            let _e2244 = _hs;
                                                                                            let _e2246 = uv_c_dx;
                                                                                            let _e2247 = hex_rot_v(_e2244.cs1_, _e2246);
                                                                                            let _e2248 = _hs;
                                                                                            let _e2250 = uv_c_dy;
                                                                                            let _e2251 = hex_rot_v(_e2248.cs1_, _e2250);
                                                                                            let _e2252 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2242.uv1_, _e2247, _e2251);
                                                                                            _c1_2 = _e2252;
                                                                                            let _e2254 = _hs;
                                                                                            let _e2256 = _hs;
                                                                                            let _e2258 = uv_c_dx;
                                                                                            let _e2259 = hex_rot_v(_e2256.cs2_, _e2258);
                                                                                            let _e2260 = _hs;
                                                                                            let _e2262 = uv_c_dy;
                                                                                            let _e2263 = hex_rot_v(_e2260.cs2_, _e2262);
                                                                                            let _e2264 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2254.uv2_, _e2259, _e2263);
                                                                                            _c2_2 = _e2264;
                                                                                            let _e2266 = _hs;
                                                                                            let _e2268 = _hs;
                                                                                            let _e2270 = uv_c_dx;
                                                                                            let _e2271 = hex_rot_v(_e2268.cs3_, _e2270);
                                                                                            let _e2272 = _hs;
                                                                                            let _e2274 = uv_c_dy;
                                                                                            let _e2275 = hex_rot_v(_e2272.cs3_, _e2274);
                                                                                            let _e2276 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2266.uv3_, _e2271, _e2275);
                                                                                            _c3_2 = _e2276;
                                                                                            let _e2278 = _c1_2;
                                                                                            let _e2279 = _c2_2;
                                                                                            let _e2280 = _c3_2;
                                                                                            let _e2281 = _bw_2;
                                                                                            let _e2282 = hex_tile_weights(_e2278, _e2279, _e2280, _e2281);
                                                                                            _hw = _e2282;
                                                                                            let _e2283 = _c1_2;
                                                                                            let _e2284 = _hw;
                                                                                            let _e2287 = _c2_2;
                                                                                            let _e2288 = _hw;
                                                                                            let _e2292 = _c3_2;
                                                                                            let _e2293 = _hw;
                                                                                            c_10 = (((_e2283 * _e2284.x) + (_e2287 * _e2288.y)) + (_e2292 * _e2293.z));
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
                                                                            let _e2301 = uv_c;
                                                                            let _e2302 = uv_c_dx;
                                                                            let _e2303 = uv_c_dy;
                                                                            let _e2304 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2301, _e2302, _e2303);
                                                                            c_10 = _e2304;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2305 = uv_c;
                                                                    let _e2306 = textureSample(layer_c_tex, layer_c_smp, _e2305);
                                                                    c_10 = _e2306;
                                                                }
                                                            }
                                                            let _e2307 = sp;
                                                            let _e2311 = c_10;
                                                            wc = clamp((_e2307.y * mix(0.45f, 1f, _e2311.w)), 0f, 1f);
                                                            let _e2319 = wc;
                                                            layer_c_w = _e2319;
                                                            let _e2320 = t;
                                                            let _e2321 = c_10;
                                                            let _e2322 = wc;
                                                            t = mix(_e2320, _e2321, vec4(_e2322));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2329 = eye_dist;
                                                    let _e2334 = flags;
                                                    let _e2339 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2329 < 50f))) && ((_e2334 & kFlagRoad) != 0u)) && ((_e2339 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2344 = v_uv0_1;
                                                            let _e2347 = textureSample(splat_map_tex, splat_map_smp, (_e2344 * 0.5f));
                                                            road_noise_luma = dot(_e2347.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2354 = road_noise_luma;
                                                            noise_edge = ((_e2354 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2359 = v_colour_1;
                                                    raw_b = clamp(_e2359.x, 0f, 1f);
                                                    let _e2367 = raw_b;
                                                    let _e2372 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2367) * (1f - smoothstep(0.88f, 1f, _e2372)));
                                                    let _e2377 = raw_b;
                                                    let _e2378 = noise_edge;
                                                    let _e2379 = edge_mask_b;
                                                    layer_b_w = clamp((_e2377 + (_e2378 * _e2379)), 0f, 1f);
                                                    let _e2385 = t;
                                                    let _e2386 = b;
                                                    let _e2387 = layer_b_w;
                                                    t = mix(_e2385, _e2386, vec4(_e2387));
                                                    let _e2390 = flags;
                                                    let _e2394 = flags;
                                                    if (((_e2390 & kFlagRoad) != 0u) && ((_e2394 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2399 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2399.params.w));
                                                            let _e2405 = tc_1;
                                                            if (abs(_e2405.x) < 0.0001f) {
                                                                let _e2411 = draw;
                                                                tc_1.x = _e2411.tint.z;
                                                            }
                                                            let _e2414 = tc_1;
                                                            if (abs(_e2414.y) < 0.0001f) {
                                                                let _e2420 = draw;
                                                                tc_1.y = _e2420.tint.w;
                                                            }
                                                            let _e2423 = v_uv0_1;
                                                            let _e2424 = tc_1;
                                                            let _e2426 = textureSample(layer_c_tex, layer_c_smp, (_e2423 * _e2424));
                                                            c_11 = _e2426;
                                                            let _e2428 = v_colour_1;
                                                            raw_c = clamp(_e2428.y, 0f, 1f);
                                                            let _e2436 = raw_c;
                                                            let _e2441 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2436) * (1f - smoothstep(0.88f, 1f, _e2441)));
                                                            let _e2446 = raw_c;
                                                            let _e2447 = noise_edge;
                                                            let _e2448 = edge_mask_c;
                                                            layer_c_w = clamp((_e2446 + (_e2447 * _e2448)), 0f, 1f);
                                                            let _e2454 = t;
                                                            let _e2455 = c_11;
                                                            let _e2456 = layer_c_w;
                                                            t = mix(_e2454, _e2455, vec4(_e2456));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2463 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2463 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2468 = flags;
                                            let _e2473 = eye_dist;
                                            if (((_e2468 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2473 < 50f))) {
                                                {
                                                    let _e2478 = road_noise_luma;
                                                    if (_e2478 >= 0f) {
                                                        let _e2481 = road_noise_luma;
                                                        local_26 = _e2481;
                                                    } else {
                                                        let _e2482 = v_uv0_1;
                                                        let _e2485 = textureSample(splat_map_tex, splat_map_smp, (_e2482 * 0.5f));
                                                        local_26 = dot(_e2485.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2493 = local_26;
                                                    rn_spec = _e2493;
                                                    let _e2495 = road_spec_mod;
                                                    let _e2498 = rn_spec;
                                                    road_spec_mod = (_e2495 * mix(0.88f, 1.12f, _e2498));
                                                }
                                            }
                                            let _e2501 = flags;
                                            let _e2506 = eye_dist;
                                            if (((_e2501 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2506 < 85f))) {
                                                {
                                                    let _e2511 = v_uv1_1;
                                                    let _e2512 = textureSample(spec_map_tex, spec_map_smp, _e2511);
                                                    r_mod = _e2512.xyz;
                                                    let _e2515 = t;
                                                    let _e2517 = t;
                                                    let _e2523 = r_mod;
                                                    let _e2530 = (_e2517.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2523), vec3(0.75f), vec3(1.22f)));
                                                    t.x = _e2530.x;
                                                    t.y = _e2530.y;
                                                    t.z = _e2530.z;
                                                    let _e2537 = road_spec_mod;
                                                    let _e2540 = r_mod;
                                                    road_spec_mod = (_e2537 * mix(0.86f, 1.14f, dot(_e2540, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                let _e2546 = flags;
                                if ((_e2546 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2550 = v_colour_1;
                                        let _e2555 = draw;
                                        let _e2558 = (pow(_e2550.xyz, vec3(2.2f)) * _e2555.tint.xyz);
                                        let _e2559 = v_colour_1;
                                        t = vec4<f32>(_e2558.x, _e2558.y, _e2558.z, _e2559.w);
                                    }
                                } else {
                                    {
                                        let _e2565 = draw;
                                        let _e2567 = _e2565.tint.xyz;
                                        t = vec4<f32>(_e2567.x, _e2567.y, _e2567.z, 1f);
                                    }
                                }
                            }
                            let _e2575 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2575 == kAdditive)) {
                                {
                                    let _e2578 = t;
                                    add_col = _e2578;
                                    let _e2580 = flags;
                                    let _e2584 = flags;
                                    let _e2589 = flags;
                                    if ((((_e2580 & kFlagTextured) != 0u) && ((_e2584 & kFlagVertexBlend) != 0u)) && ((_e2589 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2594 = frame;
                                            t_sec_1 = _e2594.env_basis_x.w;
                                            let _e2598 = v_uv0_1;
                                            let _e2599 = draw;
                                            base_uv = (_e2598 * _e2599.tint.xy);
                                            let _e2604 = base_uv;
                                            let _e2606 = t_sec_1;
                                            let _e2612 = textureSample(albedo_tex, albedo_smp, (_e2604 + vec2<f32>(0f, (-(_e2606) * 0.78f))));
                                            f1_ = _e2612;
                                            let _e2614 = base_uv;
                                            let _e2620 = t_sec_1;
                                            let _e2626 = textureSample(albedo_tex, albedo_smp, ((_e2614 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2620) * 1.24f))));
                                            f2_ = _e2626;
                                            let _e2628 = f1_;
                                            let _e2630 = f2_;
                                            let _e2634 = mix(_e2628.xyz, _e2630.xyz, vec3(0.42f));
                                            let _e2635 = f1_;
                                            let _e2637 = f2_;
                                            add_col = vec4<f32>(_e2634.x, _e2634.y, _e2634.z, clamp(max(_e2635.w, (_e2637.w * 0.85f)), 0f, 1f));
                                            let _e2649 = v_uv0_1;
                                            let _e2650 = draw;
                                            let _e2655 = t_sec_1;
                                            let _e2661 = textureSample(layer_b_tex, layer_b_smp, ((_e2649 * _e2650.tint.zw) + vec2<f32>(0f, (-(_e2655) * 0.45f))));
                                            op = _e2661;
                                            let _e2664 = add_col;
                                            let _e2666 = op;
                                            if (_e2666.w < 0.99f) {
                                                let _e2670 = op;
                                                local_27 = _e2670.w;
                                            } else {
                                                let _e2672 = op;
                                                local_27 = dot(_e2672.xyz, vec3(0.3333f));
                                            }
                                            let _e2678 = local_27;
                                            add_col.w = (_e2664.w * clamp(_e2678, 0f, 1f));
                                            let _e2686 = up_10;
                                            let _e2687 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2686, _e2687));
                                            let _e2691 = sky_col;
                                            let _e2694 = sun_col;
                                            let _e2696 = sun_above_a;
                                            foam_lit = ((_e2691 * 0.78f) + (_e2694 * (0.48f * _e2696)));
                                            let _e2701 = add_col;
                                            let _e2703 = add_col;
                                            let _e2705 = foam_lit;
                                            let _e2711 = (_e2703.xyz * clamp(_e2705, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2711.x;
                                            add_col.y = _e2711.y;
                                            add_col.z = _e2711.z;
                                        }
                                    }
                                    let _e2718 = add_col;
                                    let _e2720 = add_col;
                                    let _e2723 = v_colour_1;
                                    let _e2726 = draw;
                                    let _e2730 = v_position_1;
                                    let _e2731 = up_10;
                                    let _e2732 = haze_transmittance(_e2730, _e2731);
                                    add_lin = ((((_e2718.xyz * _e2720.w) * _e2723.w) * _e2726.up.w) * _e2732);
                                    let _e2735 = add_lin;
                                    let _e2736 = out_rgb(_e2735);
                                    out_color = vec4<f32>(_e2736.x, _e2736.y, _e2736.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2747 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2747 == kCoverage)) {
                                        {
                                            let _e2750 = t;
                                            let _e2752 = fwidth(_e2750.w);
                                            a_fw = clamp(max(_e2752, 0.0001f), 0.015f, 0.16f);
                                            let _e2759 = t;
                                            if (_e2759.w >= 0.85f) {
                                                local_28 = 1f;
                                            } else {
                                                let _e2764 = t;
                                                let _e2768 = a_fw;
                                                local_28 = clamp((((_e2764.w - 0.42f) / _e2768) + 0.5f), 0f, 1f);
                                            }
                                            let _e2776 = local_28;
                                            a2c_alpha = _e2776;
                                            let _e2777 = flags;
                                            let _e2781 = t;
                                            let _e2786 = a2c_alpha;
                                            if ((((_e2777 & kFlagAlphaTest) != 0u) && (_e2781.w < 0.42f)) || (_e2786 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e2790 = flags;
                                    if ((_e2790 & kFlagBillboard) != 0u) {
                                        let _e2794 = t;
                                        let _e2796 = t;
                                        let _e2799 = v_colour_1;
                                        let _e2808 = (_e2796.xyz * (1.85f * pow(max(_e2799.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e2808.x;
                                        t.y = _e2808.y;
                                        t.z = _e2808.z;
                                    }
                                    let _e2815 = n_geom;
                                    n_14 = _e2815;
                                    let _e2820 = flags;
                                    let _e2825 = flags;
                                    let _e2830 = draw;
                                    if (((!(kEnvProbe) && ((_e2820 & kFlagNormalMap) != 0u)) && ((_e2825 & kFlagBillboard) == 0u)) && (_e2830.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e2836 = flags;
                                                if ((_e2836 & kFlagRoad) != 0u) {
                                                    local_29 = 55f;
                                                } else {
                                                    local_29 = 45f;
                                                }
                                                let _e2843 = local_29;
                                                local_31 = _e2843;
                                            } else {
                                                let _e2844 = flags;
                                                if ((_e2844 & kFlagRoad) != 0u) {
                                                    local_30 = 95f;
                                                } else {
                                                    local_30 = 75f;
                                                }
                                                let _e2851 = local_30;
                                                local_31 = _e2851;
                                            }
                                            let _e2853 = local_31;
                                            nm_near = _e2853;
                                            if kMobileFast {
                                                let _e2855 = flags;
                                                if ((_e2855 & kFlagRoad) != 0u) {
                                                    local_32 = 95f;
                                                } else {
                                                    local_32 = 80f;
                                                }
                                                let _e2862 = local_32;
                                                local_34 = _e2862;
                                            } else {
                                                let _e2863 = flags;
                                                if ((_e2863 & kFlagRoad) != 0u) {
                                                    local_33 = 165f;
                                                } else {
                                                    local_33 = 130f;
                                                }
                                                let _e2870 = local_33;
                                                local_34 = _e2870;
                                            }
                                            let _e2872 = local_34;
                                            nm_far = _e2872;
                                            let _e2875 = nm_near;
                                            let _e2876 = nm_far;
                                            let _e2877 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e2875, _e2876, _e2877));
                                            let _e2881 = fade_nm;
                                            if (_e2881 > 0.001f) {
                                                {
                                                    let _e2889 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e2889.shadow_bias.z > 0.5f));
                                                    let _e2896 = v_uv0_1;
                                                    let _e2897 = draw;
                                                    nm_uv = (_e2896 * _e2897.tint.xy);
                                                    let _e2902 = uv0_dx_quad;
                                                    let _e2903 = draw;
                                                    nm_dx = (_e2902 * _e2903.tint.xy);
                                                    let _e2908 = uv0_dy_quad;
                                                    let _e2909 = draw;
                                                    nm_dy = (_e2908 * _e2909.tint.xy);
                                                    let _e2915 = hex_global_nm;
                                                    if _e2915 {
                                                        {
                                                            let _e2916 = use_hex;
                                                            if _e2916 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e2917 = hex_a;
                                                                            let _e2919 = hex_a;
                                                                            let _e2921 = hex_a;
                                                                            let _e2923 = nm_dx;
                                                                            let _e2924 = hex_rot_v(_e2921.cs1_, _e2923);
                                                                            let _e2925 = hex_a;
                                                                            let _e2927 = nm_dy;
                                                                            let _e2928 = hex_rot_v(_e2925.cs1_, _e2927);
                                                                            let _e2929 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2919.uv1_, _e2924, _e2928);
                                                                            let _e2936 = hex_rot_t(_e2917.cs1_, ((_e2929.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e2936;
                                                                            let _e2938 = hex_a;
                                                                            let _e2940 = hex_a;
                                                                            let _e2942 = hex_a;
                                                                            let _e2944 = nm_dx;
                                                                            let _e2945 = hex_rot_v(_e2942.cs2_, _e2944);
                                                                            let _e2946 = hex_a;
                                                                            let _e2948 = nm_dy;
                                                                            let _e2949 = hex_rot_v(_e2946.cs2_, _e2948);
                                                                            let _e2950 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2940.uv2_, _e2945, _e2949);
                                                                            let _e2957 = hex_rot_t(_e2938.cs2_, ((_e2950.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e2957;
                                                                            let _e2959 = hex_a;
                                                                            let _e2961 = hex_a;
                                                                            let _e2963 = hex_a;
                                                                            let _e2965 = nm_dx;
                                                                            let _e2966 = hex_rot_v(_e2963.cs3_, _e2965);
                                                                            let _e2967 = hex_a;
                                                                            let _e2969 = nm_dy;
                                                                            let _e2970 = hex_rot_v(_e2967.cs3_, _e2969);
                                                                            let _e2971 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2961.uv3_, _e2966, _e2970);
                                                                            let _e2978 = hex_rot_t(_e2959.cs3_, ((_e2971.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e2978;
                                                                            let _e2980 = _n1_;
                                                                            let _e2981 = hex_w_a;
                                                                            let _e2984 = _n2_;
                                                                            let _e2985 = hex_w_a;
                                                                            let _e2989 = _n3_;
                                                                            let _e2990 = hex_w_a;
                                                                            nm_dxy = (((_e2980 * _e2981.x) + (_e2984 * _e2985.y)) + (_e2989 * _e2990.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2996 = nm_uv;
                                                                    let _e2997 = nm_dx;
                                                                    let _e2998 = nm_dy;
                                                                    let _e2999 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2996, _e2997, _e2998);
                                                                    nm_dxy = ((_e2999.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3006 = nm_uv;
                                                            let _e3007 = nm_dx;
                                                            let _e3008 = nm_dy;
                                                            let _e3009 = textureSampleGrad(normal_map_tex, normal_map_smp, _e3006, _e3007, _e3008);
                                                            nm_dxy = ((_e3009.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e3016 = n_geom;
                                                    let _e3017 = dp1_quad;
                                                    let _e3018 = dp2_quad;
                                                    let _e3019 = nm_dx;
                                                    let _e3020 = nm_dy;
                                                    let _e3021 = nm_dxy;
                                                    let _e3022 = perturb_normal_dxy_dp_duv(_e3016, _e3017, _e3018, _e3019, _e3020, _e3021);
                                                    np = _e3022;
                                                    let _e3027 = flags;
                                                    let _e3032 = flags;
                                                    let _e3040 = layer_b_w;
                                                    if (((!(kMobileFast) && ((_e3027 & kFlagSpecMap) != 0u)) && ((_e3032 & 12u) != 0u)) && (_e3040 > 0.01f)) {
                                                        {
                                                            let _e3044 = uv0_dx_quad;
                                                            let _e3045 = draw;
                                                            sb_dx = (_e3044 * _e3045.tint.zw);
                                                            let _e3050 = uv0_dy_quad;
                                                            let _e3051 = draw;
                                                            sb_dy = (_e3050 * _e3051.tint.zw);
                                                            let _e3056 = uv_b_saved;
                                                            let _e3057 = sb_dx;
                                                            let _e3058 = sb_dy;
                                                            let _e3059 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3056, _e3057, _e3058);
                                                            sp_b_probe = _e3059;
                                                            let _e3061 = sp_b_probe;
                                                            let _e3065 = sp_b_probe;
                                                            let _e3067 = sp_b_probe;
                                                            if ((_e3061.z < 0.002f) && (max(_e3065.x, _e3067.y) > 0.004f)) {
                                                                {
                                                                    spec_slot_is_norm_b = true;
                                                                    let _e3075 = hex_global_nm;
                                                                    let _e3076 = use_hex;
                                                                    if (_e3075 && _e3076) {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    let _e3078 = hex_b;
                                                                                    let _e3080 = hex_b;
                                                                                    let _e3082 = hex_b;
                                                                                    let _e3084 = sb_dx;
                                                                                    let _e3085 = hex_rot_v(_e3082.cs1_, _e3084);
                                                                                    let _e3086 = hex_b;
                                                                                    let _e3088 = sb_dy;
                                                                                    let _e3089 = hex_rot_v(_e3086.cs1_, _e3088);
                                                                                    let _e3090 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3080.uv1_, _e3085, _e3089);
                                                                                    let _e3097 = hex_rot_t(_e3078.cs1_, ((_e3090.xy * 2f) - vec2(1f)));
                                                                                    _n1_1 = _e3097;
                                                                                    let _e3099 = hex_b;
                                                                                    let _e3101 = hex_b;
                                                                                    let _e3103 = hex_b;
                                                                                    let _e3105 = sb_dx;
                                                                                    let _e3106 = hex_rot_v(_e3103.cs2_, _e3105);
                                                                                    let _e3107 = hex_b;
                                                                                    let _e3109 = sb_dy;
                                                                                    let _e3110 = hex_rot_v(_e3107.cs2_, _e3109);
                                                                                    let _e3111 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3101.uv2_, _e3106, _e3110);
                                                                                    let _e3118 = hex_rot_t(_e3099.cs2_, ((_e3111.xy * 2f) - vec2(1f)));
                                                                                    _n2_1 = _e3118;
                                                                                    let _e3120 = hex_b;
                                                                                    let _e3122 = hex_b;
                                                                                    let _e3124 = hex_b;
                                                                                    let _e3126 = sb_dx;
                                                                                    let _e3127 = hex_rot_v(_e3124.cs3_, _e3126);
                                                                                    let _e3128 = hex_b;
                                                                                    let _e3130 = sb_dy;
                                                                                    let _e3131 = hex_rot_v(_e3128.cs3_, _e3130);
                                                                                    let _e3132 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3122.uv3_, _e3127, _e3131);
                                                                                    let _e3139 = hex_rot_t(_e3120.cs3_, ((_e3132.xy * 2f) - vec2(1f)));
                                                                                    _n3_1 = _e3139;
                                                                                    let _e3141 = _n1_1;
                                                                                    let _e3142 = hex_w_b;
                                                                                    let _e3145 = _n2_1;
                                                                                    let _e3146 = hex_w_b;
                                                                                    let _e3150 = _n3_1;
                                                                                    let _e3151 = hex_w_b;
                                                                                    nm_b_dxy = (((_e3141 * _e3142.x) + (_e3145 * _e3146.y)) + (_e3150 * _e3151.z));
                                                                                }
                                                                                if true {
                                                                                    break;
                                                                                }
                                                                            }
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e3157 = sp_b_probe;
                                                                            nm_b_dxy = ((_e3157.xy * 2f) - vec2(1f));
                                                                        }
                                                                    }
                                                                    let _e3164 = n_geom;
                                                                    let _e3165 = dp1_quad;
                                                                    let _e3166 = dp2_quad;
                                                                    let _e3167 = sb_dx;
                                                                    let _e3168 = sb_dy;
                                                                    let _e3169 = nm_b_dxy;
                                                                    let _e3170 = perturb_normal_dxy_dp_duv(_e3164, _e3165, _e3166, _e3167, _e3168, _e3169);
                                                                    np_b = _e3170;
                                                                    let _e3172 = np;
                                                                    let _e3173 = np_b;
                                                                    let _e3174 = layer_b_w;
                                                                    np = normalize(mix(_e3172, _e3173, vec3(_e3174)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e3178 = spec_slot_is_norm_b;
                                                    let _e3180 = flags;
                                                    let _e3185 = layer_b_w;
                                                    let _e3188 = layer_c_w;
                                                    if ((!(_e3178) && ((_e3180 & kFlagRoad) != 0u)) && ((_e3185 > 0.01f) || (_e3188 > 0.01f))) {
                                                        {
                                                            let _e3193 = nm_strength;
                                                            let _e3196 = layer_b_w;
                                                            let _e3200 = layer_c_w;
                                                            nm_strength = (_e3193 * (mix(1f, 0.58f, _e3196) * mix(1f, 0.45f, _e3200)));
                                                        }
                                                    }
                                                    let _e3204 = n_geom;
                                                    let _e3205 = np;
                                                    let _e3206 = fade_nm;
                                                    let _e3207 = nm_strength;
                                                    n_14 = normalize(mix(_e3204, _e3205, vec3((_e3206 * _e3207))));
                                                }
                                            }
                                        }
                                    }
                                    let _e3215 = flags;
                                    let _e3220 = spec_slot_is_norm_b;
                                    let _e3223 = flags;
                                    let _e3228 = flags;
                                    let _e3236 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3215 & kFlagSpecMap) != 0u)) && !(_e3220)) && ((_e3223 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3228 & 12u) != 0u)) && ((_e3236 & kFlagNormalMap) != 0u))));
                                    let _e3244 = has_real_spec;
                                    if _e3244 {
                                        {
                                            let _e3245 = v_uv0_1;
                                            let _e3246 = draw;
                                            sp_uv = (_e3245 * _e3246.tint.xy);
                                            let _e3251 = uv0_dx_quad;
                                            let _e3252 = draw;
                                            sp_dx = (_e3251 * _e3252.tint.xy);
                                            let _e3257 = uv0_dy_quad;
                                            let _e3258 = draw;
                                            sp_dy = (_e3257 * _e3258.tint.xy);
                                            let _e3266 = frame;
                                            let _e3272 = use_hex;
                                            if (((kEnableHexTiling && !(kMobileFast)) && (_e3266.shadow_bias.z > 0.5f)) && _e3272) {
                                                {
                                                    loop {
                                                        {
                                                            let _e3274 = hex_a;
                                                            let _e3276 = hex_a;
                                                            let _e3278 = sp_dx;
                                                            let _e3279 = hex_rot_v(_e3276.cs1_, _e3278);
                                                            let _e3280 = hex_a;
                                                            let _e3282 = sp_dy;
                                                            let _e3283 = hex_rot_v(_e3280.cs1_, _e3282);
                                                            let _e3284 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3274.uv1_, _e3279, _e3283);
                                                            _s1_ = _e3284;
                                                            let _e3286 = hex_a;
                                                            let _e3288 = hex_a;
                                                            let _e3290 = sp_dx;
                                                            let _e3291 = hex_rot_v(_e3288.cs2_, _e3290);
                                                            let _e3292 = hex_a;
                                                            let _e3294 = sp_dy;
                                                            let _e3295 = hex_rot_v(_e3292.cs2_, _e3294);
                                                            let _e3296 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3286.uv2_, _e3291, _e3295);
                                                            _s2_ = _e3296;
                                                            let _e3298 = hex_a;
                                                            let _e3300 = hex_a;
                                                            let _e3302 = sp_dx;
                                                            let _e3303 = hex_rot_v(_e3300.cs3_, _e3302);
                                                            let _e3304 = hex_a;
                                                            let _e3306 = sp_dy;
                                                            let _e3307 = hex_rot_v(_e3304.cs3_, _e3306);
                                                            let _e3308 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3298.uv3_, _e3303, _e3307);
                                                            _s3_ = _e3308;
                                                            let _e3310 = _s1_;
                                                            let _e3311 = hex_w_a;
                                                            let _e3314 = _s2_;
                                                            let _e3315 = hex_w_a;
                                                            let _e3319 = _s3_;
                                                            let _e3320 = hex_w_a;
                                                            sp_sample = (((_e3310 * _e3311.x) + (_e3314 * _e3315.y)) + (_e3319 * _e3320.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3326 = sp_uv;
                                                    let _e3327 = sp_dx;
                                                    let _e3328 = sp_dy;
                                                    let _e3329 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3326, _e3327, _e3328);
                                                    sp_sample = _e3329;
                                                }
                                            }
                                            let _e3330 = flags;
                                            let _e3337 = flags;
                                            let _e3342 = sp_sample;
                                            let _e3347 = sp_sample;
                                            let _e3349 = sp_sample;
                                            if (((((_e3330 & 12u) != 0u) && ((_e3337 & kFlagNormalMap) != 0u)) && (_e3342.z < 0.002f)) && (max(_e3347.x, _e3349.y) > 0.004f)) {
                                                {
                                                    has_real_spec = false;
                                                }
                                            } else {
                                                {
                                                    let _e3356 = sp_sample;
                                                    spec_mask = dot(_e3356.xyz, vec3(0.3333f));
                                                }
                                            }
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
                                            let _e3454 = v_uv2_1;
                                            let _e3455 = textureSample(ao_map_tex, ao_map_smp, _e3454);
                                            ao_s = _e3455.xyz;
                                            let _e3458 = ao_floor;
                                            let _e3460 = ao_floor;
                                            let _e3462 = ao_s;
                                            ao = (_e3458 + ((1f - _e3460) * dot(_e3462, vec3(0.3333f))));
                                        }
                                    }
                                    let _e3468 = n_14;
                                    let _e3469 = sun_8;
                                    ndl = max(dot(_e3468, _e3469), 0f);
                                    let _e3476 = flags;
                                    is_bb_shadow = ((_e3476 & kFlagBillboard) != 0u);
                                    let _e3481 = shadow_scale;
                                    let _e3484 = is_bb_shadow;
                                    let _e3485 = ndl;
                                    if ((_e3481 > 0.001f) && (_e3484 || (_e3485 > 0f))) {
                                        {
                                            let _e3490 = v_position_1;
                                            let _e3491 = is_bb_shadow;
                                            if _e3491 {
                                                let _e3492 = up_10;
                                                local_35 = _e3492;
                                            } else {
                                                let _e3493 = n_geom;
                                                local_35 = _e3493;
                                            }
                                            let _e3495 = local_35;
                                            let _e3496 = is_bb_shadow;
                                            let _e3498 = blend_2;
                                            let _e3503 = blend_2;
                                            let _e3506 = is_bb_shadow;
                                            let _e3508 = eye_dist;
                                            let _e3513 = sun_shadow(_e3490, _e3495, (!(_e3496) && (_e3498 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3503 == kCoverage)) || _e3506) || (kMobileFast && (_e3508 > 45f))));
                                            s_val = _e3513;
                                            let _e3515 = is_bb_shadow;
                                            if _e3515 {
                                                let _e3518 = s_val;
                                                local_36 = mix(0.32f, 1f, _e3518);
                                            } else {
                                                let _e3520 = s_val;
                                                local_36 = _e3520;
                                            }
                                            let _e3522 = local_36;
                                            raw_shade = _e3522;
                                        }
                                    }
                                    let _e3524 = raw_shade;
                                    let _e3525 = shadow_scale;
                                    shade = mix(1f, _e3524, _e3525);
                                    let _e3528 = frame;
                                    if (_e3528.sun_color.w >= 0f) {
                                        let _e3533 = frame;
                                        local_37 = max(_e3533.car_light_top.w, 0.01f);
                                    } else {
                                        local_37 = 1f;
                                    }
                                    let _e3540 = local_37;
                                    ibl_amb = _e3540;
                                    let _e3542 = gnd_col;
                                    let _e3543 = sky_col;
                                    let _e3546 = n_14;
                                    let _e3547 = up_10;
                                    let _e3553 = ibl_amb;
                                    hemi_amb = (mix(_e3542, _e3543, vec3((0.5f + (0.5f * dot(_e3546, _e3547))))) * _e3553);
                                    let _e3556 = frame;
                                    if (_e3556.sun_color.w >= 0f) {
                                        {
                                            let _e3561 = flags;
                                            let _e3570 = flags;
                                            if (((_e3561 & 896u) != 0u) && ((_e3570 & kFlagBillboard) == 0u)) {
                                                {
                                                    let _e3575 = hemi_amb;
                                                    let _e3576 = frame;
                                                    let _e3581 = ibl_amb;
                                                    hemi_amb = (_e3575 + ((_e3576.ambient_color.xyz * 0.35f) * _e3581));
                                                }
                                            } else {
                                                let _e3584 = flags;
                                                if ((_e3584 & 1048578u) == 0u) {
                                                    {
                                                        let _e3591 = hemi_amb;
                                                        let _e3592 = frame;
                                                        let _e3597 = ibl_amb;
                                                        hemi_amb = (_e3591 + ((_e3592.ambient_color.xyz * 0.26f) * _e3597));
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3600 = hemi_amb;
                                    let _e3602 = shade;
                                    let _e3604 = shadow_scale;
                                    let _e3606 = shadow_ambient_tint(((1f - _e3602) * _e3604));
                                    hemi_amb = (_e3600 * _e3606);
                                    let _e3608 = sun_col;
                                    let _e3609 = ndl;
                                    let _e3611 = shade;
                                    let _e3613 = hemi_amb;
                                    let _e3615 = ao;
                                    light = ((((_e3608 * _e3609) * _e3611) + _e3613) * _e3615);
                                    let _e3618 = t;
                                    let _e3620 = light;
                                    let _e3622 = draw;
                                    colour_4 = ((_e3618.xyz * _e3620) * _e3622.up.w);
                                    let _e3627 = flags;
                                    let _e3631 = blend_2;
                                    let _e3633 = flags;
                                    let _e3643 = flags;
                                    is_foliage_sss = (((_e3627 & kFlagBillboard) != 0u) || (((_e3631 == kCoverage) && ((_e3633 & 896u) != 0u)) && ((_e3643 & kFlagAnimFlag) == 0u)));
                                    let _e3650 = is_foliage_sss;
                                    if _e3650 {
                                        {
                                            let _e3651 = up_10;
                                            let _e3652 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3651, _e3652), 0f, 1f);
                                            let _e3660 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3660);
                                            let _e3663 = sss_vis;
                                            if (_e3663 > 0.001f) {
                                                {
                                                    let _e3666 = view;
                                                    let _e3667 = sun_8;
                                                    bs_d = clamp(dot(_e3666, -(_e3667)), 0f, 1f);
                                                    let _e3674 = bs_d;
                                                    let _e3675 = bs_d;
                                                    let _e3677 = bs_d;
                                                    back_scatter = ((_e3674 * _e3675) * _e3677);
                                                    let _e3680 = n_14;
                                                    let _e3682 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3680), _e3682) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3692 = flags;
                                                    if ((_e3692 & kFlagBillboard) != 0u) {
                                                        local_38 = 0.42f;
                                                    } else {
                                                        local_38 = 0.3f;
                                                    }
                                                    let _e3699 = local_38;
                                                    let _e3700 = sss_vis;
                                                    sss_gain = (_e3699 * _e3700);
                                                    let _e3703 = t;
                                                    let _e3710 = sun_col;
                                                    let _e3712 = back_scatter;
                                                    let _e3715 = rim_wrap;
                                                    let _e3722 = shade;
                                                    let _e3725 = sss_gain;
                                                    let _e3727 = ao;
                                                    fol_sss = ((((((_e3703.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3710) * ((_e3712 * 0.72f) + (_e3715 * 0.28f))) * mix(0.25f, 1f, _e3722)) * _e3725) * _e3727);
                                                    let _e3730 = colour_4;
                                                    let _e3731 = fol_sss;
                                                    let _e3732 = draw;
                                                    colour_4 = (_e3730 + (_e3731 * _e3732.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3745 = flags;
                                    let _e3750 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e3745 & kFlagRoad) != 0u)) && ((_e3750 & kFlagBillboard) == 0u));
                                    let _e3756 = is_road_pix;
                                    if _e3756 {
                                        {
                                            let _e3759 = t;
                                            let _e3761 = t;
                                            dirt_road = smoothstep(1.35f, 1.85f, (_e3759.x / max(_e3761.z, 0.02f)));
                                            let _e3770 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e3770));
                                            let _e3776 = layer_b_w;
                                            let _e3780 = layer_c_w;
                                            let _e3783 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e3776) * mix(1f, 0.26f, _e3780)) * _e3783);
                                            let _e3787 = layer_b_w;
                                            let _e3791 = layer_c_w;
                                            let _e3796 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e3787) * mix(1f, 0.22f, _e3791)) * mix(1f, 0.35f, _e3796));
                                            if kEnableSsr {
                                                let _e3801 = spec_mask;
                                                let _e3804 = road_spec_mod;
                                                let _e3806 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e3801)) * _e3804) * _e3806), 0.02f, 0.44f);
                                            }
                                            let _e3814 = up_10;
                                            let _e3815 = sun_8;
                                            let _e3819 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e3814, _e3815)) * (1f - clamp(_e3819.sky_color.w, 0f, 1f)));
                                            let _e3828 = road_day;
                                            if (_e3828 > 0.001f) {
                                                {
                                                    let _e3831 = n_14;
                                                    let _e3832 = view;
                                                    nv_road = clamp(dot(_e3831, _e3832), 0f, 1f);
                                                    let _e3838 = view;
                                                    let _e3840 = n_14;
                                                    road_refl_dir = reflect(-(_e3838), _e3840);
                                                    let _e3843 = road_refl_dir;
                                                    let _e3844 = sun_8;
                                                    rs_dot = max(dot(_e3843, _e3844), 0f);
                                                    let _e3849 = rs_dot;
                                                    let _e3850 = rs_dot;
                                                    rs2_ = (_e3849 * _e3850);
                                                    if kMobileFast {
                                                        let _e3853 = rs2_;
                                                        let _e3854 = rs2_;
                                                        local_39 = (_e3853 * _e3854);
                                                    } else {
                                                        let _e3856 = rs_dot;
                                                        local_39 = pow(_e3856, 4.5f);
                                                    }
                                                    let _e3860 = local_39;
                                                    road_sun_align = _e3860;
                                                    let _e3862 = sky_col;
                                                    let _e3863 = ibl_amb;
                                                    let _e3867 = frame;
                                                    let _e3873 = frame;
                                                    let _e3878 = sun_col;
                                                    let _e3882 = road_sun_align;
                                                    road_env_col = mix((((_e3862 * _e3863) * 1.15f) + (_e3867.fog_color.xyz * 0.35f)), max((_e3873.fog_scatter.xyz * 1.45f), (_e3878 * 0.85f)), vec3(_e3882));
                                                    let _e3887 = nv_road;
                                                    omv_rd = (1f - _e3887);
                                                    let _e3890 = omv_rd;
                                                    let _e3891 = omv_rd;
                                                    omv_rd2_ = (_e3890 * _e3891);
                                                    let _e3896 = omv_rd2_;
                                                    let _e3897 = omv_rd2_;
                                                    let _e3901 = road_layer_spec;
                                                    let _e3903 = road_spec_mod;
                                                    let _e3907 = shade;
                                                    let _e3910 = ao;
                                                    let _e3912 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e3896 * _e3897))) * _e3901) * _e3903) * mix(0.45f, 1f, _e3907)) * _e3910) * _e3912);
                                                    let _e3915 = colour_4;
                                                    let _e3916 = road_env_col;
                                                    let _e3917 = road_env_fres;
                                                    let _e3919 = draw;
                                                    colour_4 = (_e3915 + ((_e3916 * _e3917) * _e3919.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3928 = refl_strength;
                                    let _e3932 = flags;
                                    if (((kWorldPassMode != 2i) && (_e3928 > 0.01f)) && ((_e3932 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3939 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e3939, 0f, 1f)));
                                            let _e3945 = is_road_pix;
                                            if (kEnableSsr && !(_e3945)) {
                                                let _e3950 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e3950)), 0.3f, 0.68f);
                                            }
                                            let _e3956 = n_14;
                                            let _e3957 = view;
                                            nv_r = clamp(dot(_e3956, _e3957), 0f, 1f);
                                            let _e3963 = view;
                                            let _e3965 = n_14;
                                            r_dir_1 = reflect(-(_e3963), _e3965);
                                            let _e3968 = r_dir_1;
                                            let _e3969 = up_10;
                                            r_up_1 = dot(_e3968, _e3969);
                                            let _e3972 = r_up_1;
                                            if (_e3972 < 0.04f) {
                                                let _e3975 = r_dir_1;
                                                let _e3976 = up_10;
                                                let _e3978 = r_up_1;
                                                r_dir_1 = normalize((_e3975 + (_e3976 * (0.04f - _e3978))));
                                            }
                                            let _e3985 = refl_strength;
                                            refl_mip_1 = mix(2.5f, 1.2f, clamp((_e3985 * 0.45f), 0f, 1f));
                                            let _e3993 = frame;
                                            if (_e3993.shadow_far_bias.z > 0.5f) {
                                                let _e3998 = r_dir_1;
                                                let _e3999 = render_to_game_dir(_e3998);
                                                let _e4000 = refl_mip_1;
                                                let _e4001 = textureSampleLevel(environment_tex, environment_smp, _e3999, _e4000);
                                                local_40 = _e4001.xyz;
                                            } else {
                                                let _e4003 = gnd_col;
                                                let _e4004 = sky_col;
                                                let _e4008 = r_dir_1;
                                                let _e4009 = up_10;
                                                let _e4014 = ibl_amb;
                                                local_40 = (mix(_e4003, _e4004, vec3(smoothstep(-0.08f, 0.35f, dot(_e4008, _e4009)))) * _e4014);
                                            }
                                            let _e4017 = local_40;
                                            env_refl = _e4017;
                                            let _e4019 = n_14;
                                            let _e4020 = up_10;
                                            up_fac = clamp(((dot(_e4019, _e4020) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4030 = gnd_col;
                                            let _e4031 = sky_col;
                                            let _e4034 = up_fac;
                                            let _e4039 = ibl_amb;
                                            bounce_floor = ((mix(_e4030, _e4031, vec3((0.25f + (0.55f * _e4034)))) * _e4039) * 0.72f);
                                            let _e4044 = env_refl;
                                            let _e4045 = bounce_floor;
                                            env_refl = max(_e4044, _e4045);
                                            let _e4048 = nv_r;
                                            omv_r = (1f - _e4048);
                                            let _e4053 = omv_r;
                                            let _e4054 = omv_r;
                                            let _e4056 = omv_r;
                                            let _e4060 = refl_mask;
                                            let _e4062 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4053 * _e4054) * _e4056))) * _e4060) * clamp((_e4062 * 0.42f), 0.18f, 0.88f));
                                            let _e4070 = hemi_amb;
                                            let _e4073 = up_fac;
                                            let _e4077 = refl_mask;
                                            satin_sheen = ((_e4070 * (0.07f + (0.08f * _e4073))) * _e4077);
                                            let _e4080 = colour_4;
                                            let _e4081 = env_refl;
                                            let _e4082 = fres_refl;
                                            let _e4086 = shade;
                                            let _e4089 = satin_sheen;
                                            let _e4091 = ao;
                                            let _e4093 = draw;
                                            colour_4 = (_e4080 + (((((_e4081 * _e4082) * mix(0.62f, 1f, _e4086)) + _e4089) * _e4091) * _e4093.up.w));
                                        }
                                    }
                                    let _e4098 = ndl;
                                    let _e4101 = flags;
                                    if ((_e4098 > 0f) && ((_e4101 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4106 = view;
                                            let _e4107 = sun_8;
                                            h_v = normalize((_e4106 + _e4107));
                                            let _e4111 = n_14;
                                            let _e4112 = view;
                                            nv_s = clamp(dot(_e4111, _e4112), 0f, 1f);
                                            let _e4119 = nv_s;
                                            omv_s = (1f - _e4119);
                                            let _e4122 = omv_s;
                                            let _e4123 = omv_s;
                                            omv_s2_ = (_e4122 * _e4123);
                                            let _e4126 = is_road_pix;
                                            if _e4126 {
                                                {
                                                    let _e4131 = flags;
                                                    if ((_e4131 & kFlagLayerC) == 0u) {
                                                        {
                                                            let _e4135 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4135.params.w));
                                                            let _e4141 = rp;
                                                            let _e4145 = rp;
                                                            if ((_e4141.x > 0.01f) && (_e4145.x <= 4f)) {
                                                                let _e4150 = rp;
                                                                road_spec_scale = _e4150.x;
                                                            }
                                                            let _e4152 = rp;
                                                            let _e4156 = rp;
                                                            if ((_e4152.y >= 4f) && (_e4156.y <= 256f)) {
                                                                let _e4161 = rp;
                                                                road_gloss = _e4161.y;
                                                            }
                                                        }
                                                    }
                                                    let _e4163 = road_gloss;
                                                    let _e4164 = road_layer_gloss;
                                                    eff_gloss = max((_e4163 * _e4164), 6f);
                                                    if kMobileFast {
                                                        let _e4171 = omv_s2_;
                                                        let _e4172 = omv_s2_;
                                                        local_41 = (_e4171 * _e4172);
                                                    } else {
                                                        let _e4174 = omv_s;
                                                        local_41 = pow(_e4174, 3.5f);
                                                    }
                                                    let _e4178 = local_41;
                                                    fres_r = (0.05f + (0.42f * _e4178));
                                                    let _e4182 = n_14;
                                                    let _e4183 = h_v;
                                                    nh_r = max(dot(_e4182, _e4183), 0f);
                                                    let _e4190 = ndl;
                                                    let _e4194 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4190) * mix(0.55f, 1f, _e4194));
                                                    let _e4198 = nh_r;
                                                    let _e4199 = eff_gloss;
                                                    let _e4203 = nh_r;
                                                    let _e4204 = eff_gloss;
                                                    let _e4213 = road_spec_scale;
                                                    let _e4217 = road_layer_spec;
                                                    let _e4219 = fres_r;
                                                    let _e4221 = spec_mask;
                                                    let _e4223 = road_spec_mod;
                                                    let _e4225 = road_sun_vis;
                                                    let _e4227 = shade;
                                                    let _e4229 = ao;
                                                    spec_r = ((((((((((pow(_e4198, _e4199) * 0.68f) + (pow(_e4203, max((_e4204 * 0.18f), 3.5f)) * 0.26f)) * (_e4213 / 0.72f)) * _e4217) * _e4219) * _e4221) * _e4223) * _e4225) * _e4227) * _e4229);
                                                    let _e4232 = colour_4;
                                                    let _e4233 = sun_col;
                                                    let _e4234 = spec_r;
                                                    let _e4236 = draw;
                                                    colour_4 = (_e4232 + ((_e4233 * _e4234) * _e4236.up.w));
                                                }
                                            } else {
                                                let _e4243 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4243 > 0.01f)) {
                                                    {
                                                        let _e4247 = n_14;
                                                        let _e4248 = h_v;
                                                        nh_g = max(dot(_e4247, _e4248), 0f);
                                                        let _e4255 = omv_s2_;
                                                        let _e4256 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4255 * _e4256)));
                                                        let _e4261 = nh_g;
                                                        let _e4266 = nh_g;
                                                        let _e4272 = fres_g;
                                                        let _e4274 = refl_mask;
                                                        let _e4276 = ndl;
                                                        let _e4278 = shade;
                                                        let _e4280 = ao;
                                                        spec_g = (((((((pow(_e4261, 6.5f) * 0.42f) + (pow(_e4266, 36f) * 0.48f)) * _e4272) * _e4274) * _e4276) * _e4278) * _e4280);
                                                        let _e4283 = colour_4;
                                                        let _e4284 = sun_col;
                                                        let _e4285 = spec_g;
                                                        let _e4287 = draw;
                                                        colour_4 = (_e4283 + ((_e4284 * _e4285) * _e4287.up.w));
                                                    }
                                                } else {
                                                    let _e4292 = has_real_spec;
                                                    if _e4292 {
                                                        {
                                                            let _e4295 = layer_b_w;
                                                            let _e4299 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4295) * mix(1f, 0.36f, _e4299));
                                                            let _e4305 = layer_b_w;
                                                            let _e4308 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4305 * 0.72f) + (_e4308 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4319 = spec_mask;
                                                                let _e4322 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4319)) * _e4322), 0f, 0.13f);
                                                            }
                                                            let _e4329 = omv_s2_;
                                                            let _e4330 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4329 * _e4330)));
                                                            let _e4335 = n_14;
                                                            let _e4336 = h_v;
                                                            let _e4340 = terrain_layer_gloss;
                                                            let _e4342 = fres;
                                                            let _e4344 = spec_mask;
                                                            let _e4346 = terrain_layer_spec;
                                                            let _e4348 = ndl;
                                                            let _e4350 = shade;
                                                            let _e4352 = ao;
                                                            spec = (((((((pow(max(dot(_e4335, _e4336), 0f), _e4340) * _e4342) * _e4344) * _e4346) * _e4348) * _e4350) * _e4352) * 0.22f);
                                                            let _e4357 = colour_4;
                                                            let _e4358 = sun_col;
                                                            let _e4359 = spec;
                                                            let _e4361 = draw;
                                                            colour_4 = (_e4357 + ((_e4358 * _e4359) * _e4361.up.w));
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
                                    let _e4369 = local_42;
                                    hl_cap = _e4369;
                                    let _e4371 = headlights;
                                    let _e4377 = hl_cap;
                                    hl_count = min(i32((_e4371.count_night.x + 0.5f)), _e4377);
                                    let _e4380 = headlights;
                                    hl_night = _e4380.count_night.y;
                                    let _e4385 = hl_count;
                                    let _e4389 = hl_night;
                                    if ((!(kEnvProbe) && (_e4385 > 0i)) && (_e4389 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4398 = i_4;
                                                let _e4399 = hl_count;
                                                if !((_e4398 < _e4399)) {
                                                    break;
                                                }
                                                {
                                                    let _e4405 = i_4;
                                                    let _e4408 = headlights.beams[_e4405];
                                                    origin = _e4408.origin_range.xyz;
                                                    let _e4412 = i_4;
                                                    let _e4415 = headlights.beams[_e4412];
                                                    range = _e4415.origin_range.w;
                                                    let _e4419 = v_position_1;
                                                    let _e4420 = origin;
                                                    to_p = (_e4419 - _e4420);
                                                    let _e4423 = to_p;
                                                    let _e4424 = to_p;
                                                    d2_ = dot(_e4423, _e4424);
                                                    let _e4427 = d2_;
                                                    let _e4428 = range;
                                                    let _e4429 = range;
                                                    let _e4432 = d2_;
                                                    if ((_e4427 >= (_e4428 * _e4429)) || (_e4432 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4436 = i_4;
                                                    let _e4439 = headlights.beams[_e4436];
                                                    bdir = _e4439.dir_power.xyz;
                                                    let _e4443 = to_p;
                                                    let _e4444 = bdir;
                                                    fwd_dot = dot(_e4443, _e4444);
                                                    let _e4447 = fwd_dot;
                                                    if (_e4447 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4450 = i_4;
                                                    let _e4453 = headlights.beams[_e4450];
                                                    let _e4455 = v_position_1;
                                                    c_12 = (_e4453.proj * vec4<f32>(_e4455.x, _e4455.y, _e4455.z, 1f));
                                                    let _e4463 = c_12;
                                                    if (_e4463.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4467 = c_12;
                                                    let _e4469 = c_12;
                                                    buv = (((_e4467.xy / vec2(_e4469.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4479 = buv;
                                                    let _e4483 = buv;
                                                    let _e4488 = buv;
                                                    let _e4493 = buv;
                                                    if ((((_e4479.x <= 0f) || (_e4483.x >= 1f)) || (_e4488.y <= 0f)) || (_e4493.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4498 = buv;
                                                    let _e4499 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4498);
                                                    ck = _e4499;
                                                    let _e4501 = ck;
                                                    let _e4503 = ck;
                                                    let _e4506 = ck;
                                                    let _e4509 = ck;
                                                    pattern = (max(max(_e4501.x, _e4503.y), _e4506.z) * max(_e4509.w, 0.25f));
                                                    let _e4515 = d2_;
                                                    dist = sqrt(_e4515);
                                                    let _e4519 = dist;
                                                    let _e4520 = range;
                                                    att = pow(clamp((1f - (_e4519 / _e4520)), 0f, 1f), 1.35f);
                                                    let _e4531 = buv;
                                                    let _e4537 = buv;
                                                    let _e4544 = buv;
                                                    let _e4551 = buv;
                                                    edge = (((smoothstep(0f, 0.08f, _e4531.x) * (1f - smoothstep(0.92f, 1f, _e4537.x))) * smoothstep(0f, 0.08f, _e4544.y)) * (1f - smoothstep(0.92f, 1f, _e4551.y)));
                                                    let _e4557 = n_14;
                                                    let _e4558 = to_p;
                                                    let _e4560 = dist;
                                                    nl_hl = dot(_e4557, vec3<f32>((-(_e4558) / vec3(_e4560))));
                                                    let _e4569 = nl_hl;
                                                    let _e4573 = nl_hl;
                                                    facing = (smoothstep(-0.05f, 0.02f, _e4569) * mix(0.35f, 1f, clamp(_e4573, 0f, 1f)));
                                                    let _e4580 = hl_sum;
                                                    let _e4581 = i_4;
                                                    let _e4584 = headlights.beams[_e4581];
                                                    let _e4587 = pattern;
                                                    let _e4589 = att;
                                                    let _e4591 = edge;
                                                    let _e4593 = facing;
                                                    let _e4595 = i_4;
                                                    let _e4598 = headlights.beams[_e4595];
                                                    hl_sum = (_e4580 + (((((_e4584.color.xyz * _e4587) * _e4589) * _e4591) * _e4593) * _e4598.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4402 = i_4;
                                                    i_4 = (_e4402 + 1i);
                                                }
                                            }
                                            let _e4603 = colour_4;
                                            let _e4604 = t;
                                            let _e4606 = hl_sum;
                                            let _e4608 = hl_night;
                                            let _e4610 = draw;
                                            colour_4 = (_e4603 + (((_e4604.xyz * _e4606) * _e4608) * _e4610.up.w));
                                        }
                                    }
                                    let _e4615 = draw;
                                    let _e4618 = draw;
                                    emissive_force = clamp(((_e4615.params.z - floor((_e4618.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e4631 = flags;
                                    has_lm = ((_e4631 & kFlagLightMap) != 0u);
                                    let _e4636 = flags;
                                    has_em = ((_e4636 & kFlagEmissiveMap) != 0u);
                                    let _e4641 = has_lm;
                                    if _e4641 {
                                        {
                                            let _e4642 = frame;
                                            let _e4645 = emissive_force;
                                            lm_gain = max(_e4642.sky_color.w, _e4645);
                                            let _e4648 = lm_gain;
                                            if (_e4648 > 0.002f) {
                                                {
                                                    let _e4651 = v_uv2_1;
                                                    let _e4652 = textureSample(light_map_tex, light_map_smp, _e4651);
                                                    lm = _e4652.xyz;
                                                    let _e4655 = colour_4;
                                                    let _e4656 = t;
                                                    let _e4658 = lm;
                                                    let _e4660 = lm_gain;
                                                    let _e4662 = lm_scale;
                                                    let _e4664 = draw;
                                                    colour_4 = (_e4655 + ((((_e4656.xyz * _e4658) * _e4660) * _e4662) * _e4664.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4669 = has_em;
                                    if _e4669 {
                                        {
                                            let _e4670 = v_emissive_thresh_1;
                                            let _e4671 = frame;
                                            lit_flag = step(_e4670, _e4671.sky_color.w);
                                            let _e4676 = lit_flag;
                                            let _e4677 = frame;
                                            let _e4681 = emissive_force;
                                            em_gain = max((_e4676 * _e4677.sky_color.w), _e4681);
                                            let _e4684 = em_gain;
                                            if (_e4684 > 0.002f) {
                                                {
                                                    let _e4687 = v_uv0_1;
                                                    let _e4688 = draw;
                                                    em_uv = (_e4687 * _e4688.tint.xy);
                                                    let _e4693 = has_lm;
                                                    if _e4693 {
                                                        let _e4694 = em_uv;
                                                        let _e4695 = textureSample(layer_c_tex, layer_c_smp, _e4694);
                                                        local_43 = _e4695.xyz;
                                                    } else {
                                                        let _e4697 = em_uv;
                                                        let _e4698 = textureSample(light_map_tex, light_map_smp, _e4697);
                                                        local_43 = _e4698.xyz;
                                                    }
                                                    let _e4701 = local_43;
                                                    em = _e4701;
                                                    let _e4703 = colour_4;
                                                    let _e4704 = em;
                                                    let _e4705 = em_gain;
                                                    let _e4709 = draw;
                                                    colour_4 = (_e4703 + (((_e4704 * _e4705) * 1.6f) * _e4709.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4716 = frame;
                                    let _e4723 = has_lm;
                                    let _e4724 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e4716.ground_color.w < -0.5f)) && (_e4723 || _e4724)) {
                                        {
                                            let _e4727 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e4727.params.w));
                                            let _e4733 = frame;
                                            amb = _e4733.ambient_color.xyz;
                                            let _e4737 = has_lm;
                                            if _e4737 {
                                                {
                                                    let _e4738 = flags;
                                                    if ((_e4738 & kFlagAoMap) != 0u) {
                                                        let _e4742 = v_uv2_1;
                                                        let _e4743 = textureSample(ao_map_tex, ao_map_smp, _e4742);
                                                        local_44 = _e4743.y;
                                                    } else {
                                                        local_44 = 1f;
                                                    }
                                                    let _e4747 = local_44;
                                                    ao_i = _e4747;
                                                    let _e4749 = t;
                                                    let _e4751 = ip;
                                                    let _e4754 = v_uv2_1;
                                                    let _e4755 = textureSample(light_map_tex, light_map_smp, _e4754);
                                                    let _e4757 = ao_i;
                                                    let _e4760 = amb;
                                                    colour_4 = ((_e4749.xyz * _e4751.x) * (_e4755.xyz + ((_e4757 + 0.05f) * _e4760)));
                                                    let _e4764 = has_em;
                                                    if _e4764 {
                                                        let _e4765 = colour_4;
                                                        let _e4766 = v_uv0_1;
                                                        let _e4767 = draw;
                                                        let _e4771 = textureSample(layer_c_tex, layer_c_smp, (_e4766 * _e4767.tint.xy));
                                                        let _e4773 = ip;
                                                        colour_4 = (_e4765 + (_e4771.xyz * _e4773.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e4777 = t;
                                                    let _e4779 = ip;
                                                    let _e4782 = amb;
                                                    let _e4784 = v_uv0_1;
                                                    let _e4785 = draw;
                                                    let _e4789 = textureSample(light_map_tex, light_map_smp, (_e4784 * _e4785.tint.xy));
                                                    let _e4791 = ip;
                                                    colour_4 = (((_e4777.xyz * _e4779.x) * _e4782) + (_e4789.xyz * _e4791.x));
                                                }
                                            }
                                            let _e4795 = colour_4;
                                            let _e4796 = draw;
                                            colour_4 = (_e4795 * _e4796.up.w);
                                        }
                                    }
                                    let _e4800 = colour_4;
                                    let _e4801 = eye_dist;
                                    let _e4802 = view;
                                    let _e4804 = up_10;
                                    let _e4805 = sun_8;
                                    let _e4806 = apply_haze_dir(_e4800, _e4801, -(_e4802), _e4804, _e4805);
                                    colour_4 = _e4806;
                                    let _e4813 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e4813 == kCoverage))) {
                                        {
                                            let _e4817 = a2c_alpha;
                                            alpha = _e4817;
                                        }
                                    } else {
                                        let _e4820 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e4820 == kAlpha)) {
                                            {
                                                let _e4823 = flags;
                                                let _e4827 = flags;
                                                if (((_e4823 & kFlagVertexFade) != 0u) && ((_e4827 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e4832 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e4832.params.w));
                                                        let _e4838 = v_uv0_1;
                                                        let _e4839 = draw;
                                                        let _e4843 = textureSample(splat_map_tex, splat_map_smp, (_e4838 * _e4839.tint.zw));
                                                        mask_s = _e4843;
                                                        let _e4845 = c4_;
                                                        if (_e4845.y < 0f) {
                                                            {
                                                                let _e4849 = mask_s;
                                                                if (_e4849.w < 0.99f) {
                                                                    let _e4853 = mask_s;
                                                                    local_45 = _e4853.w;
                                                                } else {
                                                                    let _e4855 = mask_s;
                                                                    local_45 = dot(_e4855.xyz, vec3(0.3333f));
                                                                }
                                                                let _e4861 = local_45;
                                                                mask_val = _e4861;
                                                                let _e4863 = t;
                                                                let _e4865 = mask_val;
                                                                let _e4869 = v_colour_1;
                                                                alpha = ((_e4863.w * _e4865) * smoothstep(0.02f, 0.98f, clamp(_e4869.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e4876 = mask_s;
                                                                if (_e4876.w < 0.99f) {
                                                                    let _e4880 = mask_s;
                                                                    local_46 = _e4880.w;
                                                                } else {
                                                                    let _e4882 = mask_s;
                                                                    local_46 = dot(_e4882.xyz, vec3(0.3333f));
                                                                }
                                                                let _e4888 = local_46;
                                                                noise_v = _e4888;
                                                                let _e4890 = c4_;
                                                                gain = min(abs(_e4890.x), 3.5f);
                                                                let _e4896 = c4_;
                                                                namp = min(abs(_e4896.y), 2.5f);
                                                                let _e4903 = gain;
                                                                let _e4904 = v_colour_1;
                                                                let _e4910 = namp;
                                                                let _e4911 = noise_v;
                                                                fade = clamp(((0.5f + (_e4903 * (_e4904.w - 0.5f))) - (_e4910 * (_e4911 - 0.5f))), 0f, 1f);
                                                                let _e4920 = t;
                                                                let _e4922 = fade;
                                                                alpha = (_e4920.w * _e4922);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e4924 = flags;
                                                    if ((_e4924 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e4928 = v_colour_1;
                                                            raw_a = clamp(_e4928.z, 0f, 1f);
                                                            let _e4934 = flags;
                                                            if ((_e4934 & kFlagRoadNoise) != 0u) {
                                                                {
                                                                    let _e4938 = road_noise_luma;
                                                                    if (_e4938 >= 0f) {
                                                                        let _e4941 = road_noise_luma;
                                                                        local_47 = _e4941;
                                                                    } else {
                                                                        let _e4942 = v_uv0_1;
                                                                        let _e4945 = textureSample(splat_map_tex, splat_map_smp, (_e4942 * 0.5f));
                                                                        local_47 = dot(_e4945.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                    }
                                                                    let _e4953 = local_47;
                                                                    rn = _e4953;
                                                                    let _e4957 = raw_a;
                                                                    let _e4962 = raw_a;
                                                                    mid_mask = (smoothstep(0f, 0.18f, _e4957) * (1f - smoothstep(0.82f, 1f, _e4962)));
                                                                    let _e4967 = raw_a;
                                                                    let _e4968 = rn;
                                                                    let _e4973 = mid_mask;
                                                                    raw_a = clamp((_e4967 + (((_e4968 - 0.5f) * 0.38f) * _e4973)), 0f, 1f);
                                                                }
                                                            }
                                                            let _e4981 = raw_a;
                                                            alpha = smoothstep(0.02f, 0.98f, _e4981);
                                                        }
                                                    } else {
                                                        let _e4983 = flags;
                                                        if ((_e4983 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e4987 = t;
                                                                alpha = clamp(_e4987.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e4992 = t;
                                                                let _e4994 = flags;
                                                                if ((_e4994 & kFlagVertexFade) != 0u) {
                                                                    let _e4998 = v_colour_1;
                                                                    local_48 = _e4998.x;
                                                                } else {
                                                                    let _e5000 = v_colour_1;
                                                                    local_48 = _e5000.w;
                                                                }
                                                                let _e5003 = local_48;
                                                                alpha = (_e4992.w * _e5003);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5005 = colour_4;
                                    let _e5006 = out_rgb(_e5005);
                                    encoded_2 = _e5006;
                                    let _e5008 = blend_2;
                                    if (_e5008 == kAlpha) {
                                        {
                                            let _e5010 = encoded_2;
                                            let _e5011 = alpha;
                                            let _e5012 = (_e5010 * _e5011);
                                            let _e5013 = alpha;
                                            out_color = vec4<f32>(_e5012.x, _e5012.y, _e5012.z, _e5013);
                                            return;
                                        }
                                    } else {
                                        let _e5018 = blend_2;
                                        if ((_e5018 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5021 = encoded_2;
                                                let _e5022 = surf_gloss;
                                                out_color = vec4<f32>(_e5021.x, _e5021.y, _e5021.z, _e5022);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5027 = encoded_2;
                                                let _e5028 = alpha;
                                                out_color = vec4<f32>(_e5027.x, _e5027.y, _e5027.z, _e5028);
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
