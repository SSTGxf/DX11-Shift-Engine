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

fn perturb_normal_dxy_dp(n_6: vec3<f32>, dp1_: vec3<f32>, dp2_: vec3<f32>, uv_4: vec2<f32>, dxy: vec2<f32>) -> vec3<f32> {
    var n_7: vec3<f32>;
    var dp1_1: vec3<f32>;
    var dp2_1: vec3<f32>;
    var uv_5: vec2<f32>;
    var dxy_1: vec2<f32>;
    var nz: f32;
    var duv1_: vec2<f32>;
    var duv2_: vec2<f32>;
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
    uv_5 = uv_4;
    dxy_1 = dxy;
    let _e180 = dxy_1;
    let _e181 = dxy_1;
    nz = sqrt(max((1f - dot(_e180, _e181)), 0.01f));
    let _e188 = uv_5;
    let _e189 = dpdx(_e188);
    duv1_ = _e189;
    let _e191 = uv_5;
    let _e192 = dpdy(_e191);
    duv2_ = _e192;
    let _e194 = n_7;
    nh_1 = vec3<f32>(_e194);
    let _e197 = dp2_1;
    let _e198 = nh_1;
    dp2perp = cross(_e197, _e198);
    let _e201 = nh_1;
    let _e202 = dp1_1;
    dp1perp = cross(_e201, _e202);
    let _e205 = dp2perp;
    let _e206 = duv1_;
    let _e209 = dp1perp;
    let _e210 = duv2_;
    T = ((_e205 * _e206.x) + (_e209 * _e210.x));
    let _e215 = dp2perp;
    let _e216 = duv1_;
    let _e219 = dp1perp;
    let _e220 = duv2_;
    B = ((_e215 * _e216.y) + (_e219 * _e220.y));
    let _e225 = T;
    let _e226 = T;
    let _e228 = B;
    let _e229 = B;
    invmax = inverseSqrt((max(dot(_e225, _e226), dot(_e228, _e229)) + 0.00000001f));
    let _e236 = invmax;
    if (_e236 > 1000f) {
        let _e239 = n_7;
        return _e239;
    }
    let _e240 = dxy_1;
    let _e242 = invmax;
    sx = (_e240.x * _e242);
    let _e245 = dxy_1;
    let _e247 = invmax;
    sy = (_e245.y * _e247);
    let _e250 = T;
    let _e251 = sx;
    let _e253 = B;
    let _e254 = sy;
    let _e258 = n_7;
    let _e259 = nz;
    return normalize((vec3<f32>(((_e250 * _e251) + (_e253 * _e254))) + (_e258 * _e259)));
}

fn perturb_normal_dxy(n_8: vec3<f32>, pos: vec3<f32>, uv_6: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_7: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_9 = n_8;
    pos_1 = pos;
    uv_7 = uv_6;
    dxy_3 = dxy_2;
    let _e177 = n_9;
    let _e178 = pos_1;
    let _e179 = dpdx(_e178);
    let _e180 = pos_1;
    let _e181 = dpdy(_e180);
    let _e182 = uv_7;
    let _e183 = dxy_3;
    let _e184 = perturb_normal_dxy_dp(_e177, _e179, _e181, _e182, _e183);
    return _e184;
}

fn perturb_normal(n_10: vec3<f32>, pos_2: vec3<f32>, uv_8: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_11: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_9: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_11 = n_10;
    pos_3 = pos_2;
    uv_9 = uv_8;
    nm_xy_1 = nm_xy;
    let _e177 = n_11;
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
    var n_12: vec3<f32>;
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
    var nm_dxy: vec2<f32>;
    var nm_dx: vec2<f32>;
    var nm_dy: vec2<f32>;
    var _n1_: vec2<f32>;
    var _n2_: vec2<f32>;
    var _n3_: vec2<f32>;
    var dp1_2: vec3<f32>;
    var dp2_2: vec3<f32>;
    var np: vec3<f32>;
    var nm_strength: f32 = 0.78f;
    var sp_b_probe: vec4<f32>;
    var sb_dx: vec2<f32>;
    var sb_dy: vec2<f32>;
    var nm_b_dxy: vec2<f32>;
    var _n1_1: vec2<f32>;
    var _n2_1: vec2<f32>;
    var _n3_1: vec2<f32>;
    var np_b: vec3<f32>;
    var nm_b_dxy_1: vec2<f32>;
    var np_b_1: vec3<f32>;
    var spec_mask: f32 = 1f;
    var has_real_spec: bool;
    var sp_uv: vec2<f32>;
    var sp_sample: vec4<f32>;
    var sp_dx: vec2<f32>;
    var sp_dy: vec2<f32>;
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
    let _e184 = flags;
    if ((kWorldPassMode != 2i) && ((_e184 & kFlagSky) != 0u)) {
        {
            let _e189 = v_position_1;
            let _e191 = draw;
            let _e195 = draw;
            let _e199 = sky_colour(normalize(_e189), normalize(_e191.up.xyz), normalize(_e195.sun.xyz));
            let _e200 = sky_grade(_e199);
            let _e201 = out_rgb(_e200);
            out_color = vec4<f32>(_e201.x, _e201.y, _e201.z, 1f);
            return;
        }
    } else {
        {
            let _e207 = dither_threshold();
            door = _e207;
            let _e209 = draw;
            swap = _e209.sun.w;
            let _e213 = swap;
            if (_e213 < 1.5f) {
                let _e216 = door;
                let _e217 = swap;
                local_13 = (_e216 >= _e217);
            } else {
                let _e219 = swap;
                let _e222 = door;
                let _e223 = swap;
                local_13 = ((_e219 > 2.5f) && (_e222 < (_e223 - 3f)));
            }
            let _e229 = local_13;
            if _e229 {
                discard;
            }
            let _e230 = flags;
            let _e234 = frame;
            if (((_e230 & kFlagBillboard) != 0u) && (_e234.world_fade.y > 0f)) {
                {
                    let _e240 = door;
                    let _e241 = v_fade_1;
                    let _e244 = door;
                    let _e245 = v_fade_1;
                    if ((_e240 >= _e241.x) || (_e244 < _e245.y)) {
                        discard;
                    }
                }
            } else {
                let _e249 = flags;
                let _e258 = frame;
                if (((_e249 & 896u) != 0u) && (_e258.world_fade.y > 0f)) {
                    {
                        let _e264 = v_fade_1;
                        s_5 = _e264.x;
                        let _e267 = v_fade_1;
                        e = _e267.y;
                        let _e270 = flags;
                        if ((_e270 & kFlagLodNear) != 0u) {
                            let _e274 = door;
                            let _e275 = s_5;
                            local_14 = (_e274 < _e275);
                        } else {
                            let _e277 = door;
                            let _e278 = e;
                            let _e280 = flags;
                            let _e284 = door;
                            let _e285 = s_5;
                            local_14 = ((_e277 < _e278) || (((_e280 & kFlagLodFar) != 0u) && (_e284 >= _e285)));
                        }
                        let _e290 = local_14;
                        if _e290 {
                            discard;
                        }
                    }
                }
            }
            let _e293 = flags;
            if ((kWorldPassMode != 2i) && ((_e293 & kFlagUnlitVertexColor) != 0u)) {
                {
                    let _e298 = flags;
                    if ((_e298 & kFlagTextured) != 0u) {
                        {
                            let _e302 = draw;
                            up_led = normalize(_e302.up.xyz);
                            let _e307 = draw;
                            sun_led = normalize(_e307.sun.xyz);
                            let _e312 = frame;
                            t_led = max(_e312.env_basis_x.w, 0f);
                            let _e318 = draw;
                            mask_rep = clamp(_e318.tint.z, 4f, 128f);
                            let _e325 = v_uv0_1;
                            anim_uv = _e325;
                            let _e329 = draw;
                            if (_e329.tint.w < 1.5f) {
                                {
                                    let _e338 = t_led;
                                    if (_e338 < 1.5f) {
                                        {
                                            row_idx = 0i;
                                            let _e344 = t_led;
                                            beat = (1f + (0.3f * exp((-(fract((_e344 / 1.5f))) * 4f))));
                                        }
                                    } else {
                                        let _e354 = t_led;
                                        if (_e354 < 3f) {
                                            {
                                                row_idx = 1i;
                                                let _e360 = t_led;
                                                beat = (1f + (0.3f * exp((-(fract(((_e360 - 1.5f) / 1.5f))) * 4f))));
                                            }
                                        } else {
                                            let _e372 = t_led;
                                            if (_e372 < 4f) {
                                                {
                                                    row_idx = 2i;
                                                    let _e378 = t_led;
                                                    beat = (1.05f + (0.38f * exp((-(fract(_e378)) * 4.5f))));
                                                }
                                            } else {
                                                let _e386 = t_led;
                                                if (_e386 < 5f) {
                                                    {
                                                        row_idx = 3i;
                                                        let _e392 = t_led;
                                                        beat = (1.1f + (0.42f * exp((-(fract(_e392)) * 4.5f))));
                                                    }
                                                } else {
                                                    let _e400 = t_led;
                                                    if (_e400 < 6f) {
                                                        {
                                                            row_idx = 4i;
                                                            let _e406 = t_led;
                                                            beat = (1.15f + (0.48f * exp((-(fract(_e406)) * 4.5f))));
                                                        }
                                                    } else {
                                                        let _e414 = t_led;
                                                        if (_e414 < 10.5f) {
                                                            {
                                                                let _e418 = t_led;
                                                                row_idx = (5i + i32(floor((fract((_e418 * 2.5f)) * 2f))));
                                                                let _e429 = t_led;
                                                                beat = (1.25f + (0.3f * sin((_e429 * 15.707963f))));
                                                            }
                                                        } else {
                                                            {
                                                                row_idx = 7i;
                                                                let _e438 = t_led;
                                                                beat = (0.95f + (0.08f * sin((_e438 * 2.2f))));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e444 = v_uv0_1;
                                    let _e446 = v_uv0_1;
                                    let _e448 = row_idx;
                                    anim_uv = vec2<f32>(_e444.x, fract((_e446.y + (f32(_e448) * 0.125f))));
                                    let _e456 = beat;
                                    emissive_boost = (1.55f * _e456);
                                }
                            } else {
                                {
                                    let _e458 = t_led;
                                    let _e461 = floor((_e458 * 0.75f));
                                    frame_idx = i32((_e461 - (floor((_e461 / 16f)) * 16f)));
                                    let _e469 = frame_idx;
                                    col_i = (_e469 % 8i);
                                    let _e473 = frame_idx;
                                    row_i = (_e473 / 8i);
                                    let _e477 = v_uv0_1;
                                    let _e479 = col_i;
                                    let _e485 = v_uv0_1;
                                    let _e487 = row_i;
                                    anim_uv = vec2<f32>(fract((_e477.x + (f32(_e479) * 0.125f))), fract((_e485.y + (f32(_e487) * 0.5f))));
                                    emissive_boost = 1.3f;
                                }
                            }
                            let _e495 = anim_uv;
                            let _e496 = textureSample(albedo_tex, albedo_smp, _e495);
                            led_rgb = _e496.xyz;
                            let _e499 = flags;
                            if ((_e499 & kFlagVertexBlend) != 0u) {
                                {
                                    let _e503 = v_uv0_1;
                                    let _e504 = mask_rep;
                                    let _e506 = textureSample(layer_b_tex, layer_b_smp, (_e503 * _e504));
                                    mask_rgb = _e506.xyz;
                                    let _e509 = mask_rgb;
                                    mask_luma = clamp(dot(_e509, vec3(0.3333f)), 0f, 1f);
                                    let _e517 = led_rgb;
                                    let _e520 = mask_luma;
                                    led_rgb = (_e517 * mix(0.62f, 1.18f, _e520));
                                }
                            }
                            let _e523 = led_rgb;
                            let _e524 = emissive_boost;
                            let _e526 = draw;
                            led_col = ((_e523 * _e524) * _e526.up.w);
                            let _e531 = led_col;
                            let _e532 = v_position_1;
                            let _e533 = up_led;
                            let _e534 = sun_led;
                            let _e535 = apply_haze(_e531, _e532, _e533, _e534);
                            led_col = _e535;
                            let _e536 = led_col;
                            let _e537 = out_rgb(_e536);
                            if kLinearOut {
                                local_15 = 0f;
                            } else {
                                local_15 = 1f;
                            }
                            let _e541 = local_15;
                            out_color = vec4<f32>(_e537.x, _e537.y, _e537.z, _e541);
                            return;
                        }
                    } else {
                        let _e546 = draw;
                        if (_e546.params.w > 1.5f) {
                            {
                                let _e551 = v_colour_1;
                                t_lo = clamp(((_e551.x - 0.17255f) / 0.58039f), 0f, 1f);
                                let _e565 = t_lo;
                                g_expected = (0.57647f + (0.06667f * _e565));
                                let _e569 = g_expected;
                                let _e570 = v_colour_1;
                                t_hi = clamp(((_e569 - _e570.y) / 0.4902f), 0f, 1f);
                                let _e582 = t_lo;
                                let _e583 = t_hi;
                                u_heat = (0.5f * (_e582 + _e583));
                                let _e607 = srgb_green;
                                let _e608 = srgb_yellow;
                                let _e611 = u_heat;
                                srgb_col = mix(_e607, _e608, vec3(smoothstep(0f, 0.48f, _e611)));
                                let _e616 = srgb_col;
                                let _e617 = srgb_orange;
                                let _e620 = u_heat;
                                srgb_col = mix(_e616, _e617, vec3(smoothstep(0.46f, 0.76f, _e620)));
                                let _e624 = srgb_col;
                                let _e625 = srgb_red;
                                let _e628 = u_heat;
                                srgb_col = mix(_e624, _e625, vec3(smoothstep(0.72f, 1f, _e628)));
                                let _e636 = v_uv0_1;
                                au = abs(_e636.x);
                                let _e640 = v_uv0_1;
                                let _e642 = au;
                                let _e643 = kChevronSweep;
                                chev_s = (_e640.y + (_e642 * _e643));
                                let _e647 = chev_s;
                                let _e648 = kChevronPitch;
                                cell_u = (_e647 / _e648);
                                let _e651 = cell_u;
                                phase = f32(fract(_e651));
                                let _e655 = cell_u;
                                let _e656 = fwidth(_e655);
                                aa_s = max(_e656, 0.012f);
                                let _e660 = v_uv0_1;
                                let _e662 = fwidth(_e660.x);
                                aa_u = f32(max(_e662, 0.014f));
                                let _e669 = aa_u;
                                let _e672 = aa_u;
                                let _e674 = au;
                                lat_ribbon = (1f - smoothstep((0.48f - _e669), (0.94f + _e672), _e674));
                                let _e681 = au;
                                spine_soft = (1f - smoothstep(0f, 0.65f, _e681));
                                let _e685 = au;
                                wing_taper = (_e685 * 0.065f);
                                let _e690 = wing_taper;
                                let _e692 = aa_s;
                                let _e697 = wing_taper;
                                let _e699 = aa_s;
                                let _e703 = phase;
                                back_edge = smoothstep(((0.54f + _e690) - (_e692 * 0.85f)), ((0.59f + _e697) + (_e699 * 0.85f)), _e703);
                                let _e708 = aa_s;
                                let _e713 = aa_s;
                                let _e717 = phase;
                                front_edge = (1f - smoothstep((0.82f - (_e708 * 0.85f)), (0.87f + (_e713 * 0.85f)), _e717));
                                let _e721 = back_edge;
                                let _e722 = front_edge;
                                chev_raw = (_e721 * _e722);
                                let _e727 = aa_s;
                                far_filter = smoothstep(0.18f, 0.48f, _e727);
                                let _e730 = chev_raw;
                                let _e732 = far_filter;
                                chev_mask = mix(_e730, 0.28f, _e732);
                                let _e737 = aa_u;
                                let _e740 = aa_u;
                                let _e742 = au;
                                chev_lat = (1f - smoothstep((0.62f - _e737), (0.9f + _e740), _e742));
                                let _e746 = chev_mask;
                                let _e747 = chev_lat;
                                chev = (_e746 * _e747);
                                let _e752 = phase;
                                let _e754 = front_edge;
                                let _e757 = far_filter;
                                let _e760 = chev_lat;
                                lead_rim = (((smoothstep(0.68f, 0.83f, _e752) * _e754) * (1f - _e757)) * _e760);
                                let _e763 = lead_rim;
                                let _e766 = chev;
                                let _e770 = spine_soft;
                                highlight = clamp((((_e763 * 0.34f) + (_e766 * 0.14f)) + (_e770 * 0.08f)), 0f, 0.45f);
                                let _e778 = srgb_col;
                                let _e779 = srgb_col;
                                let _e788 = highlight;
                                srgb_lit = mix(_e778, min((_e779 + vec3<f32>(0.15f, 0.15f, 0.13f)), vec3(1f)), vec3(_e788));
                                let _e792 = srgb_lit;
                                lin_col = pow(max(_e792, vec3(0f)), vec3(2.2f));
                                let _e802 = frame;
                                tod_gain = mix(1f, 0.74f, clamp(_e802.sky_color.w, 0f, 1f));
                                let _e814 = u_heat;
                                brake_presence = mix(1f, 1.18f, smoothstep(0.45f, 0.9f, _e814));
                                let _e818 = lat_ribbon;
                                let _e821 = spine_soft;
                                ribbon_a = (_e818 * (0.26f + (0.08f * _e821)));
                                let _e826 = chev;
                                chev_a = (_e826 * 0.38f);
                                let _e830 = ribbon_a;
                                let _e831 = chev_a;
                                let _e833 = brake_presence;
                                shape_a = clamp(((_e830 + _e831) * _e833), 0f, 0.78f);
                                let _e839 = shape_a;
                                let _e840 = v_colour_1;
                                a_1 = (_e839 * _e840.w);
                                let _e844 = a_1;
                                if (_e844 > 0.004f) {
                                    let _e847 = lin_col;
                                    let _e848 = draw;
                                    let _e852 = tod_gain;
                                    let _e854 = out_rgb(((_e847 * _e848.up.w) * _e852));
                                    local_16 = _e854;
                                } else {
                                    local_16 = vec3(0f);
                                }
                                let _e858 = local_16;
                                encoded = _e858;
                                let _e860 = encoded;
                                let _e861 = a_1;
                                let _e862 = (_e860 * _e861);
                                let _e863 = a_1;
                                out_color = vec4<f32>(_e862.x, _e862.y, _e862.z, _e863);
                                return;
                            }
                        } else {
                            {
                                let _e868 = v_colour_1;
                                c_9 = pow(_e868.xyz, vec3(2.2f));
                                let _e874 = c_9;
                                let _e875 = draw;
                                let _e879 = out_rgb((_e874 * _e875.up.w));
                                encoded_1 = _e879;
                                let _e881 = v_colour_1;
                                a_2 = _e881.w;
                                let _e884 = encoded_1;
                                let _e885 = a_2;
                                let _e886 = (_e884 * _e885);
                                let _e887 = a_2;
                                out_color = vec4<f32>(_e886.x, _e886.y, _e886.z, _e887);
                                return;
                            }
                        }
                    }
                }
            } else {
                {
                    let _e892 = draw;
                    up_10 = normalize(_e892.up.xyz);
                    let _e897 = draw;
                    sun_8 = normalize(_e897.sun.xyz);
                    let _e902 = frame;
                    let _e905 = v_position_1;
                    to_eye = (_e902.eye.xyz - _e905);
                    let _e908 = to_eye;
                    eye_dist = length(_e908);
                    let _e911 = to_eye;
                    let _e912 = eye_dist;
                    view = vec3<f32>((_e911 / vec3(max(_e912, 0.0001f))));
                    let _e920 = v_normal_1;
                    let _e921 = v_normal_1;
                    if (dot(_e920, _e921) > 0.000001f) {
                        {
                            let _e925 = v_normal_1;
                            n_geom = normalize(_e925);
                        }
                    } else {
                        {
                            let _e927 = v_position_1;
                            let _e928 = dpdx(_e927);
                            let _e929 = v_position_1;
                            let _e930 = dpdy(_e929);
                            fn_ = cross(_e928, _e930);
                            let _e933 = fn_;
                            let _e934 = fn_;
                            if (dot(_e933, _e934) > 0.0000000001f) {
                                let _e938 = fn_;
                                local_17 = vec3<f32>(normalize(_e938));
                            } else {
                                let _e941 = up_10;
                                local_17 = _e941;
                            }
                            let _e943 = local_17;
                            n_geom = _e943;
                        }
                    }
                    let _e944 = blend_2;
                    let _e946 = flags;
                    let _e951 = flags;
                    let _e956 = n_geom;
                    let _e957 = view;
                    if ((((_e944 == kCoverage) || ((_e946 & kFlagAnimFlag) != 0u)) && ((_e951 & kFlagBillboard) == 0u)) && (dot(_e956, _e957) < 0f)) {
                        {
                            let _e962 = n_geom;
                            n_geom = -(_e962);
                        }
                    }
                    let _e964 = frame;
                    if (_e964.sun_color.w >= 0f) {
                        let _e969 = frame;
                        local_18 = _e969.sun_color.xyz;
                    } else {
                        local_18 = kSunColour;
                    }
                    let _e973 = local_18;
                    sun_col = _e973;
                    let _e975 = frame;
                    if (_e975.sun_color.w >= 0f) {
                        let _e980 = frame;
                        local_19 = _e980.sky_color.xyz;
                    } else {
                        local_19 = kSkyColour;
                    }
                    let _e984 = local_19;
                    sky_col = _e984;
                    let _e986 = frame;
                    if (_e986.sun_color.w >= 0f) {
                        let _e991 = frame;
                        local_20 = _e991.ground_color.xyz;
                    } else {
                        local_20 = kGroundColour;
                    }
                    let _e995 = local_20;
                    gnd_col = _e995;
                    let _e997 = frame;
                    if (_e997.sun_color.w >= 0f) {
                        let _e1002 = frame;
                        local_21 = clamp(_e1002.sun_color.w, 0f, 1f);
                    } else {
                        let _e1008 = frame;
                        local_21 = clamp(_e1008.shadow.z, 0f, 1f);
                    }
                    let _e1015 = local_21;
                    shadow_scale = _e1015;
                    let _e1019 = flags;
                    if ((kWorldPassMode == 3i) && ((_e1019 & kFlagWater) != 0u)) {
                        {
                            let _e1024 = frame;
                            t_sec = _e1024.env_basis_x.w;
                            let _e1028 = frame;
                            wind = clamp(max(_e1028.env_basis_y.w, 0.85f), 0.65f, 2.2f);
                            let _e1037 = v_uv1_1;
                            wp = _e1037;
                            let _e1039 = frame;
                            t_x = normalize(_e1039.env_basis_x.xyz);
                            let _e1044 = frame;
                            t_z = normalize(_e1044.env_basis_z.xyz);
                            let _e1051 = eye_dist;
                            dist_atten = (1f / (1f + (_e1051 * 0.01f)));
                            let _e1059 = eye_dist;
                            micro_atten = (1f / (1f + (_e1059 * 0.048f)));
                            let _e1066 = wp;
                            let _e1070 = wp;
                            meander = (0.24f * sin(((_e1066.x * 0.014f) + (_e1070.y * 0.011f))));
                            let _e1079 = meander;
                            f_ang = (0.6f + _e1079);
                            let _e1082 = f_ang;
                            let _e1084 = f_ang;
                            flow_a = vec2<f32>(cos(_e1082), sin(_e1084));
                            let _e1088 = flow_a;
                            let _e1091 = flow_a;
                            flow_b = vec2<f32>(-(_e1088.y), _e1091.x);
                            let _e1100 = flags;
                            if ((_e1100 & kFlagNormalMap) != 0u) {
                                {
                                    let _e1104 = wp;
                                    let _e1107 = flow_a;
                                    let _e1108 = t_sec;
                                    let _e1111 = wind;
                                    wuv_a = ((_e1104 * 0.145f) + (_e1107 * ((_e1108 * 0.044f) * _e1111)));
                                    let _e1124 = wp;
                                    wp_rot = (mat2x2<f32>(vec2<f32>(0.8f, -0.6f), vec2<f32>(0.6f, 0.8f)) * _e1124);
                                    let _e1127 = wp_rot;
                                    let _e1130 = flow_a;
                                    let _e1133 = flow_b;
                                    let _e1137 = t_sec;
                                    let _e1140 = wind;
                                    wuv_b = ((_e1127 * 0.225f) + (((_e1130 * 0.42f) + (_e1133 * 0.78f)) * ((_e1137 * 0.036f) * _e1140)));
                                    let _e1145 = wuv_a;
                                    let _e1146 = textureSample(normal_map_tex, normal_map_smp, _e1145);
                                    nm_a = ((_e1146.xy * 2f) - vec2(1f));
                                    let _e1154 = flags;
                                    if ((_e1154 & kFlagWaterNormalB) != 0u) {
                                        let _e1158 = wuv_b;
                                        let _e1159 = textureSample(layer_b_tex, layer_b_smp, _e1158);
                                        local_22 = ((_e1159.xy * 2f) - vec2(1f));
                                    } else {
                                        let _e1166 = wuv_b;
                                        let _e1167 = textureSample(normal_map_tex, normal_map_smp, _e1166);
                                        local_22 = ((_e1167.xy * 2f) - vec2(1f));
                                    }
                                    let _e1175 = local_22;
                                    nm_b = _e1175;
                                    let _e1177 = grad;
                                    let _e1178 = nm_a;
                                    let _e1181 = nm_b;
                                    let _e1185 = dist_atten;
                                    grad = (_e1177 + (((_e1178 * 0.36f) + (_e1181 * 0.28f)) * _e1185));
                                    let _e1188 = crest;
                                    let _e1189 = nm_a;
                                    let _e1194 = nm_b;
                                    crest = (_e1188 + (clamp((dot(_e1189, vec2<f32>(0.62f, 0.78f)) + dot(_e1194, vec2<f32>(-0.52f, 0.74f))), -1f, 1f) * 0.72f));
                                }
                            } else {
                                {
                                    let _e1208 = flow_a;
                                    let _e1211 = flow_b;
                                    k0_ = ((_e1208 * 0.82f) + (_e1211 * 0.28f));
                                    let _e1216 = flow_b;
                                    let _e1219 = flow_a;
                                    k1_ = ((_e1216 * 1.18f) - (_e1219 * 0.44f));
                                    let _e1224 = wp;
                                    let _e1225 = k0_;
                                    let _e1227 = t_sec;
                                    let _e1230 = wind;
                                    s0_ = (dot(_e1224, _e1225) - ((_e1227 * 1.35f) * _e1230));
                                    let _e1234 = wp;
                                    let _e1235 = k1_;
                                    let _e1237 = t_sec;
                                    let _e1240 = wind;
                                    s1_ = (dot(_e1234, _e1235) - ((_e1237 * 1.78f) * _e1240));
                                    let _e1244 = grad;
                                    let _e1245 = k0_;
                                    let _e1246 = s0_;
                                    let _e1251 = k1_;
                                    let _e1252 = s1_;
                                    let _e1259 = dist_atten;
                                    grad = (_e1244 + (vec2<f32>((((_e1245 * cos(_e1246)) * 0.11f) + ((_e1251 * cos(_e1252)) * 0.088f))) * _e1259));
                                    let _e1262 = crest;
                                    let _e1263 = s0_;
                                    let _e1267 = s1_;
                                    crest = (_e1262 + f32(((sin(_e1263) * 0.45f) + (sin(_e1267) * 0.32f))));
                                }
                            }
                            let _e1274 = flow_a;
                            let _e1277 = flow_b;
                            m1_k = ((_e1274 * 4.8f) + (_e1277 * 2.1f));
                            let _e1282 = flow_b;
                            let _e1285 = flow_a;
                            m2_k = ((_e1282 * 11.5f) - (_e1285 * 6.4f));
                            let _e1290 = wp;
                            let _e1291 = m1_k;
                            let _e1293 = t_sec;
                            let _e1295 = wind;
                            p1_ = (dot(_e1290, _e1291) - (_e1293 * (2.65f * _e1295)));
                            let _e1300 = wp;
                            let _e1301 = m2_k;
                            let _e1303 = t_sec;
                            let _e1305 = wind;
                            p2_ = (dot(_e1300, _e1301) + (_e1303 * (3.85f * _e1305)));
                            let _e1310 = grad;
                            let _e1311 = m1_k;
                            let _e1312 = p1_;
                            let _e1317 = m2_k;
                            let _e1318 = p2_;
                            let _e1325 = micro_atten;
                            grad = (_e1310 + (vec2<f32>(((_e1311 * (cos(_e1312) * 0.013f)) + (_e1317 * (cos(_e1318) * 0.0068f)))) * _e1325));
                            let _e1328 = crest;
                            let _e1329 = p1_;
                            let _e1333 = p2_;
                            crest = (_e1328 + f32(((sin(_e1329) * 0.28f) + (sin(_e1333) * 0.18f))));
                            let _e1340 = n_geom;
                            let _e1341 = t_x;
                            let _e1342 = grad;
                            let _e1345 = t_z;
                            let _e1346 = grad;
                            nw = normalize((_e1340 + ((_e1341 * _e1342.x) + (_e1345 * _e1346.y))));
                            let _e1353 = n_geom;
                            let _e1354 = nw;
                            nw_fres = normalize(mix(_e1353, _e1354, vec3(0.72f)));
                            let _e1360 = nw_fres;
                            let _e1361 = view;
                            nv = clamp(dot(_e1360, _e1361), 0.001f, 1f);
                            let _e1370 = nv;
                            fresnel = (0.02f + (0.98f * pow((1f - _e1370), 5f)));
                            let _e1377 = n_geom;
                            let _e1378 = nw;
                            nw_refl = normalize(mix(_e1377, _e1378, vec3(0.88f)));
                            let _e1384 = view;
                            let _e1386 = nw_refl;
                            r_dir = reflect(-(_e1384), _e1386);
                            let _e1389 = r_dir;
                            let _e1390 = up_10;
                            r_up = dot(_e1389, _e1390);
                            let _e1393 = r_up;
                            if (_e1393 < 0.06f) {
                                {
                                    let _e1396 = r_dir;
                                    let _e1397 = up_10;
                                    let _e1399 = r_up;
                                    r_dir = normalize((_e1396 + (_e1397 * (0.06f - _e1399))));
                                }
                            }
                            let _e1408 = eye_dist;
                            refl_mip = mix(0.15f, 1.1f, smoothstep(14f, 220f, _e1408));
                            let _e1413 = frame;
                            if (_e1413.shadow_far_bias.z > 0.5f) {
                                {
                                    let _e1418 = r_dir;
                                    let _e1419 = render_to_game_dir(_e1418);
                                    let _e1420 = refl_mip;
                                    let _e1421 = textureSampleLevel(environment_tex, environment_smp, _e1419, _e1420);
                                    env_c = _e1421.xyz;
                                    let _e1424 = r_dir;
                                    let _e1425 = up_10;
                                    let _e1426 = sun_8;
                                    let _e1427 = sky_colour(_e1424, _e1425, _e1426);
                                    sky_r = _e1427;
                                    let _e1431 = r_dir;
                                    let _e1432 = up_10;
                                    hor_lift = smoothstep(0.05f, 0.22f, dot(_e1431, _e1432));
                                    let _e1436 = sky_r;
                                    let _e1439 = env_c;
                                    let _e1443 = env_c;
                                    let _e1444 = hor_lift;
                                    refl = mix(mix((_e1436 * 0.72f), _e1439, vec3(0.68f)), _e1443, vec3(_e1444));
                                }
                            } else {
                                {
                                    let _e1447 = r_dir;
                                    let _e1448 = up_10;
                                    let _e1449 = sun_8;
                                    let _e1450 = sky_colour(_e1447, _e1448, _e1449);
                                    refl = _e1450;
                                }
                            }
                            let _e1451 = v_colour_1;
                            shore_a = clamp(_e1451.w, 0f, 1f);
                            let _e1461 = shore_a;
                            let _e1464 = nv;
                            depth_m = (mix(0.22f, 6.2f, smoothstep(0.02f, 0.85f, _e1461)) / max(_e1464, 0.24f));
                            let _e1474 = depth_m;
                            let _e1476 = extinction;
                            transmittance = exp((-(_e1474) * _e1476));
                            let _e1480 = up_10;
                            let _e1481 = sun_8;
                            sun_elev_1 = dot(_e1480, _e1481);
                            let _e1487 = sun_elev_1;
                            sun_above = smoothstep(-0.04f, 0.14f, _e1487);
                            let _e1490 = sun_col;
                            let _e1491 = sun_elev_1;
                            let _e1494 = sun_above;
                            let _e1499 = sky_col;
                            water_illum = max(((_e1490 * ((max(_e1491, 0f) * _e1494) * 0.85f)) + (_e1499 * 1.45f)), vec3(0.0015f));
                            let _e1511 = water_illum;
                            let _e1513 = gnd_col;
                            shallow_tint = ((vec3<f32>(0.065f, 0.215f, 0.195f) * _e1511) + (_e1513 * 0.1f));
                            let _e1522 = water_illum;
                            let _e1524 = sky_col;
                            deep_tint = ((vec3<f32>(0.015f, 0.088f, 0.135f) * _e1522) + (_e1524 * 0.12f));
                            let _e1529 = deep_tint;
                            let _e1530 = shallow_tint;
                            let _e1531 = transmittance;
                            body_col = mix(_e1529, _e1530, _e1531);
                            let _e1534 = view;
                            let _e1535 = sun_8;
                            let _e1537 = nw;
                            sss_ang = pow(clamp(dot(_e1534, (-(_e1535) + (_e1537 * 0.35f))), 0f, 1f), 3.2f);
                            let _e1548 = crest;
                            crest_mask = clamp(((_e1548 * 0.5f) + 0.5f), 0f, 1f);
                            let _e1557 = body_col;
                            let _e1562 = sun_col;
                            let _e1564 = sss_ang;
                            let _e1565 = crest_mask;
                            let _e1569 = sun_above;
                            body_col = (_e1557 + ((vec3<f32>(0.024f, 0.115f, 0.112f) * _e1562) * (((_e1564 * _e1565) * 0.42f) * _e1569)));
                            let _e1573 = view;
                            let _e1574 = sun_8;
                            h_w = normalize((_e1573 + _e1574));
                            let _e1578 = nw;
                            let _e1579 = h_w;
                            nh_2 = max(dot(_e1578, _e1579), 0f);
                            let _e1584 = nw;
                            let _e1585 = sun_8;
                            nl_w = max(dot(_e1584, _e1585), 0f);
                            let _e1594 = nh_2;
                            let _e1595 = nh_2;
                            let _e1597 = a1_1;
                            d_g1_ = (((_e1594 * _e1595) * (_e1597 - 1f)) + 1f);
                            let _e1604 = a1_1;
                            let _e1606 = d_g1_;
                            let _e1608 = d_g1_;
                            ggx_glint = f32(((_e1604 / max(((3.1415927f * _e1606) * _e1608), 0.00001f)) * 0.135f));
                            let _e1621 = nh_2;
                            let _e1622 = nh_2;
                            let _e1624 = a2_1;
                            d_g2_ = (((_e1621 * _e1622) * (_e1624 - 1f)) + 1f);
                            let _e1631 = a2_1;
                            let _e1633 = d_g2_;
                            let _e1635 = d_g2_;
                            ggx_sheen = f32(((_e1631 / max(((3.1415927f * _e1633) * _e1635), 0.00001f)) * 0.055f));
                            let _e1644 = shadow_scale;
                            if (_e1644 > 0.001f) {
                                let _e1648 = v_position_1;
                                let _e1649 = n_geom;
                                let _e1650 = sun_shadow_pcf(_e1648, _e1649);
                                let _e1651 = shadow_scale;
                                local_23 = mix(1f, _e1650, _e1651);
                            } else {
                                local_23 = 1f;
                            }
                            let _e1655 = local_23;
                            shade_w = _e1655;
                            let _e1657 = sun_col;
                            let _e1658 = ggx_glint;
                            let _e1659 = ggx_sheen;
                            let _e1662 = nl_w;
                            let _e1664 = shade_w;
                            let _e1666 = sun_above;
                            spec_col = ((((_e1657 * (_e1658 + _e1659)) * _e1662) * _e1664) * _e1666);
                            let _e1669 = body_col;
                            let _e1670 = refl;
                            let _e1671 = fresnel;
                            let _e1681 = spec_col;
                            w_col = (mix(_e1669, _e1670, vec3(clamp(((_e1671 * 0.78f) + 0.06f), 0.06f, 0.84f))) + _e1681);
                            let _e1687 = shore_a;
                            let _e1692 = shore_a;
                            shore_zone = ((1f - smoothstep(0.05f, 0.58f, _e1687)) * smoothstep(0f, 0.04f, _e1692));
                            let _e1699 = n_geom;
                            let _e1700 = up_10;
                            rapids_slope = (1f - smoothstep(0.945f, 0.992f, abs(dot(_e1699, _e1700))));
                            let _e1706 = shore_zone;
                            let _e1707 = rapids_slope;
                            foam_drive = max(_e1706, (_e1707 * 0.95f));
                            let _e1714 = foam_drive;
                            if (_e1714 > 0.005f) {
                                {
                                    let _e1717 = wp;
                                    let _e1720 = flow_a;
                                    let _e1721 = t_sec;
                                    flow_uv = ((_e1717 * 0.45f) + (_e1720 * (_e1721 * 1.15f)));
                                    let _e1729 = t_sec;
                                    let _e1732 = shore_a;
                                    let _e1736 = wp;
                                    let _e1737 = flow_a;
                                    lap = f32((0.5f + (0.5f * sin((((_e1729 * 2.4f) - (_e1732 * 14f)) + (dot(_e1736, _e1737) * 0.85f))))));
                                    let _e1747 = flow_uv;
                                    let _e1750 = sky_noise((_e1747 * 4.5f));
                                    foam_a = _e1750;
                                    let _e1752 = wp;
                                    let _e1755 = flow_a;
                                    let _e1756 = t_sec;
                                    let _e1765 = sky_noise((((_e1752 * 1.65f) + (_e1755 * (_e1756 * 1.85f))) + vec2<f32>(3.1f, 7.4f)));
                                    foam_b = _e1765;
                                    let _e1767 = foam_a;
                                    let _e1770 = foam_b;
                                    foam_tex = ((_e1767 * 0.58f) + (_e1770 * 0.42f));
                                    let _e1777 = foam_tex;
                                    let _e1780 = lap;
                                    let _e1784 = foam_drive;
                                    let _e1788 = crest;
                                    let _e1793 = foam_drive;
                                    foam_band = (smoothstep(0.4f, 0.74f, ((((_e1777 * 0.66f) + (_e1780 * 0.22f)) + (_e1784 * 0.36f)) + (_e1788 * 0.12f))) * _e1793);
                                    let _e1795 = sky_col;
                                    let _e1798 = sun_col;
                                    let _e1800 = shade_w;
                                    let _e1802 = sun_above;
                                    foam_col = (((_e1795 * 0.9f) + (_e1798 * ((0.48f * _e1800) * _e1802))) * 1.15f);
                                    let _e1809 = w_col;
                                    let _e1810 = foam_col;
                                    let _e1811 = foam_band;
                                    w_col = mix(_e1809, _e1810, vec3(clamp((_e1811 * 0.72f), 0f, 0.82f)));
                                }
                            }
                            let _e1819 = w_col;
                            let _e1820 = draw;
                            w_col = (_e1819 * _e1820.up.w);
                            let _e1824 = w_col;
                            let _e1825 = v_position_1;
                            let _e1826 = up_10;
                            let _e1827 = sun_8;
                            let _e1828 = apply_haze(_e1824, _e1825, _e1826, _e1827);
                            w_col = _e1828;
                            let _e1829 = w_col;
                            let _e1830 = out_rgb(_e1829);
                            w_enc = _e1830;
                            let _e1833 = transmittance;
                            depth_opac = (1f - _e1833.x);
                            let _e1837 = shore_a;
                            if (_e1837 < 0.985f) {
                                let _e1842 = shore_a;
                                local_24 = smoothstep(0f, 0.18f, _e1842);
                            } else {
                                local_24 = 1f;
                            }
                            let _e1846 = local_24;
                            edge_feather = _e1846;
                            let _e1848 = shore_a;
                            let _e1852 = fresnel;
                            let _e1855 = depth_opac;
                            let _e1859 = foam_band;
                            let _e1867 = edge_feather;
                            wa = clamp((mix((_e1848 * 0.72f), 0.94f, clamp((((_e1852 * 0.55f) + (_e1855 * 0.65f)) + (_e1859 * 0.45f)), 0f, 1f)) * _e1867), 0f, 0.96f);
                            let _e1873 = blend_2;
                            let _e1875 = wa;
                            if ((_e1873 == kAlpha) && (_e1875 < 0.02f)) {
                                discard;
                            }
                            let _e1879 = blend_2;
                            if (_e1879 == kAlpha) {
                                let _e1881 = w_enc;
                                let _e1882 = wa;
                                let _e1883 = (_e1881 * _e1882);
                                let _e1884 = wa;
                                local_25 = vec4<f32>(_e1883.x, _e1883.y, _e1883.z, _e1884);
                            } else {
                                let _e1889 = w_enc;
                                local_25 = vec4<f32>(_e1889.x, _e1889.y, _e1889.z, 1f);
                            }
                            let _e1896 = local_25;
                            out_color = _e1896;
                            return;
                        }
                    } else {
                        {
                            let _e1912 = v_uv0_1;
                            let _e1913 = draw;
                            uv_b_saved = (_e1912 * _e1913.tint.zw);
                            let _e1929 = flags;
                            if ((_e1929 & kFlagTextured) != 0u) {
                                {
                                    let _e1940 = frame;
                                    hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e1940.shadow_bias.z > 0.5f));
                                    let _e1947 = hex_global;
                                    let _e1948 = flags;
                                    let _e1956 = flags;
                                    let _e1964 = n_geom;
                                    let _e1965 = up_10;
                                    hex_eligible = (((_e1947 && ((_e1948 & 12u) != 0u)) && ((_e1956 & 1048608u) == 0u)) && (abs(dot(_e1964, _e1965)) > 0.78f));
                                    let _e1972 = hex_eligible;
                                    let _e1973 = eye_dist;
                                    use_hex = (_e1972 && (_e1973 < 220f));
                                    let _e1977 = v_uv0_1;
                                    let _e1978 = draw;
                                    uv_a = (_e1977 * _e1978.tint.xy);
                                    let _e1983 = hex_global;
                                    if _e1983 {
                                        {
                                            let _e1984 = uv_a;
                                            let _e1985 = dpdx(_e1984);
                                            uv_a_dx = _e1985;
                                            let _e1987 = uv_a;
                                            let _e1988 = dpdy(_e1987);
                                            uv_a_dy = _e1988;
                                            let _e1990 = use_hex;
                                            if _e1990 {
                                                {
                                                    loop {
                                                        {
                                                            let _e1992 = uv_a;
                                                            let _e1995 = hex_tile_setup(_e1992, (&_bw));
                                                            hex_a = _e1995;
                                                            let _e1996 = hex_a;
                                                            let _e1998 = hex_a;
                                                            let _e2000 = uv_a_dx;
                                                            let _e2001 = hex_rot_v(_e1998.cs1_, _e2000);
                                                            let _e2002 = hex_a;
                                                            let _e2004 = uv_a_dy;
                                                            let _e2005 = hex_rot_v(_e2002.cs1_, _e2004);
                                                            let _e2006 = textureSampleGrad(albedo_tex, albedo_smp, _e1996.uv1_, _e2001, _e2005);
                                                            _c1_ = _e2006;
                                                            let _e2008 = hex_a;
                                                            let _e2010 = hex_a;
                                                            let _e2012 = uv_a_dx;
                                                            let _e2013 = hex_rot_v(_e2010.cs2_, _e2012);
                                                            let _e2014 = hex_a;
                                                            let _e2016 = uv_a_dy;
                                                            let _e2017 = hex_rot_v(_e2014.cs2_, _e2016);
                                                            let _e2018 = textureSampleGrad(albedo_tex, albedo_smp, _e2008.uv2_, _e2013, _e2017);
                                                            _c2_ = _e2018;
                                                            let _e2020 = hex_a;
                                                            let _e2022 = hex_a;
                                                            let _e2024 = uv_a_dx;
                                                            let _e2025 = hex_rot_v(_e2022.cs3_, _e2024);
                                                            let _e2026 = hex_a;
                                                            let _e2028 = uv_a_dy;
                                                            let _e2029 = hex_rot_v(_e2026.cs3_, _e2028);
                                                            let _e2030 = textureSampleGrad(albedo_tex, albedo_smp, _e2020.uv3_, _e2025, _e2029);
                                                            _c3_ = _e2030;
                                                            let _e2032 = _c1_;
                                                            let _e2033 = _c2_;
                                                            let _e2034 = _c3_;
                                                            let _e2035 = _bw;
                                                            let _e2036 = hex_tile_weights(_e2032, _e2033, _e2034, _e2035);
                                                            hex_w_a = _e2036;
                                                            let _e2037 = _c1_;
                                                            let _e2038 = hex_w_a;
                                                            let _e2041 = _c2_;
                                                            let _e2042 = hex_w_a;
                                                            let _e2046 = _c3_;
                                                            let _e2047 = hex_w_a;
                                                            t = (((_e2037 * _e2038.x) + (_e2041 * _e2042.y)) + (_e2046 * _e2047.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2053 = uv_a;
                                                    let _e2054 = uv_a_dx;
                                                    let _e2055 = uv_a_dy;
                                                    let _e2056 = textureSampleGrad(albedo_tex, albedo_smp, _e2053, _e2054, _e2055);
                                                    t = _e2056;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e2057 = uv_a;
                                            let _e2058 = textureSample(albedo_tex, albedo_smp, _e2057);
                                            t = _e2058;
                                        }
                                    }
                                    let _e2061 = flags;
                                    if ((kWorldPassMode != 2i) && ((_e2061 & 12u) != 0u)) {
                                        {
                                            let _e2069 = v_uv0_1;
                                            let _e2070 = draw;
                                            uv_b = (_e2069 * _e2070.tint.zw);
                                            let _e2075 = uv_b;
                                            uv_b_saved = _e2075;
                                            let _e2077 = hex_global;
                                            if _e2077 {
                                                {
                                                    let _e2078 = uv_b;
                                                    let _e2079 = dpdx(_e2078);
                                                    uv_b_dx = _e2079;
                                                    let _e2081 = uv_b;
                                                    let _e2082 = dpdy(_e2081);
                                                    uv_b_dy = _e2082;
                                                    let _e2084 = use_hex;
                                                    if _e2084 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e2086 = uv_b;
                                                                    let _e2089 = hex_tile_setup(_e2086, (&_bw_1));
                                                                    hex_b = _e2089;
                                                                    let _e2090 = hex_b;
                                                                    let _e2092 = hex_b;
                                                                    let _e2094 = uv_b_dx;
                                                                    let _e2095 = hex_rot_v(_e2092.cs1_, _e2094);
                                                                    let _e2096 = hex_b;
                                                                    let _e2098 = uv_b_dy;
                                                                    let _e2099 = hex_rot_v(_e2096.cs1_, _e2098);
                                                                    let _e2100 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2090.uv1_, _e2095, _e2099);
                                                                    _c1_1 = _e2100;
                                                                    let _e2102 = hex_b;
                                                                    let _e2104 = hex_b;
                                                                    let _e2106 = uv_b_dx;
                                                                    let _e2107 = hex_rot_v(_e2104.cs2_, _e2106);
                                                                    let _e2108 = hex_b;
                                                                    let _e2110 = uv_b_dy;
                                                                    let _e2111 = hex_rot_v(_e2108.cs2_, _e2110);
                                                                    let _e2112 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2102.uv2_, _e2107, _e2111);
                                                                    _c2_1 = _e2112;
                                                                    let _e2114 = hex_b;
                                                                    let _e2116 = hex_b;
                                                                    let _e2118 = uv_b_dx;
                                                                    let _e2119 = hex_rot_v(_e2116.cs3_, _e2118);
                                                                    let _e2120 = hex_b;
                                                                    let _e2122 = uv_b_dy;
                                                                    let _e2123 = hex_rot_v(_e2120.cs3_, _e2122);
                                                                    let _e2124 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2114.uv3_, _e2119, _e2123);
                                                                    _c3_1 = _e2124;
                                                                    let _e2126 = _c1_1;
                                                                    let _e2127 = _c2_1;
                                                                    let _e2128 = _c3_1;
                                                                    let _e2129 = _bw_1;
                                                                    let _e2130 = hex_tile_weights(_e2126, _e2127, _e2128, _e2129);
                                                                    hex_w_b = _e2130;
                                                                    let _e2131 = _c1_1;
                                                                    let _e2132 = hex_w_b;
                                                                    let _e2135 = _c2_1;
                                                                    let _e2136 = hex_w_b;
                                                                    let _e2140 = _c3_1;
                                                                    let _e2141 = hex_w_b;
                                                                    b = (((_e2131 * _e2132.x) + (_e2135 * _e2136.y)) + (_e2140 * _e2141.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2147 = uv_b;
                                                            let _e2148 = uv_b_dx;
                                                            let _e2149 = uv_b_dy;
                                                            let _e2150 = textureSampleGrad(layer_b_tex, layer_b_smp, _e2147, _e2148, _e2149);
                                                            b = _e2150;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2151 = uv_b;
                                                    let _e2152 = textureSample(layer_b_tex, layer_b_smp, _e2151);
                                                    b = _e2152;
                                                }
                                            }
                                            let _e2153 = flags;
                                            if ((_e2153 & kFlagSplat) != 0u) {
                                                {
                                                    let _e2157 = v_uv1_1;
                                                    let _e2158 = textureSample(splat_map_tex, splat_map_smp, _e2157);
                                                    sp = _e2158;
                                                    let _e2160 = sp;
                                                    layer_b_w = clamp(_e2160.x, 0f, 1f);
                                                    let _e2165 = t;
                                                    let _e2166 = b;
                                                    let _e2167 = layer_b_w;
                                                    t = mix(_e2165, _e2166, vec4(_e2167));
                                                    let _e2170 = flags;
                                                    if ((_e2170 & kFlagLayerC) != 0u) {
                                                        {
                                                            let _e2174 = draw;
                                                            tc = unpack2x16float(bitcast<u32>(_e2174.params.w));
                                                            let _e2180 = tc;
                                                            if (abs(_e2180.x) < 0.0001f) {
                                                                let _e2186 = draw;
                                                                tc.x = _e2186.tint.z;
                                                            }
                                                            let _e2189 = tc;
                                                            if (abs(_e2189.y) < 0.0001f) {
                                                                let _e2195 = draw;
                                                                tc.y = _e2195.tint.w;
                                                            }
                                                            let _e2198 = v_uv0_1;
                                                            let _e2199 = tc;
                                                            uv_c = (_e2198 * _e2199);
                                                            let _e2203 = hex_global;
                                                            if _e2203 {
                                                                {
                                                                    let _e2204 = uv_c;
                                                                    let _e2205 = dpdx(_e2204);
                                                                    uv_c_dx = _e2205;
                                                                    let _e2207 = uv_c;
                                                                    let _e2208 = dpdy(_e2207);
                                                                    uv_c_dy = _e2208;
                                                                    let _e2210 = use_hex;
                                                                    if _e2210 {
                                                                        {
                                                                            loop {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e2214 = uv_c;
                                                                                            let _e2217 = hex_tile_setup(_e2214, (&_bw_2));
                                                                                            _hs = _e2217;
                                                                                            let _e2218 = _hs;
                                                                                            let _e2220 = _hs;
                                                                                            let _e2222 = uv_c_dx;
                                                                                            let _e2223 = hex_rot_v(_e2220.cs1_, _e2222);
                                                                                            let _e2224 = _hs;
                                                                                            let _e2226 = uv_c_dy;
                                                                                            let _e2227 = hex_rot_v(_e2224.cs1_, _e2226);
                                                                                            let _e2228 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2218.uv1_, _e2223, _e2227);
                                                                                            _c1_2 = _e2228;
                                                                                            let _e2230 = _hs;
                                                                                            let _e2232 = _hs;
                                                                                            let _e2234 = uv_c_dx;
                                                                                            let _e2235 = hex_rot_v(_e2232.cs2_, _e2234);
                                                                                            let _e2236 = _hs;
                                                                                            let _e2238 = uv_c_dy;
                                                                                            let _e2239 = hex_rot_v(_e2236.cs2_, _e2238);
                                                                                            let _e2240 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2230.uv2_, _e2235, _e2239);
                                                                                            _c2_2 = _e2240;
                                                                                            let _e2242 = _hs;
                                                                                            let _e2244 = _hs;
                                                                                            let _e2246 = uv_c_dx;
                                                                                            let _e2247 = hex_rot_v(_e2244.cs3_, _e2246);
                                                                                            let _e2248 = _hs;
                                                                                            let _e2250 = uv_c_dy;
                                                                                            let _e2251 = hex_rot_v(_e2248.cs3_, _e2250);
                                                                                            let _e2252 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2242.uv3_, _e2247, _e2251);
                                                                                            _c3_2 = _e2252;
                                                                                            let _e2254 = _c1_2;
                                                                                            let _e2255 = _c2_2;
                                                                                            let _e2256 = _c3_2;
                                                                                            let _e2257 = _bw_2;
                                                                                            let _e2258 = hex_tile_weights(_e2254, _e2255, _e2256, _e2257);
                                                                                            _hw = _e2258;
                                                                                            let _e2259 = _c1_2;
                                                                                            let _e2260 = _hw;
                                                                                            let _e2263 = _c2_2;
                                                                                            let _e2264 = _hw;
                                                                                            let _e2268 = _c3_2;
                                                                                            let _e2269 = _hw;
                                                                                            c_10 = (((_e2259 * _e2260.x) + (_e2263 * _e2264.y)) + (_e2268 * _e2269.z));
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
                                                                            let _e2277 = uv_c;
                                                                            let _e2278 = uv_c_dx;
                                                                            let _e2279 = uv_c_dy;
                                                                            let _e2280 = textureSampleGrad(layer_c_tex, layer_c_smp, _e2277, _e2278, _e2279);
                                                                            c_10 = _e2280;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2281 = uv_c;
                                                                    let _e2282 = textureSample(layer_c_tex, layer_c_smp, _e2281);
                                                                    c_10 = _e2282;
                                                                }
                                                            }
                                                            let _e2283 = sp;
                                                            let _e2287 = c_10;
                                                            wc = clamp((_e2283.y * mix(0.45f, 1f, _e2287.w)), 0f, 1f);
                                                            let _e2295 = wc;
                                                            layer_c_w = _e2295;
                                                            let _e2296 = t;
                                                            let _e2297 = c_10;
                                                            let _e2298 = wc;
                                                            t = mix(_e2296, _e2297, vec4(_e2298));
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e2305 = eye_dist;
                                                    let _e2310 = flags;
                                                    let _e2315 = flags;
                                                    if (((!(kEnvProbe) && (!(kMobileFast) || (_e2305 < 50f))) && ((_e2310 & kFlagRoad) != 0u)) && ((_e2315 & kFlagRoadNoise) != 0u)) {
                                                        {
                                                            let _e2320 = v_uv0_1;
                                                            let _e2323 = textureSample(splat_map_tex, splat_map_smp, (_e2320 * 0.5f));
                                                            road_noise_luma = dot(_e2323.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                            let _e2330 = road_noise_luma;
                                                            noise_edge = ((_e2330 - 0.5f) * 0.3f);
                                                        }
                                                    }
                                                    let _e2335 = v_colour_1;
                                                    raw_b = clamp(_e2335.x, 0f, 1f);
                                                    let _e2343 = raw_b;
                                                    let _e2348 = raw_b;
                                                    edge_mask_b = (smoothstep(0f, 0.12f, _e2343) * (1f - smoothstep(0.88f, 1f, _e2348)));
                                                    let _e2353 = raw_b;
                                                    let _e2354 = noise_edge;
                                                    let _e2355 = edge_mask_b;
                                                    layer_b_w = clamp((_e2353 + (_e2354 * _e2355)), 0f, 1f);
                                                    let _e2361 = t;
                                                    let _e2362 = b;
                                                    let _e2363 = layer_b_w;
                                                    t = mix(_e2361, _e2362, vec4(_e2363));
                                                    let _e2366 = flags;
                                                    let _e2370 = flags;
                                                    if (((_e2366 & kFlagRoad) != 0u) && ((_e2370 & kFlagLayerC) != 0u)) {
                                                        {
                                                            let _e2375 = draw;
                                                            tc_1 = unpack2x16float(bitcast<u32>(_e2375.params.w));
                                                            let _e2381 = tc_1;
                                                            if (abs(_e2381.x) < 0.0001f) {
                                                                let _e2387 = draw;
                                                                tc_1.x = _e2387.tint.z;
                                                            }
                                                            let _e2390 = tc_1;
                                                            if (abs(_e2390.y) < 0.0001f) {
                                                                let _e2396 = draw;
                                                                tc_1.y = _e2396.tint.w;
                                                            }
                                                            let _e2399 = v_uv0_1;
                                                            let _e2400 = tc_1;
                                                            let _e2402 = textureSample(layer_c_tex, layer_c_smp, (_e2399 * _e2400));
                                                            c_11 = _e2402;
                                                            let _e2404 = v_colour_1;
                                                            raw_c = clamp(_e2404.y, 0f, 1f);
                                                            let _e2412 = raw_c;
                                                            let _e2417 = raw_c;
                                                            edge_mask_c = (smoothstep(0f, 0.12f, _e2412) * (1f - smoothstep(0.88f, 1f, _e2417)));
                                                            let _e2422 = raw_c;
                                                            let _e2423 = noise_edge;
                                                            let _e2424 = edge_mask_c;
                                                            layer_c_w = clamp((_e2422 + (_e2423 * _e2424)), 0f, 1f);
                                                            let _e2430 = t;
                                                            let _e2431 = c_11;
                                                            let _e2432 = layer_c_w;
                                                            t = mix(_e2430, _e2431, vec4(_e2432));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e2439 = flags;
                                    if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e2439 & kFlagRoad) != 0u)) {
                                        {
                                            let _e2444 = flags;
                                            let _e2449 = eye_dist;
                                            if (((_e2444 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e2449 < 50f))) {
                                                {
                                                    let _e2454 = road_noise_luma;
                                                    if (_e2454 >= 0f) {
                                                        let _e2457 = road_noise_luma;
                                                        local_26 = _e2457;
                                                    } else {
                                                        let _e2458 = v_uv0_1;
                                                        let _e2461 = textureSample(splat_map_tex, splat_map_smp, (_e2458 * 0.5f));
                                                        local_26 = dot(_e2461.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                    }
                                                    let _e2469 = local_26;
                                                    rn_spec = _e2469;
                                                    let _e2471 = road_spec_mod;
                                                    let _e2474 = rn_spec;
                                                    road_spec_mod = (_e2471 * mix(0.88f, 1.12f, _e2474));
                                                }
                                            }
                                            let _e2477 = flags;
                                            let _e2482 = eye_dist;
                                            if (((_e2477 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e2482 < 85f))) {
                                                {
                                                    let _e2487 = v_uv1_1;
                                                    let _e2488 = textureSample(spec_map_tex, spec_map_smp, _e2487);
                                                    r_mod = _e2488.xyz;
                                                    let _e2491 = t;
                                                    let _e2493 = t;
                                                    let _e2499 = r_mod;
                                                    let _e2506 = (_e2493.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e2499), vec3(0.75f), vec3(1.22f)));
                                                    t.x = _e2506.x;
                                                    t.y = _e2506.y;
                                                    t.z = _e2506.z;
                                                    let _e2513 = road_spec_mod;
                                                    let _e2516 = r_mod;
                                                    road_spec_mod = (_e2513 * mix(0.86f, 1.14f, dot(_e2516, vec3(0.3333f))));
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                let _e2522 = flags;
                                if ((_e2522 & kFlagVertexLit) != 0u) {
                                    {
                                        let _e2526 = v_colour_1;
                                        let _e2531 = draw;
                                        let _e2534 = (pow(_e2526.xyz, vec3(2.2f)) * _e2531.tint.xyz);
                                        let _e2535 = v_colour_1;
                                        t = vec4<f32>(_e2534.x, _e2534.y, _e2534.z, _e2535.w);
                                    }
                                } else {
                                    {
                                        let _e2541 = draw;
                                        let _e2543 = _e2541.tint.xyz;
                                        t = vec4<f32>(_e2543.x, _e2543.y, _e2543.z, 1f);
                                    }
                                }
                            }
                            let _e2551 = blend_2;
                            if ((kWorldPassMode == 3i) && (_e2551 == kAdditive)) {
                                {
                                    let _e2554 = t;
                                    add_col = _e2554;
                                    let _e2556 = flags;
                                    let _e2560 = flags;
                                    let _e2565 = flags;
                                    if ((((_e2556 & kFlagTextured) != 0u) && ((_e2560 & kFlagVertexBlend) != 0u)) && ((_e2565 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e2570 = frame;
                                            t_sec_1 = _e2570.env_basis_x.w;
                                            let _e2574 = v_uv0_1;
                                            let _e2575 = draw;
                                            base_uv = (_e2574 * _e2575.tint.xy);
                                            let _e2580 = base_uv;
                                            let _e2582 = t_sec_1;
                                            let _e2588 = textureSample(albedo_tex, albedo_smp, (_e2580 + vec2<f32>(0f, (-(_e2582) * 0.78f))));
                                            f1_ = _e2588;
                                            let _e2590 = base_uv;
                                            let _e2596 = t_sec_1;
                                            let _e2602 = textureSample(albedo_tex, albedo_smp, ((_e2590 * vec2<f32>(1.12f, 0.92f)) + vec2<f32>(0.17f, (-(_e2596) * 1.24f))));
                                            f2_ = _e2602;
                                            let _e2604 = f1_;
                                            let _e2606 = f2_;
                                            let _e2610 = mix(_e2604.xyz, _e2606.xyz, vec3(0.42f));
                                            let _e2611 = f1_;
                                            let _e2613 = f2_;
                                            add_col = vec4<f32>(_e2610.x, _e2610.y, _e2610.z, clamp(max(_e2611.w, (_e2613.w * 0.85f)), 0f, 1f));
                                            let _e2625 = v_uv0_1;
                                            let _e2626 = draw;
                                            let _e2631 = t_sec_1;
                                            let _e2637 = textureSample(layer_b_tex, layer_b_smp, ((_e2625 * _e2626.tint.zw) + vec2<f32>(0f, (-(_e2631) * 0.45f))));
                                            op = _e2637;
                                            let _e2640 = add_col;
                                            let _e2642 = op;
                                            if (_e2642.w < 0.99f) {
                                                let _e2646 = op;
                                                local_27 = _e2646.w;
                                            } else {
                                                let _e2648 = op;
                                                local_27 = dot(_e2648.xyz, vec3(0.3333f));
                                            }
                                            let _e2654 = local_27;
                                            add_col.w = (_e2640.w * clamp(_e2654, 0f, 1f));
                                            let _e2662 = up_10;
                                            let _e2663 = sun_8;
                                            sun_above_a = smoothstep(-0.04f, 0.16f, dot(_e2662, _e2663));
                                            let _e2667 = sky_col;
                                            let _e2670 = sun_col;
                                            let _e2672 = sun_above_a;
                                            foam_lit = ((_e2667 * 0.78f) + (_e2670 * (0.48f * _e2672)));
                                            let _e2677 = add_col;
                                            let _e2679 = add_col;
                                            let _e2681 = foam_lit;
                                            let _e2687 = (_e2679.xyz * clamp(_e2681, vec3(0.04f), vec3(1.15f)));
                                            add_col.x = _e2687.x;
                                            add_col.y = _e2687.y;
                                            add_col.z = _e2687.z;
                                        }
                                    }
                                    let _e2694 = add_col;
                                    let _e2696 = add_col;
                                    let _e2699 = v_colour_1;
                                    let _e2702 = draw;
                                    let _e2706 = v_position_1;
                                    let _e2707 = up_10;
                                    let _e2708 = haze_transmittance(_e2706, _e2707);
                                    add_lin = ((((_e2694.xyz * _e2696.w) * _e2699.w) * _e2702.up.w) * _e2708);
                                    let _e2711 = add_lin;
                                    let _e2712 = out_rgb(_e2711);
                                    out_color = vec4<f32>(_e2712.x, _e2712.y, _e2712.z, 0f);
                                    return;
                                }
                            } else {
                                {
                                    let _e2723 = blend_2;
                                    if (((kWorldPassMode == 2i) || (kWorldPassMode == 3i)) && (_e2723 == kCoverage)) {
                                        {
                                            let _e2726 = t;
                                            let _e2728 = fwidth(_e2726.w);
                                            a_fw = clamp(max(_e2728, 0.0001f), 0.015f, 0.16f);
                                            let _e2735 = t;
                                            if (_e2735.w >= 0.85f) {
                                                local_28 = 1f;
                                            } else {
                                                let _e2740 = t;
                                                let _e2744 = a_fw;
                                                local_28 = clamp((((_e2740.w - 0.42f) / _e2744) + 0.5f), 0f, 1f);
                                            }
                                            let _e2752 = local_28;
                                            a2c_alpha = _e2752;
                                            let _e2753 = flags;
                                            let _e2757 = t;
                                            let _e2762 = a2c_alpha;
                                            if ((((_e2753 & kFlagAlphaTest) != 0u) && (_e2757.w < 0.42f)) || (_e2762 <= 0.004f)) {
                                                discard;
                                            }
                                        }
                                    }
                                    let _e2766 = flags;
                                    if ((_e2766 & kFlagBillboard) != 0u) {
                                        let _e2770 = t;
                                        let _e2772 = t;
                                        let _e2775 = v_colour_1;
                                        let _e2784 = (_e2772.xyz * (1.85f * pow(max(_e2775.xyz, vec3(0f)), vec3(1.35f))));
                                        t.x = _e2784.x;
                                        t.y = _e2784.y;
                                        t.z = _e2784.z;
                                    }
                                    let _e2791 = n_geom;
                                    n_12 = _e2791;
                                    let _e2796 = flags;
                                    let _e2801 = flags;
                                    let _e2806 = draw;
                                    if (((!(kEnvProbe) && ((_e2796 & kFlagNormalMap) != 0u)) && ((_e2801 & kFlagBillboard) == 0u)) && (_e2806.params.z < 0.5f)) {
                                        {
                                            if kMobileFast {
                                                let _e2812 = flags;
                                                if ((_e2812 & kFlagRoad) != 0u) {
                                                    local_29 = 55f;
                                                } else {
                                                    local_29 = 45f;
                                                }
                                                let _e2819 = local_29;
                                                local_31 = _e2819;
                                            } else {
                                                let _e2820 = flags;
                                                if ((_e2820 & kFlagRoad) != 0u) {
                                                    local_30 = 95f;
                                                } else {
                                                    local_30 = 75f;
                                                }
                                                let _e2827 = local_30;
                                                local_31 = _e2827;
                                            }
                                            let _e2829 = local_31;
                                            nm_near = _e2829;
                                            if kMobileFast {
                                                let _e2831 = flags;
                                                if ((_e2831 & kFlagRoad) != 0u) {
                                                    local_32 = 95f;
                                                } else {
                                                    local_32 = 80f;
                                                }
                                                let _e2838 = local_32;
                                                local_34 = _e2838;
                                            } else {
                                                let _e2839 = flags;
                                                if ((_e2839 & kFlagRoad) != 0u) {
                                                    local_33 = 165f;
                                                } else {
                                                    local_33 = 130f;
                                                }
                                                let _e2846 = local_33;
                                                local_34 = _e2846;
                                            }
                                            let _e2848 = local_34;
                                            nm_far = _e2848;
                                            let _e2851 = nm_near;
                                            let _e2852 = nm_far;
                                            let _e2853 = eye_dist;
                                            fade_nm = (1f - smoothstep(_e2851, _e2852, _e2853));
                                            let _e2857 = fade_nm;
                                            if (_e2857 > 0.001f) {
                                                {
                                                    let _e2865 = frame;
                                                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e2865.shadow_bias.z > 0.5f));
                                                    let _e2872 = v_uv0_1;
                                                    let _e2873 = draw;
                                                    nm_uv = (_e2872 * _e2873.tint.xy);
                                                    let _e2879 = hex_global_nm;
                                                    if _e2879 {
                                                        {
                                                            let _e2880 = nm_uv;
                                                            let _e2881 = dpdx(_e2880);
                                                            nm_dx = _e2881;
                                                            let _e2883 = nm_uv;
                                                            let _e2884 = dpdy(_e2883);
                                                            nm_dy = _e2884;
                                                            let _e2886 = use_hex;
                                                            if _e2886 {
                                                                {
                                                                    loop {
                                                                        {
                                                                            let _e2887 = hex_a;
                                                                            let _e2889 = hex_a;
                                                                            let _e2891 = hex_a;
                                                                            let _e2893 = nm_dx;
                                                                            let _e2894 = hex_rot_v(_e2891.cs1_, _e2893);
                                                                            let _e2895 = hex_a;
                                                                            let _e2897 = nm_dy;
                                                                            let _e2898 = hex_rot_v(_e2895.cs1_, _e2897);
                                                                            let _e2899 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2889.uv1_, _e2894, _e2898);
                                                                            let _e2906 = hex_rot_t(_e2887.cs1_, ((_e2899.xy * 2f) - vec2(1f)));
                                                                            _n1_ = _e2906;
                                                                            let _e2908 = hex_a;
                                                                            let _e2910 = hex_a;
                                                                            let _e2912 = hex_a;
                                                                            let _e2914 = nm_dx;
                                                                            let _e2915 = hex_rot_v(_e2912.cs2_, _e2914);
                                                                            let _e2916 = hex_a;
                                                                            let _e2918 = nm_dy;
                                                                            let _e2919 = hex_rot_v(_e2916.cs2_, _e2918);
                                                                            let _e2920 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2910.uv2_, _e2915, _e2919);
                                                                            let _e2927 = hex_rot_t(_e2908.cs2_, ((_e2920.xy * 2f) - vec2(1f)));
                                                                            _n2_ = _e2927;
                                                                            let _e2929 = hex_a;
                                                                            let _e2931 = hex_a;
                                                                            let _e2933 = hex_a;
                                                                            let _e2935 = nm_dx;
                                                                            let _e2936 = hex_rot_v(_e2933.cs3_, _e2935);
                                                                            let _e2937 = hex_a;
                                                                            let _e2939 = nm_dy;
                                                                            let _e2940 = hex_rot_v(_e2937.cs3_, _e2939);
                                                                            let _e2941 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2931.uv3_, _e2936, _e2940);
                                                                            let _e2948 = hex_rot_t(_e2929.cs3_, ((_e2941.xy * 2f) - vec2(1f)));
                                                                            _n3_ = _e2948;
                                                                            let _e2950 = _n1_;
                                                                            let _e2951 = hex_w_a;
                                                                            let _e2954 = _n2_;
                                                                            let _e2955 = hex_w_a;
                                                                            let _e2959 = _n3_;
                                                                            let _e2960 = hex_w_a;
                                                                            nm_dxy = (((_e2950 * _e2951.x) + (_e2954 * _e2955.y)) + (_e2959 * _e2960.z));
                                                                        }
                                                                        if true {
                                                                            break;
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2966 = nm_uv;
                                                                    let _e2967 = nm_dx;
                                                                    let _e2968 = nm_dy;
                                                                    let _e2969 = textureSampleGrad(normal_map_tex, normal_map_smp, _e2966, _e2967, _e2968);
                                                                    nm_dxy = ((_e2969.xy * 2f) - vec2(1f));
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e2976 = nm_uv;
                                                            let _e2977 = textureSample(normal_map_tex, normal_map_smp, _e2976);
                                                            nm_dxy = ((_e2977.xy * 2f) - vec2(1f));
                                                        }
                                                    }
                                                    let _e2984 = v_position_1;
                                                    let _e2985 = dpdx(_e2984);
                                                    dp1_2 = _e2985;
                                                    let _e2987 = v_position_1;
                                                    let _e2988 = dpdy(_e2987);
                                                    dp2_2 = _e2988;
                                                    let _e2990 = n_geom;
                                                    let _e2991 = dp1_2;
                                                    let _e2992 = dp2_2;
                                                    let _e2993 = nm_uv;
                                                    let _e2994 = nm_dxy;
                                                    let _e2995 = perturb_normal_dxy_dp(_e2990, _e2991, _e2992, _e2993, _e2994);
                                                    np = _e2995;
                                                    let _e3000 = flags;
                                                    let _e3005 = flags;
                                                    let _e3013 = layer_b_w;
                                                    if (((!(kMobileFast) && ((_e3000 & kFlagSpecMap) != 0u)) && ((_e3005 & 12u) != 0u)) && (_e3013 > 0.01f)) {
                                                        {
                                                            let _e3018 = hex_global_nm;
                                                            if _e3018 {
                                                                {
                                                                    let _e3019 = uv_b_saved;
                                                                    let _e3020 = dpdx(_e3019);
                                                                    sb_dx = _e3020;
                                                                    let _e3022 = uv_b_saved;
                                                                    let _e3023 = dpdy(_e3022);
                                                                    sb_dy = _e3023;
                                                                    let _e3025 = uv_b_saved;
                                                                    let _e3026 = sb_dx;
                                                                    let _e3027 = sb_dy;
                                                                    let _e3028 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3025, _e3026, _e3027);
                                                                    sp_b_probe = _e3028;
                                                                    let _e3029 = sp_b_probe;
                                                                    let _e3033 = sp_b_probe;
                                                                    let _e3038 = sp_b_probe;
                                                                    if (((_e3029.z < 0.002f) && (_e3033.x > 0.05f)) && (_e3038.y > 0.05f)) {
                                                                        {
                                                                            spec_slot_is_norm_b = true;
                                                                            let _e3045 = use_hex;
                                                                            if _e3045 {
                                                                                {
                                                                                    loop {
                                                                                        {
                                                                                            let _e3046 = hex_b;
                                                                                            let _e3048 = hex_b;
                                                                                            let _e3050 = hex_b;
                                                                                            let _e3052 = sb_dx;
                                                                                            let _e3053 = hex_rot_v(_e3050.cs1_, _e3052);
                                                                                            let _e3054 = hex_b;
                                                                                            let _e3056 = sb_dy;
                                                                                            let _e3057 = hex_rot_v(_e3054.cs1_, _e3056);
                                                                                            let _e3058 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3048.uv1_, _e3053, _e3057);
                                                                                            let _e3065 = hex_rot_t(_e3046.cs1_, ((_e3058.xy * 2f) - vec2(1f)));
                                                                                            _n1_1 = _e3065;
                                                                                            let _e3067 = hex_b;
                                                                                            let _e3069 = hex_b;
                                                                                            let _e3071 = hex_b;
                                                                                            let _e3073 = sb_dx;
                                                                                            let _e3074 = hex_rot_v(_e3071.cs2_, _e3073);
                                                                                            let _e3075 = hex_b;
                                                                                            let _e3077 = sb_dy;
                                                                                            let _e3078 = hex_rot_v(_e3075.cs2_, _e3077);
                                                                                            let _e3079 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3069.uv2_, _e3074, _e3078);
                                                                                            let _e3086 = hex_rot_t(_e3067.cs2_, ((_e3079.xy * 2f) - vec2(1f)));
                                                                                            _n2_1 = _e3086;
                                                                                            let _e3088 = hex_b;
                                                                                            let _e3090 = hex_b;
                                                                                            let _e3092 = hex_b;
                                                                                            let _e3094 = sb_dx;
                                                                                            let _e3095 = hex_rot_v(_e3092.cs3_, _e3094);
                                                                                            let _e3096 = hex_b;
                                                                                            let _e3098 = sb_dy;
                                                                                            let _e3099 = hex_rot_v(_e3096.cs3_, _e3098);
                                                                                            let _e3100 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3090.uv3_, _e3095, _e3099);
                                                                                            let _e3107 = hex_rot_t(_e3088.cs3_, ((_e3100.xy * 2f) - vec2(1f)));
                                                                                            _n3_1 = _e3107;
                                                                                            let _e3109 = _n1_1;
                                                                                            let _e3110 = hex_w_b;
                                                                                            let _e3113 = _n2_1;
                                                                                            let _e3114 = hex_w_b;
                                                                                            let _e3118 = _n3_1;
                                                                                            let _e3119 = hex_w_b;
                                                                                            nm_b_dxy = (((_e3109 * _e3110.x) + (_e3113 * _e3114.y)) + (_e3118 * _e3119.z));
                                                                                        }
                                                                                        if true {
                                                                                            break;
                                                                                        }
                                                                                    }
                                                                                }
                                                                            } else {
                                                                                {
                                                                                    let _e3125 = sp_b_probe;
                                                                                    nm_b_dxy = ((_e3125.xy * 2f) - vec2(1f));
                                                                                }
                                                                            }
                                                                            let _e3132 = n_geom;
                                                                            let _e3133 = dp1_2;
                                                                            let _e3134 = dp2_2;
                                                                            let _e3135 = uv_b_saved;
                                                                            let _e3136 = nm_b_dxy;
                                                                            let _e3137 = perturb_normal_dxy_dp(_e3132, _e3133, _e3134, _e3135, _e3136);
                                                                            np_b = _e3137;
                                                                            let _e3139 = np;
                                                                            let _e3140 = np_b;
                                                                            let _e3141 = layer_b_w;
                                                                            np = normalize(mix(_e3139, _e3140, vec3(_e3141)));
                                                                        }
                                                                    }
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3145 = uv_b_saved;
                                                                    let _e3146 = textureSample(spec_map_tex, spec_map_smp, _e3145);
                                                                    sp_b_probe = _e3146;
                                                                    let _e3147 = sp_b_probe;
                                                                    let _e3151 = sp_b_probe;
                                                                    let _e3156 = sp_b_probe;
                                                                    if (((_e3147.z < 0.002f) && (_e3151.x > 0.05f)) && (_e3156.y > 0.05f)) {
                                                                        {
                                                                            spec_slot_is_norm_b = true;
                                                                            let _e3162 = sp_b_probe;
                                                                            nm_b_dxy_1 = ((_e3162.xy * 2f) - vec2(1f));
                                                                            let _e3170 = n_geom;
                                                                            let _e3171 = dp1_2;
                                                                            let _e3172 = dp2_2;
                                                                            let _e3173 = uv_b_saved;
                                                                            let _e3174 = nm_b_dxy_1;
                                                                            let _e3175 = perturb_normal_dxy_dp(_e3170, _e3171, _e3172, _e3173, _e3174);
                                                                            np_b_1 = _e3175;
                                                                            let _e3177 = np;
                                                                            let _e3178 = np_b_1;
                                                                            let _e3179 = layer_b_w;
                                                                            np = normalize(mix(_e3177, _e3178, vec3(_e3179)));
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e3183 = spec_slot_is_norm_b;
                                                    let _e3185 = flags;
                                                    let _e3190 = layer_b_w;
                                                    let _e3193 = layer_c_w;
                                                    if ((!(_e3183) && ((_e3185 & kFlagRoad) != 0u)) && ((_e3190 > 0.01f) || (_e3193 > 0.01f))) {
                                                        {
                                                            let _e3198 = nm_strength;
                                                            let _e3201 = layer_b_w;
                                                            let _e3205 = layer_c_w;
                                                            nm_strength = (_e3198 * (mix(1f, 0.58f, _e3201) * mix(1f, 0.45f, _e3205)));
                                                        }
                                                    }
                                                    let _e3209 = n_geom;
                                                    let _e3210 = np;
                                                    let _e3211 = fade_nm;
                                                    let _e3212 = nm_strength;
                                                    n_12 = normalize(mix(_e3209, _e3210, vec3((_e3211 * _e3212))));
                                                }
                                            }
                                        }
                                    }
                                    let _e3220 = flags;
                                    let _e3225 = spec_slot_is_norm_b;
                                    let _e3228 = flags;
                                    let _e3233 = flags;
                                    let _e3241 = flags;
                                    has_real_spec = ((((!(kEnvProbe) && ((_e3220 & kFlagSpecMap) != 0u)) && !(_e3225)) && ((_e3228 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e3233 & 12u) != 0u)) && ((_e3241 & kFlagNormalMap) != 0u))));
                                    let _e3249 = has_real_spec;
                                    if _e3249 {
                                        {
                                            let _e3250 = v_uv0_1;
                                            let _e3251 = draw;
                                            sp_uv = (_e3250 * _e3251.tint.xy);
                                            let _e3259 = frame;
                                            if ((kEnableHexTiling && !(kMobileFast)) && (_e3259.shadow_bias.z > 0.5f)) {
                                                {
                                                    let _e3265 = sp_uv;
                                                    let _e3266 = dpdx(_e3265);
                                                    sp_dx = _e3266;
                                                    let _e3268 = sp_uv;
                                                    let _e3269 = dpdy(_e3268);
                                                    sp_dy = _e3269;
                                                    let _e3271 = use_hex;
                                                    if _e3271 {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e3272 = hex_a;
                                                                    let _e3274 = hex_a;
                                                                    let _e3276 = sp_dx;
                                                                    let _e3277 = hex_rot_v(_e3274.cs1_, _e3276);
                                                                    let _e3278 = hex_a;
                                                                    let _e3280 = sp_dy;
                                                                    let _e3281 = hex_rot_v(_e3278.cs1_, _e3280);
                                                                    let _e3282 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3272.uv1_, _e3277, _e3281);
                                                                    _s1_ = _e3282;
                                                                    let _e3284 = hex_a;
                                                                    let _e3286 = hex_a;
                                                                    let _e3288 = sp_dx;
                                                                    let _e3289 = hex_rot_v(_e3286.cs2_, _e3288);
                                                                    let _e3290 = hex_a;
                                                                    let _e3292 = sp_dy;
                                                                    let _e3293 = hex_rot_v(_e3290.cs2_, _e3292);
                                                                    let _e3294 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3284.uv2_, _e3289, _e3293);
                                                                    _s2_ = _e3294;
                                                                    let _e3296 = hex_a;
                                                                    let _e3298 = hex_a;
                                                                    let _e3300 = sp_dx;
                                                                    let _e3301 = hex_rot_v(_e3298.cs3_, _e3300);
                                                                    let _e3302 = hex_a;
                                                                    let _e3304 = sp_dy;
                                                                    let _e3305 = hex_rot_v(_e3302.cs3_, _e3304);
                                                                    let _e3306 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3296.uv3_, _e3301, _e3305);
                                                                    _s3_ = _e3306;
                                                                    let _e3308 = _s1_;
                                                                    let _e3309 = hex_w_a;
                                                                    let _e3312 = _s2_;
                                                                    let _e3313 = hex_w_a;
                                                                    let _e3317 = _s3_;
                                                                    let _e3318 = hex_w_a;
                                                                    sp_sample = (((_e3308 * _e3309.x) + (_e3312 * _e3313.y)) + (_e3317 * _e3318.z));
                                                                }
                                                                if true {
                                                                    break;
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        {
                                                            let _e3324 = sp_uv;
                                                            let _e3325 = sp_dx;
                                                            let _e3326 = sp_dy;
                                                            let _e3327 = textureSampleGrad(spec_map_tex, spec_map_smp, _e3324, _e3325, _e3326);
                                                            sp_sample = _e3327;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e3328 = sp_uv;
                                                    let _e3329 = textureSample(spec_map_tex, spec_map_smp, _e3328);
                                                    sp_sample = _e3329;
                                                }
                                            }
                                            let _e3330 = flags;
                                            let _e3337 = flags;
                                            let _e3342 = sp_sample;
                                            let _e3347 = sp_sample;
                                            let _e3352 = sp_sample;
                                            if ((((((_e3330 & 12u) != 0u) && ((_e3337 & kFlagNormalMap) != 0u)) && (_e3342.z < 0.002f)) && (_e3347.x > 0.05f)) && (_e3352.y > 0.05f)) {
                                                {
                                                    has_real_spec = false;
                                                }
                                            } else {
                                                {
                                                    let _e3358 = sp_sample;
                                                    spec_mask = dot(_e3358.xyz, vec3(0.3333f));
                                                }
                                            }
                                        }
                                    }
                                    let _e3369 = flags;
                                    if ((_e3369 & 1097776u) == 0u) {
                                        {
                                            let _e3382 = draw;
                                            lmp = unpack2x16float(bitcast<u32>(_e3382.params.w));
                                            let _e3388 = lmp;
                                            let _e3393 = lmp;
                                            if ((_e3388.y < -0.01f) && (_e3393.y >= -4.5f)) {
                                                {
                                                    let _e3399 = lmp;
                                                    refl_strength = -(_e3399.y);
                                                    let _e3402 = flags;
                                                    let _e3406 = lmp;
                                                    let _e3411 = lmp;
                                                    if ((((_e3402 & kFlagLightMap) != 0u) && (_e3406.x > 0.01f)) && (_e3411.x <= 6f)) {
                                                        let _e3416 = lmp;
                                                        lm_scale = _e3416.x;
                                                    }
                                                }
                                            } else {
                                                let _e3418 = flags;
                                                let _e3422 = lmp;
                                                let _e3427 = lmp;
                                                if ((((_e3418 & kFlagLightMap) != 0u) && (_e3422.x > 0.01f)) && (_e3427.x <= 6f)) {
                                                    {
                                                        let _e3432 = lmp;
                                                        lm_scale = _e3432.x;
                                                        let _e3434 = lmp;
                                                        let _e3438 = lmp;
                                                        if ((_e3434.y >= 0f) && (_e3438.y <= 0.5f)) {
                                                            let _e3443 = lmp;
                                                            ao_floor = _e3443.y;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3447 = flags;
                                    let _e3451 = flags;
                                    if (((_e3447 & kFlagAoMap) != 0u) && ((_e3451 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3456 = v_uv2_1;
                                            let _e3457 = textureSample(ao_map_tex, ao_map_smp, _e3456);
                                            ao_s = _e3457.xyz;
                                            let _e3460 = ao_floor;
                                            let _e3462 = ao_floor;
                                            let _e3464 = ao_s;
                                            ao = (_e3460 + ((1f - _e3462) * dot(_e3464, vec3(0.3333f))));
                                        }
                                    }
                                    let _e3470 = n_12;
                                    let _e3471 = sun_8;
                                    ndl = max(dot(_e3470, _e3471), 0f);
                                    let _e3478 = flags;
                                    is_bb_shadow = ((_e3478 & kFlagBillboard) != 0u);
                                    let _e3483 = shadow_scale;
                                    let _e3486 = is_bb_shadow;
                                    let _e3487 = ndl;
                                    if ((_e3483 > 0.001f) && (_e3486 || (_e3487 > 0f))) {
                                        {
                                            let _e3492 = v_position_1;
                                            let _e3493 = is_bb_shadow;
                                            if _e3493 {
                                                let _e3494 = up_10;
                                                local_35 = _e3494;
                                            } else {
                                                let _e3495 = n_geom;
                                                local_35 = _e3495;
                                            }
                                            let _e3497 = local_35;
                                            let _e3498 = is_bb_shadow;
                                            let _e3500 = blend_2;
                                            let _e3505 = blend_2;
                                            let _e3508 = is_bb_shadow;
                                            let _e3510 = eye_dist;
                                            let _e3515 = sun_shadow(_e3492, _e3497, (!(_e3498) && (_e3500 != kCoverage)), ((((kWorldPassMode == 2i) || (_e3505 == kCoverage)) || _e3508) || (kMobileFast && (_e3510 > 45f))));
                                            s_val = _e3515;
                                            let _e3517 = is_bb_shadow;
                                            if _e3517 {
                                                let _e3520 = s_val;
                                                local_36 = mix(0.32f, 1f, _e3520);
                                            } else {
                                                let _e3522 = s_val;
                                                local_36 = _e3522;
                                            }
                                            let _e3524 = local_36;
                                            raw_shade = _e3524;
                                        }
                                    }
                                    let _e3526 = raw_shade;
                                    let _e3527 = shadow_scale;
                                    shade = mix(1f, _e3526, _e3527);
                                    let _e3530 = frame;
                                    if (_e3530.sun_color.w >= 0f) {
                                        let _e3535 = frame;
                                        local_37 = max(_e3535.car_light_top.w, 0.01f);
                                    } else {
                                        local_37 = 1f;
                                    }
                                    let _e3542 = local_37;
                                    ibl_amb = _e3542;
                                    let _e3544 = gnd_col;
                                    let _e3545 = sky_col;
                                    let _e3548 = n_12;
                                    let _e3549 = up_10;
                                    let _e3555 = ibl_amb;
                                    hemi_amb = (mix(_e3544, _e3545, vec3((0.5f + (0.5f * dot(_e3548, _e3549))))) * _e3555);
                                    let _e3558 = frame;
                                    if (_e3558.sun_color.w >= 0f) {
                                        {
                                            let _e3563 = flags;
                                            let _e3572 = flags;
                                            if (((_e3563 & 896u) != 0u) && ((_e3572 & kFlagBillboard) == 0u)) {
                                                {
                                                    let _e3577 = hemi_amb;
                                                    let _e3578 = frame;
                                                    let _e3583 = ibl_amb;
                                                    hemi_amb = (_e3577 + ((_e3578.ambient_color.xyz * 0.35f) * _e3583));
                                                }
                                            } else {
                                                let _e3586 = flags;
                                                if ((_e3586 & 1048578u) == 0u) {
                                                    {
                                                        let _e3593 = hemi_amb;
                                                        let _e3594 = frame;
                                                        let _e3599 = ibl_amb;
                                                        hemi_amb = (_e3593 + ((_e3594.ambient_color.xyz * 0.26f) * _e3599));
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e3602 = hemi_amb;
                                    let _e3604 = shade;
                                    let _e3606 = shadow_scale;
                                    let _e3608 = shadow_ambient_tint(((1f - _e3604) * _e3606));
                                    hemi_amb = (_e3602 * _e3608);
                                    let _e3610 = sun_col;
                                    let _e3611 = ndl;
                                    let _e3613 = shade;
                                    let _e3615 = hemi_amb;
                                    let _e3617 = ao;
                                    light = ((((_e3610 * _e3611) * _e3613) + _e3615) * _e3617);
                                    let _e3620 = t;
                                    let _e3622 = light;
                                    let _e3624 = draw;
                                    colour_4 = ((_e3620.xyz * _e3622) * _e3624.up.w);
                                    let _e3629 = flags;
                                    let _e3633 = blend_2;
                                    let _e3635 = flags;
                                    let _e3645 = flags;
                                    is_foliage_sss = (((_e3629 & kFlagBillboard) != 0u) || (((_e3633 == kCoverage) && ((_e3635 & 896u) != 0u)) && ((_e3645 & kFlagAnimFlag) == 0u)));
                                    let _e3652 = is_foliage_sss;
                                    if _e3652 {
                                        {
                                            let _e3653 = up_10;
                                            let _e3654 = sun_8;
                                            sun_elev_fol = clamp(dot(_e3653, _e3654), 0f, 1f);
                                            let _e3662 = sun_elev_fol;
                                            sss_vis = smoothstep(0.02f, 0.22f, _e3662);
                                            let _e3665 = sss_vis;
                                            if (_e3665 > 0.001f) {
                                                {
                                                    let _e3668 = view;
                                                    let _e3669 = sun_8;
                                                    bs_d = clamp(dot(_e3668, -(_e3669)), 0f, 1f);
                                                    let _e3676 = bs_d;
                                                    let _e3677 = bs_d;
                                                    let _e3679 = bs_d;
                                                    back_scatter = ((_e3676 * _e3677) * _e3679);
                                                    let _e3682 = n_12;
                                                    let _e3684 = sun_8;
                                                    rim_wrap = clamp(((dot(-(_e3682), _e3684) * 0.5f) + 0.5f), 0f, 1f);
                                                    let _e3694 = flags;
                                                    if ((_e3694 & kFlagBillboard) != 0u) {
                                                        local_38 = 0.42f;
                                                    } else {
                                                        local_38 = 0.3f;
                                                    }
                                                    let _e3701 = local_38;
                                                    let _e3702 = sss_vis;
                                                    sss_gain = (_e3701 * _e3702);
                                                    let _e3705 = t;
                                                    let _e3712 = sun_col;
                                                    let _e3714 = back_scatter;
                                                    let _e3717 = rim_wrap;
                                                    let _e3724 = shade;
                                                    let _e3727 = sss_gain;
                                                    let _e3729 = ao;
                                                    fol_sss = ((((((_e3705.xyz * vec3<f32>(1.12f, 1.24f, 0.76f)) * _e3712) * ((_e3714 * 0.72f) + (_e3717 * 0.28f))) * mix(0.25f, 1f, _e3724)) * _e3727) * _e3729);
                                                    let _e3732 = colour_4;
                                                    let _e3733 = fol_sss;
                                                    let _e3734 = draw;
                                                    colour_4 = (_e3732 + (_e3733 * _e3734.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3747 = flags;
                                    let _e3752 = flags;
                                    is_road_pix = (((kWorldPassMode != 2i) && ((_e3747 & kFlagRoad) != 0u)) && ((_e3752 & kFlagBillboard) == 0u));
                                    let _e3758 = is_road_pix;
                                    if _e3758 {
                                        {
                                            let _e3761 = t;
                                            let _e3763 = t;
                                            dirt_road = smoothstep(1.35f, 1.85f, (_e3761.x / max(_e3763.z, 0.02f)));
                                            let _e3772 = dirt_road;
                                            road_asphalt_w = (1f - (0.85f * _e3772));
                                            let _e3778 = layer_b_w;
                                            let _e3782 = layer_c_w;
                                            let _e3785 = road_asphalt_w;
                                            road_layer_spec = ((mix(1f, 0.4f, _e3778) * mix(1f, 0.26f, _e3782)) * _e3785);
                                            let _e3789 = layer_b_w;
                                            let _e3793 = layer_c_w;
                                            let _e3798 = dirt_road;
                                            road_layer_gloss = ((mix(1f, 0.34f, _e3789) * mix(1f, 0.22f, _e3793)) * mix(1f, 0.35f, _e3798));
                                            if kEnableSsr {
                                                let _e3803 = spec_mask;
                                                let _e3806 = road_spec_mod;
                                                let _e3808 = road_layer_spec;
                                                surf_gloss = clamp((((0.18f + (0.24f * _e3803)) * _e3806) * _e3808), 0.02f, 0.44f);
                                            }
                                            let _e3816 = up_10;
                                            let _e3817 = sun_8;
                                            let _e3821 = frame;
                                            road_day = (smoothstep(-0.04f, 0.16f, dot(_e3816, _e3817)) * (1f - clamp(_e3821.sky_color.w, 0f, 1f)));
                                            let _e3830 = road_day;
                                            if (_e3830 > 0.001f) {
                                                {
                                                    let _e3833 = n_12;
                                                    let _e3834 = view;
                                                    nv_road = clamp(dot(_e3833, _e3834), 0f, 1f);
                                                    let _e3840 = view;
                                                    let _e3842 = n_12;
                                                    road_refl_dir = reflect(-(_e3840), _e3842);
                                                    let _e3845 = road_refl_dir;
                                                    let _e3846 = sun_8;
                                                    rs_dot = max(dot(_e3845, _e3846), 0f);
                                                    let _e3851 = rs_dot;
                                                    let _e3852 = rs_dot;
                                                    rs2_ = (_e3851 * _e3852);
                                                    if kMobileFast {
                                                        let _e3855 = rs2_;
                                                        let _e3856 = rs2_;
                                                        local_39 = (_e3855 * _e3856);
                                                    } else {
                                                        let _e3858 = rs_dot;
                                                        local_39 = pow(_e3858, 4.5f);
                                                    }
                                                    let _e3862 = local_39;
                                                    road_sun_align = _e3862;
                                                    let _e3864 = sky_col;
                                                    let _e3865 = ibl_amb;
                                                    let _e3869 = frame;
                                                    let _e3875 = frame;
                                                    let _e3880 = sun_col;
                                                    let _e3884 = road_sun_align;
                                                    road_env_col = mix((((_e3864 * _e3865) * 1.15f) + (_e3869.fog_color.xyz * 0.35f)), max((_e3875.fog_scatter.xyz * 1.45f), (_e3880 * 0.85f)), vec3(_e3884));
                                                    let _e3889 = nv_road;
                                                    omv_rd = (1f - _e3889);
                                                    let _e3892 = omv_rd;
                                                    let _e3893 = omv_rd;
                                                    omv_rd2_ = (_e3892 * _e3893);
                                                    let _e3898 = omv_rd2_;
                                                    let _e3899 = omv_rd2_;
                                                    let _e3903 = road_layer_spec;
                                                    let _e3905 = road_spec_mod;
                                                    let _e3909 = shade;
                                                    let _e3912 = ao;
                                                    let _e3914 = road_day;
                                                    road_env_fres = ((((((0.04f + (0.28f * (_e3898 * _e3899))) * _e3903) * _e3905) * mix(0.45f, 1f, _e3909)) * _e3912) * _e3914);
                                                    let _e3917 = colour_4;
                                                    let _e3918 = road_env_col;
                                                    let _e3919 = road_env_fres;
                                                    let _e3921 = draw;
                                                    colour_4 = (_e3917 + ((_e3918 * _e3919) * _e3921.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e3930 = refl_strength;
                                    let _e3934 = flags;
                                    if (((kWorldPassMode != 2i) && (_e3930 > 0.01f)) && ((_e3934 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e3941 = spec_mask;
                                            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e3941, 0f, 1f)));
                                            let _e3947 = is_road_pix;
                                            if (kEnableSsr && !(_e3947)) {
                                                let _e3952 = refl_mask;
                                                surf_gloss = clamp((0.32f + (0.36f * _e3952)), 0.3f, 0.68f);
                                            }
                                            let _e3958 = n_12;
                                            let _e3959 = view;
                                            nv_r = clamp(dot(_e3958, _e3959), 0f, 1f);
                                            let _e3965 = view;
                                            let _e3967 = n_12;
                                            r_dir_1 = reflect(-(_e3965), _e3967);
                                            let _e3970 = r_dir_1;
                                            let _e3971 = up_10;
                                            r_up_1 = dot(_e3970, _e3971);
                                            let _e3974 = r_up_1;
                                            if (_e3974 < 0.04f) {
                                                let _e3977 = r_dir_1;
                                                let _e3978 = up_10;
                                                let _e3980 = r_up_1;
                                                r_dir_1 = normalize((_e3977 + (_e3978 * (0.04f - _e3980))));
                                            }
                                            let _e3987 = refl_strength;
                                            refl_mip_1 = mix(2.5f, 1.2f, clamp((_e3987 * 0.45f), 0f, 1f));
                                            let _e3995 = frame;
                                            if (_e3995.shadow_far_bias.z > 0.5f) {
                                                let _e4000 = r_dir_1;
                                                let _e4001 = render_to_game_dir(_e4000);
                                                let _e4002 = refl_mip_1;
                                                let _e4003 = textureSampleLevel(environment_tex, environment_smp, _e4001, _e4002);
                                                local_40 = _e4003.xyz;
                                            } else {
                                                let _e4005 = gnd_col;
                                                let _e4006 = sky_col;
                                                let _e4010 = r_dir_1;
                                                let _e4011 = up_10;
                                                let _e4016 = ibl_amb;
                                                local_40 = (mix(_e4005, _e4006, vec3(smoothstep(-0.08f, 0.35f, dot(_e4010, _e4011)))) * _e4016);
                                            }
                                            let _e4019 = local_40;
                                            env_refl = _e4019;
                                            let _e4021 = n_12;
                                            let _e4022 = up_10;
                                            up_fac = clamp(((dot(_e4021, _e4022) * 0.5f) + 0.5f), 0f, 1f);
                                            let _e4032 = gnd_col;
                                            let _e4033 = sky_col;
                                            let _e4036 = up_fac;
                                            let _e4041 = ibl_amb;
                                            bounce_floor = ((mix(_e4032, _e4033, vec3((0.25f + (0.55f * _e4036)))) * _e4041) * 0.72f);
                                            let _e4046 = env_refl;
                                            let _e4047 = bounce_floor;
                                            env_refl = max(_e4046, _e4047);
                                            let _e4050 = nv_r;
                                            omv_r = (1f - _e4050);
                                            let _e4055 = omv_r;
                                            let _e4056 = omv_r;
                                            let _e4058 = omv_r;
                                            let _e4062 = refl_mask;
                                            let _e4064 = refl_strength;
                                            fres_refl = (((0.15f + (0.65f * ((_e4055 * _e4056) * _e4058))) * _e4062) * clamp((_e4064 * 0.42f), 0.18f, 0.88f));
                                            let _e4072 = hemi_amb;
                                            let _e4075 = up_fac;
                                            let _e4079 = refl_mask;
                                            satin_sheen = ((_e4072 * (0.07f + (0.08f * _e4075))) * _e4079);
                                            let _e4082 = colour_4;
                                            let _e4083 = env_refl;
                                            let _e4084 = fres_refl;
                                            let _e4088 = shade;
                                            let _e4091 = satin_sheen;
                                            let _e4093 = ao;
                                            let _e4095 = draw;
                                            colour_4 = (_e4082 + (((((_e4083 * _e4084) * mix(0.62f, 1f, _e4088)) + _e4091) * _e4093) * _e4095.up.w));
                                        }
                                    }
                                    let _e4100 = ndl;
                                    let _e4103 = flags;
                                    if ((_e4100 > 0f) && ((_e4103 & kFlagBillboard) == 0u)) {
                                        {
                                            let _e4108 = view;
                                            let _e4109 = sun_8;
                                            h_v = normalize((_e4108 + _e4109));
                                            let _e4113 = n_12;
                                            let _e4114 = view;
                                            nv_s = clamp(dot(_e4113, _e4114), 0f, 1f);
                                            let _e4121 = nv_s;
                                            omv_s = (1f - _e4121);
                                            let _e4124 = omv_s;
                                            let _e4125 = omv_s;
                                            omv_s2_ = (_e4124 * _e4125);
                                            let _e4128 = is_road_pix;
                                            if _e4128 {
                                                {
                                                    let _e4133 = flags;
                                                    if ((_e4133 & kFlagLayerC) == 0u) {
                                                        {
                                                            let _e4137 = draw;
                                                            rp = unpack2x16float(bitcast<u32>(_e4137.params.w));
                                                            let _e4143 = rp;
                                                            let _e4147 = rp;
                                                            if ((_e4143.x > 0.01f) && (_e4147.x <= 4f)) {
                                                                let _e4152 = rp;
                                                                road_spec_scale = _e4152.x;
                                                            }
                                                            let _e4154 = rp;
                                                            let _e4158 = rp;
                                                            if ((_e4154.y >= 4f) && (_e4158.y <= 256f)) {
                                                                let _e4163 = rp;
                                                                road_gloss = _e4163.y;
                                                            }
                                                        }
                                                    }
                                                    let _e4165 = road_gloss;
                                                    let _e4166 = road_layer_gloss;
                                                    eff_gloss = max((_e4165 * _e4166), 6f);
                                                    if kMobileFast {
                                                        let _e4173 = omv_s2_;
                                                        let _e4174 = omv_s2_;
                                                        local_41 = (_e4173 * _e4174);
                                                    } else {
                                                        let _e4176 = omv_s;
                                                        local_41 = pow(_e4176, 3.5f);
                                                    }
                                                    let _e4180 = local_41;
                                                    fres_r = (0.05f + (0.42f * _e4180));
                                                    let _e4184 = n_12;
                                                    let _e4185 = h_v;
                                                    nh_r = max(dot(_e4184, _e4185), 0f);
                                                    let _e4192 = ndl;
                                                    let _e4196 = ndl;
                                                    road_sun_vis = (smoothstep(0f, 0.14f, _e4192) * mix(0.55f, 1f, _e4196));
                                                    let _e4200 = nh_r;
                                                    let _e4201 = eff_gloss;
                                                    let _e4205 = nh_r;
                                                    let _e4206 = eff_gloss;
                                                    let _e4215 = road_spec_scale;
                                                    let _e4219 = road_layer_spec;
                                                    let _e4221 = fres_r;
                                                    let _e4223 = spec_mask;
                                                    let _e4225 = road_spec_mod;
                                                    let _e4227 = road_sun_vis;
                                                    let _e4229 = shade;
                                                    let _e4231 = ao;
                                                    spec_r = ((((((((((pow(_e4200, _e4201) * 0.68f) + (pow(_e4205, max((_e4206 * 0.18f), 3.5f)) * 0.26f)) * (_e4215 / 0.72f)) * _e4219) * _e4221) * _e4223) * _e4225) * _e4227) * _e4229) * _e4231);
                                                    let _e4234 = colour_4;
                                                    let _e4235 = sun_col;
                                                    let _e4236 = spec_r;
                                                    let _e4238 = draw;
                                                    colour_4 = (_e4234 + ((_e4235 * _e4236) * _e4238.up.w));
                                                }
                                            } else {
                                                let _e4245 = refl_strength;
                                                if ((kWorldPassMode != 2i) && (_e4245 > 0.01f)) {
                                                    {
                                                        let _e4249 = n_12;
                                                        let _e4250 = h_v;
                                                        nh_g = max(dot(_e4249, _e4250), 0f);
                                                        let _e4257 = omv_s2_;
                                                        let _e4258 = omv_s;
                                                        fres_g = (0.14f + (0.48f * (_e4257 * _e4258)));
                                                        let _e4263 = nh_g;
                                                        let _e4268 = nh_g;
                                                        let _e4274 = fres_g;
                                                        let _e4276 = refl_mask;
                                                        let _e4278 = ndl;
                                                        let _e4280 = shade;
                                                        let _e4282 = ao;
                                                        spec_g = (((((((pow(_e4263, 6.5f) * 0.42f) + (pow(_e4268, 36f) * 0.48f)) * _e4274) * _e4276) * _e4278) * _e4280) * _e4282);
                                                        let _e4285 = colour_4;
                                                        let _e4286 = sun_col;
                                                        let _e4287 = spec_g;
                                                        let _e4289 = draw;
                                                        colour_4 = (_e4285 + ((_e4286 * _e4287) * _e4289.up.w));
                                                    }
                                                } else {
                                                    let _e4294 = has_real_spec;
                                                    if _e4294 {
                                                        {
                                                            let _e4297 = layer_b_w;
                                                            let _e4301 = layer_c_w;
                                                            terrain_layer_spec = (mix(1f, 0.5f, _e4297) * mix(1f, 0.36f, _e4301));
                                                            let _e4307 = layer_b_w;
                                                            let _e4310 = layer_c_w;
                                                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e4307 * 0.72f) + (_e4310 * 0.88f)), 0f, 1f));
                                                            if kEnableSsr {
                                                                let _e4321 = spec_mask;
                                                                let _e4324 = terrain_layer_spec;
                                                                surf_gloss = clamp(((0.05f + (0.08f * _e4321)) * _e4324), 0f, 0.13f);
                                                            }
                                                            let _e4331 = omv_s2_;
                                                            let _e4332 = omv_s2_;
                                                            fres = (0.03f + (0.12f * (_e4331 * _e4332)));
                                                            let _e4337 = n_12;
                                                            let _e4338 = h_v;
                                                            let _e4342 = terrain_layer_gloss;
                                                            let _e4344 = fres;
                                                            let _e4346 = spec_mask;
                                                            let _e4348 = terrain_layer_spec;
                                                            let _e4350 = ndl;
                                                            let _e4352 = shade;
                                                            let _e4354 = ao;
                                                            spec = (((((((pow(max(dot(_e4337, _e4338), 0f), _e4342) * _e4344) * _e4346) * _e4348) * _e4350) * _e4352) * _e4354) * 0.22f);
                                                            let _e4359 = colour_4;
                                                            let _e4360 = sun_col;
                                                            let _e4361 = spec;
                                                            let _e4363 = draw;
                                                            colour_4 = (_e4359 + ((_e4360 * _e4361) * _e4363.up.w));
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
                                    let _e4371 = local_42;
                                    hl_cap = _e4371;
                                    let _e4373 = headlights;
                                    let _e4379 = hl_cap;
                                    hl_count = min(i32((_e4373.count_night.x + 0.5f)), _e4379);
                                    let _e4382 = headlights;
                                    hl_night = _e4382.count_night.y;
                                    let _e4387 = hl_count;
                                    let _e4391 = hl_night;
                                    if ((!(kEnvProbe) && (_e4387 > 0i)) && (_e4391 > 0.004f)) {
                                        {
                                            loop {
                                                let _e4400 = i_4;
                                                let _e4401 = hl_count;
                                                if !((_e4400 < _e4401)) {
                                                    break;
                                                }
                                                {
                                                    let _e4407 = i_4;
                                                    let _e4410 = headlights.beams[_e4407];
                                                    origin = _e4410.origin_range.xyz;
                                                    let _e4414 = i_4;
                                                    let _e4417 = headlights.beams[_e4414];
                                                    range = _e4417.origin_range.w;
                                                    let _e4421 = v_position_1;
                                                    let _e4422 = origin;
                                                    to_p = (_e4421 - _e4422);
                                                    let _e4425 = to_p;
                                                    let _e4426 = to_p;
                                                    d2_ = dot(_e4425, _e4426);
                                                    let _e4429 = d2_;
                                                    let _e4430 = range;
                                                    let _e4431 = range;
                                                    let _e4434 = d2_;
                                                    if ((_e4429 >= (_e4430 * _e4431)) || (_e4434 < 0.04f)) {
                                                        continue;
                                                    }
                                                    let _e4438 = i_4;
                                                    let _e4441 = headlights.beams[_e4438];
                                                    bdir = _e4441.dir_power.xyz;
                                                    let _e4445 = to_p;
                                                    let _e4446 = bdir;
                                                    fwd_dot = dot(_e4445, _e4446);
                                                    let _e4449 = fwd_dot;
                                                    if (_e4449 <= 0.15f) {
                                                        continue;
                                                    }
                                                    let _e4452 = i_4;
                                                    let _e4455 = headlights.beams[_e4452];
                                                    let _e4457 = v_position_1;
                                                    c_12 = (_e4455.proj * vec4<f32>(_e4457.x, _e4457.y, _e4457.z, 1f));
                                                    let _e4465 = c_12;
                                                    if (_e4465.w <= 0.05f) {
                                                        continue;
                                                    }
                                                    let _e4469 = c_12;
                                                    let _e4471 = c_12;
                                                    buv = (((_e4469.xy / vec2(_e4471.w)) * 0.5f) + vec2(0.5f));
                                                    let _e4481 = buv;
                                                    let _e4485 = buv;
                                                    let _e4490 = buv;
                                                    let _e4495 = buv;
                                                    if ((((_e4481.x <= 0f) || (_e4485.x >= 1f)) || (_e4490.y <= 0f)) || (_e4495.y >= 1f)) {
                                                        continue;
                                                    }
                                                    let _e4500 = buv;
                                                    let _e4501 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4500);
                                                    ck = _e4501;
                                                    let _e4503 = ck;
                                                    let _e4505 = ck;
                                                    let _e4508 = ck;
                                                    let _e4511 = ck;
                                                    pattern = (max(max(_e4503.x, _e4505.y), _e4508.z) * max(_e4511.w, 0.25f));
                                                    let _e4517 = d2_;
                                                    dist = sqrt(_e4517);
                                                    let _e4521 = dist;
                                                    let _e4522 = range;
                                                    att = pow(clamp((1f - (_e4521 / _e4522)), 0f, 1f), 1.35f);
                                                    let _e4533 = buv;
                                                    let _e4539 = buv;
                                                    let _e4546 = buv;
                                                    let _e4553 = buv;
                                                    edge = (((smoothstep(0f, 0.08f, _e4533.x) * (1f - smoothstep(0.92f, 1f, _e4539.x))) * smoothstep(0f, 0.08f, _e4546.y)) * (1f - smoothstep(0.92f, 1f, _e4553.y)));
                                                    let _e4559 = n_12;
                                                    let _e4560 = to_p;
                                                    let _e4562 = dist;
                                                    nl_hl = dot(_e4559, vec3<f32>((-(_e4560) / vec3(_e4562))));
                                                    let _e4571 = nl_hl;
                                                    let _e4575 = nl_hl;
                                                    facing = (smoothstep(-0.05f, 0.02f, _e4571) * mix(0.35f, 1f, clamp(_e4575, 0f, 1f)));
                                                    let _e4582 = hl_sum;
                                                    let _e4583 = i_4;
                                                    let _e4586 = headlights.beams[_e4583];
                                                    let _e4589 = pattern;
                                                    let _e4591 = att;
                                                    let _e4593 = edge;
                                                    let _e4595 = facing;
                                                    let _e4597 = i_4;
                                                    let _e4600 = headlights.beams[_e4597];
                                                    hl_sum = (_e4582 + (((((_e4586.color.xyz * _e4589) * _e4591) * _e4593) * _e4595) * _e4600.dir_power.w));
                                                }
                                                continuing {
                                                    let _e4404 = i_4;
                                                    i_4 = (_e4404 + 1i);
                                                }
                                            }
                                            let _e4605 = colour_4;
                                            let _e4606 = t;
                                            let _e4608 = hl_sum;
                                            let _e4610 = hl_night;
                                            let _e4612 = draw;
                                            colour_4 = (_e4605 + (((_e4606.xyz * _e4608) * _e4610) * _e4612.up.w));
                                        }
                                    }
                                    let _e4617 = draw;
                                    let _e4620 = draw;
                                    emissive_force = clamp(((_e4617.params.z - floor((_e4620.params.z + 0.01f))) / 0.45f), 0f, 1f);
                                    let _e4633 = flags;
                                    has_lm = ((_e4633 & kFlagLightMap) != 0u);
                                    let _e4638 = flags;
                                    has_em = ((_e4638 & kFlagEmissiveMap) != 0u);
                                    let _e4643 = has_lm;
                                    if _e4643 {
                                        {
                                            let _e4644 = frame;
                                            let _e4647 = emissive_force;
                                            lm_gain = max(_e4644.sky_color.w, _e4647);
                                            let _e4650 = lm_gain;
                                            if (_e4650 > 0.002f) {
                                                {
                                                    let _e4653 = v_uv2_1;
                                                    let _e4654 = textureSample(light_map_tex, light_map_smp, _e4653);
                                                    lm = _e4654.xyz;
                                                    let _e4657 = colour_4;
                                                    let _e4658 = t;
                                                    let _e4660 = lm;
                                                    let _e4662 = lm_gain;
                                                    let _e4664 = lm_scale;
                                                    let _e4666 = draw;
                                                    colour_4 = (_e4657 + ((((_e4658.xyz * _e4660) * _e4662) * _e4664) * _e4666.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4671 = has_em;
                                    if _e4671 {
                                        {
                                            let _e4672 = v_emissive_thresh_1;
                                            let _e4673 = frame;
                                            lit_flag = step(_e4672, _e4673.sky_color.w);
                                            let _e4678 = lit_flag;
                                            let _e4679 = frame;
                                            let _e4683 = emissive_force;
                                            em_gain = max((_e4678 * _e4679.sky_color.w), _e4683);
                                            let _e4686 = em_gain;
                                            if (_e4686 > 0.002f) {
                                                {
                                                    let _e4689 = v_uv0_1;
                                                    let _e4690 = draw;
                                                    em_uv = (_e4689 * _e4690.tint.xy);
                                                    let _e4695 = has_lm;
                                                    if _e4695 {
                                                        let _e4696 = em_uv;
                                                        let _e4697 = textureSample(layer_c_tex, layer_c_smp, _e4696);
                                                        local_43 = _e4697.xyz;
                                                    } else {
                                                        let _e4699 = em_uv;
                                                        let _e4700 = textureSample(light_map_tex, light_map_smp, _e4699);
                                                        local_43 = _e4700.xyz;
                                                    }
                                                    let _e4703 = local_43;
                                                    em = _e4703;
                                                    let _e4705 = colour_4;
                                                    let _e4706 = em;
                                                    let _e4707 = em_gain;
                                                    let _e4711 = draw;
                                                    colour_4 = (_e4705 + (((_e4706 * _e4707) * 1.6f) * _e4711.up.w));
                                                }
                                            }
                                        }
                                    }
                                    let _e4718 = frame;
                                    let _e4725 = has_lm;
                                    let _e4726 = has_em;
                                    if (((kWorldPassMode != 2i) && (_e4718.ground_color.w < -0.5f)) && (_e4725 || _e4726)) {
                                        {
                                            let _e4729 = draw;
                                            ip = unpack2x16float(bitcast<u32>(_e4729.params.w));
                                            let _e4735 = frame;
                                            amb = _e4735.ambient_color.xyz;
                                            let _e4739 = has_lm;
                                            if _e4739 {
                                                {
                                                    let _e4740 = flags;
                                                    if ((_e4740 & kFlagAoMap) != 0u) {
                                                        let _e4744 = v_uv2_1;
                                                        let _e4745 = textureSample(ao_map_tex, ao_map_smp, _e4744);
                                                        local_44 = _e4745.y;
                                                    } else {
                                                        local_44 = 1f;
                                                    }
                                                    let _e4749 = local_44;
                                                    ao_i = _e4749;
                                                    let _e4751 = t;
                                                    let _e4753 = ip;
                                                    let _e4756 = v_uv2_1;
                                                    let _e4757 = textureSample(light_map_tex, light_map_smp, _e4756);
                                                    let _e4759 = ao_i;
                                                    let _e4762 = amb;
                                                    colour_4 = ((_e4751.xyz * _e4753.x) * (_e4757.xyz + ((_e4759 + 0.05f) * _e4762)));
                                                    let _e4766 = has_em;
                                                    if _e4766 {
                                                        let _e4767 = colour_4;
                                                        let _e4768 = v_uv0_1;
                                                        let _e4769 = draw;
                                                        let _e4773 = textureSample(layer_c_tex, layer_c_smp, (_e4768 * _e4769.tint.xy));
                                                        let _e4775 = ip;
                                                        colour_4 = (_e4767 + (_e4773.xyz * _e4775.x));
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e4779 = t;
                                                    let _e4781 = ip;
                                                    let _e4784 = amb;
                                                    let _e4786 = v_uv0_1;
                                                    let _e4787 = draw;
                                                    let _e4791 = textureSample(light_map_tex, light_map_smp, (_e4786 * _e4787.tint.xy));
                                                    let _e4793 = ip;
                                                    colour_4 = (((_e4779.xyz * _e4781.x) * _e4784) + (_e4791.xyz * _e4793.x));
                                                }
                                            }
                                            let _e4797 = colour_4;
                                            let _e4798 = draw;
                                            colour_4 = (_e4797 * _e4798.up.w);
                                        }
                                    }
                                    let _e4802 = colour_4;
                                    let _e4803 = eye_dist;
                                    let _e4804 = view;
                                    let _e4806 = up_10;
                                    let _e4807 = sun_8;
                                    let _e4808 = apply_haze_dir(_e4802, _e4803, -(_e4804), _e4806, _e4807);
                                    colour_4 = _e4808;
                                    let _e4815 = blend_2;
                                    if ((kWorldPassMode == 2i) || ((kWorldPassMode == 3i) && (_e4815 == kCoverage))) {
                                        {
                                            let _e4819 = a2c_alpha;
                                            alpha = _e4819;
                                        }
                                    } else {
                                        let _e4822 = blend_2;
                                        if ((kWorldPassMode == 3i) && (_e4822 == kAlpha)) {
                                            {
                                                let _e4825 = flags;
                                                let _e4829 = flags;
                                                if (((_e4825 & kFlagVertexFade) != 0u) && ((_e4829 & kFlagDecalNoise) != 0u)) {
                                                    {
                                                        let _e4834 = draw;
                                                        c4_ = unpack2x16float(bitcast<u32>(_e4834.params.w));
                                                        let _e4840 = v_uv0_1;
                                                        let _e4841 = draw;
                                                        let _e4845 = textureSample(splat_map_tex, splat_map_smp, (_e4840 * _e4841.tint.zw));
                                                        mask_s = _e4845;
                                                        let _e4847 = c4_;
                                                        if (_e4847.y < 0f) {
                                                            {
                                                                let _e4851 = mask_s;
                                                                if (_e4851.w < 0.99f) {
                                                                    let _e4855 = mask_s;
                                                                    local_45 = _e4855.w;
                                                                } else {
                                                                    let _e4857 = mask_s;
                                                                    local_45 = dot(_e4857.xyz, vec3(0.3333f));
                                                                }
                                                                let _e4863 = local_45;
                                                                mask_val = _e4863;
                                                                let _e4865 = t;
                                                                let _e4867 = mask_val;
                                                                let _e4871 = v_colour_1;
                                                                alpha = ((_e4865.w * _e4867) * smoothstep(0.02f, 0.98f, clamp(_e4871.w, 0f, 1f)));
                                                            }
                                                        } else {
                                                            {
                                                                let _e4878 = mask_s;
                                                                if (_e4878.w < 0.99f) {
                                                                    let _e4882 = mask_s;
                                                                    local_46 = _e4882.w;
                                                                } else {
                                                                    let _e4884 = mask_s;
                                                                    local_46 = dot(_e4884.xyz, vec3(0.3333f));
                                                                }
                                                                let _e4890 = local_46;
                                                                noise_v = _e4890;
                                                                let _e4892 = c4_;
                                                                gain = min(abs(_e4892.x), 3.5f);
                                                                let _e4898 = c4_;
                                                                namp = min(abs(_e4898.y), 2.5f);
                                                                let _e4905 = gain;
                                                                let _e4906 = v_colour_1;
                                                                let _e4912 = namp;
                                                                let _e4913 = noise_v;
                                                                fade = clamp(((0.5f + (_e4905 * (_e4906.w - 0.5f))) - (_e4912 * (_e4913 - 0.5f))), 0f, 1f);
                                                                let _e4922 = t;
                                                                let _e4924 = fade;
                                                                alpha = (_e4922.w * _e4924);
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    let _e4926 = flags;
                                                    if ((_e4926 & kFlagRoad) != 0u) {
                                                        {
                                                            let _e4930 = v_colour_1;
                                                            raw_a = clamp(_e4930.z, 0f, 1f);
                                                            let _e4936 = flags;
                                                            if ((_e4936 & kFlagRoadNoise) != 0u) {
                                                                {
                                                                    let _e4940 = road_noise_luma;
                                                                    if (_e4940 >= 0f) {
                                                                        let _e4943 = road_noise_luma;
                                                                        local_47 = _e4943;
                                                                    } else {
                                                                        let _e4944 = v_uv0_1;
                                                                        let _e4947 = textureSample(splat_map_tex, splat_map_smp, (_e4944 * 0.5f));
                                                                        local_47 = dot(_e4947.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                                                    }
                                                                    let _e4955 = local_47;
                                                                    rn = _e4955;
                                                                    let _e4959 = raw_a;
                                                                    let _e4964 = raw_a;
                                                                    mid_mask = (smoothstep(0f, 0.18f, _e4959) * (1f - smoothstep(0.82f, 1f, _e4964)));
                                                                    let _e4969 = raw_a;
                                                                    let _e4970 = rn;
                                                                    let _e4975 = mid_mask;
                                                                    raw_a = clamp((_e4969 + (((_e4970 - 0.5f) * 0.38f) * _e4975)), 0f, 1f);
                                                                }
                                                            }
                                                            let _e4983 = raw_a;
                                                            alpha = smoothstep(0.02f, 0.98f, _e4983);
                                                        }
                                                    } else {
                                                        let _e4985 = flags;
                                                        if ((_e4985 & kFlagVertexLit) != 0u) {
                                                            {
                                                                let _e4989 = t;
                                                                alpha = clamp(_e4989.w, 0f, 1f);
                                                            }
                                                        } else {
                                                            {
                                                                let _e4994 = t;
                                                                let _e4996 = flags;
                                                                if ((_e4996 & kFlagVertexFade) != 0u) {
                                                                    let _e5000 = v_colour_1;
                                                                    local_48 = _e5000.x;
                                                                } else {
                                                                    let _e5002 = v_colour_1;
                                                                    local_48 = _e5002.w;
                                                                }
                                                                let _e5005 = local_48;
                                                                alpha = (_e4994.w * _e5005);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    let _e5007 = colour_4;
                                    let _e5008 = out_rgb(_e5007);
                                    encoded_2 = _e5008;
                                    let _e5010 = blend_2;
                                    if (_e5010 == kAlpha) {
                                        {
                                            let _e5012 = encoded_2;
                                            let _e5013 = alpha;
                                            let _e5014 = (_e5012 * _e5013);
                                            let _e5015 = alpha;
                                            out_color = vec4<f32>(_e5014.x, _e5014.y, _e5014.z, _e5015);
                                            return;
                                        }
                                    } else {
                                        let _e5020 = blend_2;
                                        if ((_e5020 == kOpaque) && kLinearOut) {
                                            {
                                                let _e5023 = encoded_2;
                                                let _e5024 = surf_gloss;
                                                out_color = vec4<f32>(_e5023.x, _e5023.y, _e5023.z, _e5024);
                                                return;
                                            }
                                        } else {
                                            {
                                                let _e5029 = encoded_2;
                                                let _e5030 = alpha;
                                                out_color = vec4<f32>(_e5029.x, _e5029.y, _e5029.z, _e5030);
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
