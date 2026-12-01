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

fn perturb_normal_dxy_dp(n_4: vec3<f32>, dp1_: vec3<f32>, dp2_: vec3<f32>, uv_4: vec2<f32>, dxy: vec2<f32>) -> vec3<f32> {
    var n_5: vec3<f32>;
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

    n_5 = n_4;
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
    let _e194 = n_5;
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
        let _e239 = n_5;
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
    let _e258 = n_5;
    let _e259 = nz;
    return normalize((vec3<f32>(((_e250 * _e251) + (_e253 * _e254))) + (_e258 * _e259)));
}

fn perturb_normal_dxy(n_6: vec3<f32>, pos: vec3<f32>, uv_6: vec2<f32>, dxy_2: vec2<f32>) -> vec3<f32> {
    var n_7: vec3<f32>;
    var pos_1: vec3<f32>;
    var uv_7: vec2<f32>;
    var dxy_3: vec2<f32>;

    n_7 = n_6;
    pos_1 = pos;
    uv_7 = uv_6;
    dxy_3 = dxy_2;
    let _e177 = n_7;
    let _e178 = pos_1;
    let _e179 = dpdx(_e178);
    let _e180 = pos_1;
    let _e181 = dpdy(_e180);
    let _e182 = uv_7;
    let _e183 = dxy_3;
    let _e184 = perturb_normal_dxy_dp(_e177, _e179, _e181, _e182, _e183);
    return _e184;
}

fn perturb_normal(n_8: vec3<f32>, pos_2: vec3<f32>, uv_8: vec2<f32>, nm_xy: vec2<f32>) -> vec3<f32> {
    var n_9: vec3<f32>;
    var pos_3: vec3<f32>;
    var uv_9: vec2<f32>;
    var nm_xy_1: vec2<f32>;

    n_9 = n_8;
    pos_3 = pos_2;
    uv_9 = uv_8;
    nm_xy_1 = nm_xy;
    let _e177 = n_9;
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

fn hex_hash22_(p_10: vec2<f32>) -> vec2<f32> {
    var p_11: vec2<f32>;
    var p3_: vec3<f32>;

    p_11 = p_10;
    let _e171 = p_11;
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
    var blend_1: u32;
    var flags: u32;
    var up_10: vec3<f32>;
    var sun_8: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var local_13: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_14: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_15: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_16: f32;
    var shadow_scale: f32;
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
    var c_9: vec4<f32>;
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
    var c_10: vec4<f32>;
    var raw_c: f32;
    var edge_mask_c: f32;
    var local_17: f32;
    var rn_spec: f32;
    var r_mod: vec3<f32>;
    var n_10: vec3<f32>;
    var spec_slot_is_norm_b: bool = false;
    var local_18: f32;
    var local_19: f32;
    var local_20: f32;
    var nm_near: f32;
    var local_21: f32;
    var local_22: f32;
    var local_23: f32;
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
    var local_24: vec3<f32>;
    var s_val: f32;
    var local_25: f32;
    var shade: f32;
    var local_26: f32;
    var ibl_amb: f32;
    var hemi_amb: vec3<f32>;
    var light: vec3<f32>;
    var colour_4: vec3<f32>;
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
    var local_27: f32;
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
    var local_28: vec3<f32>;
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
    var local_29: f32;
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
    var local_30: i32;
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
    var c_11: vec4<f32>;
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
    var local_31: vec3<f32>;
    var em: vec3<f32>;
    var ip: vec2<f32>;
    var amb: vec3<f32>;
    var local_32: f32;
    var ao_i: f32;
    var alpha: f32 = 1f;
    var encoded: vec3<f32>;

    let _e169 = draw;
    blend_1 = u32((_e169.params.x + 0.5f));
    let _e176 = draw;
    flags = u32(round(_e176.params.y));
    let _e182 = draw;
    up_10 = normalize(_e182.up.xyz);
    let _e187 = draw;
    sun_8 = normalize(_e187.sun.xyz);
    let _e192 = frame;
    let _e195 = v_position_1;
    to_eye = (_e192.eye.xyz - _e195);
    let _e198 = to_eye;
    eye_dist = length(_e198);
    let _e201 = to_eye;
    let _e202 = eye_dist;
    view = vec3<f32>((_e201 / vec3(max(_e202, 0.0001f))));
    let _e210 = v_normal_1;
    n_geom = normalize(_e210);
    let _e212 = blend_1;
    let _e214 = flags;
    let _e219 = flags;
    let _e224 = n_geom;
    let _e225 = view;
    if ((((_e212 == kCoverage) || ((_e214 & kFlagAnimFlag) != 0u)) && ((_e219 & kFlagBillboard) == 0u)) && (dot(_e224, _e225) < 0f)) {
        {
            let _e230 = n_geom;
            n_geom = -(_e230);
        }
    }
    let _e232 = frame;
    if (_e232.sun_color.w >= 0f) {
        let _e237 = frame;
        local_13 = _e237.sun_color.xyz;
    } else {
        local_13 = kSunColour;
    }
    let _e241 = local_13;
    sun_col = _e241;
    let _e243 = frame;
    if (_e243.sun_color.w >= 0f) {
        let _e248 = frame;
        local_14 = _e248.sky_color.xyz;
    } else {
        local_14 = kSkyColour;
    }
    let _e252 = local_14;
    sky_col = _e252;
    let _e254 = frame;
    if (_e254.sun_color.w >= 0f) {
        let _e259 = frame;
        local_15 = _e259.ground_color.xyz;
    } else {
        local_15 = kGroundColour;
    }
    let _e263 = local_15;
    gnd_col = _e263;
    let _e265 = frame;
    if (_e265.sun_color.w >= 0f) {
        let _e270 = frame;
        local_16 = clamp(_e270.sun_color.w, 0f, 1f);
    } else {
        let _e276 = frame;
        local_16 = clamp(_e276.shadow.z, 0f, 1f);
    }
    let _e283 = local_16;
    shadow_scale = _e283;
    let _e300 = v_uv0_1;
    let _e301 = draw;
    uv_b_saved = (_e300 * _e301.tint.zw);
    let _e317 = flags;
    if ((_e317 & kFlagTextured) != 0u) {
        {
            let _e328 = frame;
            hex_global = ((((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kEnvProbe)) && !(kMobileFast)) && (_e328.shadow_bias.z > 0.5f));
            let _e335 = hex_global;
            let _e336 = flags;
            let _e344 = flags;
            let _e352 = n_geom;
            let _e353 = up_10;
            hex_eligible = (((_e335 && ((_e336 & 12u) != 0u)) && ((_e344 & 1048608u) == 0u)) && (abs(dot(_e352, _e353)) > 0.78f));
            let _e360 = hex_eligible;
            let _e361 = eye_dist;
            use_hex = (_e360 && (_e361 < 220f));
            let _e365 = v_uv0_1;
            let _e366 = draw;
            uv_a = (_e365 * _e366.tint.xy);
            let _e371 = hex_global;
            if _e371 {
                {
                    let _e372 = uv_a;
                    let _e373 = dpdx(_e372);
                    uv_a_dx = _e373;
                    let _e375 = uv_a;
                    let _e376 = dpdy(_e375);
                    uv_a_dy = _e376;
                    let _e378 = use_hex;
                    if _e378 {
                        {
                            loop {
                                {
                                    let _e380 = uv_a;
                                    let _e383 = hex_tile_setup(_e380, (&_bw));
                                    hex_a = _e383;
                                    let _e384 = hex_a;
                                    let _e386 = hex_a;
                                    let _e388 = uv_a_dx;
                                    let _e389 = hex_rot_v(_e386.cs1_, _e388);
                                    let _e390 = hex_a;
                                    let _e392 = uv_a_dy;
                                    let _e393 = hex_rot_v(_e390.cs1_, _e392);
                                    let _e394 = textureSampleGrad(albedo_tex, albedo_smp, _e384.uv1_, _e389, _e393);
                                    _c1_ = _e394;
                                    let _e396 = hex_a;
                                    let _e398 = hex_a;
                                    let _e400 = uv_a_dx;
                                    let _e401 = hex_rot_v(_e398.cs2_, _e400);
                                    let _e402 = hex_a;
                                    let _e404 = uv_a_dy;
                                    let _e405 = hex_rot_v(_e402.cs2_, _e404);
                                    let _e406 = textureSampleGrad(albedo_tex, albedo_smp, _e396.uv2_, _e401, _e405);
                                    _c2_ = _e406;
                                    let _e408 = hex_a;
                                    let _e410 = hex_a;
                                    let _e412 = uv_a_dx;
                                    let _e413 = hex_rot_v(_e410.cs3_, _e412);
                                    let _e414 = hex_a;
                                    let _e416 = uv_a_dy;
                                    let _e417 = hex_rot_v(_e414.cs3_, _e416);
                                    let _e418 = textureSampleGrad(albedo_tex, albedo_smp, _e408.uv3_, _e413, _e417);
                                    _c3_ = _e418;
                                    let _e420 = _c1_;
                                    let _e421 = _c2_;
                                    let _e422 = _c3_;
                                    let _e423 = _bw;
                                    let _e424 = hex_tile_weights(_e420, _e421, _e422, _e423);
                                    hex_w_a = _e424;
                                    let _e425 = _c1_;
                                    let _e426 = hex_w_a;
                                    let _e429 = _c2_;
                                    let _e430 = hex_w_a;
                                    let _e434 = _c3_;
                                    let _e435 = hex_w_a;
                                    t = (((_e425 * _e426.x) + (_e429 * _e430.y)) + (_e434 * _e435.z));
                                }
                                if true {
                                    break;
                                }
                            }
                        }
                    } else {
                        {
                            let _e441 = uv_a;
                            let _e442 = uv_a_dx;
                            let _e443 = uv_a_dy;
                            let _e444 = textureSampleGrad(albedo_tex, albedo_smp, _e441, _e442, _e443);
                            t = _e444;
                        }
                    }
                }
            } else {
                {
                    let _e445 = uv_a;
                    let _e446 = textureSample(albedo_tex, albedo_smp, _e445);
                    t = _e446;
                }
            }
            let _e449 = flags;
            if ((kWorldPassMode != 2i) && ((_e449 & 12u) != 0u)) {
                {
                    let _e457 = v_uv0_1;
                    let _e458 = draw;
                    uv_b = (_e457 * _e458.tint.zw);
                    let _e463 = uv_b;
                    uv_b_saved = _e463;
                    let _e465 = hex_global;
                    if _e465 {
                        {
                            let _e466 = uv_b;
                            let _e467 = dpdx(_e466);
                            uv_b_dx = _e467;
                            let _e469 = uv_b;
                            let _e470 = dpdy(_e469);
                            uv_b_dy = _e470;
                            let _e472 = use_hex;
                            if _e472 {
                                {
                                    loop {
                                        {
                                            let _e474 = uv_b;
                                            let _e477 = hex_tile_setup(_e474, (&_bw_1));
                                            hex_b = _e477;
                                            let _e478 = hex_b;
                                            let _e480 = hex_b;
                                            let _e482 = uv_b_dx;
                                            let _e483 = hex_rot_v(_e480.cs1_, _e482);
                                            let _e484 = hex_b;
                                            let _e486 = uv_b_dy;
                                            let _e487 = hex_rot_v(_e484.cs1_, _e486);
                                            let _e488 = textureSampleGrad(layer_b_tex, layer_b_smp, _e478.uv1_, _e483, _e487);
                                            _c1_1 = _e488;
                                            let _e490 = hex_b;
                                            let _e492 = hex_b;
                                            let _e494 = uv_b_dx;
                                            let _e495 = hex_rot_v(_e492.cs2_, _e494);
                                            let _e496 = hex_b;
                                            let _e498 = uv_b_dy;
                                            let _e499 = hex_rot_v(_e496.cs2_, _e498);
                                            let _e500 = textureSampleGrad(layer_b_tex, layer_b_smp, _e490.uv2_, _e495, _e499);
                                            _c2_1 = _e500;
                                            let _e502 = hex_b;
                                            let _e504 = hex_b;
                                            let _e506 = uv_b_dx;
                                            let _e507 = hex_rot_v(_e504.cs3_, _e506);
                                            let _e508 = hex_b;
                                            let _e510 = uv_b_dy;
                                            let _e511 = hex_rot_v(_e508.cs3_, _e510);
                                            let _e512 = textureSampleGrad(layer_b_tex, layer_b_smp, _e502.uv3_, _e507, _e511);
                                            _c3_1 = _e512;
                                            let _e514 = _c1_1;
                                            let _e515 = _c2_1;
                                            let _e516 = _c3_1;
                                            let _e517 = _bw_1;
                                            let _e518 = hex_tile_weights(_e514, _e515, _e516, _e517);
                                            hex_w_b = _e518;
                                            let _e519 = _c1_1;
                                            let _e520 = hex_w_b;
                                            let _e523 = _c2_1;
                                            let _e524 = hex_w_b;
                                            let _e528 = _c3_1;
                                            let _e529 = hex_w_b;
                                            b = (((_e519 * _e520.x) + (_e523 * _e524.y)) + (_e528 * _e529.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e535 = uv_b;
                                    let _e536 = uv_b_dx;
                                    let _e537 = uv_b_dy;
                                    let _e538 = textureSampleGrad(layer_b_tex, layer_b_smp, _e535, _e536, _e537);
                                    b = _e538;
                                }
                            }
                        }
                    } else {
                        {
                            let _e539 = uv_b;
                            let _e540 = textureSample(layer_b_tex, layer_b_smp, _e539);
                            b = _e540;
                        }
                    }
                    let _e541 = flags;
                    if ((_e541 & kFlagSplat) != 0u) {
                        {
                            let _e545 = v_uv1_1;
                            let _e546 = textureSample(splat_map_tex, splat_map_smp, _e545);
                            sp = _e546;
                            let _e548 = sp;
                            layer_b_w = clamp(_e548.x, 0f, 1f);
                            let _e553 = t;
                            let _e554 = b;
                            let _e555 = layer_b_w;
                            t = mix(_e553, _e554, vec4(_e555));
                            let _e558 = flags;
                            if ((_e558 & kFlagLayerC) != 0u) {
                                {
                                    let _e562 = draw;
                                    tc = unpack2x16float(bitcast<u32>(_e562.params.w));
                                    let _e568 = tc;
                                    if (abs(_e568.x) < 0.0001f) {
                                        let _e574 = draw;
                                        tc.x = _e574.tint.z;
                                    }
                                    let _e577 = tc;
                                    if (abs(_e577.y) < 0.0001f) {
                                        let _e583 = draw;
                                        tc.y = _e583.tint.w;
                                    }
                                    let _e586 = v_uv0_1;
                                    let _e587 = tc;
                                    uv_c = (_e586 * _e587);
                                    let _e591 = hex_global;
                                    if _e591 {
                                        {
                                            let _e592 = uv_c;
                                            let _e593 = dpdx(_e592);
                                            uv_c_dx = _e593;
                                            let _e595 = uv_c;
                                            let _e596 = dpdy(_e595);
                                            uv_c_dy = _e596;
                                            let _e598 = use_hex;
                                            if _e598 {
                                                {
                                                    loop {
                                                        {
                                                            loop {
                                                                {
                                                                    let _e602 = uv_c;
                                                                    let _e605 = hex_tile_setup(_e602, (&_bw_2));
                                                                    _hs = _e605;
                                                                    let _e606 = _hs;
                                                                    let _e608 = _hs;
                                                                    let _e610 = uv_c_dx;
                                                                    let _e611 = hex_rot_v(_e608.cs1_, _e610);
                                                                    let _e612 = _hs;
                                                                    let _e614 = uv_c_dy;
                                                                    let _e615 = hex_rot_v(_e612.cs1_, _e614);
                                                                    let _e616 = textureSampleGrad(layer_c_tex, layer_c_smp, _e606.uv1_, _e611, _e615);
                                                                    _c1_2 = _e616;
                                                                    let _e618 = _hs;
                                                                    let _e620 = _hs;
                                                                    let _e622 = uv_c_dx;
                                                                    let _e623 = hex_rot_v(_e620.cs2_, _e622);
                                                                    let _e624 = _hs;
                                                                    let _e626 = uv_c_dy;
                                                                    let _e627 = hex_rot_v(_e624.cs2_, _e626);
                                                                    let _e628 = textureSampleGrad(layer_c_tex, layer_c_smp, _e618.uv2_, _e623, _e627);
                                                                    _c2_2 = _e628;
                                                                    let _e630 = _hs;
                                                                    let _e632 = _hs;
                                                                    let _e634 = uv_c_dx;
                                                                    let _e635 = hex_rot_v(_e632.cs3_, _e634);
                                                                    let _e636 = _hs;
                                                                    let _e638 = uv_c_dy;
                                                                    let _e639 = hex_rot_v(_e636.cs3_, _e638);
                                                                    let _e640 = textureSampleGrad(layer_c_tex, layer_c_smp, _e630.uv3_, _e635, _e639);
                                                                    _c3_2 = _e640;
                                                                    let _e642 = _c1_2;
                                                                    let _e643 = _c2_2;
                                                                    let _e644 = _c3_2;
                                                                    let _e645 = _bw_2;
                                                                    let _e646 = hex_tile_weights(_e642, _e643, _e644, _e645);
                                                                    _hw = _e646;
                                                                    let _e647 = _c1_2;
                                                                    let _e648 = _hw;
                                                                    let _e651 = _c2_2;
                                                                    let _e652 = _hw;
                                                                    let _e656 = _c3_2;
                                                                    let _e657 = _hw;
                                                                    c_9 = (((_e647 * _e648.x) + (_e651 * _e652.y)) + (_e656 * _e657.z));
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
                                                    let _e665 = uv_c;
                                                    let _e666 = uv_c_dx;
                                                    let _e667 = uv_c_dy;
                                                    let _e668 = textureSampleGrad(layer_c_tex, layer_c_smp, _e665, _e666, _e667);
                                                    c_9 = _e668;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e669 = uv_c;
                                            let _e670 = textureSample(layer_c_tex, layer_c_smp, _e669);
                                            c_9 = _e670;
                                        }
                                    }
                                    let _e671 = sp;
                                    let _e675 = c_9;
                                    wc = clamp((_e671.y * mix(0.45f, 1f, _e675.w)), 0f, 1f);
                                    let _e683 = wc;
                                    layer_c_w = _e683;
                                    let _e684 = t;
                                    let _e685 = c_9;
                                    let _e686 = wc;
                                    t = mix(_e684, _e685, vec4(_e686));
                                }
                            }
                        }
                    } else {
                        {
                            let _e693 = eye_dist;
                            let _e698 = flags;
                            let _e703 = flags;
                            if (((!(kEnvProbe) && (!(kMobileFast) || (_e693 < 50f))) && ((_e698 & kFlagRoad) != 0u)) && ((_e703 & kFlagRoadNoise) != 0u)) {
                                {
                                    let _e708 = v_uv0_1;
                                    let _e711 = textureSample(splat_map_tex, splat_map_smp, (_e708 * 0.5f));
                                    road_noise_luma = dot(_e711.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                                    let _e718 = road_noise_luma;
                                    noise_edge = ((_e718 - 0.5f) * 0.3f);
                                }
                            }
                            let _e723 = v_colour_1;
                            raw_b = clamp(_e723.x, 0f, 1f);
                            let _e731 = raw_b;
                            let _e736 = raw_b;
                            edge_mask_b = (smoothstep(0f, 0.12f, _e731) * (1f - smoothstep(0.88f, 1f, _e736)));
                            let _e741 = raw_b;
                            let _e742 = noise_edge;
                            let _e743 = edge_mask_b;
                            layer_b_w = clamp((_e741 + (_e742 * _e743)), 0f, 1f);
                            let _e749 = t;
                            let _e750 = b;
                            let _e751 = layer_b_w;
                            t = mix(_e749, _e750, vec4(_e751));
                            let _e754 = flags;
                            let _e758 = flags;
                            if (((_e754 & kFlagRoad) != 0u) && ((_e758 & kFlagLayerC) != 0u)) {
                                {
                                    let _e763 = draw;
                                    tc_1 = unpack2x16float(bitcast<u32>(_e763.params.w));
                                    let _e769 = tc_1;
                                    if (abs(_e769.x) < 0.0001f) {
                                        let _e775 = draw;
                                        tc_1.x = _e775.tint.z;
                                    }
                                    let _e778 = tc_1;
                                    if (abs(_e778.y) < 0.0001f) {
                                        let _e784 = draw;
                                        tc_1.y = _e784.tint.w;
                                    }
                                    let _e787 = v_uv0_1;
                                    let _e788 = tc_1;
                                    let _e790 = textureSample(layer_c_tex, layer_c_smp, (_e787 * _e788));
                                    c_10 = _e790;
                                    let _e792 = v_colour_1;
                                    raw_c = clamp(_e792.y, 0f, 1f);
                                    let _e800 = raw_c;
                                    let _e805 = raw_c;
                                    edge_mask_c = (smoothstep(0f, 0.12f, _e800) * (1f - smoothstep(0.88f, 1f, _e805)));
                                    let _e810 = raw_c;
                                    let _e811 = noise_edge;
                                    let _e812 = edge_mask_c;
                                    layer_c_w = clamp((_e810 + (_e811 * _e812)), 0f, 1f);
                                    let _e818 = t;
                                    let _e819 = c_10;
                                    let _e820 = layer_c_w;
                                    t = mix(_e818, _e819, vec4(_e820));
                                }
                            }
                        }
                    }
                }
            }
            let _e827 = flags;
            if (((kWorldPassMode != 2i) && !(kEnvProbe)) && ((_e827 & kFlagRoad) != 0u)) {
                {
                    let _e832 = flags;
                    let _e837 = eye_dist;
                    if (((_e832 & kFlagRoadNoise) != 0u) && (!(kMobileFast) || (_e837 < 50f))) {
                        {
                            let _e842 = road_noise_luma;
                            if (_e842 >= 0f) {
                                let _e845 = road_noise_luma;
                                local_17 = _e845;
                            } else {
                                let _e846 = v_uv0_1;
                                let _e849 = textureSample(splat_map_tex, splat_map_smp, (_e846 * 0.5f));
                                local_17 = dot(_e849.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
                            }
                            let _e857 = local_17;
                            rn_spec = _e857;
                            let _e859 = road_spec_mod;
                            let _e862 = rn_spec;
                            road_spec_mod = (_e859 * mix(0.88f, 1.12f, _e862));
                        }
                    }
                    let _e865 = flags;
                    let _e870 = eye_dist;
                    if (((_e865 & kFlagRoadModulate) != 0u) && (!(kMobileFast) || (_e870 < 85f))) {
                        {
                            let _e875 = v_uv1_1;
                            let _e876 = textureSample(spec_map_tex, spec_map_smp, _e875);
                            r_mod = _e876.xyz;
                            let _e879 = t;
                            let _e881 = t;
                            let _e887 = r_mod;
                            let _e894 = (_e881.xyz * clamp(mix(vec3(0.82f), vec3(1.16f), _e887), vec3(0.75f), vec3(1.22f)));
                            t.x = _e894.x;
                            t.y = _e894.y;
                            t.z = _e894.z;
                            let _e901 = road_spec_mod;
                            let _e904 = r_mod;
                            road_spec_mod = (_e901 * mix(0.86f, 1.14f, dot(_e904, vec3(0.3333f))));
                        }
                    }
                }
            }
        }
    } else {
        let _e910 = flags;
        if ((_e910 & kFlagVertexLit) != 0u) {
            {
                let _e914 = v_colour_1;
                let _e919 = draw;
                let _e922 = (pow(_e914.xyz, vec3(2.2f)) * _e919.tint.xyz);
                let _e923 = v_colour_1;
                t = vec4<f32>(_e922.x, _e922.y, _e922.z, _e923.w);
            }
        } else {
            {
                let _e929 = draw;
                let _e931 = _e929.tint.xyz;
                t = vec4<f32>(_e931.x, _e931.y, _e931.z, 1f);
            }
        }
    }
    let _e937 = n_geom;
    n_10 = _e937;
    let _e942 = flags;
    let _e947 = flags;
    let _e952 = draw;
    if (((!(kEnvProbe) && ((_e942 & kFlagNormalMap) != 0u)) && ((_e947 & kFlagBillboard) == 0u)) && (_e952.params.z < 0.5f)) {
        {
            if kMobileFast {
                let _e958 = flags;
                if ((_e958 & kFlagRoad) != 0u) {
                    local_18 = 55f;
                } else {
                    local_18 = 45f;
                }
                let _e965 = local_18;
                local_20 = _e965;
            } else {
                let _e966 = flags;
                if ((_e966 & kFlagRoad) != 0u) {
                    local_19 = 95f;
                } else {
                    local_19 = 75f;
                }
                let _e973 = local_19;
                local_20 = _e973;
            }
            let _e975 = local_20;
            nm_near = _e975;
            if kMobileFast {
                let _e977 = flags;
                if ((_e977 & kFlagRoad) != 0u) {
                    local_21 = 95f;
                } else {
                    local_21 = 80f;
                }
                let _e984 = local_21;
                local_23 = _e984;
            } else {
                let _e985 = flags;
                if ((_e985 & kFlagRoad) != 0u) {
                    local_22 = 165f;
                } else {
                    local_22 = 130f;
                }
                let _e992 = local_22;
                local_23 = _e992;
            }
            let _e994 = local_23;
            nm_far = _e994;
            let _e997 = nm_near;
            let _e998 = nm_far;
            let _e999 = eye_dist;
            fade_nm = (1f - smoothstep(_e997, _e998, _e999));
            let _e1003 = fade_nm;
            if (_e1003 > 0.001f) {
                {
                    let _e1011 = frame;
                    hex_global_nm = (((kEnableHexTiling && (kWorldPassMode != 2i)) && !(kMobileFast)) && (_e1011.shadow_bias.z > 0.5f));
                    let _e1018 = v_uv0_1;
                    let _e1019 = draw;
                    nm_uv = (_e1018 * _e1019.tint.xy);
                    let _e1025 = hex_global_nm;
                    if _e1025 {
                        {
                            let _e1026 = nm_uv;
                            let _e1027 = dpdx(_e1026);
                            nm_dx = _e1027;
                            let _e1029 = nm_uv;
                            let _e1030 = dpdy(_e1029);
                            nm_dy = _e1030;
                            let _e1032 = use_hex;
                            if _e1032 {
                                {
                                    loop {
                                        {
                                            let _e1033 = hex_a;
                                            let _e1035 = hex_a;
                                            let _e1037 = hex_a;
                                            let _e1039 = nm_dx;
                                            let _e1040 = hex_rot_v(_e1037.cs1_, _e1039);
                                            let _e1041 = hex_a;
                                            let _e1043 = nm_dy;
                                            let _e1044 = hex_rot_v(_e1041.cs1_, _e1043);
                                            let _e1045 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1035.uv1_, _e1040, _e1044);
                                            let _e1052 = hex_rot_t(_e1033.cs1_, ((_e1045.xy * 2f) - vec2(1f)));
                                            _n1_ = _e1052;
                                            let _e1054 = hex_a;
                                            let _e1056 = hex_a;
                                            let _e1058 = hex_a;
                                            let _e1060 = nm_dx;
                                            let _e1061 = hex_rot_v(_e1058.cs2_, _e1060);
                                            let _e1062 = hex_a;
                                            let _e1064 = nm_dy;
                                            let _e1065 = hex_rot_v(_e1062.cs2_, _e1064);
                                            let _e1066 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1056.uv2_, _e1061, _e1065);
                                            let _e1073 = hex_rot_t(_e1054.cs2_, ((_e1066.xy * 2f) - vec2(1f)));
                                            _n2_ = _e1073;
                                            let _e1075 = hex_a;
                                            let _e1077 = hex_a;
                                            let _e1079 = hex_a;
                                            let _e1081 = nm_dx;
                                            let _e1082 = hex_rot_v(_e1079.cs3_, _e1081);
                                            let _e1083 = hex_a;
                                            let _e1085 = nm_dy;
                                            let _e1086 = hex_rot_v(_e1083.cs3_, _e1085);
                                            let _e1087 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1077.uv3_, _e1082, _e1086);
                                            let _e1094 = hex_rot_t(_e1075.cs3_, ((_e1087.xy * 2f) - vec2(1f)));
                                            _n3_ = _e1094;
                                            let _e1096 = _n1_;
                                            let _e1097 = hex_w_a;
                                            let _e1100 = _n2_;
                                            let _e1101 = hex_w_a;
                                            let _e1105 = _n3_;
                                            let _e1106 = hex_w_a;
                                            nm_dxy = (((_e1096 * _e1097.x) + (_e1100 * _e1101.y)) + (_e1105 * _e1106.z));
                                        }
                                        if true {
                                            break;
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1112 = nm_uv;
                                    let _e1113 = nm_dx;
                                    let _e1114 = nm_dy;
                                    let _e1115 = textureSampleGrad(normal_map_tex, normal_map_smp, _e1112, _e1113, _e1114);
                                    nm_dxy = ((_e1115.xy * 2f) - vec2(1f));
                                }
                            }
                        }
                    } else {
                        {
                            let _e1122 = nm_uv;
                            let _e1123 = textureSample(normal_map_tex, normal_map_smp, _e1122);
                            nm_dxy = ((_e1123.xy * 2f) - vec2(1f));
                        }
                    }
                    let _e1130 = v_position_1;
                    let _e1131 = dpdx(_e1130);
                    dp1_2 = _e1131;
                    let _e1133 = v_position_1;
                    let _e1134 = dpdy(_e1133);
                    dp2_2 = _e1134;
                    let _e1136 = n_geom;
                    let _e1137 = dp1_2;
                    let _e1138 = dp2_2;
                    let _e1139 = nm_uv;
                    let _e1140 = nm_dxy;
                    let _e1141 = perturb_normal_dxy_dp(_e1136, _e1137, _e1138, _e1139, _e1140);
                    np = _e1141;
                    let _e1146 = flags;
                    let _e1151 = flags;
                    let _e1159 = layer_b_w;
                    if (((!(kMobileFast) && ((_e1146 & kFlagSpecMap) != 0u)) && ((_e1151 & 12u) != 0u)) && (_e1159 > 0.01f)) {
                        {
                            let _e1164 = hex_global_nm;
                            if _e1164 {
                                {
                                    let _e1165 = uv_b_saved;
                                    let _e1166 = dpdx(_e1165);
                                    sb_dx = _e1166;
                                    let _e1168 = uv_b_saved;
                                    let _e1169 = dpdy(_e1168);
                                    sb_dy = _e1169;
                                    let _e1171 = uv_b_saved;
                                    let _e1172 = sb_dx;
                                    let _e1173 = sb_dy;
                                    let _e1174 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1171, _e1172, _e1173);
                                    sp_b_probe = _e1174;
                                    let _e1175 = sp_b_probe;
                                    let _e1179 = sp_b_probe;
                                    let _e1184 = sp_b_probe;
                                    if (((_e1175.z < 0.002f) && (_e1179.x > 0.05f)) && (_e1184.y > 0.05f)) {
                                        {
                                            spec_slot_is_norm_b = true;
                                            let _e1191 = use_hex;
                                            if _e1191 {
                                                {
                                                    loop {
                                                        {
                                                            let _e1192 = hex_b;
                                                            let _e1194 = hex_b;
                                                            let _e1196 = hex_b;
                                                            let _e1198 = sb_dx;
                                                            let _e1199 = hex_rot_v(_e1196.cs1_, _e1198);
                                                            let _e1200 = hex_b;
                                                            let _e1202 = sb_dy;
                                                            let _e1203 = hex_rot_v(_e1200.cs1_, _e1202);
                                                            let _e1204 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1194.uv1_, _e1199, _e1203);
                                                            let _e1211 = hex_rot_t(_e1192.cs1_, ((_e1204.xy * 2f) - vec2(1f)));
                                                            _n1_1 = _e1211;
                                                            let _e1213 = hex_b;
                                                            let _e1215 = hex_b;
                                                            let _e1217 = hex_b;
                                                            let _e1219 = sb_dx;
                                                            let _e1220 = hex_rot_v(_e1217.cs2_, _e1219);
                                                            let _e1221 = hex_b;
                                                            let _e1223 = sb_dy;
                                                            let _e1224 = hex_rot_v(_e1221.cs2_, _e1223);
                                                            let _e1225 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1215.uv2_, _e1220, _e1224);
                                                            let _e1232 = hex_rot_t(_e1213.cs2_, ((_e1225.xy * 2f) - vec2(1f)));
                                                            _n2_1 = _e1232;
                                                            let _e1234 = hex_b;
                                                            let _e1236 = hex_b;
                                                            let _e1238 = hex_b;
                                                            let _e1240 = sb_dx;
                                                            let _e1241 = hex_rot_v(_e1238.cs3_, _e1240);
                                                            let _e1242 = hex_b;
                                                            let _e1244 = sb_dy;
                                                            let _e1245 = hex_rot_v(_e1242.cs3_, _e1244);
                                                            let _e1246 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1236.uv3_, _e1241, _e1245);
                                                            let _e1253 = hex_rot_t(_e1234.cs3_, ((_e1246.xy * 2f) - vec2(1f)));
                                                            _n3_1 = _e1253;
                                                            let _e1255 = _n1_1;
                                                            let _e1256 = hex_w_b;
                                                            let _e1259 = _n2_1;
                                                            let _e1260 = hex_w_b;
                                                            let _e1264 = _n3_1;
                                                            let _e1265 = hex_w_b;
                                                            nm_b_dxy = (((_e1255 * _e1256.x) + (_e1259 * _e1260.y)) + (_e1264 * _e1265.z));
                                                        }
                                                        if true {
                                                            break;
                                                        }
                                                    }
                                                }
                                            } else {
                                                {
                                                    let _e1271 = sp_b_probe;
                                                    nm_b_dxy = ((_e1271.xy * 2f) - vec2(1f));
                                                }
                                            }
                                            let _e1278 = n_geom;
                                            let _e1279 = dp1_2;
                                            let _e1280 = dp2_2;
                                            let _e1281 = uv_b_saved;
                                            let _e1282 = nm_b_dxy;
                                            let _e1283 = perturb_normal_dxy_dp(_e1278, _e1279, _e1280, _e1281, _e1282);
                                            np_b = _e1283;
                                            let _e1285 = np;
                                            let _e1286 = np_b;
                                            let _e1287 = layer_b_w;
                                            np = normalize(mix(_e1285, _e1286, vec3(_e1287)));
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e1291 = uv_b_saved;
                                    let _e1292 = textureSample(spec_map_tex, spec_map_smp, _e1291);
                                    sp_b_probe = _e1292;
                                    let _e1293 = sp_b_probe;
                                    let _e1297 = sp_b_probe;
                                    let _e1302 = sp_b_probe;
                                    if (((_e1293.z < 0.002f) && (_e1297.x > 0.05f)) && (_e1302.y > 0.05f)) {
                                        {
                                            spec_slot_is_norm_b = true;
                                            let _e1308 = sp_b_probe;
                                            nm_b_dxy_1 = ((_e1308.xy * 2f) - vec2(1f));
                                            let _e1316 = n_geom;
                                            let _e1317 = dp1_2;
                                            let _e1318 = dp2_2;
                                            let _e1319 = uv_b_saved;
                                            let _e1320 = nm_b_dxy_1;
                                            let _e1321 = perturb_normal_dxy_dp(_e1316, _e1317, _e1318, _e1319, _e1320);
                                            np_b_1 = _e1321;
                                            let _e1323 = np;
                                            let _e1324 = np_b_1;
                                            let _e1325 = layer_b_w;
                                            np = normalize(mix(_e1323, _e1324, vec3(_e1325)));
                                        }
                                    }
                                }
                            }
                        }
                    }
                    let _e1329 = spec_slot_is_norm_b;
                    let _e1331 = flags;
                    let _e1336 = layer_b_w;
                    let _e1339 = layer_c_w;
                    if ((!(_e1329) && ((_e1331 & kFlagRoad) != 0u)) && ((_e1336 > 0.01f) || (_e1339 > 0.01f))) {
                        {
                            let _e1344 = nm_strength;
                            let _e1347 = layer_b_w;
                            let _e1351 = layer_c_w;
                            nm_strength = (_e1344 * (mix(1f, 0.58f, _e1347) * mix(1f, 0.45f, _e1351)));
                        }
                    }
                    let _e1355 = n_geom;
                    let _e1356 = np;
                    let _e1357 = fade_nm;
                    let _e1358 = nm_strength;
                    n_10 = normalize(mix(_e1355, _e1356, vec3((_e1357 * _e1358))));
                }
            }
        }
    }
    let _e1366 = flags;
    let _e1371 = spec_slot_is_norm_b;
    let _e1374 = flags;
    let _e1379 = flags;
    let _e1387 = flags;
    has_real_spec = ((((!(kEnvProbe) && ((_e1366 & kFlagSpecMap) != 0u)) && !(_e1371)) && ((_e1374 & kFlagBillboard) == 0u)) && !(((kMobileFast && ((_e1379 & 12u) != 0u)) && ((_e1387 & kFlagNormalMap) != 0u))));
    let _e1395 = has_real_spec;
    if _e1395 {
        {
            let _e1396 = v_uv0_1;
            let _e1397 = draw;
            sp_uv = (_e1396 * _e1397.tint.xy);
            let _e1405 = frame;
            if ((kEnableHexTiling && !(kMobileFast)) && (_e1405.shadow_bias.z > 0.5f)) {
                {
                    let _e1411 = sp_uv;
                    let _e1412 = dpdx(_e1411);
                    sp_dx = _e1412;
                    let _e1414 = sp_uv;
                    let _e1415 = dpdy(_e1414);
                    sp_dy = _e1415;
                    let _e1417 = use_hex;
                    if _e1417 {
                        {
                            loop {
                                {
                                    let _e1418 = hex_a;
                                    let _e1420 = hex_a;
                                    let _e1422 = sp_dx;
                                    let _e1423 = hex_rot_v(_e1420.cs1_, _e1422);
                                    let _e1424 = hex_a;
                                    let _e1426 = sp_dy;
                                    let _e1427 = hex_rot_v(_e1424.cs1_, _e1426);
                                    let _e1428 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1418.uv1_, _e1423, _e1427);
                                    _s1_ = _e1428;
                                    let _e1430 = hex_a;
                                    let _e1432 = hex_a;
                                    let _e1434 = sp_dx;
                                    let _e1435 = hex_rot_v(_e1432.cs2_, _e1434);
                                    let _e1436 = hex_a;
                                    let _e1438 = sp_dy;
                                    let _e1439 = hex_rot_v(_e1436.cs2_, _e1438);
                                    let _e1440 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1430.uv2_, _e1435, _e1439);
                                    _s2_ = _e1440;
                                    let _e1442 = hex_a;
                                    let _e1444 = hex_a;
                                    let _e1446 = sp_dx;
                                    let _e1447 = hex_rot_v(_e1444.cs3_, _e1446);
                                    let _e1448 = hex_a;
                                    let _e1450 = sp_dy;
                                    let _e1451 = hex_rot_v(_e1448.cs3_, _e1450);
                                    let _e1452 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1442.uv3_, _e1447, _e1451);
                                    _s3_ = _e1452;
                                    let _e1454 = _s1_;
                                    let _e1455 = hex_w_a;
                                    let _e1458 = _s2_;
                                    let _e1459 = hex_w_a;
                                    let _e1463 = _s3_;
                                    let _e1464 = hex_w_a;
                                    sp_sample = (((_e1454 * _e1455.x) + (_e1458 * _e1459.y)) + (_e1463 * _e1464.z));
                                }
                                if true {
                                    break;
                                }
                            }
                        }
                    } else {
                        {
                            let _e1470 = sp_uv;
                            let _e1471 = sp_dx;
                            let _e1472 = sp_dy;
                            let _e1473 = textureSampleGrad(spec_map_tex, spec_map_smp, _e1470, _e1471, _e1472);
                            sp_sample = _e1473;
                        }
                    }
                }
            } else {
                {
                    let _e1474 = sp_uv;
                    let _e1475 = textureSample(spec_map_tex, spec_map_smp, _e1474);
                    sp_sample = _e1475;
                }
            }
            let _e1476 = flags;
            let _e1483 = flags;
            let _e1488 = sp_sample;
            let _e1493 = sp_sample;
            let _e1498 = sp_sample;
            if ((((((_e1476 & 12u) != 0u) && ((_e1483 & kFlagNormalMap) != 0u)) && (_e1488.z < 0.002f)) && (_e1493.x > 0.05f)) && (_e1498.y > 0.05f)) {
                {
                    has_real_spec = false;
                }
            } else {
                {
                    let _e1504 = sp_sample;
                    spec_mask = dot(_e1504.xyz, vec3(0.3333f));
                }
            }
        }
    }
    let _e1515 = flags;
    if ((_e1515 & 1097776u) == 0u) {
        {
            let _e1528 = draw;
            lmp = unpack2x16float(bitcast<u32>(_e1528.params.w));
            let _e1534 = lmp;
            let _e1539 = lmp;
            if ((_e1534.y < -0.01f) && (_e1539.y >= -4.5f)) {
                {
                    let _e1545 = lmp;
                    refl_strength = -(_e1545.y);
                    let _e1548 = flags;
                    let _e1552 = lmp;
                    let _e1557 = lmp;
                    if ((((_e1548 & kFlagLightMap) != 0u) && (_e1552.x > 0.01f)) && (_e1557.x <= 6f)) {
                        let _e1562 = lmp;
                        lm_scale = _e1562.x;
                    }
                }
            } else {
                let _e1564 = flags;
                let _e1568 = lmp;
                let _e1573 = lmp;
                if ((((_e1564 & kFlagLightMap) != 0u) && (_e1568.x > 0.01f)) && (_e1573.x <= 6f)) {
                    {
                        let _e1578 = lmp;
                        lm_scale = _e1578.x;
                        let _e1580 = lmp;
                        let _e1584 = lmp;
                        if ((_e1580.y >= 0f) && (_e1584.y <= 0.5f)) {
                            let _e1589 = lmp;
                            ao_floor = _e1589.y;
                        }
                    }
                }
            }
        }
    }
    let _e1593 = flags;
    let _e1597 = flags;
    if (((_e1593 & kFlagAoMap) != 0u) && ((_e1597 & kFlagBillboard) == 0u)) {
        {
            let _e1602 = v_uv2_1;
            let _e1603 = textureSample(ao_map_tex, ao_map_smp, _e1602);
            ao_s = _e1603.xyz;
            let _e1606 = ao_floor;
            let _e1608 = ao_floor;
            let _e1610 = ao_s;
            ao = (_e1606 + ((1f - _e1608) * dot(_e1610, vec3(0.3333f))));
        }
    }
    let _e1616 = n_10;
    let _e1617 = sun_8;
    ndl = max(dot(_e1616, _e1617), 0f);
    let _e1624 = flags;
    is_bb_shadow = ((_e1624 & kFlagBillboard) != 0u);
    let _e1629 = shadow_scale;
    let _e1632 = is_bb_shadow;
    let _e1633 = ndl;
    if ((_e1629 > 0.001f) && (_e1632 || (_e1633 > 0f))) {
        {
            let _e1638 = v_position_1;
            let _e1639 = is_bb_shadow;
            if _e1639 {
                let _e1640 = up_10;
                local_24 = _e1640;
            } else {
                let _e1641 = n_geom;
                local_24 = _e1641;
            }
            let _e1643 = local_24;
            let _e1644 = is_bb_shadow;
            let _e1646 = blend_1;
            let _e1651 = blend_1;
            let _e1654 = is_bb_shadow;
            let _e1656 = eye_dist;
            let _e1661 = sun_shadow(_e1638, _e1643, (!(_e1644) && (_e1646 != kCoverage)), ((((kWorldPassMode == 2i) || (_e1651 == kCoverage)) || _e1654) || (kMobileFast && (_e1656 > 45f))));
            s_val = _e1661;
            let _e1663 = is_bb_shadow;
            if _e1663 {
                let _e1666 = s_val;
                local_25 = mix(0.32f, 1f, _e1666);
            } else {
                let _e1668 = s_val;
                local_25 = _e1668;
            }
            let _e1670 = local_25;
            raw_shade = _e1670;
        }
    }
    let _e1672 = raw_shade;
    let _e1673 = shadow_scale;
    shade = mix(1f, _e1672, _e1673);
    let _e1676 = frame;
    if (_e1676.sun_color.w >= 0f) {
        let _e1681 = frame;
        local_26 = max(_e1681.car_light_top.w, 0.01f);
    } else {
        local_26 = 1f;
    }
    let _e1688 = local_26;
    ibl_amb = _e1688;
    let _e1690 = gnd_col;
    let _e1691 = sky_col;
    let _e1694 = n_10;
    let _e1695 = up_10;
    let _e1701 = ibl_amb;
    hemi_amb = (mix(_e1690, _e1691, vec3((0.5f + (0.5f * dot(_e1694, _e1695))))) * _e1701);
    let _e1704 = frame;
    if (_e1704.sun_color.w >= 0f) {
        {
            let _e1709 = flags;
            let _e1718 = flags;
            if (((_e1709 & 896u) != 0u) && ((_e1718 & kFlagBillboard) == 0u)) {
                {
                    let _e1723 = hemi_amb;
                    let _e1724 = frame;
                    let _e1729 = ibl_amb;
                    hemi_amb = (_e1723 + ((_e1724.ambient_color.xyz * 0.35f) * _e1729));
                }
            } else {
                let _e1732 = flags;
                if ((_e1732 & 1048578u) == 0u) {
                    {
                        let _e1739 = hemi_amb;
                        let _e1740 = frame;
                        let _e1745 = ibl_amb;
                        hemi_amb = (_e1739 + ((_e1740.ambient_color.xyz * 0.26f) * _e1745));
                    }
                }
            }
        }
    }
    let _e1748 = hemi_amb;
    let _e1750 = shade;
    let _e1752 = shadow_scale;
    let _e1754 = shadow_ambient_tint(((1f - _e1750) * _e1752));
    hemi_amb = (_e1748 * _e1754);
    let _e1756 = sun_col;
    let _e1757 = ndl;
    let _e1759 = shade;
    let _e1761 = hemi_amb;
    let _e1763 = ao;
    light = ((((_e1756 * _e1757) * _e1759) + _e1761) * _e1763);
    let _e1766 = t;
    let _e1768 = light;
    let _e1770 = draw;
    colour_4 = ((_e1766.xyz * _e1768) * _e1770.up.w);
    let _e1783 = flags;
    let _e1788 = flags;
    is_road_pix = (((kWorldPassMode != 2i) && ((_e1783 & kFlagRoad) != 0u)) && ((_e1788 & kFlagBillboard) == 0u));
    let _e1794 = is_road_pix;
    if _e1794 {
        {
            let _e1797 = t;
            let _e1799 = t;
            dirt_road = smoothstep(1.35f, 1.85f, (_e1797.x / max(_e1799.z, 0.02f)));
            let _e1808 = dirt_road;
            road_asphalt_w = (1f - (0.85f * _e1808));
            let _e1814 = layer_b_w;
            let _e1818 = layer_c_w;
            let _e1821 = road_asphalt_w;
            road_layer_spec = ((mix(1f, 0.4f, _e1814) * mix(1f, 0.26f, _e1818)) * _e1821);
            let _e1825 = layer_b_w;
            let _e1829 = layer_c_w;
            let _e1834 = dirt_road;
            road_layer_gloss = ((mix(1f, 0.34f, _e1825) * mix(1f, 0.22f, _e1829)) * mix(1f, 0.35f, _e1834));
            if kEnableSsr {
                let _e1839 = spec_mask;
                let _e1842 = road_spec_mod;
                let _e1844 = road_layer_spec;
                surf_gloss = clamp((((0.18f + (0.24f * _e1839)) * _e1842) * _e1844), 0.02f, 0.44f);
            }
            let _e1852 = up_10;
            let _e1853 = sun_8;
            let _e1857 = frame;
            road_day = (smoothstep(-0.04f, 0.16f, dot(_e1852, _e1853)) * (1f - clamp(_e1857.sky_color.w, 0f, 1f)));
            let _e1866 = road_day;
            if (_e1866 > 0.001f) {
                {
                    let _e1869 = n_10;
                    let _e1870 = view;
                    nv_road = clamp(dot(_e1869, _e1870), 0f, 1f);
                    let _e1876 = view;
                    let _e1878 = n_10;
                    road_refl_dir = reflect(-(_e1876), _e1878);
                    let _e1881 = road_refl_dir;
                    let _e1882 = sun_8;
                    rs_dot = max(dot(_e1881, _e1882), 0f);
                    let _e1887 = rs_dot;
                    let _e1888 = rs_dot;
                    rs2_ = (_e1887 * _e1888);
                    if kMobileFast {
                        let _e1891 = rs2_;
                        let _e1892 = rs2_;
                        local_27 = (_e1891 * _e1892);
                    } else {
                        let _e1894 = rs_dot;
                        local_27 = pow(_e1894, 4.5f);
                    }
                    let _e1898 = local_27;
                    road_sun_align = _e1898;
                    let _e1900 = sky_col;
                    let _e1901 = ibl_amb;
                    let _e1905 = frame;
                    let _e1911 = frame;
                    let _e1916 = sun_col;
                    let _e1920 = road_sun_align;
                    road_env_col = mix((((_e1900 * _e1901) * 1.15f) + (_e1905.fog_color.xyz * 0.35f)), max((_e1911.fog_scatter.xyz * 1.45f), (_e1916 * 0.85f)), vec3(_e1920));
                    let _e1925 = nv_road;
                    omv_rd = (1f - _e1925);
                    let _e1928 = omv_rd;
                    let _e1929 = omv_rd;
                    omv_rd2_ = (_e1928 * _e1929);
                    let _e1934 = omv_rd2_;
                    let _e1935 = omv_rd2_;
                    let _e1939 = road_layer_spec;
                    let _e1941 = road_spec_mod;
                    let _e1945 = shade;
                    let _e1948 = ao;
                    let _e1950 = road_day;
                    road_env_fres = ((((((0.04f + (0.28f * (_e1934 * _e1935))) * _e1939) * _e1941) * mix(0.45f, 1f, _e1945)) * _e1948) * _e1950);
                    let _e1953 = colour_4;
                    let _e1954 = road_env_col;
                    let _e1955 = road_env_fres;
                    let _e1957 = draw;
                    colour_4 = (_e1953 + ((_e1954 * _e1955) * _e1957.up.w));
                }
            }
        }
    }
    let _e1966 = refl_strength;
    let _e1970 = flags;
    if (((kWorldPassMode != 2i) && (_e1966 > 0.01f)) && ((_e1970 & kFlagBillboard) == 0u)) {
        {
            let _e1977 = spec_mask;
            refl_mask = mix(0.75f, 1f, sqrt(clamp(_e1977, 0f, 1f)));
            let _e1983 = is_road_pix;
            if (kEnableSsr && !(_e1983)) {
                let _e1988 = refl_mask;
                surf_gloss = clamp((0.32f + (0.36f * _e1988)), 0.3f, 0.68f);
            }
            let _e1994 = n_10;
            let _e1995 = view;
            nv_r = clamp(dot(_e1994, _e1995), 0f, 1f);
            let _e2001 = view;
            let _e2003 = n_10;
            r_dir = reflect(-(_e2001), _e2003);
            let _e2006 = r_dir;
            let _e2007 = up_10;
            r_up = dot(_e2006, _e2007);
            let _e2010 = r_up;
            if (_e2010 < 0.04f) {
                let _e2013 = r_dir;
                let _e2014 = up_10;
                let _e2016 = r_up;
                r_dir = normalize((_e2013 + (_e2014 * (0.04f - _e2016))));
            }
            let _e2023 = refl_strength;
            refl_mip = mix(2.5f, 1.2f, clamp((_e2023 * 0.45f), 0f, 1f));
            let _e2031 = frame;
            if (_e2031.shadow_far_bias.z > 0.5f) {
                let _e2036 = r_dir;
                let _e2037 = render_to_game_dir(_e2036);
                let _e2038 = refl_mip;
                let _e2039 = textureSampleLevel(environment_tex, environment_smp, _e2037, _e2038);
                local_28 = _e2039.xyz;
            } else {
                let _e2041 = gnd_col;
                let _e2042 = sky_col;
                let _e2046 = r_dir;
                let _e2047 = up_10;
                let _e2052 = ibl_amb;
                local_28 = (mix(_e2041, _e2042, vec3(smoothstep(-0.08f, 0.35f, dot(_e2046, _e2047)))) * _e2052);
            }
            let _e2055 = local_28;
            env_refl = _e2055;
            let _e2057 = n_10;
            let _e2058 = up_10;
            up_fac = clamp(((dot(_e2057, _e2058) * 0.5f) + 0.5f), 0f, 1f);
            let _e2068 = gnd_col;
            let _e2069 = sky_col;
            let _e2072 = up_fac;
            let _e2077 = ibl_amb;
            bounce_floor = ((mix(_e2068, _e2069, vec3((0.25f + (0.55f * _e2072)))) * _e2077) * 0.72f);
            let _e2082 = env_refl;
            let _e2083 = bounce_floor;
            env_refl = max(_e2082, _e2083);
            let _e2086 = nv_r;
            omv_r = (1f - _e2086);
            let _e2091 = omv_r;
            let _e2092 = omv_r;
            let _e2094 = omv_r;
            let _e2098 = refl_mask;
            let _e2100 = refl_strength;
            fres_refl = (((0.15f + (0.65f * ((_e2091 * _e2092) * _e2094))) * _e2098) * clamp((_e2100 * 0.42f), 0.18f, 0.88f));
            let _e2108 = hemi_amb;
            let _e2111 = up_fac;
            let _e2115 = refl_mask;
            satin_sheen = ((_e2108 * (0.07f + (0.08f * _e2111))) * _e2115);
            let _e2118 = colour_4;
            let _e2119 = env_refl;
            let _e2120 = fres_refl;
            let _e2124 = shade;
            let _e2127 = satin_sheen;
            let _e2129 = ao;
            let _e2131 = draw;
            colour_4 = (_e2118 + (((((_e2119 * _e2120) * mix(0.62f, 1f, _e2124)) + _e2127) * _e2129) * _e2131.up.w));
        }
    }
    let _e2136 = ndl;
    let _e2139 = flags;
    if ((_e2136 > 0f) && ((_e2139 & kFlagBillboard) == 0u)) {
        {
            let _e2144 = view;
            let _e2145 = sun_8;
            h_v = normalize((_e2144 + _e2145));
            let _e2149 = n_10;
            let _e2150 = view;
            nv_s = clamp(dot(_e2149, _e2150), 0f, 1f);
            let _e2157 = nv_s;
            omv_s = (1f - _e2157);
            let _e2160 = omv_s;
            let _e2161 = omv_s;
            omv_s2_ = (_e2160 * _e2161);
            let _e2164 = is_road_pix;
            if _e2164 {
                {
                    let _e2169 = flags;
                    if ((_e2169 & kFlagLayerC) == 0u) {
                        {
                            let _e2173 = draw;
                            rp = unpack2x16float(bitcast<u32>(_e2173.params.w));
                            let _e2179 = rp;
                            let _e2183 = rp;
                            if ((_e2179.x > 0.01f) && (_e2183.x <= 4f)) {
                                let _e2188 = rp;
                                road_spec_scale = _e2188.x;
                            }
                            let _e2190 = rp;
                            let _e2194 = rp;
                            if ((_e2190.y >= 4f) && (_e2194.y <= 256f)) {
                                let _e2199 = rp;
                                road_gloss = _e2199.y;
                            }
                        }
                    }
                    let _e2201 = road_gloss;
                    let _e2202 = road_layer_gloss;
                    eff_gloss = max((_e2201 * _e2202), 6f);
                    if kMobileFast {
                        let _e2209 = omv_s2_;
                        let _e2210 = omv_s2_;
                        local_29 = (_e2209 * _e2210);
                    } else {
                        let _e2212 = omv_s;
                        local_29 = pow(_e2212, 3.5f);
                    }
                    let _e2216 = local_29;
                    fres_r = (0.05f + (0.42f * _e2216));
                    let _e2220 = n_10;
                    let _e2221 = h_v;
                    nh_r = max(dot(_e2220, _e2221), 0f);
                    let _e2228 = ndl;
                    let _e2232 = ndl;
                    road_sun_vis = (smoothstep(0f, 0.14f, _e2228) * mix(0.55f, 1f, _e2232));
                    let _e2236 = nh_r;
                    let _e2237 = eff_gloss;
                    let _e2241 = nh_r;
                    let _e2242 = eff_gloss;
                    let _e2251 = road_spec_scale;
                    let _e2255 = road_layer_spec;
                    let _e2257 = fres_r;
                    let _e2259 = spec_mask;
                    let _e2261 = road_spec_mod;
                    let _e2263 = road_sun_vis;
                    let _e2265 = shade;
                    let _e2267 = ao;
                    spec_r = ((((((((((pow(_e2236, _e2237) * 0.68f) + (pow(_e2241, max((_e2242 * 0.18f), 3.5f)) * 0.26f)) * (_e2251 / 0.72f)) * _e2255) * _e2257) * _e2259) * _e2261) * _e2263) * _e2265) * _e2267);
                    let _e2270 = colour_4;
                    let _e2271 = sun_col;
                    let _e2272 = spec_r;
                    let _e2274 = draw;
                    colour_4 = (_e2270 + ((_e2271 * _e2272) * _e2274.up.w));
                }
            } else {
                let _e2281 = refl_strength;
                if ((kWorldPassMode != 2i) && (_e2281 > 0.01f)) {
                    {
                        let _e2285 = n_10;
                        let _e2286 = h_v;
                        nh_g = max(dot(_e2285, _e2286), 0f);
                        let _e2293 = omv_s2_;
                        let _e2294 = omv_s;
                        fres_g = (0.14f + (0.48f * (_e2293 * _e2294)));
                        let _e2299 = nh_g;
                        let _e2304 = nh_g;
                        let _e2310 = fres_g;
                        let _e2312 = refl_mask;
                        let _e2314 = ndl;
                        let _e2316 = shade;
                        let _e2318 = ao;
                        spec_g = (((((((pow(_e2299, 6.5f) * 0.42f) + (pow(_e2304, 36f) * 0.48f)) * _e2310) * _e2312) * _e2314) * _e2316) * _e2318);
                        let _e2321 = colour_4;
                        let _e2322 = sun_col;
                        let _e2323 = spec_g;
                        let _e2325 = draw;
                        colour_4 = (_e2321 + ((_e2322 * _e2323) * _e2325.up.w));
                    }
                } else {
                    let _e2330 = has_real_spec;
                    if _e2330 {
                        {
                            let _e2333 = layer_b_w;
                            let _e2337 = layer_c_w;
                            terrain_layer_spec = (mix(1f, 0.5f, _e2333) * mix(1f, 0.36f, _e2337));
                            let _e2343 = layer_b_w;
                            let _e2346 = layer_c_w;
                            terrain_layer_gloss = mix(14f, 8f, clamp(((_e2343 * 0.72f) + (_e2346 * 0.88f)), 0f, 1f));
                            if kEnableSsr {
                                let _e2357 = spec_mask;
                                let _e2360 = terrain_layer_spec;
                                surf_gloss = clamp(((0.05f + (0.08f * _e2357)) * _e2360), 0f, 0.13f);
                            }
                            let _e2367 = omv_s2_;
                            let _e2368 = omv_s2_;
                            fres = (0.03f + (0.12f * (_e2367 * _e2368)));
                            let _e2373 = n_10;
                            let _e2374 = h_v;
                            let _e2378 = terrain_layer_gloss;
                            let _e2380 = fres;
                            let _e2382 = spec_mask;
                            let _e2384 = terrain_layer_spec;
                            let _e2386 = ndl;
                            let _e2388 = shade;
                            let _e2390 = ao;
                            spec = (((((((pow(max(dot(_e2373, _e2374), 0f), _e2378) * _e2380) * _e2382) * _e2384) * _e2386) * _e2388) * _e2390) * 0.22f);
                            let _e2395 = colour_4;
                            let _e2396 = sun_col;
                            let _e2397 = spec;
                            let _e2399 = draw;
                            colour_4 = (_e2395 + ((_e2396 * _e2397) * _e2399.up.w));
                        }
                    }
                }
            }
        }
    }
    if kMobileFast {
        local_30 = 6i;
    } else {
        local_30 = 16i;
    }
    let _e2407 = local_30;
    hl_cap = _e2407;
    let _e2409 = headlights;
    let _e2415 = hl_cap;
    hl_count = min(i32((_e2409.count_night.x + 0.5f)), _e2415);
    let _e2418 = headlights;
    hl_night = _e2418.count_night.y;
    let _e2423 = hl_count;
    let _e2427 = hl_night;
    if ((!(kEnvProbe) && (_e2423 > 0i)) && (_e2427 > 0.004f)) {
        {
            loop {
                let _e2436 = i_4;
                let _e2437 = hl_count;
                if !((_e2436 < _e2437)) {
                    break;
                }
                {
                    let _e2443 = i_4;
                    let _e2446 = headlights.beams[_e2443];
                    origin = _e2446.origin_range.xyz;
                    let _e2450 = i_4;
                    let _e2453 = headlights.beams[_e2450];
                    range = _e2453.origin_range.w;
                    let _e2457 = v_position_1;
                    let _e2458 = origin;
                    to_p = (_e2457 - _e2458);
                    let _e2461 = to_p;
                    let _e2462 = to_p;
                    d2_ = dot(_e2461, _e2462);
                    let _e2465 = d2_;
                    let _e2466 = range;
                    let _e2467 = range;
                    let _e2470 = d2_;
                    if ((_e2465 >= (_e2466 * _e2467)) || (_e2470 < 0.04f)) {
                        continue;
                    }
                    let _e2474 = i_4;
                    let _e2477 = headlights.beams[_e2474];
                    bdir = _e2477.dir_power.xyz;
                    let _e2481 = to_p;
                    let _e2482 = bdir;
                    fwd_dot = dot(_e2481, _e2482);
                    let _e2485 = fwd_dot;
                    if (_e2485 <= 0.15f) {
                        continue;
                    }
                    let _e2488 = i_4;
                    let _e2491 = headlights.beams[_e2488];
                    let _e2493 = v_position_1;
                    c_11 = (_e2491.proj * vec4<f32>(_e2493.x, _e2493.y, _e2493.z, 1f));
                    let _e2501 = c_11;
                    if (_e2501.w <= 0.05f) {
                        continue;
                    }
                    let _e2505 = c_11;
                    let _e2507 = c_11;
                    buv = (((_e2505.xy / vec2(_e2507.w)) * 0.5f) + vec2(0.5f));
                    let _e2517 = buv;
                    let _e2521 = buv;
                    let _e2526 = buv;
                    let _e2531 = buv;
                    if ((((_e2517.x <= 0f) || (_e2521.x >= 1f)) || (_e2526.y <= 0f)) || (_e2531.y >= 1f)) {
                        continue;
                    }
                    let _e2536 = buv;
                    let _e2537 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e2536);
                    ck = _e2537;
                    let _e2539 = ck;
                    let _e2541 = ck;
                    let _e2544 = ck;
                    let _e2547 = ck;
                    pattern = (max(max(_e2539.x, _e2541.y), _e2544.z) * max(_e2547.w, 0.25f));
                    let _e2553 = d2_;
                    dist = sqrt(_e2553);
                    let _e2557 = dist;
                    let _e2558 = range;
                    att = pow(clamp((1f - (_e2557 / _e2558)), 0f, 1f), 1.35f);
                    let _e2569 = buv;
                    let _e2575 = buv;
                    let _e2582 = buv;
                    let _e2589 = buv;
                    edge = (((smoothstep(0f, 0.08f, _e2569.x) * (1f - smoothstep(0.92f, 1f, _e2575.x))) * smoothstep(0f, 0.08f, _e2582.y)) * (1f - smoothstep(0.92f, 1f, _e2589.y)));
                    let _e2595 = n_10;
                    let _e2596 = to_p;
                    let _e2598 = dist;
                    nl_hl = dot(_e2595, vec3<f32>((-(_e2596) / vec3(_e2598))));
                    let _e2607 = nl_hl;
                    let _e2611 = nl_hl;
                    facing = (smoothstep(-0.05f, 0.02f, _e2607) * mix(0.35f, 1f, clamp(_e2611, 0f, 1f)));
                    let _e2618 = hl_sum;
                    let _e2619 = i_4;
                    let _e2622 = headlights.beams[_e2619];
                    let _e2625 = pattern;
                    let _e2627 = att;
                    let _e2629 = edge;
                    let _e2631 = facing;
                    let _e2633 = i_4;
                    let _e2636 = headlights.beams[_e2633];
                    hl_sum = (_e2618 + (((((_e2622.color.xyz * _e2625) * _e2627) * _e2629) * _e2631) * _e2636.dir_power.w));
                }
                continuing {
                    let _e2440 = i_4;
                    i_4 = (_e2440 + 1i);
                }
            }
            let _e2641 = colour_4;
            let _e2642 = t;
            let _e2644 = hl_sum;
            let _e2646 = hl_night;
            let _e2648 = draw;
            colour_4 = (_e2641 + (((_e2642.xyz * _e2644) * _e2646) * _e2648.up.w));
        }
    }
    let _e2653 = draw;
    let _e2656 = draw;
    emissive_force = clamp(((_e2653.params.z - floor((_e2656.params.z + 0.01f))) / 0.45f), 0f, 1f);
    let _e2669 = flags;
    has_lm = ((_e2669 & kFlagLightMap) != 0u);
    let _e2674 = flags;
    has_em = ((_e2674 & kFlagEmissiveMap) != 0u);
    let _e2679 = has_lm;
    if _e2679 {
        {
            let _e2680 = frame;
            let _e2683 = emissive_force;
            lm_gain = max(_e2680.sky_color.w, _e2683);
            let _e2686 = lm_gain;
            if (_e2686 > 0.002f) {
                {
                    let _e2689 = v_uv2_1;
                    let _e2690 = textureSample(light_map_tex, light_map_smp, _e2689);
                    lm = _e2690.xyz;
                    let _e2693 = colour_4;
                    let _e2694 = t;
                    let _e2696 = lm;
                    let _e2698 = lm_gain;
                    let _e2700 = lm_scale;
                    let _e2702 = draw;
                    colour_4 = (_e2693 + ((((_e2694.xyz * _e2696) * _e2698) * _e2700) * _e2702.up.w));
                }
            }
        }
    }
    let _e2707 = has_em;
    if _e2707 {
        {
            let _e2708 = v_emissive_thresh_1;
            let _e2709 = frame;
            lit_flag = step(_e2708, _e2709.sky_color.w);
            let _e2714 = lit_flag;
            let _e2715 = frame;
            let _e2719 = emissive_force;
            em_gain = max((_e2714 * _e2715.sky_color.w), _e2719);
            let _e2722 = em_gain;
            if (_e2722 > 0.002f) {
                {
                    let _e2725 = v_uv0_1;
                    let _e2726 = draw;
                    em_uv = (_e2725 * _e2726.tint.xy);
                    let _e2731 = has_lm;
                    if _e2731 {
                        let _e2732 = em_uv;
                        let _e2733 = textureSample(layer_c_tex, layer_c_smp, _e2732);
                        local_31 = _e2733.xyz;
                    } else {
                        let _e2735 = em_uv;
                        let _e2736 = textureSample(light_map_tex, light_map_smp, _e2735);
                        local_31 = _e2736.xyz;
                    }
                    let _e2739 = local_31;
                    em = _e2739;
                    let _e2741 = colour_4;
                    let _e2742 = em;
                    let _e2743 = em_gain;
                    let _e2747 = draw;
                    colour_4 = (_e2741 + (((_e2742 * _e2743) * 1.6f) * _e2747.up.w));
                }
            }
        }
    }
    let _e2754 = frame;
    let _e2761 = has_lm;
    let _e2762 = has_em;
    if (((kWorldPassMode != 2i) && (_e2754.ground_color.w < -0.5f)) && (_e2761 || _e2762)) {
        {
            let _e2765 = draw;
            ip = unpack2x16float(bitcast<u32>(_e2765.params.w));
            let _e2771 = frame;
            amb = _e2771.ambient_color.xyz;
            let _e2775 = has_lm;
            if _e2775 {
                {
                    let _e2776 = flags;
                    if ((_e2776 & kFlagAoMap) != 0u) {
                        let _e2780 = v_uv2_1;
                        let _e2781 = textureSample(ao_map_tex, ao_map_smp, _e2780);
                        local_32 = _e2781.y;
                    } else {
                        local_32 = 1f;
                    }
                    let _e2785 = local_32;
                    ao_i = _e2785;
                    let _e2787 = t;
                    let _e2789 = ip;
                    let _e2792 = v_uv2_1;
                    let _e2793 = textureSample(light_map_tex, light_map_smp, _e2792);
                    let _e2795 = ao_i;
                    let _e2798 = amb;
                    colour_4 = ((_e2787.xyz * _e2789.x) * (_e2793.xyz + ((_e2795 + 0.05f) * _e2798)));
                    let _e2802 = has_em;
                    if _e2802 {
                        let _e2803 = colour_4;
                        let _e2804 = v_uv0_1;
                        let _e2805 = draw;
                        let _e2809 = textureSample(layer_c_tex, layer_c_smp, (_e2804 * _e2805.tint.xy));
                        let _e2811 = ip;
                        colour_4 = (_e2803 + (_e2809.xyz * _e2811.x));
                    }
                }
            } else {
                {
                    let _e2815 = t;
                    let _e2817 = ip;
                    let _e2820 = amb;
                    let _e2822 = v_uv0_1;
                    let _e2823 = draw;
                    let _e2827 = textureSample(light_map_tex, light_map_smp, (_e2822 * _e2823.tint.xy));
                    let _e2829 = ip;
                    colour_4 = (((_e2815.xyz * _e2817.x) * _e2820) + (_e2827.xyz * _e2829.x));
                }
            }
            let _e2833 = colour_4;
            let _e2834 = draw;
            colour_4 = (_e2833 * _e2834.up.w);
        }
    }
    let _e2838 = colour_4;
    let _e2839 = eye_dist;
    let _e2840 = view;
    let _e2842 = up_10;
    let _e2843 = sun_8;
    let _e2844 = apply_haze_dir(_e2838, _e2839, -(_e2840), _e2842, _e2843);
    colour_4 = _e2844;
    let _e2847 = colour_4;
    let _e2848 = out_rgb(_e2847);
    encoded = _e2848;
    let _e2850 = blend_1;
    if (_e2850 == kAlpha) {
        {
            let _e2852 = encoded;
            let _e2853 = alpha;
            let _e2854 = (_e2852 * _e2853);
            let _e2855 = alpha;
            out_color = vec4<f32>(_e2854.x, _e2854.y, _e2854.z, _e2855);
            return;
        }
    } else {
        let _e2860 = blend_1;
        if ((_e2860 == kOpaque) && kLinearOut) {
            {
                let _e2863 = encoded;
                let _e2864 = surf_gloss;
                out_color = vec4<f32>(_e2863.x, _e2863.y, _e2863.z, _e2864);
                return;
            }
        } else {
            {
                let _e2869 = encoded;
                let _e2870 = alpha;
                out_color = vec4<f32>(_e2869.x, _e2869.y, _e2869.z, _e2870);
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
    let _e266 = out_color;
    return FragmentOutput(_e266);
}
