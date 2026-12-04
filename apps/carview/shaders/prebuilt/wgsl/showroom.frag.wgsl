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

struct CarInstanceGpu {
    model: mat4x4<f32>,
    stripe: vec4<f32>,
    lamp_rgb: array<vec4<f32>, 30>,
    pad: vec4<f32>,
}

struct CarInstances {
    car_instances: array<CarInstanceGpu>,
}

struct Draw {
    model: mat4x4<f32>,
    uv0_: vec4<f32>,
    uv1_: vec4<f32>,
    tint: vec4<f32>,
    params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

const kOpaque: u32 = 0u;
const kPaint: u32 = 1u;
const kGlass: u32 = 2u;
const kLamp: u32 = 3u;
const kInterior: u32 = 4u;
const kGauge: u32 = 5u;
const kTyre: u32 = 6u;
const kRim: u32 = 7u;
const kCaliper: u32 = 8u;
const kChrome: u32 = 9u;
const kCarbon: u32 = 10u;
const kWorld: u32 = 11u;
const kFlagSlot1_: u32 = 1u;
const kFlagMetallic: u32 = 2u;
const kFlagBlurRim: u32 = 4u;
const kFlagLivery: u32 = 8u;
const kFlagNoSlot0_: u32 = 16u;
const kFlagStripe: u32 = 32u;
const kFlagFlat: u32 = 64u;
const kFlagRaceLivery: u32 = 128u;
const kFlagGrille: u32 = 256u;
const kFlagCutout: u32 = 512u;
const kFlagCover: u32 = 1024u;
const kFlagLampEmissive: u32 = 2048u;
const kFlagMirror: u32 = 4096u;
const kFlagInstanced: u32 = 8192u;
const kFlagNormalMap: u32 = 524288u;
const kFlagNormalUv1_: u32 = 1048576u;
const kFlagDamageMap: u32 = 2097152u;
const kFlagCarbonTex: u32 = 4194304u;
const kFlagHasBlurMesh: u32 = 8388608u;
const kSunColour: vec3<f32> = vec3<f32>(0.9695f, 0.8358f, 0.584f);
const kSkyColour: vec3<f32> = vec3<f32>(0.1687f, 0.2229f, 0.2746f);
const kGroundColour: vec3<f32> = vec3<f32>(0.1788f, 0.1729f, 0.1024f);
const kSkyHorizon: vec3<f32> = vec3<f32>(0.42f, 0.56f, 0.72f);
const kSkyZenith: vec3<f32> = vec3<f32>(0.05f, 0.16f, 0.5f);
const kDirtReflect: vec3<f32> = vec3<f32>(0.5f, 0.29f, 0.15f);
const kCarShadowDisk: array<vec2<f32>, 16> = array<vec2<f32>, 16>(vec2<f32>(0.388f, 0.1607f), vec2<f32>(-0.1607f, 0.388f), vec2<f32>(-0.388f, -0.1607f), vec2<f32>(0.1607f, -0.388f), vec2<f32>(1f, 0f), vec2<f32>(0.7071f, 0.7071f), vec2<f32>(0f, 1f), vec2<f32>(-0.7071f, 0.7071f), vec2<f32>(-1f, 0f), vec2<f32>(-0.7071f, -0.7071f), vec2<f32>(0f, -1f), vec2<f32>(0.7071f, -0.7071f), vec2<f32>(0.5091f, 0.5091f), vec2<f32>(-0.5091f, 0.5091f), vec2<f32>(-0.5091f, -0.5091f), vec2<f32>(0.5091f, -0.5091f));

@id(0) override kLinearOut: bool = false;
@id(2) override kMobileFast: bool = false;
@id(3) override kCarClean: bool = false;
@id(5) override kEnableCarDetail: bool = true;
@id(6) override kEnvProbe: bool = false;
@id(8) override kThreeCascades: bool = true;
@id(9) override kEnableSsr: bool = true;
@id(10) override kCarPassMode: i32 = 0i;
@id(11) override kDriveMode: bool = false;
@id(12) override kCarDayOnly: bool = false;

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
@group(0) @binding(4) 
var<uniform> headlights: Headlights;
@group(0) @binding(5) 
var mirror_map_tex: texture_2d<f32>;
@group(0) @binding(21) 
var mirror_map_smp: sampler;
@group(0) @binding(6) 
var<storage> global: CarInstances;
@group(0) @binding(7) 
var static_environment_tex: texture_cube<f32>;
@group(0) @binding(23) 
var static_environment_smp: sampler;
@group(0) @binding(8) 
var shared_dirt_pattern_tex: texture_2d<f32>;
@group(0) @binding(24) 
var shared_dirt_pattern_smp: sampler;
@group(0) @binding(9) 
var shared_dirt_mask_tex: texture_2d<f32>;
@group(0) @binding(25) 
var shared_dirt_mask_smp: sampler;
@group(0) @binding(10) 
var shared_glass_crack_tex: texture_2d<f32>;
@group(0) @binding(26) 
var shared_glass_crack_smp: sampler;
@group(0) @binding(11) 
var shadow_depth_raw_tex: texture_2d_array<f32>;
@group(0) @binding(27) 
var shadow_depth_raw_smp: sampler;
@group(1) @binding(0) 
var slot0_tex: texture_2d<f32>;
@group(1) @binding(16) 
var slot0_smp: sampler;
@group(1) @binding(1) 
var slot1_tex: texture_2d<f32>;
@group(1) @binding(17) 
var slot1_smp: sampler;
@group(1) @binding(2) 
var livery_tex: texture_2d<f32>;
@group(1) @binding(18) 
var livery_smp: sampler;
@group(1) @binding(3) 
var normal_map_tex: texture_2d<f32>;
@group(1) @binding(19) 
var normal_map_smp: sampler;
@group(1) @binding(4) 
var damage_map_tex: texture_2d<f32>;
@group(1) @binding(20) 
var damage_map_smp: sampler;
@group(2) @binding(0) 
var<uniform> draw: Draw;
var<private> v_position_1: vec3<f32>;
var<private> v_normal_1: vec3<f32>;
var<private> v_uv0_1: vec2<f32>;
var<private> v_uv1_1: vec2<f32>;
var<private> v_occlusion_1: f32;
var<private> v_instance_1: u32;
var<private> v_tangent_1: vec3<f32>;
var<private> v_bitangent_1: vec3<f32>;
var<private> v_local_pos_1: vec3<f32>;
var<private> v_hub_radial_1: vec3<f32>;
var<private> out_color: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn encode_srgb(c: vec3<f32>) -> vec3<f32> {
    var c_1: vec3<f32>;

    c_1 = c;
    let _e191 = c_1;
    c_1 = max(_e191, vec3(0f));
    let _e195 = c_1;
    let _e199 = c_1;
    let _e211 = c_1;
    return mix((_e195 * 12.92f), ((1.055f * pow(_e199, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e211));
}

fn filmic_showroom(x: vec3<f32>) -> vec3<f32> {
    var x_1: vec3<f32>;
    var A: f32 = 0.22f;
    var B: f32 = 0.3f;
    var C: f32 = 0.1f;
    var D: f32 = 0.2f;
    var E: f32 = 0.01f;
    var F: f32 = 0.3f;
    var num: vec3<f32>;
    var w: f32 = 8f;
    var den: f32;

    x_1 = x;
    let _e213 = x_1;
    let _e214 = A;
    let _e215 = x_1;
    let _e217 = C;
    let _e218 = B;
    let _e223 = D;
    let _e224 = E;
    let _e228 = x_1;
    let _e229 = A;
    let _e230 = x_1;
    let _e232 = B;
    let _e236 = D;
    let _e237 = F;
    let _e242 = E;
    let _e243 = F;
    num = ((((_e213 * ((_e214 * _e215) + vec3((_e217 * _e218)))) + vec3((_e223 * _e224))) / ((_e228 * ((_e229 * _e230) + vec3(_e232))) + vec3((_e236 * _e237)))) - vec3((_e242 / _e243)));
    let _e250 = w;
    let _e251 = A;
    let _e252 = w;
    let _e254 = C;
    let _e255 = B;
    let _e259 = D;
    let _e260 = E;
    let _e263 = w;
    let _e264 = A;
    let _e265 = w;
    let _e267 = B;
    let _e270 = D;
    let _e271 = F;
    let _e275 = E;
    let _e276 = F;
    den = ((((_e250 * ((_e251 * _e252) + (_e254 * _e255))) + (_e259 * _e260)) / ((_e263 * ((_e264 * _e265) + _e267)) + (_e270 * _e271))) - (_e275 / _e276));
    let _e280 = num;
    let _e281 = den;
    return clamp((_e280 / vec3(_e281)), vec3(0f), vec3(1f));
}

fn sanitize_hdr(c_2: vec3<f32>, hi: f32) -> vec3<f32> {
    var c_3: vec3<f32>;
    var hi_1: f32;

    c_3 = c_2;
    hi_1 = hi;
    let _e205 = c_3;
    let _e206 = c_3;
    c_3 = select(vec3(0f), _e205, (_e206 >= vec3(0f)));
    let _e213 = c_3;
    let _e214 = hi_1;
    let _e217 = c_3;
    return select(vec3(0f), min(_e213, vec3(_e214)), (_e217 < vec3(32768f)));
}

fn safe_unit(v: vec3<f32>, fallback: vec3<f32>) -> vec3<f32> {
    var v_1: vec3<f32>;
    var fallback_1: vec3<f32>;
    var l2_: f32;
    var local: vec3<f32>;

    v_1 = v;
    fallback_1 = fallback;
    let _e203 = v_1;
    let _e204 = v_1;
    l2_ = dot(_e203, _e204);
    let _e207 = l2_;
    if (_e207 > 0.00000001f) {
        let _e210 = v_1;
        let _e211 = l2_;
        local = vec3<f32>((_e210 * inverseSqrt(_e211)));
    } else {
        let _e215 = fallback_1;
        local = _e215;
    }
    let _e217 = local;
    return _e217;
}

fn safe_half_vec(a: vec3<f32>, b: vec3<f32>) -> vec3<f32> {
    var a_1: vec3<f32>;
    var b_1: vec3<f32>;
    var s: vec3<f32>;
    var l2_1: f32;
    var local_1: vec3<f32>;

    a_1 = a;
    b_1 = b;
    let _e203 = a_1;
    let _e204 = b_1;
    s = (_e203 + _e204);
    let _e207 = s;
    let _e208 = s;
    l2_1 = dot(_e207, _e208);
    let _e211 = l2_1;
    if (_e211 > 0.000001f) {
        let _e214 = s;
        let _e215 = l2_1;
        local_1 = vec3<f32>((_e214 * inverseSqrt(_e215)));
    } else {
        local_1 = vec3(0f);
    }
    let _e222 = local_1;
    return _e222;
}

fn safe_spec_pow(x_2: f32, e: f32) -> f32 {
    var x_3: f32;
    var e_1: f32;
    var xc: f32;
    var local_2: f32;

    x_3 = x_2;
    e_1 = e;
    let _e203 = x_3;
    xc = clamp(_e203, 0f, 1f);
    let _e208 = xc;
    if (_e208 > 0.0001f) {
        let _e211 = xc;
        let _e212 = e_1;
        local_2 = pow(_e211, _e212);
    } else {
        local_2 = 0f;
    }
    let _e216 = local_2;
    return _e216;
}

fn out_rgb(c_4: vec3<f32>) -> vec3<f32> {
    var c_5: vec3<f32>;

    c_5 = c_4;
    if kLinearOut {
        let _e201 = c_5;
        let _e203 = sanitize_hdr(_e201, 64f);
        return _e203;
    }
    let _e204 = c_5;
    let _e206 = sanitize_hdr(_e204, 64f);
    c_5 = _e206;
    let _e208 = frame;
    if (!(kDriveMode) && (_e208.drive.w < 0.5f)) {
        let _e214 = c_5;
        let _e217 = filmic_showroom((_e214 * 1.65f));
        let _e218 = encode_srgb(_e217);
        return _e218;
    }
    let _e219 = c_5;
    let _e220 = encode_srgb(_e219);
    return _e220;
}

fn hash21_(p: vec2<f32>) -> f32 {
    var p_1: vec2<f32>;

    p_1 = p;
    let _e207 = p_1;
    p_1 = fract((_e207 * vec2<f32>(123.34f, 456.21f)));
    let _e213 = p_1;
    let _e214 = p_1;
    let _e215 = p_1;
    p_1 = (_e213 + vec2(dot(_e214, (_e215 + vec2(45.32f)))));
    let _e222 = p_1;
    let _e224 = p_1;
    return fract((_e222.x * _e224.y));
}

fn vnoise(p_2: vec2<f32>) -> f32 {
    var p_3: vec2<f32>;
    var i: vec2<f32>;
    var f: vec2<f32>;
    var u: vec2<f32>;

    p_3 = p_2;
    let _e207 = p_3;
    i = floor(_e207);
    let _e210 = p_3;
    f = fract(_e210);
    let _e213 = f;
    let _e214 = f;
    let _e218 = f;
    u = ((_e213 * _e214) * (vec2(3f) - (2f * _e218)));
    let _e224 = i;
    let _e225 = hash21_(_e224);
    let _e226 = i;
    let _e231 = hash21_((_e226 + vec2<f32>(1f, 0f)));
    let _e232 = u;
    let _e235 = i;
    let _e240 = hash21_((_e235 + vec2<f32>(0f, 1f)));
    let _e241 = i;
    let _e246 = hash21_((_e241 + vec2<f32>(1f, 1f)));
    let _e247 = u;
    let _e250 = u;
    return mix(mix(_e225, _e231, _e232.x), mix(_e240, _e246, _e247.x), _e250.y);
}

fn fbm(p_4: vec2<f32>) -> f32 {
    var p_5: vec2<f32>;
    var v_2: f32 = 0f;
    var a_2: f32 = 0.5f;
    var i_1: i32 = 0i;

    p_5 = p_4;
    loop {
        let _e213 = i_1;
        if !((_e213 < 4i)) {
            break;
        }
        {
            let _e220 = v_2;
            let _e221 = a_2;
            let _e222 = p_5;
            let _e223 = vnoise(_e222);
            v_2 = (_e220 + (_e221 * _e223));
            let _e226 = p_5;
            p_5 = (_e226 * 2.07f);
            let _e229 = a_2;
            a_2 = (_e229 * 0.5f);
        }
        continuing {
            let _e217 = i_1;
            i_1 = (_e217 + 1i);
        }
    }
    let _e232 = v_2;
    return _e232;
}

fn hash22_(p_6: vec2<f32>) -> vec2<f32> {
    var p_7: vec2<f32>;
    var p3_: vec3<f32>;

    p_7 = p_6;
    let _e207 = p_7;
    p3_ = fract((vec3<f32>(_e207.xyx) * vec3<f32>(0.1031f, 0.103f, 0.0973f)));
    let _e217 = p3_;
    let _e218 = p3_;
    let _e219 = p3_;
    p3_ = (_e217 + vec3(dot(_e218, (_e219.yzx + vec3(33.33f)))));
    let _e227 = p3_;
    let _e229 = p3_;
    let _e232 = p3_;
    return fract(((_e227.xx + _e229.yz) * _e232.zy));
}

fn ggx_d(nh: f32, alpha: f32) -> f32 {
    var nh_1: f32;
    var alpha_1: f32;
    var nhc: f32;
    var a2_: f32;
    var denom: f32;

    nh_1 = nh;
    alpha_1 = alpha;
    let _e209 = nh_1;
    nhc = clamp(_e209, 0f, 1f);
    let _e214 = alpha_1;
    let _e215 = alpha_1;
    a2_ = (_e214 * _e215);
    let _e218 = nhc;
    let _e219 = nhc;
    let _e221 = a2_;
    denom = (((_e218 * _e219) * (_e221 - 1f)) + 1f);
    let _e228 = a2_;
    let _e230 = denom;
    let _e232 = denom;
    return min((_e228 / max(((3.1415927f * _e230) * _e232), 0.00001f)), 120f);
}

fn aniso_ggx_d(n: vec3<f32>, h: vec3<f32>, t: vec3<f32>, b_2: vec3<f32>, at: f32, ab: f32) -> f32 {
    var n_1: vec3<f32>;
    var h_1: vec3<f32>;
    var t_1: vec3<f32>;
    var b_3: vec3<f32>;
    var at_1: f32;
    var ab_1: f32;
    var th: f32;
    var bh: f32;
    var nh_2: f32;
    var a2_1: f32;
    var d: vec3<f32>;
    var d2_: f32;
    var s_1: f32;

    n_1 = n;
    h_1 = h;
    t_1 = t;
    b_3 = b_2;
    at_1 = at;
    ab_1 = ab;
    let _e217 = t_1;
    let _e218 = h_1;
    th = dot(_e217, _e218);
    let _e221 = b_3;
    let _e222 = h_1;
    bh = dot(_e221, _e222);
    let _e225 = n_1;
    let _e226 = h_1;
    nh_2 = clamp(dot(_e225, _e226), 0f, 1f);
    let _e232 = at_1;
    let _e233 = ab_1;
    a2_1 = (_e232 * _e233);
    let _e236 = ab_1;
    let _e237 = th;
    let _e239 = at_1;
    let _e240 = bh;
    let _e242 = a2_1;
    let _e243 = nh_2;
    d = vec3<f32>((_e236 * _e237), (_e239 * _e240), (_e242 * _e243));
    let _e247 = d;
    let _e248 = d;
    d2_ = dot(_e247, _e248);
    let _e251 = a2_1;
    let _e252 = d2_;
    s_1 = (_e251 / max(_e252, 0.000001f));
    let _e257 = a2_1;
    let _e258 = s_1;
    let _e260 = s_1;
    return min((((_e257 * _e258) * _e260) / 3.1415927f), 120f);
}

fn eval_multiscale_flake(local_pos: vec3<f32>, n_2: vec3<f32>, h_2: vec3<f32>, T: vec3<f32>, B_1: vec3<f32>, freq: f32, detail_on: f32) -> f32 {
    var local_pos_1: vec3<f32>;
    var n_3: vec3<f32>;
    var h_3: vec3<f32>;
    var T_1: vec3<f32>;
    var B_2: vec3<f32>;
    var freq_1: f32;
    var detail_on_1: f32;
    var an: vec3<f32>;
    var local_3: vec2<f32>;
    var local_4: vec2<f32>;
    var fuv: vec2<f32>;
    var duv: vec2<f32>;
    var fp: f32;
    var lod: f32;
    var vis: f32;
    var l0_: f32;
    var l1_: f32;
    var frac_l: f32;
    var s0_: f32;
    var s1_: f32;
    var h0_: vec2<f32>;
    var nf0_: vec3<f32>;
    var g0_: f32;
    var h1_: vec2<f32>;
    var nf1_: vec3<f32>;
    var g1_: f32;

    local_pos_1 = local_pos;
    n_3 = n_2;
    h_3 = h_2;
    T_1 = T;
    B_2 = B_1;
    freq_1 = freq;
    detail_on_1 = detail_on;
    let _e219 = n_3;
    an = abs(_e219);
    let _e222 = an;
    let _e224 = an;
    let _e227 = an;
    let _e229 = an;
    if ((_e222.y >= _e224.x) && (_e227.y >= _e229.z)) {
        let _e233 = local_pos_1;
        local_4 = _e233.xz;
    } else {
        let _e235 = an;
        let _e237 = an;
        if (_e235.x >= _e237.z) {
            let _e240 = local_pos_1;
            local_3 = _e240.zy;
        } else {
            let _e242 = local_pos_1;
            local_3 = _e242.xy;
        }
        let _e245 = local_3;
        local_4 = _e245;
    }
    let _e247 = local_4;
    fuv = _e247;
    let _e249 = fuv;
    let _e250 = dpdx(_e249);
    let _e252 = fuv;
    let _e253 = dpdy(_e252);
    duv = max(abs(_e250), abs(_e253));
    let _e257 = duv;
    let _e259 = duv;
    fp = max(_e257.x, _e259.y);
    let _e263 = fp;
    let _e264 = freq_1;
    lod = log2(max((_e263 * _e264), 1f));
    let _e273 = lod;
    vis = (1f - smoothstep(0.25f, 3.2f, _e273));
    let _e277 = vis;
    if (_e277 <= 0.002f) {
        return 0f;
    }
    let _e281 = lod;
    l0_ = floor(clamp(_e281, 0f, 3f));
    let _e287 = l0_;
    l1_ = min((_e287 + 1f), 3f);
    let _e293 = lod;
    let _e294 = l0_;
    frac_l = clamp((_e293 - _e294), 0f, 1f);
    let _e300 = freq_1;
    let _e301 = l0_;
    s0_ = (_e300 / exp2(_e301));
    let _e305 = freq_1;
    let _e306 = l1_;
    s1_ = (_e305 / exp2(_e306));
    let _e310 = fuv;
    let _e311 = s0_;
    let _e314 = hash22_(floor((_e310 * _e311)));
    h0_ = ((_e314 * 2f) - vec2(1f));
    let _e321 = n_3;
    let _e322 = T_1;
    let _e323 = h0_;
    let _e326 = B_2;
    let _e327 = h0_;
    nf0_ = normalize((_e321 + (((_e322 * _e323.x) + (_e326 * _e327.y)) * 0.22f)));
    let _e336 = nf0_;
    let _e337 = h_3;
    let _e342 = ggx_d(max(dot(_e336, _e337), 0f), 0.24f);
    g0_ = min((_e342 * 0.016f), 1.25f);
    let _e348 = detail_on_1;
    if (_e348 < 0.5f) {
        let _e351 = g0_;
        let _e352 = vis;
        return (_e351 * _e352);
    }
    let _e354 = fuv;
    let _e355 = s1_;
    let _e362 = hash22_((floor((_e354 * _e355)) + vec2<f32>(37.1f, 91.7f)));
    h1_ = ((_e362 * 2f) - vec2(1f));
    let _e369 = n_3;
    let _e370 = T_1;
    let _e371 = h1_;
    let _e374 = B_2;
    let _e375 = h1_;
    nf1_ = normalize((_e369 + (((_e370 * _e371.x) + (_e374 * _e375.y)) * 0.18f)));
    let _e384 = nf1_;
    let _e385 = h_3;
    let _e390 = ggx_d(max(dot(_e384, _e385), 0f), 0.28f);
    g1_ = min((_e390 * 0.016f), 1.15f);
    let _e396 = g0_;
    let _e397 = g1_;
    let _e398 = frac_l;
    let _e400 = vis;
    return (mix(_e396, _e397, _e398) * _e400);
}

fn blackbody_rotor_rgb(heat: f32) -> vec3<f32> {
    var heat_1: f32;
    var h_4: f32;
    var t_2: f32;
    var local_5: f32;
    var radiance: f32;
    var tint: vec3<f32>;

    heat_1 = heat;
    let _e207 = heat_1;
    h_4 = clamp(_e207, 0f, 1f);
    let _e212 = h_4;
    if (_e212 <= 0.02f) {
        return vec3(0f);
    }
    let _e217 = h_4;
    t_2 = ((_e217 - 0.02f) / 0.98f);
    let _e223 = t_2;
    let _e224 = t_2;
    if kLinearOut {
        local_5 = 11.5f;
    } else {
        local_5 = 3.2f;
    }
    let _e229 = local_5;
    radiance = ((_e223 * _e224) * _e229);
    let _e234 = t_2;
    let _e242 = t_2;
    let _e244 = t_2;
    let _e252 = t_2;
    let _e254 = t_2;
    let _e256 = t_2;
    tint = vec3<f32>(clamp((0.85f + (0.15f * _e234)), 0f, 1f), clamp((0.06f + ((0.54f * _e242) * _e244)), 0f, 1f), clamp((0.01f + (((0.22f * _e252) * _e254) * _e256)), 0f, 1f));
    let _e264 = tint;
    let _e265 = radiance;
    return (_e264 * _e265);
}

fn drive_env(dir: vec3<f32>, lod_1: f32) -> vec3<f32> {
    var dir_1: vec3<f32>;
    var lod_2: f32;
    var local_6: vec3<f32>;
    var up: vec3<f32>;
    var local_7: vec3<f32>;
    var sun: vec3<f32>;
    var rough: f32;
    var h_5: f32;
    var local_8: f32;
    var sun_vis: f32;
    var local_9: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_10: vec3<f32>;
    var hor_col: vec3<f32>;
    var local_11: vec3<f32>;
    var zen_col: vec3<f32>;
    var local_12: vec3<f32>;
    var gnd_col: vec3<f32>;
    var sky: vec3<f32>;
    var toward: f32;
    var local_13: vec3<f32>;
    var haze_c: vec3<f32>;
    var edge: f32;

    dir_1 = dir;
    lod_2 = lod_1;
    let _e209 = frame;
    let _e212 = frame;
    if (dot(_e209.drive.xyz, _e212.drive.xyz) > 0.000001f) {
        let _e218 = frame;
        local_6 = normalize(_e218.drive.xyz);
    } else {
        local_6 = vec3<f32>(0f, 1f, 0f);
    }
    let _e227 = local_6;
    up = _e227;
    let _e229 = frame;
    let _e232 = frame;
    if (dot(_e229.key_light.xyz, _e232.key_light.xyz) > 0.000001f) {
        let _e238 = frame;
        local_7 = normalize(_e238.key_light.xyz);
    } else {
        local_7 = vec3<f32>(0f, 1f, 0f);
    }
    let _e247 = local_7;
    sun = _e247;
    let _e249 = lod_2;
    rough = (_e249 / 7f);
    let _e253 = dir_1;
    let _e254 = up;
    h_5 = dot(_e253, _e254);
    let _e257 = frame;
    if (_e257.sun_color.w >= 0f) {
        let _e265 = sun;
        let _e266 = up;
        local_8 = smoothstep(-0.08f, 0.14f, dot(_e265, _e266));
    } else {
        local_8 = 1f;
    }
    let _e271 = local_8;
    sun_vis = _e271;
    let _e273 = frame;
    if (_e273.sun_color.w >= 0f) {
        let _e278 = frame;
        local_9 = _e278.sun_color.xyz;
    } else {
        local_9 = kSunColour;
    }
    let _e282 = local_9;
    sun_col = _e282;
    let _e284 = frame;
    if (_e284.sun_color.w >= 0f) {
        let _e289 = frame;
        let _e294 = frame;
        local_10 = max((_e289.fog_color.xyz * 2f), (_e294.sky_color.xyz * 1.2f));
    } else {
        local_10 = kSkyHorizon;
    }
    let _e301 = local_10;
    hor_col = _e301;
    let _e303 = frame;
    if (_e303.sun_color.w >= 0f) {
        let _e308 = frame;
        local_11 = (_e308.sky_color.xyz * 0.75f);
    } else {
        local_11 = kSkyZenith;
    }
    let _e314 = local_11;
    zen_col = _e314;
    let _e316 = frame;
    if (_e316.sun_color.w >= 0f) {
        let _e321 = frame;
        local_12 = (_e321.ground_color.xyz * 1.6f);
    } else {
        local_12 = kDirtReflect;
    }
    let _e327 = local_12;
    gnd_col = _e327;
    let _e329 = hor_col;
    let _e330 = zen_col;
    let _e331 = h_5;
    sky = mix(_e329, _e330, vec3(pow(clamp(_e331, 0f, 1f), 0.55f)));
    let _e340 = dir_1;
    let _e341 = sun;
    toward = max(dot(_e340, _e341), 0f);
    let _e346 = frame;
    if (_e346.sun_color.w >= 0f) {
        let _e351 = frame;
        local_13 = _e351.fog_scatter.xyz;
    } else {
        local_13 = vec3<f32>(0.8f, 0.7f, 0.55f);
    }
    let _e359 = local_13;
    haze_c = _e359;
    let _e361 = sky;
    let _e362 = haze_c;
    let _e363 = toward;
    let _e367 = h_5;
    let _e375 = sun_vis;
    sky = mix(_e361, _e362, vec3((((pow(_e363, 6f) * (1f - clamp(_e367, 0f, 1f))) * 0.55f) * _e375)));
    let _e379 = sky;
    let _e380 = sun_col;
    let _e381 = toward;
    let _e384 = rough;
    let _e390 = rough;
    let _e393 = sun_vis;
    sky = (_e379 + (((_e380 * pow(_e381, mix(48f, 6f, _e384))) * mix(0.9f, 0.25f, _e390)) * _e393));
    let _e398 = rough;
    edge = mix(0.02f, 0.5f, _e398);
    let _e401 = gnd_col;
    let _e404 = h_5;
    let _e414 = sky;
    let _e415 = edge;
    let _e417 = edge;
    let _e418 = h_5;
    return mix((_e401 * (0.85f + (0.15f * clamp((-(_e404) * 3f), 0f, 1f)))), _e414, vec3(smoothstep(-(_e415), _e417, _e418)));
}

fn ign_shadow() -> f32 {
    var k: vec2<f32> = vec2<f32>(0.06711056f, 0.00583715f);

    let _e212 = gl_FragCoord_1;
    let _e214 = k;
    return fract((52.982918f * fract(dot(_e212.xy, _e214))));
}

fn sample_cascade_pcf(s_2: vec4<f32>, layer: f32) -> f32 {
    var s_3: vec4<f32>;
    var layer_1: f32;
    var uv: vec2<f32>;
    var t_3: f32;
    var uv0_: vec2<f32>;
    var uv1_: vec2<f32>;
    var uv2_: vec2<f32>;
    var uv3_: vec2<f32>;
    var uvc: vec2<f32>;

    s_3 = s_2;
    layer_1 = layer;
    let _e211 = s_3;
    uv = ((_e211.xy * 0.5f) + vec2(0.5f));
    let _e219 = frame;
    if (_e219.shadow.w > 1.5f) {
        {
            let _e224 = frame;
            t_3 = (_e224.shadow.y * 0.75f);
            let _e230 = uv;
            let _e231 = t_3;
            let _e233 = t_3;
            uv0_ = clamp((_e230 + vec2<f32>(-(_e231), -(_e233))), vec2(0.0005f), vec2(0.9995f));
            let _e243 = uv;
            let _e244 = t_3;
            let _e245 = t_3;
            uv1_ = clamp((_e243 + vec2<f32>(_e244, -(_e245))), vec2(0.0005f), vec2(0.9995f));
            let _e255 = uv;
            let _e256 = t_3;
            let _e258 = t_3;
            uv2_ = clamp((_e255 + vec2<f32>(-(_e256), _e258)), vec2(0.0005f), vec2(0.9995f));
            let _e267 = uv;
            let _e268 = t_3;
            let _e269 = t_3;
            uv3_ = clamp((_e267 + vec2<f32>(_e268, _e269)), vec2(0.0005f), vec2(0.9995f));
            let _e279 = uv0_;
            let _e280 = layer_1;
            let _e281 = s_3;
            let _e285 = vec4<f32>(_e279.x, _e279.y, _e280, _e281.z);
            let _e290 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e285.xy, i32(_e285.z), _e285.w);
            let _e291 = uv1_;
            let _e292 = layer_1;
            let _e293 = s_3;
            let _e297 = vec4<f32>(_e291.x, _e291.y, _e292, _e293.z);
            let _e302 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e297.xy, i32(_e297.z), _e297.w);
            let _e304 = uv2_;
            let _e305 = layer_1;
            let _e306 = s_3;
            let _e310 = vec4<f32>(_e304.x, _e304.y, _e305, _e306.z);
            let _e315 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e310.xy, i32(_e310.z), _e310.w);
            let _e317 = uv3_;
            let _e318 = layer_1;
            let _e319 = s_3;
            let _e323 = vec4<f32>(_e317.x, _e317.y, _e318, _e319.z);
            let _e328 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e323.xy, i32(_e323.z), _e323.w);
            return (0.25f * (((_e290 + _e302) + _e315) + _e328));
        }
    }
    let _e331 = uv;
    uvc = clamp(_e331, vec2(0.0005f), vec2(0.9995f));
    let _e338 = uvc;
    let _e339 = layer_1;
    let _e340 = s_3;
    let _e344 = vec4<f32>(_e338.x, _e338.y, _e339, _e340.z);
    let _e349 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e344.xy, i32(_e344.z), _e344.w);
    return _e349;
}

fn sample_cascade_car(s_4: vec4<f32>, layer_2: f32, pcss_mode: f32, cascade_scale: f32) -> f32 {
    var s_5: vec4<f32>;
    var layer_3: f32;
    var pcss_mode_1: f32;
    var cascade_scale_1: f32;
    var uv_1: vec2<f32>;
    var local_14: f32;
    var radius: f32;
    var filter_uv: f32;
    var local_15: i32;
    var taps: i32;
    var lit: f32 = 0f;
    var wsum: f32 = 0f;
    var i_2: i32 = 0i;
    var local_16: f32;
    var local_17: f32;
    var w_1: f32;
    var local_18: array<vec2<f32>, 16> = kCarShadowDisk;
    var o: vec2<f32>;
    var suv: vec2<f32>;

    s_5 = s_4;
    layer_3 = layer_2;
    pcss_mode_1 = pcss_mode;
    cascade_scale_1 = cascade_scale;
    let _e215 = pcss_mode_1;
    if (kMobileFast || (_e215 < 0.5f)) {
        let _e219 = s_5;
        let _e220 = layer_3;
        let _e221 = sample_cascade_pcf(_e219, _e220);
        return _e221;
    }
    let _e222 = s_5;
    uv_1 = ((_e222.xy * 0.5f) + vec2(0.5f));
    let _e230 = pcss_mode_1;
    if (_e230 > 1.5f) {
        local_14 = 1.85f;
    } else {
        local_14 = 1.5f;
    }
    let _e236 = local_14;
    let _e237 = cascade_scale_1;
    radius = (_e236 * _e237);
    let _e240 = frame;
    let _e243 = radius;
    filter_uv = (_e240.shadow.y * _e243);
    let _e246 = pcss_mode_1;
    if (_e246 > 1.5f) {
        local_15 = 16i;
    } else {
        local_15 = 12i;
    }
    let _e252 = local_15;
    taps = _e252;
    loop {
        let _e260 = i_2;
        let _e261 = taps;
        if !((_e260 < _e261)) {
            break;
        }
        {
            let _e267 = i_2;
            if (_e267 < 4i) {
                local_17 = 1.35f;
            } else {
                let _e271 = i_2;
                if (_e271 < 12i) {
                    local_16 = 0.85f;
                } else {
                    local_16 = 1.05f;
                }
                let _e277 = local_16;
                local_17 = _e277;
            }
            let _e279 = local_17;
            w_1 = _e279;
            let _e281 = i_2;
            let _e285 = local_18[_e281];
            let _e287 = filter_uv;
            o = (vec2<f32>(_e285) * _e287);
            let _e290 = uv_1;
            let _e291 = o;
            suv = clamp((_e290 + _e291), vec2(0.0005f), vec2(0.9995f));
            let _e299 = lit;
            let _e300 = suv;
            let _e301 = layer_3;
            let _e302 = s_5;
            let _e306 = vec4<f32>(_e300.x, _e300.y, _e301, _e302.z);
            let _e311 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e306.xy, i32(_e306.z), _e306.w);
            let _e312 = w_1;
            lit = (_e299 + (_e311 * _e312));
            let _e315 = wsum;
            let _e316 = w_1;
            wsum = (_e315 + _e316);
        }
        continuing {
            let _e264 = i_2;
            i_2 = (_e264 + 1i);
        }
    }
    let _e318 = lit;
    let _e319 = wsum;
    return (_e318 / _e319);
}

fn decode_shadow_color() -> vec3<f32> {
    var bits: u32;

    let _e207 = frame;
    bits = bitcast<u32>(_e207.shadow_bias.w);
    let _e212 = bits;
    if ((_e212 >> 24u) != 63u) {
        return vec3(1f);
    }
    let _e219 = bits;
    let _e223 = bits;
    let _e229 = bits;
    return (vec3<f32>(f32((_e219 & 255u)), f32(((_e223 >> 8u) & 255u)), f32(((_e229 >> 16u) & 255u))) * 0.003921569f);
}

fn shadow_ambient_tint(occluded: f32) -> vec3<f32> {
    var occluded_1: f32;
    var sc: vec3<f32>;
    var luma: f32;
    var local_19: vec3<f32>;
    var chroma: vec3<f32>;
    var depth: f32;

    occluded_1 = occluded;
    let _e209 = occluded_1;
    if (_e209 <= 0.001f) {
        return vec3(1f);
    }
    let _e214 = decode_shadow_color();
    sc = _e214;
    let _e216 = sc;
    luma = dot(_e216, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e223 = luma;
    if (_e223 > 0.01f) {
        let _e226 = sc;
        let _e227 = luma;
        local_19 = clamp((_e226 / vec3(_e227)), vec3(0.65f), vec3(1.35f));
    } else {
        local_19 = vec3(1f);
    }
    let _e238 = local_19;
    chroma = _e238;
    let _e242 = luma;
    depth = mix(0.76f, 1f, clamp(_e242, 0f, 1f));
    let _e250 = chroma;
    let _e251 = depth;
    let _e253 = occluded_1;
    return mix(vec3(1f), (_e250 * _e251), vec3(clamp(_e253, 0f, 1f)));
}

fn sample_cascade_pcf_fast(s_6: vec4<f32>, layer_4: f32) -> f32 {
    var s_7: vec4<f32>;
    var layer_5: f32;
    var uvc_1: vec2<f32>;

    s_7 = s_6;
    layer_5 = layer_4;
    let _e211 = s_7;
    uvc_1 = clamp(((_e211.xy * 0.5f) + vec2(0.5f)), vec2(0.0005f), vec2(0.9995f));
    let _e224 = uvc_1;
    let _e225 = layer_5;
    let _e226 = s_7;
    let _e230 = vec4<f32>(_e224.x, _e224.y, _e225, _e226.z);
    let _e235 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e230.xy, i32(_e230.z), _e230.w);
    return _e235;
}

fn drive_shadow(p_8: vec3<f32>, n_4: vec3<f32>, fast_1tap: bool) -> f32 {
    var p_9: vec3<f32>;
    var n_5: vec3<f32>;
    var fast_1tap_1: bool;
    var sn_f: vec4<f32>;
    var sf_f: vec4<f32>;
    var three_c: bool;
    var local_20: f32;
    var pcss_mode_2: f32;
    var sun_dir: vec3<f32>;
    var ndl_s: f32;
    var sin_t: f32;
    var bias_dir: vec3<f32>;
    var bias_len: f32;
    var bias_unit: vec3<f32>;
    var off_n: f32;
    var off_m: f32;
    var off_f: f32;
    var sn: vec4<f32>;
    var edge_n: f32;
    var near_ok: bool;
    var local_21: f32;
    var local_22: f32;
    var lit_n: f32;
    var sm: vec4<f32>;
    var edge_m: f32;
    var mid_ok: bool;
    var local_23: f32;
    var local_24: f32;
    var lit_m: f32;
    var bn: f32;
    var sf: vec4<f32>;
    var edge_f: f32;
    var lit_f: f32 = 1f;
    var local_25: f32;
    var bm: f32;
    var sf_1: vec4<f32>;
    var edge_f_1: f32;
    var lit_f_1: f32 = 1f;
    var local_26: f32;
    var blend: f32;

    p_9 = p_8;
    n_5 = n_4;
    fast_1tap_1 = fast_1tap;
    let _e213 = frame;
    if (_e213.shadow.x < 0.5f) {
        return 1f;
    }
    if (kMobileFast && (kCarPassMode == 1i)) {
        {
            let _e222 = frame;
            let _e224 = p_9;
            let _e225 = n_5;
            let _e227 = frame;
            let _e235 = (_e224 + (vec3<f32>(_e225) * min((_e227.shadow_bias.x * 1.5f), 0.045f)));
            sn_f = (_e222.shadow_matrix * vec4<f32>(_e235.x, _e235.y, _e235.z, 1f));
            let _e243 = sn_f;
            let _e246 = sn_f;
            let _e252 = sn_f;
            let _e257 = sn_f;
            if (((max(abs(_e243.x), abs(_e246.y)) < 0.98f) && (_e252.z > 0f)) && (_e257.z < 1f)) {
                {
                    let _e262 = sn_f;
                    let _e264 = sample_cascade_pcf_fast(_e262, 0f);
                    return _e264;
                }
            }
            let _e265 = frame;
            if (_e265.shadow_far_bias.y > 0.5f) {
                {
                    let _e270 = frame;
                    let _e272 = p_9;
                    let _e273 = n_5;
                    let _e275 = frame;
                    let _e283 = (_e272 + (vec3<f32>(_e273) * min((_e275.shadow_far_bias.x * 1.5f), 0.24f)));
                    sf_f = (_e270.shadow_matrix_far * vec4<f32>(_e283.x, _e283.y, _e283.z, 1f));
                    let _e291 = sf_f;
                    let _e294 = sf_f;
                    let _e300 = sf_f;
                    let _e305 = sf_f;
                    if (((max(abs(_e291.x), abs(_e294.y)) < 0.98f) && (_e300.z > 0f)) && (_e305.z < 1f)) {
                        {
                            let _e310 = sf_f;
                            let _e312 = sample_cascade_pcf_fast(_e310, 1f);
                            return _e312;
                        }
                    }
                }
            }
            return 1f;
        }
    }
    let _e314 = frame;
    three_c = (kThreeCascades && (_e314.shadow_mid_bias.y > 0.5f));
    if kMobileFast {
        local_20 = 0f;
    } else {
        let _e322 = frame;
        local_20 = _e322.shadow_mid_bias.z;
    }
    let _e326 = local_20;
    pcss_mode_2 = _e326;
    let _e328 = frame;
    sun_dir = normalize(_e328.key_light.xyz);
    let _e333 = n_5;
    let _e334 = sun_dir;
    ndl_s = clamp(dot(_e333, _e334), 0f, 1f);
    let _e341 = ndl_s;
    let _e342 = ndl_s;
    sin_t = sqrt(max((1f - (_e341 * _e342)), 0f));
    let _e349 = n_5;
    let _e352 = sin_t;
    let _e356 = sun_dir;
    let _e360 = ndl_s;
    bias_dir = vec3<f32>(((_e349 * (0.95f + (1.35f * _e352))) + (_e356 * (0.85f + (1.25f * (1f - _e360))))));
    let _e368 = bias_dir;
    bias_len = max(length(_e368), 0.0001f);
    let _e373 = bias_dir;
    let _e374 = bias_len;
    bias_unit = (_e373 / vec3(_e374));
    let _e378 = bias_len;
    let _e379 = frame;
    off_n = min((_e378 * _e379.shadow_bias.x), 0.045f);
    let _e386 = bias_len;
    let _e387 = frame;
    off_m = min((_e386 * _e387.shadow_mid_bias.x), 0.1f);
    let _e394 = bias_len;
    let _e395 = frame;
    off_f = min((_e394 * _e395.shadow_far_bias.x), 0.24f);
    let _e402 = frame;
    let _e404 = p_9;
    let _e405 = bias_unit;
    let _e406 = off_n;
    let _e408 = (_e404 + (_e405 * _e406));
    sn = (_e402.shadow_matrix * vec4<f32>(_e408.x, _e408.y, _e408.z, 1f));
    let _e416 = sn;
    let _e419 = sn;
    edge_n = max(abs(_e416.x), abs(_e419.y));
    let _e424 = edge_n;
    let _e427 = sn;
    let _e432 = sn;
    near_ok = (((_e424 < 1f) && (_e427.z > 0f)) && (_e432.z < 1f));
    let _e438 = near_ok;
    if _e438 {
        let _e441 = fast_1tap_1;
        if ((kCarPassMode == 1i) || _e441) {
            let _e443 = sn;
            let _e445 = sample_cascade_pcf_fast(_e443, 0f);
            local_21 = _e445;
        } else {
            let _e446 = sn;
            let _e448 = pcss_mode_2;
            let _e450 = sample_cascade_car(_e446, 0f, _e448, 1f);
            local_21 = _e450;
        }
        let _e452 = local_21;
        local_22 = _e452;
    } else {
        local_22 = 1f;
    }
    let _e455 = local_22;
    lit_n = _e455;
    let _e457 = three_c;
    if (kThreeCascades && _e457) {
        {
            let _e459 = near_ok;
            let _e460 = edge_n;
            if (_e459 && (_e460 < 0.8f)) {
                let _e464 = lit_n;
                return clamp(_e464, 0f, 1f);
            }
            let _e468 = frame;
            let _e470 = p_9;
            let _e471 = bias_unit;
            let _e472 = off_m;
            let _e474 = (_e470 + (_e471 * _e472));
            sm = (_e468.shadow_matrix_mid * vec4<f32>(_e474.x, _e474.y, _e474.z, 1f));
            let _e482 = sm;
            let _e485 = sm;
            edge_m = max(abs(_e482.x), abs(_e485.y));
            let _e490 = edge_m;
            let _e493 = sm;
            let _e498 = sm;
            mid_ok = (((_e490 < 1f) && (_e493.z > 0f)) && (_e498.z < 1f));
            let _e504 = mid_ok;
            if _e504 {
                let _e505 = fast_1tap_1;
                if _e505 {
                    let _e506 = sm;
                    let _e508 = sample_cascade_pcf_fast(_e506, 1f);
                    local_23 = _e508;
                } else {
                    let _e509 = sm;
                    let _e511 = pcss_mode_2;
                    let _e513 = sample_cascade_car(_e509, 1f, _e511, 0.7f);
                    local_23 = _e513;
                }
                let _e515 = local_23;
                local_24 = _e515;
            } else {
                local_24 = 1f;
            }
            let _e518 = local_24;
            lit_m = _e518;
            let _e520 = near_ok;
            if _e520 {
                {
                    let _e523 = edge_n;
                    bn = smoothstep(0.8f, 0.98f, _e523);
                    let _e526 = lit_n;
                    let _e527 = lit_m;
                    let _e528 = bn;
                    return clamp(mix(_e526, _e527, _e528), 0f, 1f);
                }
            }
            let _e533 = mid_ok;
            let _e534 = edge_m;
            if (_e533 && (_e534 < 0.8f)) {
                let _e538 = lit_m;
                return clamp(_e538, 0f, 1f);
            }
            let _e542 = frame;
            let _e544 = p_9;
            let _e545 = bias_unit;
            let _e546 = off_f;
            let _e548 = (_e544 + (_e545 * _e546));
            sf = (_e542.shadow_matrix_far * vec4<f32>(_e548.x, _e548.y, _e548.z, 1f));
            let _e556 = sf;
            let _e559 = sf;
            edge_f = max(abs(_e556.x), abs(_e559.y));
            let _e566 = edge_f;
            let _e569 = sf;
            let _e574 = sf;
            if (((_e566 < 1f) && (_e569.z > 0f)) && (_e574.z < 1f)) {
                {
                    let _e579 = sf;
                    let _e581 = sample_cascade_pcf_fast(_e579, 2f);
                    let _e585 = edge_f;
                    lit_f = mix(_e581, 1f, smoothstep(0.84f, 1f, _e585));
                }
            }
            let _e588 = mid_ok;
            if _e588 {
                let _e591 = edge_m;
                local_25 = smoothstep(0.8f, 0.98f, _e591);
            } else {
                local_25 = 1f;
            }
            let _e595 = local_25;
            bm = _e595;
            let _e597 = lit_m;
            let _e598 = lit_f;
            let _e599 = bm;
            return clamp(mix(_e597, _e598, _e599), 0f, 1f);
        }
    }
    let _e604 = frame;
    if (_e604.shadow_far_bias.y > 0.5f) {
        {
            let _e609 = near_ok;
            let _e610 = edge_n;
            if (_e609 && (_e610 < 0.78f)) {
                let _e614 = lit_n;
                return clamp(_e614, 0f, 1f);
            }
            let _e618 = frame;
            let _e620 = p_9;
            let _e621 = bias_unit;
            let _e622 = off_f;
            let _e624 = (_e620 + (_e621 * _e622));
            sf_1 = (_e618.shadow_matrix_far * vec4<f32>(_e624.x, _e624.y, _e624.z, 1f));
            let _e632 = sf_1;
            let _e635 = sf_1;
            edge_f_1 = max(abs(_e632.x), abs(_e635.y));
            let _e642 = edge_f_1;
            let _e645 = sf_1;
            let _e650 = sf_1;
            if (((_e642 < 1f) && (_e645.z > 0f)) && (_e650.z < 1f)) {
                {
                    let _e655 = sf_1;
                    let _e657 = sample_cascade_pcf_fast(_e655, 1f);
                    let _e661 = edge_f_1;
                    lit_f_1 = mix(_e657, 1f, smoothstep(0.82f, 1f, _e661));
                }
            }
            let _e664 = near_ok;
            if _e664 {
                let _e667 = edge_n;
                local_26 = smoothstep(0.78f, 0.98f, _e667);
            } else {
                local_26 = 1f;
            }
            let _e671 = local_26;
            blend = _e671;
            let _e673 = lit_n;
            let _e674 = lit_f_1;
            let _e675 = blend;
            return clamp(mix(_e673, _e674, _e675), 0f, 1f);
        }
    }
    let _e680 = near_ok;
    if !(_e680) {
        return 1f;
    }
    let _e683 = lit_n;
    let _e687 = edge_n;
    return clamp(mix(_e683, 1f, smoothstep(0.8f, 1f, _e687)), 0f, 1f);
}

fn env(dir_2: vec3<f32>, lod_3: f32) -> vec3<f32> {
    var dir_3: vec3<f32>;
    var lod_4: f32;
    var gdir: vec3<f32>;

    dir_3 = dir_2;
    lod_4 = lod_3;
    let _e211 = frame;
    if (kDriveMode || (_e211.drive.w > 0.5f)) {
        {
            let _e223 = frame;
            if ((kMobileFast && ((kCarPassMode == 1i) || (kCarPassMode == 5i))) || (_e223.shadow_far_bias.z > 0.5f)) {
                {
                    let _e229 = dir_3;
                    let _e230 = frame;
                    let _e234 = dir_3;
                    let _e235 = frame;
                    let _e239 = dir_3;
                    let _e240 = frame;
                    gdir = vec3<f32>(dot(_e229, _e230.env_basis_x.xyz), dot(_e234, _e235.env_basis_y.xyz), dot(_e239, _e240.env_basis_z.xyz));
                    let _e246 = gdir;
                    let _e247 = lod_4;
                    let _e248 = textureSampleLevel(environment_tex, environment_smp, _e246, _e247);
                    let _e251 = sanitize_hdr(_e248.xyz, 32f);
                    return _e251;
                }
            }
            let _e252 = dir_3;
            let _e253 = lod_4;
            let _e254 = drive_env(_e252, _e253);
            let _e256 = sanitize_hdr(_e254, 32f);
            return _e256;
        }
    }
    let _e257 = dir_3;
    let _e258 = lod_4;
    let _e259 = textureSampleLevel(static_environment_tex, static_environment_smp, _e257, _e258);
    let _e261 = frame;
    let _e266 = sanitize_hdr((_e259.xyz * _e261.options.y), 32f);
    return _e266;
}

fn mfd_seg_h(p_10: vec2<f32>, c_6: vec2<f32>, hw: f32, hh: f32) -> f32 {
    var p_11: vec2<f32>;
    var c_7: vec2<f32>;
    var hw_1: f32;
    var hh_1: f32;
    var d_1: vec2<f32>;

    p_11 = p_10;
    c_7 = c_6;
    hw_1 = hw;
    hh_1 = hh;
    let _e215 = p_11;
    let _e216 = c_7;
    d_1 = abs((_e215 - _e216));
    let _e221 = hh_1;
    let _e224 = hh_1;
    let _e225 = d_1;
    let _e230 = hw_1;
    let _e233 = hw_1;
    let _e234 = d_1;
    let _e236 = d_1;
    return ((1f - smoothstep((_e221 * 0.45f), _e224, _e225.y)) * (1f - smoothstep((_e230 * 0.72f), _e233, (_e234.x + (_e236.y * 0.75f)))));
}

fn mfd_seg_v(p_12: vec2<f32>, c_8: vec2<f32>, hw_2: f32, hh_2: f32) -> f32 {
    var p_13: vec2<f32>;
    var c_9: vec2<f32>;
    var hw_3: f32;
    var hh_3: f32;
    var d_2: vec2<f32>;

    p_13 = p_12;
    c_9 = c_8;
    hw_3 = hw_2;
    hh_3 = hh_2;
    let _e215 = p_13;
    let _e216 = c_9;
    d_2 = abs((_e215 - _e216));
    let _e221 = hw_3;
    let _e224 = hw_3;
    let _e225 = d_2;
    let _e230 = hh_3;
    let _e233 = hh_3;
    let _e234 = d_2;
    let _e236 = d_2;
    return ((1f - smoothstep((_e221 * 0.45f), _e224, _e225.x)) * (1f - smoothstep((_e230 * 0.72f), _e233, (_e234.y + (_e236.x * 0.75f)))));
}

fn mfd_digit(p_14: vec2<f32>, digit: i32) -> f32 {
    var p_15: vec2<f32>;
    var digit_1: i32;
    var kMask: array<i32, 12> = array<i32, 12>(63i, 6i, 91i, 79i, 102i, 109i, 125i, 7i, 127i, 111i, 55i, 80i);
    var m: i32;
    var v_3: f32 = 0f;

    p_15 = p_14;
    digit_1 = digit;
    let _e225 = digit_1;
    let _e230 = kMask[clamp(_e225, 0i, 11i)];
    m = _e230;
    let _e234 = m;
    if ((_e234 & 1i) != 0i) {
        let _e239 = v_3;
        let _e240 = p_15;
        let _e246 = mfd_seg_h(_e240, vec2<f32>(0.5f, 0.88f), 0.34f, 0.075f);
        v_3 = max(_e239, _e246);
    }
    let _e248 = m;
    if ((_e248 & 2i) != 0i) {
        let _e253 = v_3;
        let _e254 = p_15;
        let _e260 = mfd_seg_v(_e254, vec2<f32>(0.84f, 0.69f), 0.09f, 0.21f);
        v_3 = max(_e253, _e260);
    }
    let _e262 = m;
    if ((_e262 & 4i) != 0i) {
        let _e267 = v_3;
        let _e268 = p_15;
        let _e274 = mfd_seg_v(_e268, vec2<f32>(0.84f, 0.31f), 0.09f, 0.21f);
        v_3 = max(_e267, _e274);
    }
    let _e276 = m;
    if ((_e276 & 8i) != 0i) {
        let _e281 = v_3;
        let _e282 = p_15;
        let _e288 = mfd_seg_h(_e282, vec2<f32>(0.5f, 0.12f), 0.34f, 0.075f);
        v_3 = max(_e281, _e288);
    }
    let _e290 = m;
    if ((_e290 & 16i) != 0i) {
        let _e295 = v_3;
        let _e296 = p_15;
        let _e302 = mfd_seg_v(_e296, vec2<f32>(0.16f, 0.31f), 0.09f, 0.21f);
        v_3 = max(_e295, _e302);
    }
    let _e304 = m;
    if ((_e304 & 32i) != 0i) {
        let _e309 = v_3;
        let _e310 = p_15;
        let _e316 = mfd_seg_v(_e310, vec2<f32>(0.16f, 0.69f), 0.09f, 0.21f);
        v_3 = max(_e309, _e316);
    }
    let _e318 = m;
    if ((_e318 & 64i) != 0i) {
        let _e323 = v_3;
        let _e324 = p_15;
        let _e330 = mfd_seg_h(_e324, vec2<f32>(0.5f, 0.5f), 0.34f, 0.075f);
        v_3 = max(_e323, _e330);
    }
    let _e332 = v_3;
    return _e332;
}

fn eval_cockpit_mfd(muv: vec2<f32>) -> vec3<f32> {
    var muv_1: vec2<f32>;
    var spd_n: f32;
    var rpm_n: f32;
    var fuel_n: f32;
    var boost_n: f32;
    var mfd_flags: u32;
    var has_live: bool;
    var is_metric: bool;
    var warn_abs: bool;
    var warn_tcs: bool;
    var warn_hb: bool;
    var ind_highbeam: bool;
    var ind_turn_l: bool;
    var ind_turn_r: bool;
    var shift_led: bool;
    var dc: vec2<f32>;
    var bg_glow: f32;
    var scan: f32;
    var col: vec3<f32>;
    var bx: f32;
    var by: f32;
    var frame_line: f32;
    var div_top: f32;
    var div_bot: f32;
    var ap: vec2<f32>;
    var tri: f32;
    var local_27: vec3<f32>;
    var ap_1: vec2<f32>;
    var tri_1: f32;
    var local_28: vec3<f32>;
    var tx: f32;
    var seg_f: f32;
    var seg_idx: f32;
    var seg_loc: f32;
    var in_seg: f32;
    var seg_t: f32;
    var seg_h: f32;
    var ty: f32;
    var lit_1: bool;
    var local_29: vec3<f32>;
    var local_30: vec3<f32>;
    var seg_col: vec3<f32>;
    var pulse: f32;
    var local_31: vec3<f32>;
    var local_32: i32;
    var spd_val: i32;
    var d_h: i32;
    var d_t: i32;
    var d_o: i32;
    var ly: f32;
    var dig: f32 = 0f;
    var ghost: f32 = 0f;
    var dp: vec2<f32>;
    var dp_1: vec2<f32>;
    var dp_2: vec2<f32>;
    var local_33: vec3<f32>;
    var gp: vec2<f32>;
    var g_box: f32;
    var local_34: vec3<f32>;
    var box_col: vec3<f32>;
    var local_35: i32;
    var raw_gear: i32;
    var local_36: i32;
    var local_37: i32;
    var gear_glyph: i32;
    var dp_3: vec2<f32>;
    var gd: f32;
    var local_38: vec3<f32>;
    var gcol: vec3<f32>;
    var fx: f32;
    var local_39: vec3<f32>;
    var px: f32;
    var bar: f32;
    var local_40: vec3<f32>;
    var local_41: vec3<f32>;
    var local_42: vec3<f32>;
    var local_43: vec3<f32>;
    var local_44: vec3<f32>;

    muv_1 = muv;
    let _e209 = frame;
    spd_n = clamp(_e209.cockpit_mfd.x, 0f, 1f);
    let _e216 = frame;
    rpm_n = clamp(_e216.cockpit_mfd.y, 0.08f, 1f);
    let _e223 = frame;
    fuel_n = clamp(_e223.cockpit_mfd.z, 0.05f, 1f);
    let _e230 = frame;
    boost_n = clamp(_e230.cockpit_mfd.w, 0f, 1f);
    let _e237 = frame;
    mfd_flags = u32((max(_e237.cockpit_mfd_ext.z, 0f) + 0.5f));
    let _e246 = mfd_flags;
    has_live = ((_e246 & 256u) != 0u);
    let _e252 = has_live;
    let _e254 = mfd_flags;
    is_metric = (!(_e252) || ((_e254 & 1u) != 0u));
    let _e261 = mfd_flags;
    warn_abs = ((_e261 & 2u) != 0u);
    let _e267 = mfd_flags;
    warn_tcs = ((_e267 & 4u) != 0u);
    let _e273 = mfd_flags;
    warn_hb = ((_e273 & 8u) != 0u);
    let _e279 = mfd_flags;
    ind_highbeam = ((_e279 & 16u) != 0u);
    let _e285 = mfd_flags;
    ind_turn_l = ((_e285 & 32u) != 0u);
    let _e291 = mfd_flags;
    ind_turn_r = ((_e291 & 64u) != 0u);
    let _e297 = mfd_flags;
    shift_led = ((_e297 & 128u) != 0u);
    let _e303 = muv_1;
    dc = (_e303 - vec2(0.5f));
    let _e308 = dc;
    let _e313 = dc;
    bg_glow = exp((-(dot((_e308 * vec2<f32>(1.4f, 2f)), (_e313 * vec2<f32>(1.4f, 2f)))) * 2.2f));
    let _e326 = muv_1;
    scan = (0.92f + (0.08f * sin((_e326.y * 140f))));
    let _e342 = bg_glow;
    let _e345 = scan;
    col = (mix(vec3<f32>(0.012f, 0.02f, 0.034f), vec3<f32>(0.032f, 0.068f, 0.115f), vec3(_e342)) * _e345);
    let _e348 = muv_1;
    let _e351 = muv_1;
    bx = min(_e348.x, (1f - _e351.x));
    let _e356 = muv_1;
    let _e359 = muv_1;
    by = min(_e356.y, (1f - _e359.y));
    let _e367 = bx;
    let _e368 = by;
    let _e373 = bx;
    let _e374 = by;
    frame_line = ((1f - smoothstep(0.012f, 0.028f, min(_e367, _e368))) * step(0.006f, min(_e373, _e374)));
    let _e379 = col;
    let _e384 = frame_line;
    col = (_e379 + ((vec3<f32>(0.1f, 0.34f, 0.52f) * _e384) * 0.65f));
    let _e392 = muv_1;
    let _e400 = muv_1;
    let _e404 = muv_1;
    div_top = (((1f - smoothstep(0.004f, 0.014f, abs((_e392.y - 0.72f)))) * step(0.05f, _e400.x)) * step(_e404.x, 0.95f));
    let _e413 = muv_1;
    let _e421 = muv_1;
    let _e425 = muv_1;
    div_bot = (((1f - smoothstep(0.004f, 0.014f, abs((_e413.y - 0.24f)))) * step(0.05f, _e421.x)) * step(_e425.x, 0.95f));
    let _e431 = col;
    let _e436 = div_top;
    let _e437 = div_bot;
    col = (_e431 + ((vec3<f32>(0.12f, 0.32f, 0.46f) * max(_e436, _e437)) * 0.55f));
    let _e443 = muv_1;
    let _e447 = muv_1;
    if ((_e443.y > 0.76f) && (_e447.y < 0.91f)) {
        {
            let _e452 = muv_1;
            let _e456 = muv_1;
            if ((_e452.x > 0.04f) && (_e456.x < 0.11f)) {
                {
                    let _e461 = muv_1;
                    let _e467 = muv_1;
                    ap = vec2<f32>(((_e461.x - 0.04f) / 0.07f), ((_e467.y - 0.76f) / 0.15f));
                    let _e475 = ap;
                    let _e482 = ap;
                    tri = step((abs((_e475.y - 0.5f)) * 1.4f), _e482.x);
                    let _e486 = col;
                    let _e487 = ind_turn_l;
                    if _e487 {
                        let _e492 = tri;
                        local_27 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e492) * 1.1f);
                    } else {
                        let _e500 = tri;
                        local_27 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e500);
                    }
                    let _e503 = local_27;
                    col = (_e486 + _e503);
                }
            } else {
                let _e505 = muv_1;
                let _e509 = muv_1;
                if ((_e505.x > 0.89f) && (_e509.x < 0.96f)) {
                    {
                        let _e514 = muv_1;
                        let _e520 = muv_1;
                        ap_1 = vec2<f32>(((_e514.x - 0.89f) / 0.07f), ((_e520.y - 0.76f) / 0.15f));
                        let _e528 = ap_1;
                        let _e536 = ap_1;
                        tri_1 = step((abs((_e528.y - 0.5f)) * 1.4f), (1f - _e536.x));
                        let _e541 = col;
                        let _e542 = ind_turn_r;
                        if _e542 {
                            let _e547 = tri_1;
                            local_28 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e547) * 1.1f);
                        } else {
                            let _e555 = tri_1;
                            local_28 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e555);
                        }
                        let _e558 = local_28;
                        col = (_e541 + _e558);
                    }
                } else {
                    let _e560 = muv_1;
                    let _e564 = muv_1;
                    if ((_e560.x > 0.12f) && (_e564.x < 0.88f)) {
                        {
                            let _e569 = muv_1;
                            tx = ((_e569.x - 0.12f) / 0.76f);
                            let _e576 = tx;
                            seg_f = (_e576 * 16f);
                            let _e580 = seg_f;
                            seg_idx = floor(_e580);
                            let _e583 = seg_f;
                            seg_loc = fract(_e583);
                            let _e587 = seg_loc;
                            let _e589 = seg_loc;
                            in_seg = (step(0.12f, _e587) * step(_e589, 0.88f));
                            let _e594 = seg_idx;
                            seg_t = ((_e594 + 0.5f) / 16f);
                            let _e602 = seg_t;
                            seg_h = mix(0.38f, 1f, _e602);
                            let _e605 = muv_1;
                            ty = ((_e605.y - 0.76f) / 0.15f);
                            let _e612 = in_seg;
                            let _e615 = ty;
                            let _e619 = ty;
                            let _e620 = seg_h;
                            if (((_e612 > 0.5f) && (_e615 >= 0f)) && (_e619 <= _e620)) {
                                {
                                    let _e623 = seg_t;
                                    let _e624 = rpm_n;
                                    lit_1 = (_e623 <= max(_e624, 0.12f));
                                    let _e629 = seg_t;
                                    if (_e629 > 0.84f) {
                                        local_30 = vec3<f32>(1.15f, 0.14f, 0.08f);
                                    } else {
                                        let _e636 = seg_t;
                                        if (_e636 > 0.68f) {
                                            local_29 = vec3<f32>(1.05f, 0.58f, 0.06f);
                                        } else {
                                            local_29 = vec3<f32>(0.24f, 0.86f, 1.08f);
                                        }
                                        let _e648 = local_29;
                                        local_30 = _e648;
                                    }
                                    let _e650 = local_30;
                                    seg_col = _e650;
                                    let _e652 = shift_led;
                                    if _e652 {
                                        {
                                            let _e655 = frame;
                                            pulse = (0.65f + (0.35f * sin((_e655.env_basis_x.w * 28f))));
                                            let _e664 = seg_col;
                                            let _e670 = pulse;
                                            seg_col = mix(_e664, vec3<f32>(1.25f, 0.12f, 0.1f), vec3((0.75f * _e670)));
                                            lit_1 = true;
                                        }
                                    }
                                    let _e675 = col;
                                    let _e676 = lit_1;
                                    if _e676 {
                                        let _e677 = seg_col;
                                        local_31 = (_e677 * 0.95f);
                                    } else {
                                        local_31 = vec3<f32>(0.04f, 0.08f, 0.11f);
                                    }
                                    let _e685 = local_31;
                                    col = (_e675 + _e685);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e687 = has_live;
    if _e687 {
        let _e688 = frame;
        local_32 = i32(clamp(floor((_e688.cockpit_mfd_ext.y + 0.5f)), 0f, 499f));
    } else {
        let _e698 = spd_n;
        local_32 = i32(clamp(floor(((_e698 * 260f) + 0.5f)), 0f, 499f));
    }
    let _e709 = local_32;
    spd_val = _e709;
    let _e711 = spd_val;
    d_h = ((_e711 / 100i) % 10i);
    let _e717 = spd_val;
    d_t = ((_e717 / 10i) % 10i);
    let _e723 = spd_val;
    d_o = (_e723 % 10i);
    let _e727 = muv_1;
    let _e731 = muv_1;
    let _e736 = muv_1;
    let _e741 = muv_1;
    if ((((_e727.y > 0.28f) && (_e731.y < 0.68f)) && (_e736.x > 0.08f)) && (_e741.x < 0.65f)) {
        {
            let _e746 = muv_1;
            ly = ((_e746.y - 0.32f) / 0.34f);
            let _e753 = ly;
            let _e756 = ly;
            if ((_e753 >= 0f) && (_e756 <= 1f)) {
                {
                    let _e764 = muv_1;
                    let _e768 = muv_1;
                    if ((_e764.x >= 0.1f) && (_e768.x <= 0.26f)) {
                        {
                            let _e773 = muv_1;
                            let _e779 = ly;
                            dp = vec2<f32>(((_e773.x - 0.1f) / 0.16f), _e779);
                            let _e782 = dp;
                            let _e784 = mfd_digit(_e782, 8i);
                            ghost = _e784;
                            let _e785 = d_h;
                            if (_e785 > 0i) {
                                let _e788 = dp;
                                let _e789 = d_h;
                                let _e790 = mfd_digit(_e788, _e789);
                                dig = _e790;
                            }
                        }
                    } else {
                        let _e791 = muv_1;
                        let _e795 = muv_1;
                        if ((_e791.x >= 0.28f) && (_e795.x <= 0.44f)) {
                            {
                                let _e800 = muv_1;
                                let _e806 = ly;
                                dp_1 = vec2<f32>(((_e800.x - 0.28f) / 0.16f), _e806);
                                let _e809 = dp_1;
                                let _e811 = mfd_digit(_e809, 8i);
                                ghost = _e811;
                                let _e812 = d_h;
                                let _e815 = d_t;
                                if ((_e812 > 0i) || (_e815 > 0i)) {
                                    let _e819 = dp_1;
                                    let _e820 = d_t;
                                    let _e821 = mfd_digit(_e819, _e820);
                                    dig = _e821;
                                }
                            }
                        } else {
                            let _e822 = muv_1;
                            let _e826 = muv_1;
                            if ((_e822.x >= 0.46f) && (_e826.x <= 0.62f)) {
                                {
                                    let _e831 = muv_1;
                                    let _e837 = ly;
                                    dp_2 = vec2<f32>(((_e831.x - 0.46f) / 0.16f), _e837);
                                    let _e840 = dp_2;
                                    let _e842 = mfd_digit(_e840, 8i);
                                    ghost = _e842;
                                    let _e843 = dp_2;
                                    let _e844 = d_o;
                                    let _e845 = mfd_digit(_e843, _e844);
                                    dig = _e845;
                                }
                            }
                        }
                    }
                    let _e846 = col;
                    let _e851 = ghost;
                    col = (_e846 + (vec3<f32>(0.025f, 0.05f, 0.07f) * _e851));
                    let _e854 = col;
                    let _e859 = dig;
                    col = (_e854 + ((vec3<f32>(0.76f, 0.94f, 1.05f) * _e859) * 1.15f));
                }
            } else {
                let _e864 = muv_1;
                let _e868 = muv_1;
                let _e873 = muv_1;
                let _e878 = muv_1;
                if ((((_e864.y > 0.285f) && (_e868.y < 0.312f)) && (_e873.x >= 0.44f)) && (_e878.x <= 0.62f)) {
                    {
                        let _e883 = col;
                        let _e884 = is_metric;
                        if _e884 {
                            local_33 = vec3<f32>(0.16499999f, 0.54f, 0.7125f);
                        } else {
                            local_33 = vec3<f32>(0.7125f, 0.555f, 0.27f);
                        }
                        let _e906 = local_33;
                        col = (_e883 + _e906);
                    }
                }
            }
        }
    }
    let _e908 = muv_1;
    let _e912 = muv_1;
    let _e917 = muv_1;
    let _e922 = muv_1;
    if ((((_e908.y > 0.28f) && (_e912.y < 0.68f)) && (_e917.x > 0.7f)) && (_e922.x < 0.92f)) {
        {
            let _e927 = muv_1;
            let _e933 = muv_1;
            gp = vec2<f32>(((_e927.x - 0.7f) / 0.22f), ((_e933.y - 0.28f) / 0.4f));
            let _e944 = gp;
            let _e947 = gp;
            let _e951 = gp;
            let _e954 = gp;
            g_box = (1f - smoothstep(0.04f, 0.09f, min(min(_e944.x, (1f - _e947.x)), min(_e951.y, (1f - _e954.y)))));
            let _e962 = shift_led;
            if _e962 {
                local_34 = vec3<f32>(1.15f, 0.12f, 0.08f);
            } else {
                local_34 = vec3<f32>(0.85f, 0.2f, 0.08f);
            }
            let _e972 = local_34;
            box_col = _e972;
            let _e974 = col;
            let _e975 = box_col;
            let _e976 = g_box;
            col = (_e974 + ((_e975 * _e976) * 0.55f));
            let _e981 = has_live;
            if _e981 {
                let _e982 = frame;
                local_35 = i32(round(_e982.cockpit_mfd_ext.x));
            } else {
                local_35 = 0i;
            }
            let _e989 = local_35;
            raw_gear = _e989;
            let _e991 = raw_gear;
            if (_e991 < 0i) {
                local_37 = 11i;
            } else {
                let _e995 = raw_gear;
                if (_e995 == 0i) {
                    local_36 = 10i;
                } else {
                    let _e999 = raw_gear;
                    local_36 = clamp(_e999, 1i, 9i);
                }
                let _e1004 = local_36;
                local_37 = _e1004;
            }
            let _e1006 = local_37;
            gear_glyph = _e1006;
            let _e1008 = gp;
            dp_3 = clamp(((_e1008 - vec2<f32>(0.16f, 0.12f)) / vec2<f32>(0.68f, 0.76f)), vec2(0f), vec2(1f));
            let _e1023 = gp;
            let _e1027 = gp;
            let _e1032 = gp;
            let _e1037 = gp;
            if ((((_e1023.x > 0.16f) && (_e1027.x < 0.84f)) && (_e1032.y > 0.12f)) && (_e1037.y < 0.88f)) {
                {
                    let _e1042 = dp_3;
                    let _e1043 = gear_glyph;
                    let _e1044 = mfd_digit(_e1042, _e1043);
                    gd = _e1044;
                    let _e1046 = raw_gear;
                    if (_e1046 < 0i) {
                        local_38 = vec3<f32>(1.1f, 0.82f, 0.18f);
                    } else {
                        local_38 = vec3<f32>(1.15f, 0.34f, 0.1f);
                    }
                    let _e1058 = local_38;
                    gcol = _e1058;
                    let _e1060 = col;
                    let _e1061 = gcol;
                    let _e1062 = gd;
                    col = (_e1060 + ((_e1061 * _e1062) * 1.25f));
                }
            }
        }
    }
    let _e1067 = muv_1;
    let _e1071 = muv_1;
    if ((_e1067.y > 0.13f) && (_e1071.y < 0.2f)) {
        {
            let _e1076 = muv_1;
            let _e1080 = muv_1;
            if ((_e1076.x > 0.08f) && (_e1080.x < 0.46f)) {
                {
                    let _e1085 = muv_1;
                    fx = ((_e1085.x - 0.08f) / 0.38f);
                    let _e1092 = col;
                    let _e1093 = fx;
                    let _e1094 = fuel_n;
                    if (_e1093 <= _e1094) {
                        local_39 = vec3<f32>(0.135f, 0.585f, 0.315f);
                    } else {
                        local_39 = vec3<f32>(0.03f, 0.06f, 0.08f);
                    }
                    let _e1111 = local_39;
                    col = (_e1092 + _e1111);
                }
            } else {
                let _e1113 = muv_1;
                let _e1117 = muv_1;
                if ((_e1113.x > 0.54f) && (_e1117.x < 0.92f)) {
                    {
                        let _e1122 = muv_1;
                        px = ((_e1122.x - 0.54f) / 0.38f);
                        let _e1129 = boost_n;
                        let _e1130 = rpm_n;
                        bar = max(_e1129, (_e1130 * 0.75f));
                        let _e1135 = col;
                        let _e1136 = px;
                        let _e1137 = bar;
                        if (_e1136 <= _e1137) {
                            local_40 = vec3<f32>(0.78400004f, 0.49600002f, 0.112f);
                        } else {
                            local_40 = vec3<f32>(0.03f, 0.06f, 0.08f);
                        }
                        let _e1154 = local_40;
                        col = (_e1135 + _e1154);
                    }
                }
            }
        }
    } else {
        let _e1156 = muv_1;
        let _e1160 = muv_1;
        if ((_e1156.y > 0.05f) && (_e1160.y < 0.11f)) {
            {
                let _e1165 = muv_1;
                let _e1169 = muv_1;
                if ((_e1165.x > 0.1f) && (_e1169.x < 0.26f)) {
                    {
                        let _e1174 = col;
                        let _e1175 = warn_abs;
                        if _e1175 {
                            local_41 = vec3<f32>(1.0925f, 0.684f, 0.076f);
                        } else {
                            local_41 = vec3<f32>(0.03f, 0.04f, 0.05f);
                        }
                        let _e1191 = local_41;
                        col = (_e1174 + _e1191);
                    }
                } else {
                    let _e1193 = muv_1;
                    let _e1197 = muv_1;
                    if ((_e1193.x > 0.32f) && (_e1197.x < 0.48f)) {
                        {
                            let _e1202 = col;
                            let _e1203 = warn_tcs;
                            if _e1203 {
                                local_42 = vec3<f32>(1.0925f, 0.62700003f, 0.056999996f);
                            } else {
                                local_42 = vec3<f32>(0.03f, 0.04f, 0.05f);
                            }
                            let _e1219 = local_42;
                            col = (_e1202 + _e1219);
                        }
                    } else {
                        let _e1221 = muv_1;
                        let _e1225 = muv_1;
                        if ((_e1221.x > 0.54f) && (_e1225.x < 0.7f)) {
                            {
                                let _e1230 = col;
                                let _e1231 = warn_hb;
                                if _e1231 {
                                    local_43 = vec3<f32>(1.26f, 0.12599999f, 0.105f);
                                } else {
                                    local_43 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                }
                                let _e1247 = local_43;
                                col = (_e1230 + _e1247);
                            }
                        } else {
                            let _e1249 = muv_1;
                            let _e1253 = muv_1;
                            if ((_e1249.x > 0.76f) && (_e1253.x < 0.92f)) {
                                {
                                    let _e1258 = col;
                                    let _e1259 = ind_highbeam;
                                    if _e1259 {
                                        local_44 = vec3<f32>(0.189f, 0.60899997f, 1.4175f);
                                    } else {
                                        local_44 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                    }
                                    let _e1275 = local_44;
                                    col = (_e1258 + _e1275);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1277 = col;
    return _e1277;
}

fn apply_car_haze_dir(colour: vec3<f32>, d_3: f32, view_dir: vec3<f32>, up_1: vec3<f32>, sun_1: vec3<f32>, alpha_w: f32, is_additive: bool) -> vec3<f32> {
    var colour_1: vec3<f32>;
    var d_4: f32;
    var view_dir_1: vec3<f32>;
    var up_2: vec3<f32>;
    var sun_2: vec3<f32>;
    var alpha_w_1: f32;
    var is_additive_1: bool;
    var fog_amt: f32 = 0f;
    var fog_col: vec3<f32> = vec3<f32>(0.5f, 0.56f, 0.64f);
    var fog_start: f32;
    var fog_dens: f32;
    var fog_dist: f32;
    var vd_hp: vec3<f32>;
    var up_hp: vec3<f32>;
    var world_y: f32;
    var h_span: f32;
    var h_u: f32;
    var h_smooth: f32;
    var sc_dist: f32;
    var sc_ang: f32;
    var sc_ang_1: f32;

    colour_1 = colour;
    d_4 = d_3;
    view_dir_1 = view_dir;
    up_2 = up_1;
    sun_2 = sun_1;
    alpha_w_1 = alpha_w;
    is_additive_1 = is_additive;
    let _e221 = d_4;
    if (_e221 < 12f) {
        let _e224 = colour_1;
        return _e224;
    }
    let _e232 = frame;
    if (_e232.sun_color.w >= 0f) {
        {
            let _e237 = frame;
            fog_start = _e237.fog_color.w;
            let _e241 = frame;
            fog_dens = max(_e241.fog_params.x, 0f);
            let _e248 = d_4;
            let _e249 = fog_start;
            let _e254 = fog_dens;
            fog_dist = (1f - exp2((-(max((_e248 - _e249), 0f)) * _e254)));
            let _e259 = view_dir_1;
            vd_hp = _e259;
            let _e261 = up_2;
            up_hp = _e261;
            let _e263 = vd_hp;
            let _e264 = up_hp;
            let _e266 = d_4;
            let _e268 = frame;
            world_y = ((dot(_e263, _e264) * _e266) + _e268.car_light_bot.w);
            let _e273 = frame;
            let _e276 = frame;
            h_span = max((_e273.fog_params.z - _e276.fog_params.y), 1f);
            let _e283 = world_y;
            let _e284 = frame;
            let _e288 = h_span;
            h_u = f32(clamp(((_e283 - _e284.fog_params.y) / _e288), 0f, 1f));
            let _e295 = h_u;
            let _e296 = h_u;
            let _e300 = h_u;
            h_smooth = ((_e295 * _e296) * (3f - (2f * _e300)));
            let _e305 = fog_dist;
            let _e307 = h_smooth;
            let _e308 = frame;
            fog_amt = clamp((_e305 * (1f - (_e307 * _e308.fog_params.w))), 0f, 1f);
            let _e317 = fog_amt;
            let _e320 = d_4;
            fog_amt = max(_e317, smoothstep(6500f, 11500f, _e320));
            let _e323 = d_4;
            sc_dist = clamp((_e323 / 6000f), 0f, 1f);
            let _e330 = frame;
            fog_col = _e330.fog_color.xyz;
            let _e334 = fog_amt;
            let _e337 = sc_dist;
            if (!(kMobileFast) || ((_e334 > 0.02f) && (_e337 > 0.02f))) {
                {
                    let _e342 = view_dir_1;
                    let _e343 = sun_2;
                    let _e348 = frame;
                    sc_ang = pow(clamp(dot(_e342, _e343), 0f, 1f), max(_e348.fog_scatter.w, 1f));
                    let _e355 = fog_col;
                    let _e356 = frame;
                    let _e359 = sc_dist;
                    let _e360 = sc_ang;
                    fog_col = mix(_e355, _e356.fog_scatter.xyz, vec3((_e359 * _e360)));
                }
            }
        }
    } else {
        {
            let _e366 = d_4;
            fog_amt = (0.78f * (1f - exp((-(max((_e366 - 60f), 0f)) / 1400f))));
            let _e377 = view_dir_1;
            let _e378 = sun_2;
            sc_ang_1 = pow(clamp(dot(_e377, _e378), 0f, 1f), 6f);
            let _e394 = sc_ang_1;
            fog_col = mix(vec3<f32>(0.46f, 0.54f, 0.66f), vec3<f32>(0.95f, 0.85f, 0.68f), vec3((_e394 * 0.5f)));
        }
    }
    let _e399 = is_additive_1;
    if _e399 {
        let _e400 = colour_1;
        let _e402 = fog_amt;
        return (_e400 * (1f - _e402));
    }
    let _e405 = colour_1;
    let _e407 = fog_amt;
    let _e410 = fog_amt;
    let _e411 = fog_col;
    let _e413 = alpha_w_1;
    return ((_e405 * (1f - _e407)) + ((_e410 * _e411) * _e413));
}

fn main_1() {
    var klass: u32;
    var flags: u32;
    var draw_tint: vec4<f32>;
    var local_45: vec3<f32>;
    var lens_tex: vec3<f32>;
    var is_red: bool;
    var is_amber: bool;
    var local_46: vec3<f32>;
    var local_47: vec3<f32>;
    var trans: vec3<f32>;
    var kIsInstPass: bool;
    var kIsPlayerDrive: bool;
    var kIsGlassAdd: bool;
    var kIsGlassBlend: bool;
    var kAllowOpaqueMats: bool;
    var kAllowPlayerOnly: bool;
    var kAllowFullSpecial: bool;
    var stripe_rgb: vec3<f32>;
    var submat: u32;
    var ch: u32;
    var lrgb: vec3<f32>;
    var local_48: vec4<f32>;
    var t0_: vec4<f32>;
    var t1_: vec4<f32> = vec4(1f);
    var local_49: vec2<f32>;
    var uv1_s: vec2<f32>;
    var to_eye_car: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var local_50: f32;
    var flip_n: f32;
    var n_smooth: vec3<f32>;
    var n_6: vec3<f32>;
    var T_frame: vec3<f32> = vec3<f32>(1f, 0f, 0f);
    var B_frame: vec3<f32> = vec3<f32>(0f, 0f, 1f);
    var need_tb_nm: bool;
    var local_51: vec3<f32>;
    var up_ref: vec3<f32>;
    var T_fb: vec3<f32>;
    var B_fb: vec3<f32>;
    var local_52: vec2<f32>;
    var local_53: vec2<f32>;
    var nm_uv: vec2<f32>;
    var nm_xy: vec2<f32>;
    var local_54: f32;
    var local_55: f32;
    var nm_strength: f32;
    var nz: f32;
    var r: vec3<f32>;
    var nv: f32;
    var local_56: vec3<f32>;
    var base: vec3<f32>;
    var reflectivity: f32 = 0.04f;
    var gloss: f32 = 0.3f;
    var metal: f32 = 0f;
    var alpha_2: f32 = 1f;
    var emissive: vec3<f32> = vec3(0f);
    var flake_boost: f32 = 0f;
    var is_clearcoat: bool = false;
    var coat_uses_smooth_normal: bool = false;
    var is_matte_paint: bool = false;
    var is_fading_spoke: bool = false;
    var coat_mask: f32 = 1f;
    var paint_metallic: f32 = 0f;
    var paint_scale: f32 = 1f;
    var glass_crack_vein: f32 = 0f;
    var paint_col: vec3<f32>;
    var is_inst_paint: bool;
    var local_57: f32;
    var inst_fin_enc: f32;
    var use_reg: bool;
    var local_58: vec4<f32>;
    var reg_fin: vec4<f32>;
    var local_59: vec4<f32>;
    var reg_tt: vec4<f32>;
    var local_60: i32;
    var local_61: i32;
    var local_62: i32;
    var local_63: i32;
    var local_64: i32;
    var local_65: i32;
    var local_66: i32;
    var local_67: i32;
    var local_68: i32;
    var finish: i32;
    var xml_paint_scale: f32;
    var use_matte_ubo: bool;
    var local_69: f32;
    var m_fidx: f32;
    var local_70: f32;
    var m_fscl: f32;
    var local_71: f32;
    var m_cube: f32;
    var m_f0_: f32;
    var local_72: f32;
    var m_p2_: f32;
    var sin2_t: f32;
    var cos_t: f32;
    var tt_scale: f32;
    var tt_bias: f32;
    var tt_pow: f32;
    var fres: f32;
    var an_c: vec3<f32>;
    var local_73: vec2<f32>;
    var local_74: vec2<f32>;
    var cuv: vec2<f32>;
    var cf_uv: vec2<f32>;
    var cf_diff: vec3<f32>;
    var cf_nm: vec2<f32>;
    var cf_nz: f32;
    var wuv: vec2<f32>;
    var weave: f32;
    var ring: f32;
    var c1_: f32;
    var c2_: f32;
    var dark_c: vec3<f32>;
    var mid_c: vec3<f32>;
    var local_75: vec3<f32>;
    var local_76: vec3<f32>;
    var m_scale: f32;
    var m_pow: f32;
    var m_bias: f32;
    var m_t: f32;
    var inst_flop: vec3<f32>;
    var m_t_1: f32;
    var local_77: vec3<f32>;
    var texel: vec3<f32>;
    var liv: vec4<f32>;
    var mask_a: f32;
    var is_red_1: bool;
    var is_amber_1: bool;
    var local_78: vec3<f32>;
    var lens_tex_1: vec3<f32>;
    var local_79: vec3<f32>;
    var local_80: vec3<f32>;
    var trans_1: vec3<f32>;
    var local_81: f32;
    var local_82: f32;
    var local_83: f32;
    var local_84: f32;
    var is_windshield: bool;
    var cockpit_interior_glass: bool;
    var local_85: f32;
    var raw_wtint: f32;
    var local_86: f32;
    var wtint: f32;
    var local_87: f32;
    var local_88: f32;
    var local_89: f32;
    var win_dmg: f32 = 0f;
    var guv: vec2<f32>;
    var gt: vec4<f32>;
    var tempered: bool;
    var crack_rgb: f32;
    var spider_uv: vec2<f32>;
    var sp: vec3<f32>;
    var dmg_vis: f32;
    var vein: f32;
    var local_90: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_91: f32;
    var local_92: f32;
    var local_93: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_94: f32;
    var local_95: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var gauge_night_atten: f32;
    var local_96: f32;
    var needle_emit: f32;
    var local_97: f32;
    var local_98: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_99: f32;
    var mfd_gain: f32;
    var local_100: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_101: vec3<f32>;
    var mark: vec3<f32>;
    var local_102: f32;
    var dial_emit: f32;
    var local_103: f32;
    var local_104: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_105: vec3<f32>;
    var tyre_dirt_amt: f32 = 0f;
    var td_bits: u32;
    var local_106: f32;
    var mud_n: f32;
    var mud: f32;
    var local_107: vec3<f32>;
    var local_108: vec3<f32>;
    var local_109: vec3<f32>;
    var local_110: vec3<f32>;
    var local_111: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_112: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var local_113: vec3<f32>;
    var rim_paint: vec3<f32>;
    var wblur: f32;
    var blur_vis: f32;
    var local_114: vec4<f32>;
    var btex: vec4<f32>;
    var duv_1: vec2<f32>;
    var acc: vec3<f32>;
    var span: f32;
    var k_1: i32 = -3i;
    var a_3: f32;
    var ca: f32;
    var sa: f32;
    var ruv: vec2<f32>;
    var s0_1: vec4<f32>;
    var local_115: f32;
    var wblur_1: f32;
    var blur_vis_1: f32;
    var local_116: vec4<f32>;
    var btex_1: vec4<f32>;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_4: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_117: vec3<f32>;
    var local_118: vec3<f32>;
    var local_119: vec3<f32>;
    var ao: vec3<f32>;
    var local_120: vec3<f32>;
    var uc: vec3<f32>;
    var inst_dd: bool;
    var dmg_zones_v: vec4<f32>;
    var dmg_scratch_v: f32;
    var body_dirt_v: f32;
    var zbits: u32;
    var dbits: u32;
    var z_front: f32;
    var z_rear: f32;
    var x_left: f32;
    var x_right: f32;
    var local_dmg: f32;
    var dmg_amt: f32;
    var local_121: f32;
    var streak: f32;
    var scratch_mask: f32 = 0f;
    var dmg_col: vec3<f32> = vec3<f32>(0.14f, 0.145f, 0.155f);
    var dm: vec4<f32>;
    var alpha_delta: f32;
    var opaque_delta: f32;
    var tex_dmg: f32;
    var dm_safe: vec3<f32>;
    var bare_metal: vec3<f32>;
    var dp_4: vec3<f32>;
    var low_mask: f32;
    var dirt_uv: vec2<f32>;
    var dpat: vec4<f32>;
    var has_car_dirt: bool;
    var m_1: f32 = 0.5f;
    var dirt: f32 = 0f;
    var dmsk: vec4<f32>;
    var dmsk_1: vec4<f32>;
    var mud_col: vec3<f32>;
    var occlusion: f32;
    var key: vec3<f32>;
    var h_6: vec3<f32>;
    var nh_3: f32;
    var ndl: f32;
    var diffuse_light: vec3<f32> = vec3(0f);
    var direct_col: vec3<f32> = vec3(0f);
    var dyn_spec_coat: vec3<f32> = vec3(0f);
    var dyn_spec_std: vec3<f32> = vec3(0f);
    var lit_2: f32 = 1f;
    var occ_refl: f32;
    var up_3: vec3<f32> = vec3<f32>(0f, 1f, 0f);
    var local_122: vec3<f32>;
    var local_123: vec3<f32>;
    var local_124: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_125: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_126: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_127: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_128: f32;
    var shadow_scale: f32;
    var fast_car_sh: bool;
    var local_129: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_130: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var skip_inst_glass_lights: bool;
    var local_131: i32;
    var local_132: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_133: f32;
    var hl_sum: vec3<f32> = vec3(0f);
    var i_3: i32 = 0i;
    var origin: vec3<f32>;
    var range: f32;
    var to_p: vec3<f32>;
    var d2_1: f32;
    var bdir: vec3<f32>;
    var c_10: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pattern: f32;
    var dist: f32;
    var att: f32;
    var edge_1: f32;
    var facing: f32;
    var local_134: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var std_pow: f32;
    var i_4: i32 = 0i;
    var lpos: vec3<f32>;
    var radius_1: f32;
    var to_l: vec3<f32>;
    var d2_2: f32;
    var r2_: f32;
    var dist_1: f32;
    var L: vec3<f32>;
    var ndl_l: f32;
    var ratio: f32;
    var win: f32;
    var att_1: f32;
    var lcol: vec3<f32>;
    var spec_s: f32;
    var H_l: vec3<f32>;
    var nh_l: f32;
    var local_135: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo: f32 = 0.338f;
    var u_hi: f32 = 0.662f;
    var mir_mode: u32;
    var u_loc: f32 = 0.5f;
    var v_loc: f32 = 0.5f;
    var muv_3: vec2<f32>;
    var is_red_2: bool;
    var is_amber_2: bool;
    var F_cov: f32;
    var cov_occ: f32;
    var cov_refl: vec3<f32>;
    var cov_spec: vec3<f32>;
    var local_136: vec3<f32>;
    var local_137: vec3<f32>;
    var lens_diff: vec3<f32>;
    var cockpit_interior_glass_1: bool;
    var F_glass: f32;
    var local_138: f32;
    var cockpit_refl_damp: f32;
    var glass_refl: vec3<f32>;
    var local_139: f32;
    var sun_glass_spec: vec3<f32>;
    var glass_spec: vec3<f32>;
    var crack_scatter: vec3<f32>;
    var local_140: f32;
    var glass_premul: f32;
    var local_141: f32;
    var local_142: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_143: vec2<f32>;
    var local_144: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_145: f32;
    var p_fidx: f32;
    var local_146: f32;
    var p_fscl: f32;
    var local_147: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_148: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_149: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var local_150: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_151: vec4<f32>;
    var ps_b: vec4<f32>;
    var s2_gain: f32;
    var s2_alpha: f32;
    var lobe_mid: f32;
    var lobe_broad: f32 = 0f;
    var s3_gain: f32;
    var s3_alpha: f32;
    var flake_tint: vec3<f32>;
    var glint: f32;
    var rad_v: vec3<f32>;
    var rlen: f32;
    var local_152: vec3<f32>;
    var R_axis: vec3<f32>;
    var T_axis: vec3<f32>;
    var d_aniso: f32;
    var rotor_f0_: vec3<f32>;
    var omv_rot: f32;
    var omv_rot2_: f32;
    var rotor_f: vec3<f32>;
    var aniso_spec: vec3<f32>;
    var thermal_glow: vec3<f32> = vec3(0f);
    var rotor_heat: f32 = 0f;
    var disc_r: f32;
    var local_153: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_154: f32;
    var rear_h: f32;
    var local_155: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_156: f32;
    var local_157: f32;
    var local_158: f32;
    var local_159: vec3<f32>;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_160: f32;
    var local_161: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var local_162: vec3<f32>;
    var tyre_env: vec3<f32>;
    var is_add_pass: bool;
    var local_163: f32;
    var haze_alpha: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_164: f32;
    var local_165: f32;
    var encoded_rgb: vec3<f32>;

    let _e207 = draw;
    klass = u32(round(_e207.params.x));
    let _e213 = draw;
    flags = u32(round(_e213.params.y));
    let _e219 = draw;
    draw_tint = _e219.tint;
    if (kCarPassMode == 2i) {
        {
            let _e224 = flags;
            if ((_e224 & kFlagSlot1_) != 0u) {
                let _e230 = v_uv0_1;
                let _e231 = textureSample(slot1_tex, slot1_smp, _e230);
                local_45 = mix(vec3(1f), _e231.xyz, vec3(0.25f));
            } else {
                local_45 = vec3(1f);
            }
            let _e239 = local_45;
            lens_tex = _e239;
            let _e241 = draw_tint;
            let _e245 = draw_tint;
            is_red = ((_e241.x > 0.15f) && (_e245.y < 0.05f));
            let _e251 = draw_tint;
            let _e255 = draw_tint;
            let _e260 = draw_tint;
            is_amber = (((_e251.x > 0.35f) && (_e255.y > 0.1f)) && (_e260.z < 0.05f));
            let _e266 = is_red;
            if _e266 {
                local_47 = vec3<f32>(0.92f, 0.1f, 0.07f);
            } else {
                let _e271 = is_amber;
                if _e271 {
                    local_46 = vec3<f32>(0.95f, 0.54f, 0.09f);
                } else {
                    local_46 = vec3<f32>(0.88f, 0.9f, 0.93f);
                }
                let _e281 = local_46;
                local_47 = _e281;
            }
            let _e283 = local_47;
            trans = _e283;
            let _e285 = trans;
            let _e286 = lens_tex;
            let _e292 = clamp((_e285 * _e286), vec3(0.03f), vec3(1f));
            out_color = vec4<f32>(_e292.x, _e292.y, _e292.z, 1f);
            return;
        }
    } else {
        {
            kIsInstPass = (kCarPassMode == 1i);
            kIsPlayerDrive = (kCarPassMode == 5i);
            kIsGlassAdd = (kCarPassMode == 3i);
            kIsGlassBlend = (kCarPassMode == 4i);
            kAllowOpaqueMats = (((kCarPassMode == 0i) || (kCarPassMode == 1i)) || (kCarPassMode == 5i));
            kAllowPlayerOnly = (((kCarPassMode == 0i) || (kCarPassMode == 4i)) || (kCarPassMode == 5i));
            kAllowFullSpecial = (kCarPassMode == 0i);
            let _e331 = frame;
            stripe_rgb = _e331.stripe.xyz;
            let _e335 = draw;
            submat = u32((max(_e335.params.z, 0f) + 0.5f));
            let _e344 = kIsInstPass;
            let _e345 = kIsPlayerDrive;
            let _e347 = flags;
            if (_e344 || (!(_e345) && ((_e347 & kFlagInstanced) != 0u))) {
                {
                    let _e353 = v_instance_1;
                    let _e355 = global.car_instances[_e353];
                    stripe_rgb = _e355.stripe.xyz;
                    let _e358 = kIsGlassAdd;
                    if !(_e358) {
                        {
                            let _e360 = flags;
                            ch = ((_e360 >> 14u) & 31u);
                            let _e366 = ch;
                            let _e369 = ch;
                            if ((_e366 > 0u) && (_e369 < 30u)) {
                                {
                                    let _e373 = ch;
                                    let _e374 = v_instance_1;
                                    let _e378 = global.car_instances[_e374].lamp_rgb[_e373];
                                    lrgb = _e378.xyz;
                                    let _e381 = lrgb;
                                    let _e383 = lrgb;
                                    let _e385 = lrgb;
                                    if (max(_e381.x, max(_e383.y, _e385.z)) > 0.0001f) {
                                        {
                                            let _e391 = draw_tint;
                                            let _e393 = lrgb;
                                            draw_tint.x = _e393.x;
                                            draw_tint.y = _e393.y;
                                            draw_tint.z = _e393.z;
                                            let _e400 = flags;
                                            flags = (_e400 | kFlagLampEmissive);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e402 = kIsGlassAdd;
            let _e403 = flags;
            if (_e402 || ((_e403 & kFlagNoSlot0_) != 0u)) {
                local_48 = vec4<f32>(1f, 1f, 1f, 0f);
            } else {
                let _e413 = v_uv0_1;
                let _e414 = textureSample(slot0_tex, slot0_smp, _e413);
                local_48 = _e414;
            }
            let _e416 = local_48;
            t0_ = _e416;
            let _e421 = kIsGlassAdd;
            let _e423 = flags;
            if (!(_e421) && ((_e423 & kFlagSlot1_) != 0u)) {
                {
                    let _e428 = kAllowOpaqueMats;
                    let _e429 = klass;
                    if (_e428 && (_e429 == kCarbon)) {
                        let _e432 = v_uv1_1;
                        local_49 = (_e432 * 1.5f);
                    } else {
                        let _e435 = v_uv0_1;
                        local_49 = _e435;
                    }
                    let _e437 = local_49;
                    uv1_s = _e437;
                    let _e439 = uv1_s;
                    let _e440 = textureSample(slot1_tex, slot1_smp, _e439);
                    t1_ = _e440;
                }
            }
            let _e441 = frame;
            let _e444 = v_position_1;
            to_eye_car = (_e441.eye.xyz - _e444);
            let _e447 = to_eye_car;
            eye_dist = length(_e447);
            let _e450 = to_eye_car;
            let _e451 = eye_dist;
            view = vec3<f32>((_e450 / vec3(max(_e451, 0.0001f))));
            let _e458 = v_normal_1;
            let _e463 = safe_unit(_e458, vec3<f32>(0f, 1f, 0f));
            n_geom = _e463;
            let _e465 = n_geom;
            let _e466 = view;
            if (dot(_e465, _e466) < 0f) {
                local_50 = -1f;
            } else {
                local_50 = 1f;
            }
            let _e474 = local_50;
            flip_n = _e474;
            let _e476 = n_geom;
            let _e477 = flip_n;
            n_smooth = (_e476 * _e477);
            let _e480 = n_smooth;
            n_6 = _e480;
            let _e492 = flags;
            let _e496 = kIsInstPass;
            need_tb_nm = (((_e492 & kFlagNormalMap) != 0u) && !((kMobileFast && _e496)));
            let _e501 = kAllowOpaqueMats;
            let _e502 = kIsInstPass;
            let _e506 = need_tb_nm;
            let _e507 = klass;
            let _e511 = kIsInstPass;
            let _e513 = flags;
            let _e521 = klass;
            let _e524 = klass;
            let _e526 = submat;
            let _e529 = submat;
            if ((_e501 && !((kMobileFast && _e502))) && (((_e506 || ((_e507 == kPaint) && ((!(kMobileFast) && kEnableCarDetail) || (!(_e511) && ((_e513 & kFlagCarbonTex) != 0u))))) || (_e521 == kCarbon)) || ((_e524 == kRim) && ((_e526 == 3u) || (_e529 == 13u))))) {
                {
                    let _e536 = n_6;
                    if (abs(_e536.y) < 0.95f) {
                        local_51 = vec3<f32>(0f, 1f, 0f);
                    } else {
                        local_51 = vec3<f32>(1f, 0f, 0f);
                    }
                    let _e550 = local_51;
                    up_ref = _e550;
                    let _e552 = up_ref;
                    let _e553 = n_6;
                    let _e559 = safe_unit(cross(_e552, _e553), vec3<f32>(1f, 0f, 0f));
                    T_fb = _e559;
                    let _e561 = n_6;
                    let _e562 = T_fb;
                    B_fb = cross(_e561, _e562);
                    let _e565 = v_tangent_1;
                    let _e566 = v_tangent_1;
                    let _e570 = v_bitangent_1;
                    let _e571 = v_bitangent_1;
                    if ((dot(_e565, _e566) > 0.0001f) && (dot(_e570, _e571) > 0.0001f)) {
                        {
                            let _e576 = v_tangent_1;
                            let _e577 = n_6;
                            let _e578 = v_tangent_1;
                            let _e579 = n_6;
                            let _e583 = T_fb;
                            let _e584 = safe_unit((_e576 - (_e577 * dot(_e578, _e579))), _e583);
                            T_frame = _e584;
                            let _e585 = v_bitangent_1;
                            let _e586 = n_6;
                            let _e587 = v_bitangent_1;
                            let _e588 = n_6;
                            let _e592 = B_fb;
                            let _e593 = safe_unit((_e585 - (_e586 * dot(_e587, _e588))), _e592);
                            B_frame = _e593;
                        }
                    } else {
                        {
                            let _e594 = T_fb;
                            T_frame = _e594;
                            let _e595 = B_fb;
                            B_frame = _e595;
                        }
                    }
                }
            }
            let _e596 = kAllowOpaqueMats;
            let _e599 = need_tb_nm;
            if ((_e596 && !(kEnvProbe)) && _e599) {
                {
                    let _e601 = klass;
                    if (_e601 == kCarbon) {
                        let _e603 = v_uv1_1;
                        local_53 = (_e603 * 1.5f);
                    } else {
                        let _e606 = flags;
                        if ((_e606 & kFlagNormalUv1_) != 0u) {
                            let _e610 = v_uv1_1;
                            local_52 = _e610;
                        } else {
                            let _e611 = v_uv0_1;
                            local_52 = _e611;
                        }
                        let _e613 = local_52;
                        local_53 = _e613;
                    }
                    let _e615 = local_53;
                    nm_uv = _e615;
                    let _e617 = nm_uv;
                    let _e618 = textureSample(normal_map_tex, normal_map_smp, _e617);
                    nm_xy = ((_e618.xy * 2f) - vec2(1f));
                    let _e626 = klass;
                    if (_e626 == kInterior) {
                        local_55 = 0.5f;
                    } else {
                        let _e629 = klass;
                        if (_e629 == kTyre) {
                            local_54 = 1.15f;
                        } else {
                            local_54 = 1f;
                        }
                        let _e634 = local_54;
                        local_55 = _e634;
                    }
                    let _e636 = local_55;
                    nm_strength = _e636;
                    let _e638 = nm_xy;
                    let _e639 = nm_strength;
                    nm_xy = (_e638 * _e639);
                    let _e642 = nm_xy;
                    let _e643 = nm_xy;
                    nz = sqrt(max((1f - dot(_e642, _e643)), 0.04f));
                    let _e650 = T_frame;
                    let _e651 = nm_xy;
                    let _e654 = B_frame;
                    let _e655 = nm_xy;
                    let _e659 = n_6;
                    let _e660 = nz;
                    n_6 = normalize((((_e650 * _e651.x) + (_e654 * _e655.y)) + (_e659 * _e660)));
                }
            }
            let _e664 = view;
            let _e666 = n_6;
            r = reflect(-(_e664), _e666);
            let _e669 = n_6;
            let _e670 = view;
            nv = clamp(dot(_e669, _e670), 0f, 1f);
            let _e676 = flags;
            if ((_e676 & kFlagFlat) != 0u) {
                let _e680 = draw_tint;
                local_56 = _e680.xyz;
            } else {
                let _e682 = t0_;
                local_56 = _e682.xyz;
            }
            let _e685 = local_56;
            base = _e685;
            let _e716 = kAllowOpaqueMats;
            let _e717 = flags;
            if (_e716 && ((_e717 & kFlagGrille) != 0u)) {
                {
                    let _e722 = flags;
                    if ((_e722 & kFlagCutout) != 0u) {
                        {
                            let _e726 = t1_;
                            if (_e726.w < 0.35f) {
                                discard;
                            }
                            let _e730 = t1_;
                            alpha_2 = _e730.w;
                        }
                    }
                    let _e732 = t1_;
                    base = _e732.xyz;
                }
            }
            let _e734 = kAllowOpaqueMats;
            let _e735 = klass;
            if (_e734 && (_e735 == kPaint)) {
                {
                    let _e738 = draw_tint;
                    paint_col = _e738.xyz;
                    let _e741 = kIsInstPass;
                    let _e742 = flags;
                    is_inst_paint = (_e741 || ((_e742 & kFlagInstanced) != 0u));
                    let _e748 = is_inst_paint;
                    let _e750 = v_instance_1;
                    let _e754 = global.car_instances[_e750].lamp_rgb[0];
                    if (_e748 && (_e754.w > 0.5f)) {
                        {
                            let _e760 = v_instance_1;
                            let _e764 = global.car_instances[_e760].lamp_rgb[0];
                            paint_col = _e764.xyz;
                        }
                    }
                    let _e766 = is_inst_paint;
                    if _e766 {
                        let _e767 = v_instance_1;
                        let _e769 = global.car_instances[_e767];
                        local_57 = _e769.stripe.w;
                    } else {
                        local_57 = 0f;
                    }
                    let _e774 = local_57;
                    inst_fin_enc = _e774;
                    let _e776 = kIsInstPass;
                    let _e778 = flags;
                    let _e783 = frame;
                    let _e791 = submat;
                    let _e795 = submat;
                    let _e799 = submat;
                    let _e804 = frame.region_finish[(_e799 - 1u)];
                    use_reg = ((((!(_e776) && (((_e778 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e783.drive.w < 0.5f)))) && (_e791 >= 1u)) && (_e795 <= 3u)) && (_e804.w > 0.5f));
                    let _e810 = use_reg;
                    if _e810 {
                        let _e811 = submat;
                        let _e816 = frame.region_finish[(_e811 - 1u)];
                        local_58 = _e816;
                    } else {
                        let _e817 = frame;
                        local_58 = _e817.paint_finish;
                    }
                    let _e820 = local_58;
                    reg_fin = _e820;
                    let _e822 = use_reg;
                    if _e822 {
                        let _e823 = submat;
                        let _e828 = frame.region_two_tone[(_e823 - 1u)];
                        local_59 = _e828;
                    } else {
                        let _e829 = frame;
                        local_59 = _e829.paint_two_tone;
                    }
                    let _e832 = local_59;
                    reg_tt = _e832;
                    let _e834 = kIsInstPass;
                    if _e834 {
                        let _e835 = inst_fin_enc;
                        if (_e835 > 0.5f) {
                            let _e838 = inst_fin_enc;
                            local_62 = (i32((_e838 + 0.5f)) - 1i);
                        } else {
                            let _e844 = draw;
                            if (_e844.params.w > 0.5f) {
                                let _e849 = draw;
                                local_61 = (i32((_e849.params.w + 0.5f)) - 1i);
                            } else {
                                let _e857 = flags;
                                if ((_e857 & kFlagMetallic) != 0u) {
                                    local_60 = 1i;
                                } else {
                                    local_60 = 0i;
                                }
                                let _e864 = local_60;
                                local_61 = _e864;
                            }
                            let _e866 = local_61;
                            local_62 = _e866;
                        }
                        let _e868 = local_62;
                        local_68 = _e868;
                    } else {
                        let _e869 = use_reg;
                        if _e869 {
                            let _e870 = reg_fin;
                            local_67 = i32((_e870.x + 0.5f));
                        } else {
                            let _e875 = draw;
                            if (_e875.params.w > 0.5f) {
                                let _e880 = draw;
                                local_66 = (i32((_e880.params.w + 0.5f)) - 1i);
                            } else {
                                let _e888 = flags;
                                let _e893 = frame;
                                if (((_e888 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e893.drive.w < 0.5f))) {
                                    let _e900 = frame;
                                    local_65 = i32((_e900.paint_finish.x + 0.5f));
                                } else {
                                    let _e906 = inst_fin_enc;
                                    if (_e906 > 0.5f) {
                                        let _e909 = inst_fin_enc;
                                        local_64 = (i32((_e909 + 0.5f)) - 1i);
                                    } else {
                                        let _e915 = flags;
                                        if ((_e915 & kFlagMetallic) != 0u) {
                                            local_63 = 1i;
                                        } else {
                                            local_63 = 0i;
                                        }
                                        let _e922 = local_63;
                                        local_64 = _e922;
                                    }
                                    let _e924 = local_64;
                                    local_65 = _e924;
                                }
                                let _e926 = local_65;
                                local_66 = _e926;
                            }
                            let _e928 = local_66;
                            local_67 = _e928;
                        }
                        let _e930 = local_67;
                        local_68 = _e930;
                    }
                    let _e932 = local_68;
                    finish = _e932;
                    let _e934 = draw_tint;
                    xml_paint_scale = clamp(_e934.w, 0.15f, 1.85f);
                    let _e940 = finish;
                    if (_e940 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e949 = finish;
                        if (_e949 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e953 = is_inst_paint;
                                let _e955 = use_reg;
                                use_matte_ubo = (!(_e953) && !(_e955));
                                let _e959 = use_matte_ubo;
                                if _e959 {
                                    let _e960 = frame;
                                    local_69 = clamp(_e960.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_69 = 1.32f;
                                }
                                let _e968 = local_69;
                                m_fidx = _e968;
                                let _e970 = use_matte_ubo;
                                if _e970 {
                                    let _e971 = frame;
                                    local_70 = clamp(_e971.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_70 = 0.3f;
                                }
                                let _e979 = local_70;
                                m_fscl = _e979;
                                let _e981 = use_matte_ubo;
                                if _e981 {
                                    let _e982 = frame;
                                    local_71 = clamp(_e982.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_71 = 0.25f;
                                }
                                let _e990 = local_71;
                                m_cube = _e990;
                                let _e992 = m_fidx;
                                let _e995 = m_fidx;
                                m_f0_ = ((_e992 - 1f) / (_e995 + 1f));
                                let _e1000 = use_matte_ubo;
                                if _e1000 {
                                    let _e1001 = frame;
                                    local_72 = clamp(_e1001.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_72 = 12f;
                                }
                                let _e1009 = local_72;
                                m_p2_ = _e1009;
                                metal = 0.04f;
                                let _e1013 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e1013) * 0.032f)), 0.14f, 0.42f);
                                let _e1021 = m_f0_;
                                let _e1022 = m_f0_;
                                let _e1024 = m_fscl;
                                let _e1028 = m_cube;
                                reflectivity = clamp(((((_e1021 * _e1022) * max(_e1024, 0.18f)) * max(_e1028, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1037 = kIsInstPass;
                            let _e1039 = finish;
                            if (!(_e1037) && (_e1039 == 3i)) {
                                {
                                    let _e1044 = nv;
                                    let _e1045 = nv;
                                    sin2_t = (max((1f - (_e1044 * _e1045)), 0f) / 2.4025f);
                                    let _e1056 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1056), 0f));
                                    let _e1062 = reg_fin;
                                    tt_scale = max(_e1062.y, 0.15f);
                                    let _e1067 = reg_fin;
                                    tt_bias = _e1067.z;
                                    let _e1070 = reg_tt;
                                    tt_pow = max(_e1070.w, 1f);
                                    let _e1076 = cos_t;
                                    let _e1078 = tt_pow;
                                    let _e1086 = tt_scale;
                                    let _e1091 = tt_bias;
                                    fres = clamp(((pow((1f - _e1076), clamp((_e1078 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1086 * 2.2f))) + _e1091), 0f, 1f);
                                    let _e1097 = paint_col;
                                    let _e1098 = reg_tt;
                                    let _e1100 = fres;
                                    paint_col = mix(_e1097, _e1098.xyz, vec3(_e1100));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1109 = finish;
                                if (_e1109 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1115 = kIsInstPass;
                                    let _e1117 = finish;
                                    if (!(_e1115) && (_e1117 == 5i)) {
                                        {
                                            let _e1121 = n_6;
                                            an_c = abs(_e1121);
                                            let _e1124 = an_c;
                                            let _e1126 = an_c;
                                            let _e1129 = an_c;
                                            let _e1131 = an_c;
                                            if ((_e1124.y >= _e1126.x) && (_e1129.y >= _e1131.z)) {
                                                let _e1135 = v_local_pos_1;
                                                local_74 = _e1135.xz;
                                            } else {
                                                let _e1137 = an_c;
                                                let _e1139 = an_c;
                                                if (_e1137.x >= _e1139.z) {
                                                    let _e1142 = v_local_pos_1;
                                                    local_73 = _e1142.zy;
                                                } else {
                                                    let _e1144 = v_local_pos_1;
                                                    local_73 = _e1144.xy;
                                                }
                                                let _e1147 = local_73;
                                                local_74 = _e1147;
                                            }
                                            let _e1149 = local_74;
                                            cuv = _e1149;
                                            let _e1151 = flags;
                                            if ((_e1151 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1155 = cuv;
                                                    cf_uv = (_e1155 * 12f);
                                                    let _e1159 = cf_uv;
                                                    let _e1160 = textureSample(slot1_tex, slot1_smp, _e1159);
                                                    cf_diff = _e1160.xyz;
                                                    let _e1163 = cf_uv;
                                                    let _e1164 = textureSample(normal_map_tex, normal_map_smp, _e1163);
                                                    cf_nm = (((_e1164.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1175 = cf_nm;
                                                    let _e1176 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1175, _e1176)), 0.04f));
                                                    let _e1183 = T_frame;
                                                    let _e1184 = cf_nm;
                                                    let _e1187 = B_frame;
                                                    let _e1188 = cf_nm;
                                                    let _e1192 = n_6;
                                                    let _e1193 = cf_nz;
                                                    n_6 = normalize((((_e1183 * _e1184.x) + (_e1187 * _e1188.y)) + (_e1192 * _e1193)));
                                                    let _e1197 = view;
                                                    let _e1199 = n_6;
                                                    r = reflect(-(_e1197), _e1199);
                                                    let _e1201 = n_6;
                                                    let _e1202 = view;
                                                    nv = clamp(dot(_e1201, _e1202), 0f, 1f);
                                                    let _e1207 = cf_diff;
                                                    let _e1210 = paint_col;
                                                    let _e1211 = cf_diff;
                                                    paint_col = mix((_e1207 * 0.65f), ((_e1210 * _e1211) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1218 = v_local_pos_1;
                                                    let _e1222 = v_local_pos_1;
                                                    wuv = ((_e1218.xz * 55f) + (_e1222.yy * 55f));
                                                    let _e1228 = wuv;
                                                    let _e1231 = wuv;
                                                    weave = (sin(_e1228.x) * cos(_e1231.y));
                                                    let _e1236 = paint_col;
                                                    let _e1239 = paint_col;
                                                    let _e1244 = weave;
                                                    paint_col = mix((_e1236 * 0.22f), (_e1239 * 0.52f), vec3((0.5f + (0.5f * _e1244))));
                                                }
                                            }
                                            is_clearcoat = true;
                                            coat_uses_smooth_normal = true;
                                            paint_metallic = 0.2f;
                                            paint_scale = 0.9f;
                                            gloss = 0.92f;
                                            reflectivity = 0.047f;
                                        }
                                    } else {
                                        let _e1255 = kAllowFullSpecial;
                                        let _e1256 = finish;
                                        if (_e1255 && (_e1256 == 6i)) {
                                            {
                                                let _e1260 = v_local_pos_1;
                                                let _e1264 = v_local_pos_1;
                                                let _e1268 = fbm((_e1264.xz * 6f));
                                                ring = sin((((_e1260.z * 16f) + (_e1268 * 4f)) * 3.14159f));
                                                let _e1276 = paint_col;
                                                let _e1279 = paint_col;
                                                let _e1284 = ring;
                                                paint_col = mix((_e1276 * 0.45f), (_e1279 * 1.05f), vec3((0.5f + (0.5f * _e1284))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1294 = kAllowFullSpecial;
                                            let _e1295 = finish;
                                            if (_e1294 && (_e1295 == 7i)) {
                                                {
                                                    let _e1299 = v_local_pos_1;
                                                    let _e1303 = v_local_pos_1;
                                                    let _e1309 = fbm(((_e1299.xz * 3.2f) + vec2((_e1303.y * 2.4f))));
                                                    c1_ = _e1309;
                                                    let _e1311 = v_local_pos_1;
                                                    let _e1315 = v_local_pos_1;
                                                    let _e1324 = fbm((((_e1311.xz * 5.8f) - vec2((_e1315.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1324;
                                                    let _e1326 = paint_col;
                                                    dark_c = (_e1326 * 0.3f);
                                                    let _e1330 = paint_col;
                                                    let _e1331 = reg_tt;
                                                    mid_c = mix(_e1330, _e1331.xyz, vec3(0.6f));
                                                    let _e1337 = c1_;
                                                    if (_e1337 < 0.42f) {
                                                        let _e1340 = dark_c;
                                                        local_76 = _e1340;
                                                    } else {
                                                        let _e1341 = c2_;
                                                        if (_e1341 > 0.56f) {
                                                            let _e1344 = mid_c;
                                                            local_75 = _e1344;
                                                        } else {
                                                            let _e1345 = paint_col;
                                                            local_75 = _e1345;
                                                        }
                                                        let _e1347 = local_75;
                                                        local_76 = _e1347;
                                                    }
                                                    let _e1349 = local_76;
                                                    paint_col = _e1349;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1356 = flags;
                                                    if ((_e1356 & kFlagMetallic) != 0u) {
                                                        {
                                                            paint_metallic = 1f;
                                                            paint_scale = 0.5f;
                                                            flake_boost = 0.72f;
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
                    let _e1363 = use_reg;
                    let _e1365 = finish;
                    let _e1368 = finish;
                    let _e1372 = finish;
                    if (!(_e1363) && (((_e1365 == 0i) || (_e1368 == 1i)) || (_e1372 == 2i))) {
                        {
                            let _e1377 = kIsInstPass;
                            let _e1379 = flags;
                            if (!(_e1377) && ((_e1379 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1384 = frame;
                                    m_scale = _e1384.paint_shader_d.y;
                                    let _e1388 = m_scale;
                                    if (_e1388 > 0.001f) {
                                        {
                                            let _e1391 = frame;
                                            m_pow = clamp(_e1391.paint_shader_c.w, 0.25f, 16f);
                                            let _e1398 = frame;
                                            m_bias = _e1398.paint_shader_d.x;
                                            let _e1403 = nv;
                                            let _e1405 = m_pow;
                                            let _e1407 = m_scale;
                                            let _e1409 = m_bias;
                                            m_t = clamp(((pow((1f - _e1403), _e1405) * _e1407) + _e1409), 0f, 1f);
                                            let _e1415 = paint_col;
                                            let _e1416 = frame;
                                            let _e1419 = m_t;
                                            let _e1421 = t0_;
                                            paint_col = mix(_e1415, _e1416.paint_shader_c.xyz, vec3((_e1419 * (1f - _e1421.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1427 = finish;
                                if (_e1427 == 1i) {
                                    {
                                        let _e1430 = paint_col;
                                        inst_flop = (_e1430 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1438 = nv;
                                        m_t_1 = clamp((pow((1f - _e1438), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1448 = paint_col;
                                        let _e1449 = inst_flop;
                                        let _e1450 = m_t_1;
                                        let _e1452 = t0_;
                                        paint_col = mix(_e1448, _e1449, vec3((_e1450 * (1f - _e1452.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1458 = flags;
                    if ((_e1458 & kFlagStripe) != 0u) {
                        let _e1462 = t0_;
                        let _e1464 = stripe_rgb;
                        local_77 = (_e1462.xyz * _e1464);
                    } else {
                        let _e1466 = t0_;
                        local_77 = _e1466.xyz;
                    }
                    let _e1469 = local_77;
                    texel = _e1469;
                    let _e1471 = paint_col;
                    let _e1472 = texel;
                    let _e1473 = t0_;
                    base = mix(_e1471, _e1472, vec3(_e1473.w));
                    let _e1477 = use_reg;
                    let _e1479 = draw;
                    let _e1485 = finish;
                    let _e1488 = finish;
                    let _e1492 = finish;
                    let _e1497 = xml_paint_scale;
                    if (((!(_e1477) && (_e1479.params.w <= 0.5f)) && (((_e1485 == 0i) || (_e1488 == 1i)) || (_e1492 == 2i))) && (abs((_e1497 - 1f)) > 0.01f)) {
                        {
                            let _e1504 = xml_paint_scale;
                            paint_scale = _e1504;
                        }
                    }
                    let _e1505 = paint_metallic;
                    let _e1507 = t0_;
                    paint_metallic = (_e1505 * (1f - _e1507.w));
                    let _e1511 = paint_scale;
                    let _e1513 = t0_;
                    paint_scale = mix(_e1511, 1f, _e1513.w);
                    let _e1516 = flags;
                    if ((_e1516 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1520 = t0_;
                            base = _e1520.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1524 = kIsInstPass;
                    if !(_e1524) {
                        {
                            let _e1526 = flags;
                            let _e1530 = frame;
                            if (((_e1526 & kFlagLivery) != 0u) && (_e1530.options.z > 1.5f)) {
                                {
                                    let _e1536 = v_uv0_1;
                                    let _e1537 = textureSample(livery_tex, livery_smp, _e1536);
                                    liv = _e1537;
                                    let _e1539 = liv;
                                    let _e1542 = t0_;
                                    mask_a = (_e1539.w * (1f - _e1542.w));
                                    let _e1547 = base;
                                    let _e1548 = liv;
                                    let _e1550 = mask_a;
                                    base = mix(_e1547, _e1548.xyz, vec3(_e1550));
                                    let _e1553 = paint_metallic;
                                    let _e1555 = mask_a;
                                    paint_metallic = (_e1553 * (1f - (_e1555 * 0.85f)));
                                    let _e1560 = paint_scale;
                                    let _e1562 = mask_a;
                                    paint_scale = mix(_e1560, 1f, _e1562);
                                    let _e1564 = metal;
                                    let _e1566 = mask_a;
                                    metal = mix(_e1564, 0.04f, (_e1566 * 0.85f));
                                    let _e1570 = gloss;
                                    let _e1572 = mask_a;
                                    gloss = mix(_e1570, 0.9f, (_e1572 * 0.75f));
                                }
                            } else {
                                let _e1576 = flags;
                                let _e1580 = frame;
                                if (((_e1576 & kFlagLivery) != 0u) && (_e1580.options.z > 0.5f)) {
                                    {
                                        let _e1586 = base;
                                        let _e1592 = v_uv0_1;
                                        let _e1593 = textureSample(livery_tex, livery_smp, _e1592);
                                        let _e1597 = t0_;
                                        base = mix(_e1586, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1593.x) * (1f - _e1597.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1603 = kAllowOpaqueMats;
                let _e1604 = klass;
                if (_e1603 && (_e1604 == kCaliper)) {
                    {
                        let _e1607 = draw_tint;
                        let _e1609 = t0_;
                        let _e1611 = t0_;
                        base = mix(_e1607.xyz, _e1609.xyz, vec3(_e1611.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1616 = kIsGlassAdd;
                    let _e1617 = kIsGlassBlend;
                    let _e1622 = klass;
                    if (((_e1616 || _e1617) || (kCarPassMode == 0i)) && (_e1622 == kGlass)) {
                        {
                            let _e1625 = kIsGlassAdd;
                            if _e1625 {
                                {
                                    let _e1626 = draw_tint;
                                    base = _e1626.xyz;
                                    gloss = 0.98f;
                                    alpha_2 = 1f;
                                }
                            } else {
                                let _e1630 = submat;
                                if (_e1630 == 6u) {
                                    {
                                        base = vec3<f32>(0.24f, 0.08f, 0.02f);
                                        reflectivity = 0.02f;
                                        gloss = 0.35f;
                                        alpha_2 = 0.24f;
                                    }
                                } else {
                                    let _e1640 = flags;
                                    if ((_e1640 & kFlagCover) != 0u) {
                                        {
                                            let _e1644 = draw_tint;
                                            let _e1648 = draw_tint;
                                            is_red_1 = ((_e1644.x > 0.15f) && (_e1648.y < 0.05f));
                                            let _e1654 = draw_tint;
                                            let _e1658 = draw_tint;
                                            let _e1663 = draw_tint;
                                            is_amber_1 = (((_e1654.x > 0.35f) && (_e1658.y > 0.1f)) && (_e1663.z < 0.05f));
                                            let _e1669 = submat;
                                            if (_e1669 == 7u) {
                                                {
                                                    let _e1672 = flags;
                                                    if ((_e1672 & kFlagSlot1_) != 0u) {
                                                        let _e1678 = t1_;
                                                        local_78 = mix(vec3(1f), _e1678.xyz, vec3(0.25f));
                                                    } else {
                                                        local_78 = vec3(1f);
                                                    }
                                                    let _e1686 = local_78;
                                                    lens_tex_1 = _e1686;
                                                    let _e1688 = is_red_1;
                                                    if _e1688 {
                                                        local_80 = vec3<f32>(0.92f, 0.1f, 0.07f);
                                                    } else {
                                                        let _e1693 = is_amber_1;
                                                        if _e1693 {
                                                            local_79 = vec3<f32>(0.95f, 0.54f, 0.09f);
                                                        } else {
                                                            local_79 = vec3<f32>(0.88f, 0.9f, 0.93f);
                                                        }
                                                        let _e1703 = local_79;
                                                        local_80 = _e1703;
                                                    }
                                                    let _e1705 = local_80;
                                                    trans_1 = _e1705;
                                                    let _e1707 = trans_1;
                                                    let _e1708 = lens_tex_1;
                                                    trans_1 = clamp((_e1707 * _e1708), vec3(0.03f), vec3(1f));
                                                    let _e1715 = trans_1;
                                                    out_color = vec4<f32>(_e1715.x, _e1715.y, _e1715.z, 1f);
                                                    return;
                                                }
                                            }
                                            let _e1721 = draw_tint;
                                            base = _e1721.xyz;
                                            let _e1723 = is_red_1;
                                            if _e1723 {
                                                local_82 = 0.06f;
                                            } else {
                                                let _e1725 = is_amber_1;
                                                if _e1725 {
                                                    local_81 = 0.05f;
                                                } else {
                                                    local_81 = 0.08f;
                                                }
                                                let _e1729 = local_81;
                                                local_82 = _e1729;
                                            }
                                            let _e1731 = local_82;
                                            reflectivity = _e1731;
                                            gloss = 0.98f;
                                            let _e1733 = is_red_1;
                                            if _e1733 {
                                                local_84 = 0.65f;
                                            } else {
                                                let _e1735 = is_amber_1;
                                                if _e1735 {
                                                    local_83 = 0.45f;
                                                } else {
                                                    local_83 = 0.16f;
                                                }
                                                let _e1739 = local_83;
                                                local_84 = _e1739;
                                            }
                                            let _e1741 = local_84;
                                            alpha_2 = _e1741;
                                        }
                                    } else {
                                        {
                                            let _e1742 = submat;
                                            is_windshield = (_e1742 == 20u);
                                            let _e1746 = frame;
                                            let _e1751 = flags;
                                            cockpit_interior_glass = ((_e1746.shadow_bias.y > 0.5f) && ((_e1751 & kFlagInstanced) == 0u));
                                            let _e1757 = flags;
                                            if ((_e1757 & kFlagInstanced) == 0u) {
                                                let _e1761 = frame;
                                                local_85 = clamp(_e1761.paint_finish.w, 0f, 1f);
                                            } else {
                                                local_85 = 0f;
                                            }
                                            let _e1769 = local_85;
                                            raw_wtint = _e1769;
                                            let _e1771 = is_windshield;
                                            if _e1771 {
                                                let _e1772 = raw_wtint;
                                                local_86 = (_e1772 * 0.15f);
                                            } else {
                                                let _e1775 = raw_wtint;
                                                local_86 = _e1775;
                                            }
                                            let _e1777 = local_86;
                                            wtint = _e1777;
                                            let _e1779 = cockpit_interior_glass;
                                            if _e1779 {
                                                {
                                                    let _e1780 = wtint;
                                                    wtint = (_e1780 * 0.25f);
                                                }
                                            }
                                            let _e1791 = wtint;
                                            base = mix(vec3<f32>(0f, 0.01f, 0.0072f), vec3<f32>(0.001f, 0.003f, 0.0025f), vec3(_e1791));
                                            let _e1794 = cockpit_interior_glass;
                                            if _e1794 {
                                                local_87 = 0.018f;
                                            } else {
                                                local_87 = 0.047f;
                                            }
                                            let _e1798 = local_87;
                                            reflectivity = _e1798;
                                            gloss = 0.97f;
                                            let _e1800 = is_windshield;
                                            if _e1800 {
                                                let _e1803 = raw_wtint;
                                                local_88 = mix(0.14f, 0.22f, _e1803);
                                            } else {
                                                let _e1807 = wtint;
                                                local_88 = mix(0.29f, 0.88f, _e1807);
                                            }
                                            let _e1810 = local_88;
                                            alpha_2 = _e1810;
                                            let _e1811 = cockpit_interior_glass;
                                            if _e1811 {
                                                {
                                                    let _e1812 = alpha_2;
                                                    let _e1813 = is_windshield;
                                                    if _e1813 {
                                                        local_89 = 0.35f;
                                                    } else {
                                                        local_89 = 0.45f;
                                                    }
                                                    let _e1817 = local_89;
                                                    alpha_2 = (_e1812 * _e1817);
                                                }
                                            }
                                            let _e1819 = flags;
                                            if ((_e1819 & kFlagLampEmissive) != 0u) {
                                                {
                                                    let _e1823 = draw_tint;
                                                    emissive = _e1823.xyz;
                                                }
                                            }
                                            let _e1825 = flags;
                                            let _e1829 = submat;
                                            if (((_e1825 & kFlagInstanced) == 0u) && (_e1829 != 9u)) {
                                                {
                                                    let _e1835 = submat;
                                                    if (_e1835 == 20u) {
                                                        {
                                                            let _e1838 = frame;
                                                            let _e1843 = frame;
                                                            win_dmg = max(_e1838.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1843.damage_zones.x));
                                                        }
                                                    } else {
                                                        let _e1848 = submat;
                                                        if (_e1848 == 21u) {
                                                            {
                                                                let _e1853 = frame;
                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1853.damage_zones.y);
                                                            }
                                                        } else {
                                                            let _e1857 = submat;
                                                            if (_e1857 == 22u) {
                                                                {
                                                                    let _e1862 = frame;
                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1862.damage_zones.z);
                                                                }
                                                            } else {
                                                                let _e1866 = submat;
                                                                if (_e1866 == 23u) {
                                                                    {
                                                                        let _e1871 = frame;
                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1871.damage_zones.w);
                                                                    }
                                                                } else {
                                                                    let _e1875 = v_uv0_1;
                                                                    if (_e1875.x < 0.5f) {
                                                                        {
                                                                            let _e1879 = frame;
                                                                            let _e1884 = frame;
                                                                            win_dmg = max(_e1879.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1884.damage_zones.x));
                                                                        }
                                                                    } else {
                                                                        let _e1889 = v_local_pos_1;
                                                                        let _e1893 = v_local_pos_1;
                                                                        if ((_e1889.z > 0.55f) && (abs(_e1893.x) < 0.65f)) {
                                                                            {
                                                                                let _e1901 = frame;
                                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1901.damage_zones.y);
                                                                            }
                                                                        } else {
                                                                            let _e1905 = v_local_pos_1;
                                                                            if (_e1905.x < -0.4f) {
                                                                                {
                                                                                    let _e1912 = frame;
                                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1912.damage_zones.z);
                                                                                }
                                                                            } else {
                                                                                let _e1916 = v_local_pos_1;
                                                                                if (_e1916.x > 0.4f) {
                                                                                    {
                                                                                        let _e1922 = frame;
                                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1922.damage_zones.w);
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e1926 = win_dmg;
                                                    if (_e1926 > 0.04f) {
                                                        {
                                                            let _e1929 = v_uv0_1;
                                                            guv = clamp(_e1929, vec2(0.002f), vec2(0.998f));
                                                            let _e1936 = guv;
                                                            let _e1937 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1936);
                                                            gt = _e1937;
                                                            let _e1939 = submat;
                                                            let _e1942 = submat;
                                                            let _e1946 = submat;
                                                            let _e1950 = guv;
                                                            tempered = ((((_e1939 == 21u) || (_e1942 == 22u)) || (_e1946 == 23u)) || (_e1950.x >= 0.5f));
                                                            let _e1956 = tempered;
                                                            let _e1957 = win_dmg;
                                                            let _e1961 = gt;
                                                            if ((_e1956 && (_e1957 > 0.72f)) && (_e1961.w < 0.5f)) {
                                                                {
                                                                    discard;
                                                                }
                                                            }
                                                            let _e1966 = gt;
                                                            let _e1968 = gt;
                                                            let _e1970 = gt;
                                                            crack_rgb = max(_e1966.x, max(_e1968.y, _e1970.z));
                                                            let _e1975 = tempered;
                                                            let _e1976 = win_dmg;
                                                            if (_e1975 && (_e1976 <= 0.72f)) {
                                                                {
                                                                    let _e1980 = guv;
                                                                    let _e1991 = guv;
                                                                    spider_uv = vec2<f32>(clamp((((_e1980.x - 0.5f) * 0.96f) + 0.02f), 0.004f, 0.496f), _e1991.y);
                                                                    let _e1995 = spider_uv;
                                                                    let _e1996 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1995);
                                                                    sp = _e1996.xyz;
                                                                    let _e1999 = crack_rgb;
                                                                    let _e2000 = sp;
                                                                    let _e2002 = sp;
                                                                    let _e2004 = sp;
                                                                    crack_rgb = max(_e1999, max(_e2000.x, max(_e2002.y, _e2004.z)));
                                                                }
                                                            }
                                                            let _e2011 = win_dmg;
                                                            dmg_vis = smoothstep(0.04f, 0.85f, _e2011);
                                                            let _e2016 = dmg_vis;
                                                            let _e2019 = crack_rgb;
                                                            let _e2021 = dmg_vis;
                                                            vein = (smoothstep(mix(0.3f, 0.08f, _e2016), 0.6f, _e2019) * _e2021);
                                                            let _e2024 = vein;
                                                            glass_crack_vein = _e2024;
                                                            let _e2025 = base;
                                                            let _e2030 = vein;
                                                            base = mix(_e2025, vec3<f32>(0.46f, 0.54f, 0.52f), vec3((_e2030 * 0.7f)));
                                                            let _e2035 = alpha_2;
                                                            let _e2036 = vein;
                                                            alpha_2 = clamp((_e2035 + (_e2036 * 0.36f)), 0f, 0.88f);
                                                            let _e2043 = gloss;
                                                            let _e2045 = vein;
                                                            gloss = mix(_e2043, 0.3f, _e2045);
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    } else {
                        let _e2047 = kAllowOpaqueMats;
                        let _e2048 = klass;
                        if (_e2047 && (_e2048 == kLamp)) {
                            {
                                let _e2051 = flags;
                                if ((_e2051 & kFlagSlot1_) != 0u) {
                                    let _e2055 = t1_;
                                    local_90 = _e2055.xyz;
                                } else {
                                    let _e2057 = t0_;
                                    local_90 = _e2057.xyz;
                                }
                                let _e2060 = local_90;
                                base = _e2060;
                                reflectivity = 0.3f;
                                gloss = 0.85f;
                                metal = 0.5f;
                                let _e2066 = kIsInstPass;
                                let _e2068 = flags;
                                if (!(_e2066) && ((_e2068 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e2073 = v_local_pos_1;
                                        is_front = (_e2073.z < 0f);
                                        let _e2078 = v_local_pos_1;
                                        is_left = (_e2078.x < 0f);
                                        let _e2083 = is_front;
                                        if _e2083 {
                                            let _e2084 = is_left;
                                            if _e2084 {
                                                let _e2085 = frame;
                                                local_91 = _e2085.damage_corners.x;
                                            } else {
                                                let _e2088 = frame;
                                                local_91 = _e2088.damage_corners.y;
                                            }
                                            let _e2092 = local_91;
                                            local_93 = _e2092;
                                        } else {
                                            let _e2093 = is_left;
                                            if _e2093 {
                                                let _e2094 = frame;
                                                local_92 = _e2094.damage_corners.z;
                                            } else {
                                                let _e2097 = frame;
                                                local_92 = _e2097.damage_corners.w;
                                            }
                                            let _e2101 = local_92;
                                            local_93 = _e2101;
                                        }
                                        let _e2103 = local_93;
                                        corner_dmg = _e2103;
                                        let _e2105 = corner_dmg;
                                        let _e2108 = frame;
                                        if ((_e2105 <= 0.001f) && (_e2108.damage_dirt.w > 0.01f)) {
                                            {
                                                let _e2116 = v_local_pos_1;
                                                let _e2120 = frame;
                                                lf = (smoothstep(0.55f, 1.75f, -(_e2116.z)) * _e2120.damage_zones.x);
                                                let _e2127 = v_local_pos_1;
                                                let _e2130 = frame;
                                                lr = (smoothstep(0.55f, 1.75f, _e2127.z) * _e2130.damage_zones.y);
                                                let _e2137 = v_local_pos_1;
                                                let _e2141 = frame;
                                                ll = (smoothstep(0.35f, 0.88f, -(_e2137.x)) * _e2141.damage_zones.z);
                                                let _e2148 = v_local_pos_1;
                                                let _e2151 = frame;
                                                lri = (smoothstep(0.35f, 0.88f, _e2148.x) * _e2151.damage_zones.w);
                                                let _e2156 = lf;
                                                let _e2157 = lr;
                                                let _e2161 = ll;
                                                let _e2162 = lri;
                                                let _e2170 = frame;
                                                corner_dmg = (clamp(((max(_e2156, _e2157) * 0.72f) + (max(_e2161, _e2162) * 0.35f)), 0f, 1f) * _e2170.damage_dirt.w);
                                            }
                                        }
                                        let _e2174 = corner_dmg;
                                        if (_e2174 >= 0.45f) {
                                            {
                                                let _e2179 = corner_dmg;
                                                shatter = smoothstep(0.45f, 0.78f, _e2179);
                                                lamp_alive = 0f;
                                                let _e2183 = base;
                                                let _e2186 = shatter;
                                                base = (_e2183 * mix(0.55f, 0.25f, _e2186));
                                                let _e2189 = gloss;
                                                let _e2192 = shatter;
                                                gloss = (_e2189 * mix(0.45f, 0.18f, _e2192));
                                            }
                                        } else {
                                            let _e2195 = corner_dmg;
                                            if (_e2195 > 0.22f) {
                                                {
                                                    let _e2202 = corner_dmg;
                                                    lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e2202));
                                                }
                                            }
                                        }
                                    }
                                }
                                let _e2205 = flags;
                                if ((_e2205 & kFlagLampEmissive) != 0u) {
                                    {
                                        let _e2209 = base;
                                        let _e2211 = base;
                                        let _e2213 = base;
                                        peak = max(_e2209.x, max(_e2211.y, _e2213.z));
                                        let _e2222 = peak;
                                        lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e2222));
                                        let _e2228 = nv;
                                        ang = (0.65f + (0.35f * pow(_e2228, 0.85f)));
                                        let _e2234 = draw_tint;
                                        let _e2236 = lens_detail;
                                        let _e2238 = ang;
                                        if kLinearOut {
                                            local_94 = 1.85f;
                                        } else {
                                            local_94 = 0.95f;
                                        }
                                        let _e2243 = local_94;
                                        let _e2245 = lamp_alive;
                                        emissive = ((((_e2234.xyz * _e2236) * _e2238) * _e2243) * _e2245);
                                    }
                                }
                            }
                        } else {
                            let _e2247 = kAllowOpaqueMats;
                            let _e2248 = klass;
                            let _e2250 = kAllowFullSpecial;
                            let _e2251 = klass;
                            if (_e2247 && ((_e2248 == kInterior) || (_e2250 && (_e2251 == kGauge)))) {
                                {
                                    let _e2256 = flags;
                                    let _e2260 = flags;
                                    let _e2265 = t1_;
                                    if ((((_e2256 & kFlagCutout) != 0u) && ((_e2260 & kFlagSlot1_) != 0u)) && (_e2265.w < 0.5f)) {
                                        discard;
                                    }
                                    let _e2270 = flags;
                                    if ((_e2270 & kFlagSlot1_) != 0u) {
                                        let _e2274 = t1_;
                                        local_95 = _e2274.xyz;
                                    } else {
                                        let _e2276 = t0_;
                                        local_95 = _e2276.xyz;
                                    }
                                    let _e2279 = local_95;
                                    base = _e2279;
                                    let _e2280 = frame;
                                    head_amt = clamp(_e2280.cockpit_mfd_ext.w, 0f, 1f);
                                    let _e2287 = frame;
                                    gauge_scale = clamp((_e2287.paint_shader_d.w / 3f), 0f, 3f);
                                    let _e2298 = frame;
                                    let _e2301 = frame;
                                    gauge_night_atten = mix(1f, 0.12f, clamp(max(_e2298.sky_color.w, _e2301.ground_color.w), 0f, 1f));
                                    let _e2310 = kAllowFullSpecial;
                                    let _e2311 = submat;
                                    if (_e2310 && (_e2311 == 15u)) {
                                        {
                                            let _e2319 = base;
                                            base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e2319, vec3(0.25f));
                                            let _e2323 = flags;
                                            if ((_e2323 & kFlagLampEmissive) != 0u) {
                                                let _e2327 = draw_tint;
                                                let _e2329 = draw_tint;
                                                let _e2331 = draw_tint;
                                                local_96 = (max(_e2327.x, max(_e2329.y, _e2331.z)) * 0.35f);
                                            } else {
                                                let _e2337 = head_amt;
                                                let _e2338 = gauge_scale;
                                                local_96 = (_e2337 * _e2338);
                                            }
                                            let _e2341 = local_96;
                                            needle_emit = _e2341;
                                            let _e2347 = needle_emit;
                                            if kLinearOut {
                                                local_97 = 0.85f;
                                            } else {
                                                local_97 = 0.65f;
                                            }
                                            let _e2352 = local_97;
                                            let _e2354 = gauge_night_atten;
                                            emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e2347) * _e2352) * _e2354);
                                            gloss = 0.35f;
                                        }
                                    } else {
                                        let _e2357 = kAllowFullSpecial;
                                        let _e2358 = submat;
                                        if (_e2357 && (_e2358 == 16u)) {
                                            {
                                                let _e2362 = draw;
                                                let _e2367 = draw;
                                                if ((_e2362.uv1_.y > 0.01f) && (_e2367.uv1_.w > 0.01f)) {
                                                    let _e2373 = v_local_pos_1;
                                                    let _e2375 = draw;
                                                    let _e2379 = draw;
                                                    local_98 = clamp(((_e2373.xy - _e2375.uv1_.xz) * _e2379.uv1_.yw), vec2(0f), vec2(1f));
                                                } else {
                                                    let _e2388 = v_uv0_1;
                                                    local_98 = clamp(_e2388, vec2(0f), vec2(1f));
                                                }
                                                let _e2395 = local_98;
                                                muv_2 = _e2395;
                                                let _e2397 = muv_2;
                                                let _e2398 = eval_cockpit_mfd(_e2397);
                                                mfd_lit = _e2398;
                                                let _e2404 = mfd_lit;
                                                base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2404 * 0.15f));
                                                if kLinearOut {
                                                    local_99 = 0.72f;
                                                } else {
                                                    local_99 = 0.65f;
                                                }
                                                let _e2411 = local_99;
                                                let _e2412 = gauge_night_atten;
                                                mfd_gain = (_e2411 * _e2412);
                                                let _e2415 = mfd_lit;
                                                let _e2416 = mfd_gain;
                                                emissive = (_e2415 * _e2416);
                                                gloss = 0.88f;
                                                reflectivity = 0.06f;
                                            }
                                        } else {
                                            let _e2420 = kAllowFullSpecial;
                                            let _e2421 = submat;
                                            if (_e2420 && (_e2421 == 17u)) {
                                                {
                                                    let _e2425 = flags;
                                                    if ((_e2425 & kFlagNoSlot0_) == 0u) {
                                                        let _e2429 = t0_;
                                                        local_100 = (_e2429.xyz * 0.35f);
                                                    } else {
                                                        local_100 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                    }
                                                    let _e2438 = local_100;
                                                    dial_bg = _e2438;
                                                    let _e2440 = flags;
                                                    if ((_e2440 & kFlagSlot1_) != 0u) {
                                                        let _e2444 = t1_;
                                                        local_101 = _e2444.xyz;
                                                    } else {
                                                        local_101 = vec3(0f);
                                                    }
                                                    let _e2449 = local_101;
                                                    mark = _e2449;
                                                    let _e2451 = dial_bg;
                                                    let _e2452 = mark;
                                                    base = max(_e2451, (_e2452 * 0.58f));
                                                    let _e2456 = flags;
                                                    if ((_e2456 & kFlagLampEmissive) != 0u) {
                                                        let _e2460 = draw_tint;
                                                        let _e2462 = draw_tint;
                                                        let _e2464 = draw_tint;
                                                        local_102 = (max(_e2460.x, max(_e2462.y, _e2464.z)) * 0.38f);
                                                    } else {
                                                        let _e2470 = head_amt;
                                                        let _e2471 = gauge_scale;
                                                        local_102 = (_e2470 * _e2471);
                                                    }
                                                    let _e2474 = local_102;
                                                    dial_emit = _e2474;
                                                    let _e2476 = mark;
                                                    let _e2477 = dial_emit;
                                                    if kLinearOut {
                                                        local_103 = 1.15f;
                                                    } else {
                                                        local_103 = 0.9f;
                                                    }
                                                    let _e2482 = local_103;
                                                    let _e2484 = gauge_night_atten;
                                                    emissive = (((_e2476 * _e2477) * _e2482) * _e2484);
                                                    gloss = 0.32f;
                                                }
                                            } else {
                                                let _e2487 = kAllowFullSpecial;
                                                let _e2489 = klass;
                                                if (!(_e2487) || (_e2489 == kInterior)) {
                                                    {
                                                        let _e2492 = flags;
                                                        if ((_e2492 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2496 = t1_;
                                                                let _e2498 = draw_tint;
                                                                base = (_e2496.xyz * _e2498.xyz);
                                                            }
                                                        } else {
                                                            {
                                                                let _e2501 = submat;
                                                                if (_e2501 == 5u) {
                                                                    local_104 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                                } else {
                                                                    local_104 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                                }
                                                                let _e2513 = local_104;
                                                                fallback_col = _e2513;
                                                                let _e2515 = fallback_col;
                                                                let _e2516 = draw_tint;
                                                                base = (_e2515 * _e2516.xyz);
                                                            }
                                                        }
                                                        let _e2519 = submat;
                                                        if (_e2519 == 5u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.4f;
                                                                reflectivity = 0.08f;
                                                            }
                                                        } else {
                                                            let _e2525 = submat;
                                                            if (_e2525 == 19u) {
                                                                {
                                                                    gloss = 0.62f;
                                                                    reflectivity = 0.05f;
                                                                }
                                                            } else {
                                                                let _e2530 = submat;
                                                                if (_e2530 == 23u) {
                                                                    {
                                                                        gloss = 0.04f;
                                                                        reflectivity = 0f;
                                                                    }
                                                                } else {
                                                                    {
                                                                        gloss = 0.14f;
                                                                        reflectivity = 0.02f;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    {
                                                        let _e2537 = flags;
                                                        if ((_e2537 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2543 = t1_;
                                                                surround_a = smoothstep(0.15f, 0.55f, _e2543.w);
                                                                let _e2549 = t1_;
                                                                let _e2551 = t1_;
                                                                let _e2559 = t1_;
                                                                let _e2565 = t1_;
                                                                mint_excess = ((smoothstep(0.04f, 0.16f, (_e2549.y - (_e2551.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2559.y)) * smoothstep(0.08f, 0.22f, _e2565.z));
                                                                let _e2570 = surround_a;
                                                                let _e2572 = mint_excess;
                                                                keep_dial = (_e2570 * (1f - (_e2572 * 0.94f)));
                                                                let _e2582 = base;
                                                                let _e2583 = keep_dial;
                                                                base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2582, vec3(_e2583));
                                                                let _e2586 = flags;
                                                                if ((_e2586 & kFlagLampEmissive) != 0u) {
                                                                    {
                                                                        let _e2590 = base;
                                                                        let _e2591 = draw_tint;
                                                                        let _e2594 = keep_dial;
                                                                        let _e2596 = gauge_night_atten;
                                                                        emissive = (((_e2590 * _e2591.xyz) * _e2594) * _e2596);
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            let _e2598 = flags;
                                                            if ((_e2598 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2602 = base;
                                                                    let _e2603 = draw_tint;
                                                                    let _e2606 = gauge_night_atten;
                                                                    emissive = ((_e2602 * _e2603.xyz) * _e2606);
                                                                }
                                                            }
                                                        }
                                                        gloss = 0.28f;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                let _e2609 = kAllowOpaqueMats;
                                let _e2610 = klass;
                                if (_e2609 && (_e2610 == kTyre)) {
                                    {
                                        let _e2613 = flags;
                                        if ((_e2613 & kFlagSlot1_) != 0u) {
                                            let _e2617 = t1_;
                                            local_105 = _e2617.xyz;
                                        } else {
                                            local_105 = vec3(0.035f);
                                        }
                                        let _e2622 = local_105;
                                        base = _e2622;
                                        let _e2625 = kIsInstPass;
                                        let _e2627 = flags;
                                        if (!(_e2625) && ((_e2627 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e2632 = frame;
                                                tyre_dirt_amt = _e2632.damage_dirt.y;
                                            }
                                        } else {
                                            let _e2635 = kIsInstPass;
                                            let _e2636 = flags;
                                            if (_e2635 || ((_e2636 & kFlagInstanced) != 0u)) {
                                                {
                                                    let _e2641 = v_instance_1;
                                                    let _e2643 = global.car_instances[_e2641];
                                                    td_bits = u32(round(max(_e2643.pad.w, 0f)));
                                                    let _e2651 = td_bits;
                                                    tyre_dirt_amt = (f32(((_e2651 >> 8u) & 255u)) * 0.003921569f);
                                                }
                                            }
                                        }
                                        let _e2661 = tyre_dirt_amt;
                                        if (_e2661 > 0.01f) {
                                            {
                                                let _e2664 = kIsPlayerDrive;
                                                let _e2665 = kIsInstPass;
                                                if (_e2664 || _e2665) {
                                                    let _e2669 = v_local_pos_1;
                                                    let _e2673 = v_local_pos_1;
                                                    let _e2680 = v_local_pos_1;
                                                    local_106 = (0.5f + ((0.5f * sin(((_e2669.y * 34f) + (_e2673.z * 29f)))) * cos((_e2680.x * 23f))));
                                                } else {
                                                    let _e2687 = v_local_pos_1;
                                                    let _e2691 = v_local_pos_1;
                                                    let _e2695 = v_local_pos_1;
                                                    let _e2702 = fbm(((_e2687.yz * 18f) + vec2<f32>((_e2691.x * 14f), (-(_e2695.x) * 11f))));
                                                    local_106 = _e2702;
                                                }
                                                let _e2704 = local_106;
                                                mud_n = _e2704;
                                                let _e2706 = tyre_dirt_amt;
                                                let _e2709 = mud_n;
                                                mud = clamp((_e2706 * (0.55f + (0.65f * _e2709))), 0f, 0.88f);
                                                let _e2717 = base;
                                                let _e2722 = mud;
                                                base = mix(_e2717, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2722));
                                            }
                                        }
                                        reflectivity = 0.035f;
                                        gloss = 0.18f;
                                    }
                                } else {
                                    let _e2727 = kAllowOpaqueMats;
                                    let _e2728 = kIsGlassBlend;
                                    let _e2730 = klass;
                                    if ((_e2727 || _e2728) && (_e2730 == kRim)) {
                                        {
                                            let _e2733 = submat;
                                            if (_e2733 == 1u) {
                                                local_111 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                            } else {
                                                let _e2740 = submat;
                                                if (_e2740 == 2u) {
                                                    local_110 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                                } else {
                                                    let _e2747 = submat;
                                                    let _e2750 = submat;
                                                    if ((_e2747 == 3u) || (_e2750 == 13u)) {
                                                        local_109 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                    } else {
                                                        let _e2758 = submat;
                                                        if (_e2758 == 14u) {
                                                            local_108 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                        } else {
                                                            let _e2765 = submat;
                                                            if (_e2765 == 4u) {
                                                                local_107 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                            } else {
                                                                local_107 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                            }
                                                            let _e2777 = local_107;
                                                            local_108 = _e2777;
                                                        }
                                                        let _e2779 = local_108;
                                                        local_109 = _e2779;
                                                    }
                                                    let _e2781 = local_109;
                                                    local_110 = _e2781;
                                                }
                                                let _e2783 = local_110;
                                                local_111 = _e2783;
                                            }
                                            let _e2785 = local_111;
                                            rim_default = _e2785;
                                            let _e2787 = kIsInstPass;
                                            let _e2789 = frame;
                                            let _e2795 = flags;
                                            if ((!(_e2787) && (_e2789.rim_shader.w > 0.5f)) && ((_e2795 & kFlagInstanced) == 0u)) {
                                                let _e2800 = frame;
                                                local_112 = _e2800.rim_tint_dirt.xyz;
                                            } else {
                                                local_112 = vec3(1f);
                                            }
                                            let _e2806 = local_112;
                                            rim_xml_tint = _e2806;
                                            let _e2808 = submat;
                                            let _e2811 = submat;
                                            let _e2815 = submat;
                                            let _e2819 = submat;
                                            let _e2823 = submat;
                                            if (((((_e2808 == 2u) || (_e2811 == 3u)) || (_e2815 == 4u)) || (_e2819 == 13u)) || (_e2823 == 14u)) {
                                                let _e2827 = rim_default;
                                                local_113 = _e2827;
                                            } else {
                                                let _e2828 = rim_default;
                                                let _e2829 = draw_tint;
                                                let _e2832 = rim_xml_tint;
                                                local_113 = ((_e2828 * _e2829.xyz) * _e2832);
                                            }
                                            let _e2835 = local_113;
                                            rim_paint = _e2835;
                                            let _e2837 = draw;
                                            wblur = clamp(_e2837.params.w, 0f, 1f);
                                            let _e2844 = flags;
                                            if ((_e2844 & kFlagBlurRim) != 0u) {
                                                {
                                                    let _e2850 = wblur;
                                                    let _e2852 = draw_tint;
                                                    blur_vis = (smoothstep(0.05f, 0.55f, _e2850) * clamp(_e2852.w, 0f, 1f));
                                                    let _e2859 = blur_vis;
                                                    if (_e2859 <= 0.004f) {
                                                        discard;
                                                    }
                                                    let _e2862 = flags;
                                                    if ((_e2862 & kFlagSlot1_) != 0u) {
                                                        let _e2866 = t1_;
                                                        local_114 = _e2866;
                                                    } else {
                                                        let _e2867 = t0_;
                                                        local_114 = _e2867;
                                                    }
                                                    let _e2869 = local_114;
                                                    btex = _e2869;
                                                    let _e2871 = rim_paint;
                                                    let _e2872 = btex;
                                                    let _e2874 = draw_tint;
                                                    let _e2877 = rim_xml_tint;
                                                    base = mix(_e2871, ((_e2872.xyz * _e2874.xyz) * _e2877), vec3(0.85f));
                                                    let _e2882 = btex;
                                                    let _e2884 = blur_vis;
                                                    alpha_2 = clamp((_e2882.w * _e2884), 0f, 1f);
                                                    let _e2889 = alpha_2;
                                                    if (_e2889 <= 0.01f) {
                                                        discard;
                                                    }
                                                }
                                            } else {
                                                let _e2892 = kAllowOpaqueMats;
                                                let _e2893 = kIsGlassBlend;
                                                if (_e2892 || _e2893) {
                                                    {
                                                        let _e2895 = flags;
                                                        if ((_e2895 & kFlagNoSlot0_) == 0u) {
                                                            {
                                                                let _e2899 = rim_paint;
                                                                let _e2900 = t0_;
                                                                let _e2902 = t0_;
                                                                base = mix(_e2899, _e2900.xyz, vec3(_e2902.w));
                                                            }
                                                        } else {
                                                            {
                                                                let _e2906 = rim_paint;
                                                                base = _e2906;
                                                            }
                                                        }
                                                        let _e2907 = kIsGlassBlend;
                                                        let _e2908 = flags;
                                                        let _e2913 = wblur;
                                                        if ((_e2907 && ((_e2908 & kFlagHasBlurMesh) != 0u)) && (_e2913 > 0.35f)) {
                                                            {
                                                                let _e2920 = wblur;
                                                                alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2920)), 0f, 1f);
                                                                is_fading_spoke = true;
                                                            }
                                                        }
                                                        let _e2927 = kAllowOpaqueMats;
                                                        let _e2930 = kIsInstPass;
                                                        let _e2933 = flags;
                                                        let _e2938 = wblur;
                                                        let _e2942 = flags;
                                                        if (((((_e2927 && !(kMobileFast)) && !(_e2930)) && ((_e2933 & kFlagHasBlurMesh) == 0u)) && (_e2938 > 0.01f)) && ((_e2942 & kFlagNoSlot0_) == 0u)) {
                                                            {
                                                                let _e2947 = v_uv0_1;
                                                                duv_1 = (_e2947 - vec2(0.5f));
                                                                let _e2952 = base;
                                                                acc = _e2952;
                                                                let _e2954 = wblur;
                                                                span = (_e2954 * 0.52f);
                                                                loop {
                                                                    let _e2961 = k_1;
                                                                    if !((_e2961 <= 3i)) {
                                                                        break;
                                                                    }
                                                                    {
                                                                        let _e2968 = k_1;
                                                                        if (_e2968 == 0i) {
                                                                            continue;
                                                                        }
                                                                        let _e2971 = k_1;
                                                                        let _e2973 = span;
                                                                        a_3 = (f32(_e2971) * (_e2973 / 3f));
                                                                        let _e2978 = a_3;
                                                                        ca = cos(_e2978);
                                                                        let _e2981 = a_3;
                                                                        sa = sin(_e2981);
                                                                        let _e2986 = ca;
                                                                        let _e2987 = duv_1;
                                                                        let _e2990 = sa;
                                                                        let _e2991 = duv_1;
                                                                        let _e2995 = sa;
                                                                        let _e2996 = duv_1;
                                                                        let _e2999 = ca;
                                                                        let _e3000 = duv_1;
                                                                        ruv = (vec2(0.5f) + vec2<f32>(((_e2986 * _e2987.x) - (_e2990 * _e2991.y)), ((_e2995 * _e2996.x) + (_e2999 * _e3000.y))));
                                                                        let _e3007 = ruv;
                                                                        let _e3008 = textureSample(slot0_tex, slot0_smp, _e3007);
                                                                        s0_1 = _e3008;
                                                                        let _e3010 = acc;
                                                                        let _e3011 = rim_paint;
                                                                        let _e3012 = s0_1;
                                                                        let _e3014 = s0_1;
                                                                        acc = (_e3010 + mix(_e3011, _e3012.xyz, vec3(_e3014.w)));
                                                                    }
                                                                    continuing {
                                                                        let _e2965 = k_1;
                                                                        k_1 = (_e2965 + 1i);
                                                                    }
                                                                }
                                                                let _e3019 = base;
                                                                let _e3020 = acc;
                                                                let _e3024 = wblur;
                                                                base = mix(_e3019, (_e3020 / vec3(7f)), vec3((_e3024 * 0.92f)));
                                                                let _e3029 = base;
                                                                let _e3030 = base;
                                                                let _e3039 = wblur;
                                                                base = mix(_e3029, (vec3(dot(_e3030, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e3039 * 0.22f)));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            let _e3044 = submat;
                                            if (_e3044 == 1u) {
                                                {
                                                    metal = 0.94f;
                                                    gloss = 0.96f;
                                                    reflectivity = 0.72f;
                                                }
                                            } else {
                                                let _e3050 = submat;
                                                if (_e3050 == 2u) {
                                                    {
                                                        metal = 0.12f;
                                                        gloss = 0.22f;
                                                        reflectivity = 0.03f;
                                                    }
                                                } else {
                                                    let _e3056 = submat;
                                                    let _e3059 = submat;
                                                    if ((_e3056 == 3u) || (_e3059 == 13u)) {
                                                        {
                                                            metal = 0.65f;
                                                            gloss = 0.52f;
                                                            reflectivity = 0.24f;
                                                        }
                                                    } else {
                                                        let _e3066 = submat;
                                                        if (_e3066 == 14u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.24f;
                                                                reflectivity = 0.06f;
                                                            }
                                                        } else {
                                                            let _e3072 = submat;
                                                            if (_e3072 == 4u) {
                                                                {
                                                                    metal = 0.72f;
                                                                    gloss = 0.7f;
                                                                    reflectivity = 0.35f;
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3080 = wblur;
                                                                    gloss = mix(0.8f, 0.9f, _e3080);
                                                                    metal = 0.66f;
                                                                    let _e3083 = kIsInstPass;
                                                                    let _e3085 = frame;
                                                                    let _e3091 = flags;
                                                                    if ((!(_e3083) && (_e3085.rim_shader.w > 0.5f)) && ((_e3091 & kFlagInstanced) == 0u)) {
                                                                        let _e3097 = frame;
                                                                        let _e3101 = frame;
                                                                        local_115 = clamp(((0.42f * _e3097.rim_shader.y) * _e3101.rim_shader.z), 0.08f, 0.9f);
                                                                    } else {
                                                                        local_115 = 0.42f;
                                                                    }
                                                                    let _e3110 = local_115;
                                                                    reflectivity = _e3110;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    } else {
                                        let _e3111 = kAllowOpaqueMats;
                                        let _e3112 = kIsGlassBlend;
                                        let _e3114 = klass;
                                        if ((_e3111 || _e3112) && (_e3114 == kChrome)) {
                                            {
                                                let _e3117 = draw;
                                                wblur_1 = clamp(_e3117.params.w, 0f, 1f);
                                                let _e3124 = flags;
                                                let _e3128 = flags;
                                                if (((_e3124 & kFlagCutout) != 0u) && ((_e3128 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e3133 = t0_;
                                                        if (_e3133.w < 0.35f) {
                                                            discard;
                                                        }
                                                        let _e3137 = t0_;
                                                        alpha_2 = _e3137.w;
                                                    }
                                                }
                                                let _e3139 = flags;
                                                if ((_e3139 & kFlagBlurRim) != 0u) {
                                                    {
                                                        let _e3145 = wblur_1;
                                                        let _e3147 = draw_tint;
                                                        blur_vis_1 = (smoothstep(0.05f, 0.55f, _e3145) * clamp(_e3147.w, 0f, 1f));
                                                        let _e3154 = blur_vis_1;
                                                        if (_e3154 <= 0.004f) {
                                                            discard;
                                                        }
                                                        let _e3157 = flags;
                                                        if ((_e3157 & kFlagSlot1_) != 0u) {
                                                            let _e3161 = t1_;
                                                            local_116 = _e3161;
                                                        } else {
                                                            let _e3162 = t0_;
                                                            local_116 = _e3162;
                                                        }
                                                        let _e3164 = local_116;
                                                        btex_1 = _e3164;
                                                        let _e3170 = btex_1;
                                                        base = mix(vec3<f32>(0.76f, 0.78f, 0.82f), _e3170.xyz, vec3(0.75f));
                                                        let _e3175 = btex_1;
                                                        let _e3177 = blur_vis_1;
                                                        alpha_2 = clamp((_e3175.w * _e3177), 0f, 1f);
                                                        let _e3182 = alpha_2;
                                                        if (_e3182 <= 0.01f) {
                                                            discard;
                                                        }
                                                    }
                                                } else {
                                                    let _e3185 = kAllowOpaqueMats;
                                                    let _e3186 = kIsGlassBlend;
                                                    if (_e3185 || _e3186) {
                                                        {
                                                            let _e3188 = kIsGlassBlend;
                                                            let _e3189 = flags;
                                                            let _e3194 = wblur_1;
                                                            if ((_e3188 && ((_e3189 & kFlagHasBlurMesh) != 0u)) && (_e3194 > 0.35f)) {
                                                                {
                                                                    let _e3201 = wblur_1;
                                                                    alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e3201)), 0f, 1f);
                                                                    is_fading_spoke = true;
                                                                }
                                                            }
                                                            let _e3208 = kAllowOpaqueMats;
                                                            let _e3211 = kIsInstPass;
                                                            let _e3214 = flags;
                                                            let _e3219 = wblur_1;
                                                            let _e3223 = flags;
                                                            if (((((_e3208 && !(kMobileFast)) && !(_e3211)) && ((_e3214 & kFlagHasBlurMesh) == 0u)) && (_e3219 > 0.01f)) && ((_e3223 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3228 = v_uv0_1;
                                                                    duv_2 = (_e3228 - vec2(0.5f));
                                                                    let _e3233 = t0_;
                                                                    acc_1 = _e3233.xyz;
                                                                    let _e3236 = wblur_1;
                                                                    span_1 = (_e3236 * 0.52f);
                                                                    loop {
                                                                        let _e3243 = k_2;
                                                                        if !((_e3243 <= 3i)) {
                                                                            break;
                                                                        }
                                                                        {
                                                                            let _e3250 = k_2;
                                                                            if (_e3250 == 0i) {
                                                                                continue;
                                                                            }
                                                                            let _e3253 = k_2;
                                                                            let _e3255 = span_1;
                                                                            a_4 = (f32(_e3253) * (_e3255 / 3f));
                                                                            let _e3260 = a_4;
                                                                            ca_1 = cos(_e3260);
                                                                            let _e3263 = a_4;
                                                                            sa_1 = sin(_e3263);
                                                                            let _e3268 = ca_1;
                                                                            let _e3269 = duv_2;
                                                                            let _e3272 = sa_1;
                                                                            let _e3273 = duv_2;
                                                                            let _e3277 = sa_1;
                                                                            let _e3278 = duv_2;
                                                                            let _e3281 = ca_1;
                                                                            let _e3282 = duv_2;
                                                                            ruv_1 = (vec2(0.5f) + vec2<f32>(((_e3268 * _e3269.x) - (_e3272 * _e3273.y)), ((_e3277 * _e3278.x) + (_e3281 * _e3282.y))));
                                                                            let _e3289 = acc_1;
                                                                            let _e3290 = ruv_1;
                                                                            let _e3291 = textureSample(slot0_tex, slot0_smp, _e3290);
                                                                            acc_1 = (_e3289 + _e3291.xyz);
                                                                        }
                                                                        continuing {
                                                                            let _e3247 = k_2;
                                                                            k_2 = (_e3247 + 1i);
                                                                        }
                                                                    }
                                                                    let _e3294 = base;
                                                                    let _e3295 = acc_1;
                                                                    let _e3299 = wblur_1;
                                                                    base = mix(_e3294, (_e3295 / vec3(7f)), vec3((_e3299 * 0.88f)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3304 = submat;
                                                if (_e3304 == 24u) {
                                                    {
                                                        let _e3307 = flags;
                                                        if ((_e3307 & kFlagSlot1_) != 0u) {
                                                            let _e3311 = t1_;
                                                            local_117 = (_e3311.xyz * 0.55f);
                                                        } else {
                                                            local_117 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                        }
                                                        let _e3320 = local_117;
                                                        base = _e3320;
                                                        gloss = 0.72f;
                                                        metal = 0.75f;
                                                        reflectivity = 0.3f;
                                                    }
                                                } else {
                                                    {
                                                        gloss = 0.96f;
                                                        metal = 0.92f;
                                                        reflectivity = 0.8f;
                                                    }
                                                }
                                            }
                                        } else {
                                            let _e3327 = kAllowOpaqueMats;
                                            let _e3328 = klass;
                                            if (_e3327 && (_e3328 == kWorld)) {
                                                {
                                                    let _e3331 = draw_tint;
                                                    base = _e3331.xyz;
                                                    reflectivity = 0.02f;
                                                    gloss = 0.05f;
                                                }
                                            } else {
                                                let _e3335 = kAllowOpaqueMats;
                                                let _e3336 = klass;
                                                if (_e3335 && (_e3336 == kCarbon)) {
                                                    {
                                                        let _e3339 = t0_;
                                                        let _e3341 = flags;
                                                        if ((_e3341 & kFlagSlot1_) != 0u) {
                                                            let _e3345 = t1_;
                                                            local_118 = _e3345.xyz;
                                                        } else {
                                                            local_118 = vec3(1f);
                                                        }
                                                        let _e3350 = local_118;
                                                        base = (_e3339.xyz * _e3350);
                                                        is_clearcoat = true;
                                                        coat_uses_smooth_normal = true;
                                                        paint_metallic = 0.12f;
                                                        paint_scale = 0.85f;
                                                        reflectivity = 0.06f;
                                                        gloss = 0.88f;
                                                    }
                                                } else {
                                                    let _e3358 = kAllowOpaqueMats;
                                                    let _e3359 = klass;
                                                    if (_e3358 && (_e3359 == kOpaque)) {
                                                        {
                                                            let _e3362 = flags;
                                                            let _e3366 = flags;
                                                            let _e3371 = flags;
                                                            if ((((_e3362 & kFlagCutout) != 0u) && ((_e3366 & kFlagGrille) == 0u)) && ((_e3371 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3376 = t0_;
                                                                    if (_e3376.w < 0.35f) {
                                                                        discard;
                                                                    }
                                                                    let _e3380 = t0_;
                                                                    alpha_2 = _e3380.w;
                                                                }
                                                            }
                                                            let _e3382 = flags;
                                                            if ((_e3382 & kFlagGrille) != 0u) {
                                                                {
                                                                    gloss = 0.25f;
                                                                    reflectivity = 0.04f;
                                                                }
                                                            } else {
                                                                let _e3388 = flags;
                                                                if ((_e3388 & kFlagFlat) != 0u) {
                                                                    {
                                                                        gloss = 0.15f;
                                                                        reflectivity = 0.03f;
                                                                    }
                                                                } else {
                                                                    let _e3394 = submat;
                                                                    if (_e3394 == 18u) {
                                                                        {
                                                                            let _e3397 = flags;
                                                                            if ((_e3397 & kFlagNoSlot0_) == 0u) {
                                                                                let _e3403 = t0_;
                                                                                local_119 = mix(vec3(0.35f), clamp(_e3403.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                            } else {
                                                                                local_119 = vec3(1f);
                                                                            }
                                                                            let _e3416 = local_119;
                                                                            ao = _e3416;
                                                                            let _e3418 = flags;
                                                                            if ((_e3418 & kFlagSlot1_) != 0u) {
                                                                                let _e3426 = t1_;
                                                                                local_120 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3426.xyz * 0.35f), vec3(0.7f));
                                                                            } else {
                                                                                local_120 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                            }
                                                                            let _e3438 = local_120;
                                                                            uc = _e3438;
                                                                            let _e3440 = uc;
                                                                            let _e3441 = ao;
                                                                            base = (_e3440 * _e3441);
                                                                            gloss = 0.1f;
                                                                            reflectivity = 0.02f;
                                                                        }
                                                                    } else {
                                                                        let _e3445 = flags;
                                                                        if ((_e3445 & kFlagNoSlot0_) != 0u) {
                                                                            {
                                                                                base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                gloss = 0.15f;
                                                                                reflectivity = 0.025f;
                                                                            }
                                                                        } else {
                                                                            let _e3455 = t0_;
                                                                            let _e3459 = n_geom;
                                                                            if ((_e3455.w < 0.1f) && (_e3459.y < -0.45f)) {
                                                                                {
                                                                                    let _e3471 = t0_;
                                                                                    base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3471.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
                                                                                    gloss = 0.1f;
                                                                                    reflectivity = 0.02f;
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
                                }
                            }
                        }
                    }
                }
            }
            let _e3484 = kAllowOpaqueMats;
            let _e3487 = kIsInstPass;
            let _e3491 = klass;
            let _e3493 = klass;
            let _e3496 = klass;
            let _e3499 = klass;
            let _e3502 = klass;
            let _e3504 = flags;
            if (((_e3484 && !(kCarClean)) && !((kMobileFast && _e3487))) && (((((_e3491 == kPaint) || (_e3493 == kOpaque)) || (_e3496 == kCarbon)) || (_e3499 == kRim)) || ((_e3502 == kLamp) && ((_e3504 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3511 = kIsInstPass;
                    let _e3512 = flags;
                    inst_dd = (_e3511 || ((_e3512 & kFlagInstanced) != 0u));
                    let _e3518 = frame;
                    dmg_zones_v = _e3518.damage_zones;
                    let _e3521 = frame;
                    dmg_scratch_v = _e3521.damage_dirt.w;
                    let _e3525 = frame;
                    body_dirt_v = _e3525.damage_dirt.x;
                    let _e3529 = inst_dd;
                    if _e3529 {
                        {
                            let _e3530 = v_instance_1;
                            let _e3532 = global.car_instances[_e3530];
                            zbits = u32(round(max(_e3532.pad.y, 0f)));
                            let _e3540 = zbits;
                            let _e3544 = zbits;
                            let _e3550 = zbits;
                            let _e3556 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e3540 & 63u)), f32(((_e3544 >> 6u) & 63u)), f32(((_e3550 >> 12u) & 63u)), f32(((_e3556 >> 18u) & 63u))) * 0.015873017f);
                            let _e3567 = v_instance_1;
                            let _e3569 = global.car_instances[_e3567];
                            dmg_scratch_v = clamp(_e3569.pad.z, 0f, 1f);
                            let _e3575 = v_instance_1;
                            let _e3577 = global.car_instances[_e3575];
                            dbits = u32(round(max(_e3577.pad.w, 0f)));
                            let _e3585 = dbits;
                            body_dirt_v = (f32((_e3585 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3595 = v_local_pos_1;
                    let _e3599 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3595.z)) * _e3599.x);
                    let _e3605 = v_local_pos_1;
                    let _e3608 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3605.z) * _e3608.y);
                    let _e3614 = v_local_pos_1;
                    let _e3618 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3614.x)) * _e3618.z);
                    let _e3624 = v_local_pos_1;
                    let _e3627 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3624.x) * _e3627.w);
                    let _e3631 = z_front;
                    let _e3632 = z_rear;
                    let _e3634 = x_left;
                    let _e3635 = x_right;
                    local_dmg = clamp(max(max(_e3631, _e3632), max(_e3634, _e3635)), 0f, 1f);
                    let _e3642 = local_dmg;
                    let _e3645 = dmg_scratch_v;
                    if ((_e3642 > 0.02f) && (_e3645 > 0.01f)) {
                        {
                            let _e3649 = local_dmg;
                            let _e3650 = dmg_scratch_v;
                            dmg_amt = clamp((_e3649 * _e3650), 0f, 1f);
                            let _e3656 = kIsPlayerDrive;
                            let _e3658 = inst_dd;
                            if ((kMobileFast || _e3656) || _e3658) {
                                local_121 = 0.55f;
                            } else {
                                let _e3663 = v_local_pos_1;
                                let _e3667 = v_local_pos_1;
                                let _e3672 = v_local_pos_1;
                                let _e3677 = fbm(vec2<f32>(((_e3663.z * 7.5f) + (_e3667.x * 3f)), (_e3672.y * 22f)));
                                local_121 = smoothstep(0.48f, 0.84f, _e3677);
                            }
                            let _e3680 = local_121;
                            streak = _e3680;
                            let _e3689 = flags;
                            if ((_e3689 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3693 = v_uv0_1;
                                    let _e3694 = textureSample(damage_map_tex, damage_map_smp, _e3693);
                                    dm = _e3694;
                                    let _e3696 = dm;
                                    let _e3698 = t0_;
                                    alpha_delta = clamp((_e3696.w - _e3698.w), 0f, 1f);
                                    let _e3707 = dm;
                                    let _e3709 = t0_;
                                    let _e3715 = t0_;
                                    let _e3717 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3707.xyz - _e3709.xyz))) * step(0.95f, min(_e3715.w, _e3717.w)));
                                    let _e3723 = alpha_delta;
                                    let _e3724 = opaque_delta;
                                    tex_dmg = max(_e3723, _e3724);
                                    let _e3727 = tex_dmg;
                                    let _e3730 = dmg_amt;
                                    let _e3735 = dmg_amt;
                                    scratch_mask = clamp(((_e3727 * smoothstep(0.02f, 0.55f, _e3730)) * (0.45f + (0.55f * _e3735))), 0f, 0.92f);
                                    let _e3742 = dm;
                                    dm_safe = min(_e3742.xyz, vec3(0.36f));
                                    let _e3758 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3758)));
                                    let _e3763 = dm_safe;
                                    let _e3764 = bare_metal;
                                    let _e3767 = tex_dmg;
                                    dmg_col = mix(_e3763, _e3764, vec3((smoothstep(0.5f, 0.9f, _e3767) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3773 = v_uv0_1;
                                    let _e3776 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3773 * 4f));
                                    dp_4 = _e3776.xyz;
                                    let _e3779 = streak;
                                    let _e3780 = dmg_amt;
                                    scratch_mask = clamp(((_e3779 * _e3780) * 0.65f), 0f, 0.65f);
                                    let _e3791 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3791, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3798 = base;
                            let _e3799 = dmg_col;
                            let _e3800 = scratch_mask;
                            base = mix(_e3798, _e3799, vec3(_e3800));
                            let _e3803 = gloss;
                            let _e3805 = scratch_mask;
                            gloss = mix(_e3803, 0.14f, (_e3805 * 0.85f));
                            let _e3809 = metal;
                            let _e3813 = scratch_mask;
                            metal = mix(_e3809, 0.45f, smoothstep(0.5f, 0.88f, _e3813));
                            let _e3816 = coat_mask;
                            let _e3818 = scratch_mask;
                            coat_mask = (_e3816 * (1f - (_e3818 * 0.92f)));
                        }
                    }
                    let _e3823 = body_dirt_v;
                    if (_e3823 > 0.01f) {
                        {
                            let _e3829 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3829.y));
                            let _e3834 = v_local_pos_1;
                            let _e3838 = v_local_pos_1;
                            let _e3842 = v_local_pos_1;
                            dirt_uv = ((_e3834.xz * 0.75f) + vec2<f32>((_e3838.y * 0.9f), (_e3842.y * 0.6f)));
                            let _e3849 = dirt_uv;
                            let _e3852 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3849 * 2.5f));
                            dpat = _e3852;
                            let _e3854 = inst_dd;
                            let _e3856 = frame;
                            has_car_dirt = (!(_e3854) && ((u32((max(_e3856.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3874 = has_car_dirt;
                            let _e3875 = flags;
                            let _e3880 = klass;
                            if ((_e3874 && ((_e3875 & kFlagNoSlot0_) == 0u)) && (_e3880 != kRim)) {
                                {
                                    let _e3883 = v_uv0_1;
                                    let _e3884 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3883);
                                    dmsk = _e3884;
                                    let _e3886 = dmsk;
                                    let _e3888 = dmsk;
                                    let _e3890 = dmsk;
                                    m_1 = clamp(max(_e3886.x, max(_e3888.y, _e3890.w)), 0.05f, 1f);
                                    let _e3897 = body_dirt_v;
                                    let _e3900 = low_mask;
                                    let _e3903 = m_1;
                                    dirt = clamp(((_e3897 * mix(0.45f, 1.05f, _e3900)) * _e3903), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3908 = dirt_uv;
                                    let _e3911 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3908 * 1.2f));
                                    dmsk_1 = _e3911;
                                    let _e3913 = dmsk_1;
                                    let _e3915 = dmsk_1;
                                    m_1 = clamp(max(_e3913.x, _e3915.w), 0.15f, 1f);
                                    let _e3921 = body_dirt_v;
                                    let _e3922 = low_mask;
                                    let _e3928 = m_1;
                                    dirt = clamp(((_e3921 * ((_e3922 * 0.85f) + 0.2f)) * _e3928), 0f, 0.88f);
                                }
                            }
                            let _e3937 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3937.xyz * 0.45f), vec3(0.65f));
                            let _e3945 = base;
                            let _e3946 = mud_col;
                            let _e3947 = dirt;
                            base = mix(_e3945, _e3946, vec3(_e3947));
                            let _e3950 = gloss;
                            let _e3952 = dirt;
                            gloss = mix(_e3950, 0.08f, (_e3952 * 0.92f));
                            let _e3956 = metal;
                            let _e3958 = dirt;
                            metal = mix(_e3956, 0f, (_e3958 * 0.95f));
                            let _e3962 = coat_mask;
                            let _e3964 = dirt;
                            coat_mask = (_e3962 * (1f - (_e3964 * 0.95f)));
                        }
                    }
                }
            }
            let _e3971 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3971);
            let _e3974 = klass;
            let _e3976 = klass;
            let _e3979 = klass;
            let _e3981 = submat;
            if (((_e3974 == kInterior) || (_e3976 == kGauge)) || ((_e3979 == kChrome) && (_e3981 == 24u))) {
                let _e3986 = occlusion;
                occlusion = (_e3986 * 0.72f);
            }
            let _e3989 = frame;
            let _e3996 = safe_unit(_e3989.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e3996;
            let _e3998 = view;
            let _e3999 = key;
            let _e4000 = safe_half_vec(_e3998, _e3999);
            h_6 = _e4000;
            let _e4002 = n_6;
            let _e4003 = h_6;
            nh_3 = clamp(dot(_e4002, _e4003), 0f, 1f);
            let _e4009 = n_6;
            let _e4010 = key;
            ndl = clamp(dot(_e4009, _e4010), 0f, 1f);
            let _e4030 = occlusion;
            occ_refl = _e4030;
            let _e4037 = frame;
            if (kDriveMode || (_e4037.drive.w > 0.5f)) {
                {
                    let _e4043 = frame;
                    let _e4046 = frame;
                    if (dot(_e4043.drive.xyz, _e4046.drive.xyz) > 0.000001f) {
                        let _e4052 = frame;
                        local_122 = normalize(_e4052.drive.xyz);
                    } else {
                        local_122 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e4061 = local_122;
                    up_3 = _e4061;
                    let _e4062 = frame;
                    if (_e4062.car_sun_color.w >= 0f) {
                        let _e4067 = frame;
                        local_124 = _e4067.car_sun_color.xyz;
                    } else {
                        let _e4070 = frame;
                        if (_e4070.sun_color.w >= 0f) {
                            let _e4075 = frame;
                            local_123 = (_e4075.sun_color.xyz * 0.48f);
                        } else {
                            local_123 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e4091 = local_123;
                        local_124 = _e4091;
                    }
                    let _e4093 = local_124;
                    sun_col_1 = _e4093;
                    let _e4095 = frame;
                    if (_e4095.sun_color.w >= 0f) {
                        let _e4100 = frame;
                        local_125 = _e4100.car_light_top.xyz;
                    } else {
                        local_125 = kSkyColour;
                    }
                    let _e4104 = local_125;
                    sky_col = _e4104;
                    let _e4106 = frame;
                    if (_e4106.sun_color.w >= 0f) {
                        let _e4111 = frame;
                        local_126 = _e4111.car_light_bot.xyz;
                    } else {
                        local_126 = kGroundColour;
                    }
                    let _e4115 = local_126;
                    gnd_col_1 = _e4115;
                    let _e4117 = gnd_col_1;
                    if (dot(_e4117, vec3(1f)) < 0.02f) {
                        {
                            let _e4123 = frame;
                            if (_e4123.sun_color.w >= 0f) {
                                let _e4128 = frame;
                                local_127 = _e4128.ground_color.xyz;
                            } else {
                                local_127 = kGroundColour;
                            }
                            let _e4132 = local_127;
                            world_gnd = _e4132;
                            let _e4134 = world_gnd;
                            let _e4137 = sky_col;
                            gnd_col_1 = max((_e4134 * 0.45f), (_e4137 * 0.16f));
                        }
                    }
                    let _e4141 = frame;
                    if (_e4141.sun_color.w >= 0f) {
                        let _e4146 = frame;
                        local_128 = clamp(_e4146.sun_color.w, 0f, 1f);
                    } else {
                        let _e4152 = frame;
                        local_128 = clamp(_e4152.shadow.z, 0f, 1f);
                    }
                    let _e4159 = local_128;
                    shadow_scale = _e4159;
                    let _e4161 = kIsInstPass;
                    let _e4162 = kIsGlassBlend;
                    let _e4164 = flags;
                    fast_car_sh = (_e4161 || ((kMobileFast && _e4162) && ((_e4164 & kFlagInstanced) != 0u)));
                    let _e4171 = shadow_scale;
                    let _e4174 = ndl;
                    if ((_e4171 > 0.001f) && (_e4174 > 0f)) {
                        let _e4178 = v_position_1;
                        let _e4179 = n_geom;
                        let _e4180 = fast_car_sh;
                        let _e4181 = drive_shadow(_e4178, _e4179, _e4180);
                        local_129 = _e4181;
                    } else {
                        local_129 = 1f;
                    }
                    let _e4184 = local_129;
                    raw_lit = _e4184;
                    let _e4188 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e4188);
                    let _e4193 = raw_lit;
                    let _e4194 = term_w;
                    let _e4196 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e4193, _e4194), _e4196);
                    let _e4198 = frame;
                    if (_e4198.sun_color.w >= 0f) {
                        let _e4203 = frame;
                        local_130 = max(_e4203.car_light_top.w, 0.01f);
                    } else {
                        local_130 = 1f;
                    }
                    let _e4210 = local_130;
                    ibl_amb = _e4210;
                    let _e4213 = lit_2;
                    let _e4215 = shadow_scale;
                    let _e4217 = shadow_ambient_tint(((1f - _e4213) * _e4215));
                    sh_amb_tint = _e4217;
                    let _e4219 = sun_col_1;
                    let _e4220 = ndl;
                    let _e4222 = lit_2;
                    let _e4226 = occlusion;
                    let _e4229 = gnd_col_1;
                    let _e4230 = sky_col;
                    let _e4233 = n_6;
                    let _e4234 = up_3;
                    let _e4240 = ibl_amb;
                    let _e4242 = occlusion;
                    let _e4244 = sh_amb_tint;
                    diffuse_light = ((((_e4219 * _e4220) * _e4222) * mix(0.6f, 1f, _e4226)) + (((mix(_e4229, _e4230, vec3((0.5f + (0.5f * dot(_e4233, _e4234))))) * _e4240) * _e4242) * _e4244));
                    let _e4247 = kIsGlassBlend;
                    let _e4249 = flags;
                    skip_inst_glass_lights = ((kMobileFast && _e4247) && ((_e4249 & kFlagInstanced) != 0u));
                    if kMobileFast {
                        let _e4255 = kIsInstPass;
                        if _e4255 {
                            local_131 = 2i;
                        } else {
                            local_131 = 4i;
                        }
                        let _e4259 = local_131;
                        local_132 = _e4259;
                    } else {
                        local_132 = 24i;
                    }
                    let _e4262 = local_132;
                    hl_cap = _e4262;
                    let _e4264 = headlights;
                    let _e4270 = hl_cap;
                    hl_count = min(i32((_e4264.count_night.x + 0.5f)), _e4270);
                    let _e4273 = headlights;
                    hl_night = _e4273.count_night.y;
                    let _e4278 = skip_inst_glass_lights;
                    let _e4281 = hl_count;
                    let _e4285 = hl_night;
                    if kMobileFast {
                        local_133 = 0.02f;
                    } else {
                        local_133 = 0.004f;
                    }
                    let _e4289 = local_133;
                    let _e4293 = kIsInstPass;
                    let _e4296 = eye_dist;
                    if ((((!(kCarDayOnly) && !(_e4278)) && (_e4281 > 0i)) && (_e4285 > _e4289)) && ((!(kMobileFast) || !(_e4293)) || (_e4296 < 36f))) {
                        {
                            loop {
                                let _e4306 = i_3;
                                let _e4307 = hl_count;
                                if !((_e4306 < _e4307)) {
                                    break;
                                }
                                {
                                    let _e4313 = i_3;
                                    let _e4316 = headlights.beams[_e4313];
                                    origin = _e4316.origin_range.xyz;
                                    let _e4320 = i_3;
                                    let _e4323 = headlights.beams[_e4320];
                                    range = _e4323.origin_range.w;
                                    let _e4327 = v_position_1;
                                    let _e4328 = origin;
                                    to_p = (_e4327 - _e4328);
                                    let _e4331 = to_p;
                                    let _e4332 = to_p;
                                    d2_1 = dot(_e4331, _e4332);
                                    let _e4335 = d2_1;
                                    let _e4336 = range;
                                    let _e4337 = range;
                                    let _e4340 = d2_1;
                                    if ((_e4335 >= (_e4336 * _e4337)) || (_e4340 < 1.2f)) {
                                        continue;
                                    }
                                    let _e4344 = i_3;
                                    let _e4347 = headlights.beams[_e4344];
                                    bdir = _e4347.dir_power.xyz;
                                    let _e4351 = to_p;
                                    let _e4352 = bdir;
                                    if (dot(_e4351, _e4352) <= 0.35f) {
                                        continue;
                                    }
                                    let _e4356 = i_3;
                                    let _e4359 = headlights.beams[_e4356];
                                    let _e4361 = v_position_1;
                                    c_10 = (_e4359.proj * vec4<f32>(_e4361.x, _e4361.y, _e4361.z, 1f));
                                    let _e4369 = c_10;
                                    if (_e4369.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e4373 = c_10;
                                    let _e4375 = c_10;
                                    buv = (((_e4373.xy / vec2(_e4375.w)) * 0.5f) + vec2(0.5f));
                                    let _e4385 = buv;
                                    let _e4389 = buv;
                                    let _e4394 = buv;
                                    let _e4399 = buv;
                                    if ((((_e4385.x <= 0f) || (_e4389.x >= 1f)) || (_e4394.y <= 0f)) || (_e4399.y >= 1f)) {
                                        continue;
                                    }
                                    let _e4404 = buv;
                                    let _e4405 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4404);
                                    ck = _e4405;
                                    let _e4407 = ck;
                                    let _e4409 = ck;
                                    let _e4412 = ck;
                                    let _e4415 = ck;
                                    pattern = (max(max(_e4407.x, _e4409.y), _e4412.z) * max(_e4415.w, 0.25f));
                                    let _e4421 = d2_1;
                                    dist = sqrt(_e4421);
                                    let _e4425 = dist;
                                    let _e4426 = range;
                                    att = pow(clamp(f32((1f - (_e4425 / _e4426))), 0f, 1f), 1.45f);
                                    let _e4438 = buv;
                                    let _e4445 = buv;
                                    let _e4453 = buv;
                                    let _e4461 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4438.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4445.x)))) * smoothstep(0f, 0.08f, f32(_e4453.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4461.y))));
                                    let _e4468 = n_6;
                                    let _e4469 = to_p;
                                    let _e4471 = dist;
                                    facing = max(dot(_e4468, vec3<f32>((-(_e4469) / vec3(_e4471)))), 0f);
                                    let _e4479 = hl_sum;
                                    let _e4480 = i_3;
                                    let _e4483 = headlights.beams[_e4480];
                                    let _e4486 = pattern;
                                    let _e4488 = att;
                                    let _e4490 = edge_1;
                                    let _e4492 = facing;
                                    let _e4494 = i_3;
                                    let _e4497 = headlights.beams[_e4494];
                                    hl_sum = (_e4479 + (((((_e4483.color.xyz * _e4486) * _e4488) * _e4490) * _e4492) * _e4497.dir_power.w));
                                }
                                continuing {
                                    let _e4310 = i_3;
                                    i_3 = (_e4310 + 1i);
                                }
                            }
                            let _e4502 = diffuse_light;
                            let _e4503 = hl_sum;
                            let _e4504 = hl_night;
                            diffuse_light = (_e4502 + ((_e4503 * _e4504) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_134 = 2i;
                    } else {
                        local_134 = 6i;
                    }
                    let _e4512 = local_134;
                    dyn_cap = _e4512;
                    let _e4514 = frame;
                    let _e4521 = dyn_cap;
                    dyn_count = clamp(i32((_e4514.dyn_light_meta.x + 0.5f)), 0i, _e4521);
                    let _e4525 = skip_inst_glass_lights;
                    let _e4528 = dyn_count;
                    if ((!(kCarDayOnly) && !(_e4525)) && (_e4528 > 0i)) {
                        {
                            let _e4537 = gloss;
                            std_pow = mix(12f, 220f, _e4537);
                            loop {
                                let _e4542 = i_4;
                                let _e4543 = dyn_count;
                                if !((_e4542 < _e4543)) {
                                    break;
                                }
                                {
                                    let _e4549 = i_4;
                                    let _e4552 = frame.dyn_light_pos[_e4549];
                                    lpos = _e4552.xyz;
                                    let _e4555 = i_4;
                                    let _e4558 = frame.dyn_light_pos[_e4555];
                                    radius_1 = max(_e4558.w, 0.5f);
                                    let _e4563 = lpos;
                                    let _e4564 = v_position_1;
                                    to_l = (_e4563 - _e4564);
                                    let _e4567 = to_l;
                                    let _e4568 = to_l;
                                    d2_2 = dot(_e4567, _e4568);
                                    let _e4571 = radius_1;
                                    let _e4572 = radius_1;
                                    r2_ = (_e4571 * _e4572);
                                    let _e4575 = d2_2;
                                    let _e4576 = r2_;
                                    let _e4578 = d2_2;
                                    if ((_e4575 >= _e4576) || (_e4578 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4582 = d2_2;
                                    dist_1 = sqrt(_e4582);
                                    let _e4585 = to_l;
                                    let _e4586 = dist_1;
                                    L = vec3<f32>((_e4585 / vec3(_e4586)));
                                    let _e4591 = n_6;
                                    let _e4592 = L;
                                    ndl_l = max(dot(_e4591, _e4592), 0f);
                                    let _e4597 = ndl_l;
                                    if (_e4597 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4600 = d2_2;
                                    let _e4601 = r2_;
                                    ratio = f32((_e4600 / _e4601));
                                    let _e4606 = ratio;
                                    let _e4607 = ratio;
                                    win = clamp((1f - (_e4606 * _e4607)), 0f, 1f);
                                    let _e4614 = win;
                                    let _e4615 = win;
                                    let _e4619 = d2_2;
                                    att_1 = ((_e4614 * _e4615) / f32((1f + (0.28f * _e4619))));
                                    let _e4625 = i_4;
                                    let _e4628 = frame.dyn_light_col[_e4625];
                                    let _e4630 = att_1;
                                    lcol = (_e4628.xyz * _e4630);
                                    let _e4633 = i_4;
                                    let _e4636 = frame.dyn_light_col[_e4633];
                                    spec_s = max(_e4636.w, 0f);
                                    let _e4641 = dyn_diff;
                                    let _e4642 = lcol;
                                    let _e4643 = ndl_l;
                                    dyn_diff = (_e4641 + (_e4642 * _e4643));
                                    if !(kMobileFast) {
                                        {
                                            let _e4647 = L;
                                            let _e4648 = view;
                                            let _e4649 = safe_half_vec(_e4647, _e4648);
                                            H_l = _e4649;
                                            let _e4651 = n_6;
                                            let _e4652 = H_l;
                                            nh_l = clamp(dot(_e4651, _e4652), 0f, 1f);
                                            let _e4658 = dyn_spec_coat;
                                            let _e4659 = lcol;
                                            let _e4660 = nh_l;
                                            let _e4662 = ggx_d(_e4660, 0.09f);
                                            let _e4666 = ndl_l;
                                            let _e4668 = spec_s;
                                            dyn_spec_coat = (_e4658 + (((_e4659 * (_e4662 * 0.045f)) * _e4666) * _e4668));
                                            let _e4671 = dyn_spec_std;
                                            let _e4672 = lcol;
                                            let _e4673 = nh_l;
                                            let _e4674 = std_pow;
                                            let _e4675 = safe_spec_pow(_e4673, _e4674);
                                            let _e4678 = std_pow;
                                            let _e4684 = ndl_l;
                                            let _e4686 = gloss;
                                            let _e4688 = spec_s;
                                            dyn_spec_std = (_e4671 + (((((_e4672 * f32(_e4675)) * ((_e4678 + 8f) * 0.035f)) * _e4684) * _e4686) * _e4688));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4546 = i_4;
                                    i_4 = (_e4546 + 1i);
                                }
                            }
                            let _e4691 = diffuse_light;
                            let _e4692 = dyn_diff;
                            diffuse_light = (_e4691 + _e4692);
                        }
                    }
                    let _e4694 = sun_col_1;
                    direct_col = _e4694;
                    let _e4695 = klass;
                    let _e4697 = submat;
                    if ((_e4695 == kChrome) && (_e4697 != 24u)) {
                        local_135 = 0.5f;
                    } else {
                        local_135 = 0.3f;
                    }
                    let _e4704 = local_135;
                    damp = _e4704;
                    let _e4706 = occlusion;
                    let _e4707 = damp;
                    let _e4709 = lit_2;
                    occ_refl = (_e4706 * mix(_e4707, 1f, _e4709));
                }
            } else {
                {
                    let _e4712 = frame;
                    fill = normalize(_e4712.fill_light.xyz);
                    let _e4717 = n_6;
                    let _e4719 = env(_e4717, 6f);
                    let _e4720 = frame;
                    let _e4724 = occlusion;
                    let _e4726 = frame;
                    let _e4729 = ndl;
                    let _e4733 = occlusion;
                    let _e4736 = frame;
                    let _e4739 = n_6;
                    let _e4740 = fill;
                    let _e4745 = occlusion;
                    let _e4748 = frame;
                    diffuse_light = (((_e4719 * _e4720.tint_light.xyz) * _e4724) + ((((_e4726.key_light.w * _e4729) * mix(0.5f, 1f, _e4733)) + ((_e4736.fill_light.w * max(dot(_e4739, _e4740), 0f)) * _e4745)) * _e4748.tint_light.xyz));
                    let _e4753 = frame;
                    let _e4756 = frame;
                    direct_col = (_e4753.key_light.w * _e4756.tint_light.xyz);
                }
            }
            let _e4763 = flags;
            if ((kCarPassMode == 0i) && ((_e4763 & kFlagMirror) != 0u)) {
                {
                    let _e4768 = frame;
                    let _e4773 = draw;
                    let _e4779 = draw;
                    if (((_e4768.shadow_far_bias.w > 0.5f) && (_e4773.uv1_.y > 0f)) && (_e4779.uv1_.w > 0f)) {
                        {
                            let _e4789 = submat;
                            if (_e4789 == 10u) {
                                {
                                    u_lo = 0.004f;
                                    u_hi = 0.329f;
                                }
                            } else {
                                let _e4794 = submat;
                                if (_e4794 == 12u) {
                                    {
                                        u_lo = 0.671f;
                                        u_hi = 0.996f;
                                    }
                                }
                            }
                            let _e4799 = draw;
                            mir_mode = u32((max(_e4799.params.w, 0f) + 0.5f));
                            let _e4812 = mir_mode;
                            if ((_e4812 & 1u) != 0u) {
                                {
                                    let _e4817 = v_uv0_1;
                                    let _e4819 = draw;
                                    let _e4823 = draw;
                                    u_loc = clamp(((_e4817.x - _e4819.uv1_.x) * _e4823.uv1_.y), 0f, 1f);
                                    let _e4830 = mir_mode;
                                    if ((_e4830 & 2u) != 0u) {
                                        let _e4836 = u_loc;
                                        u_loc = (1f - _e4836);
                                    }
                                    let _e4838 = v_uv0_1;
                                    let _e4840 = draw;
                                    let _e4844 = draw;
                                    v_loc = clamp(((_e4838.y - _e4840.uv1_.z) * _e4844.uv1_.w), 0f, 1f);
                                    let _e4851 = mir_mode;
                                    if ((_e4851 & 4u) != 0u) {
                                        let _e4857 = v_loc;
                                        v_loc = (1f - _e4857);
                                    }
                                }
                            } else {
                                {
                                    let _e4859 = v_position_1;
                                    let _e4861 = draw;
                                    let _e4865 = draw;
                                    u_loc = clamp(((_e4859.x - _e4861.uv1_.x) * _e4865.uv1_.y), 0f, 1f);
                                    let _e4873 = v_position_1;
                                    let _e4875 = draw;
                                    let _e4879 = draw;
                                    v_loc = clamp((1f - ((_e4873.y - _e4875.uv1_.z) * _e4879.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4887 = u_lo;
                            let _e4888 = u_hi;
                            let _e4890 = u_loc;
                            let _e4893 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4887, _e4888, (1f - _e4890)), clamp(_e4893, 0.01f, 0.99f));
                            let _e4899 = muv_3;
                            let _e4900 = textureSample(mirror_map_tex, mirror_map_smp, _e4899);
                            colour_2 = (_e4900.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4904 = r;
                            let _e4906 = env(_e4904, 0.25f);
                            colour_2 = (_e4906 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4910 = kIsGlassAdd;
                let _e4911 = kIsGlassBlend;
                let _e4915 = klass;
                if (_e4910 || ((_e4911 || (kCarPassMode == 0i)) && (_e4915 == kGlass))) {
                    {
                        let _e4919 = kIsGlassAdd;
                        let _e4920 = flags;
                        let _e4924 = submat;
                        if (_e4919 || (((_e4920 & kFlagCover) != 0u) && (_e4924 == 8u))) {
                            {
                                let _e4929 = draw;
                                let _e4934 = draw;
                                is_red_2 = ((_e4929.tint.x > 0.15f) && (_e4934.tint.y < 0.05f));
                                let _e4941 = draw;
                                let _e4946 = draw;
                                let _e4952 = draw;
                                is_amber_2 = (((_e4941.tint.x > 0.35f) && (_e4946.tint.y > 0.1f)) && (_e4952.tint.z < 0.05f));
                                let _e4962 = nv;
                                F_cov = mix(0.1f, 0.4f, pow((1f - _e4962), 5f));
                                let _e4968 = occlusion;
                                let _e4971 = lit_2;
                                cov_occ = (_e4968 * mix(0.85f, 1f, _e4971));
                                let _e4975 = r;
                                let _e4977 = env(_e4975, 0f);
                                let _e4978 = frame;
                                let _e4982 = cov_occ;
                                cov_refl = ((_e4977 * _e4978.reflect_tint.xyz) * _e4982);
                                let _e4985 = direct_col;
                                let _e4986 = nh_3;
                                let _e4988 = safe_spec_pow(_e4986, 128f);
                                let _e4993 = ndl;
                                let _e4995 = lit_2;
                                let _e4997 = dyn_spec_coat;
                                cov_spec = (((((_e4985 * f32(_e4988)) * 1.4f) * _e4993) * _e4995) + (_e4997 * 0.65f));
                                let _e5002 = is_red_2;
                                if _e5002 {
                                    let _e5007 = diffuse_light;
                                    local_137 = (vec3<f32>(0.065f, 0.002f, 0.002f) * _e5007);
                                } else {
                                    let _e5009 = is_amber_2;
                                    if _e5009 {
                                        let _e5014 = diffuse_light;
                                        local_136 = (vec3<f32>(0.14f, 0.055f, 0.004f) * _e5014);
                                    } else {
                                        local_136 = vec3(0f);
                                    }
                                    let _e5019 = local_136;
                                    local_137 = _e5019;
                                }
                                let _e5021 = local_137;
                                lens_diff = _e5021;
                                let _e5023 = lens_diff;
                                let _e5024 = F_cov;
                                let _e5025 = cov_refl;
                                let _e5028 = cov_spec;
                                colour_2 = ((_e5023 + (_e5024 * _e5025)) + _e5028);
                                alpha_2 = 1f;
                            }
                        } else {
                            let _e5031 = submat;
                            if (_e5031 == 6u) {
                                {
                                    let _e5034 = base;
                                    let _e5035 = diffuse_light;
                                    colour_2 = (_e5034 * (_e5035 + vec3(0.02f)));
                                }
                            } else {
                                {
                                    let _e5040 = frame;
                                    let _e5045 = flags;
                                    cockpit_interior_glass_1 = ((_e5040.shadow_bias.y > 0.5f) && ((_e5045 & kFlagInstanced) == 0u));
                                    let _e5054 = nv;
                                    F_glass = clamp((0.047f + (0.7f * pow((1f - _e5054), 4.35f))), 0.047f, 0.92f);
                                    let _e5064 = cockpit_interior_glass_1;
                                    if _e5064 {
                                        local_138 = 0.18f;
                                    } else {
                                        local_138 = 1f;
                                    }
                                    let _e5068 = local_138;
                                    cockpit_refl_damp = _e5068;
                                    let _e5070 = r;
                                    let _e5072 = env(_e5070, 0f);
                                    let _e5073 = frame;
                                    let _e5077 = occ_refl;
                                    let _e5080 = glass_crack_vein;
                                    let _e5085 = cockpit_refl_damp;
                                    glass_refl = ((((_e5072 * _e5073.reflect_tint.xyz) * _e5077) * (1f - (_e5080 * 0.55f))) * _e5085);
                                    let _e5088 = direct_col;
                                    let _e5089 = nh_3;
                                    let _e5091 = safe_spec_pow(_e5089, 180f);
                                    let _e5096 = ndl;
                                    let _e5098 = lit_2;
                                    let _e5101 = glass_crack_vein;
                                    let _e5106 = cockpit_interior_glass_1;
                                    if _e5106 {
                                        local_139 = 0.35f;
                                    } else {
                                        local_139 = 1f;
                                    }
                                    let _e5110 = local_139;
                                    sun_glass_spec = ((((((_e5088 * f32(_e5091)) * 1.45f) * _e5096) * _e5098) * (1f - (_e5101 * 0.6f))) * _e5110);
                                    let _e5113 = sun_glass_spec;
                                    let _e5114 = dyn_spec_coat;
                                    let _e5116 = glass_crack_vein;
                                    glass_spec = (_e5113 + (_e5114 * (1f - (_e5116 * 0.5f))));
                                    let _e5127 = diffuse_light;
                                    let _e5128 = direct_col;
                                    let _e5133 = glass_crack_vein;
                                    crack_scatter = (((vec3<f32>(0.48f, 0.56f, 0.54f) * (_e5127 + (_e5128 * 0.25f))) * _e5133) * 0.42f);
                                    if kLinearOut {
                                        let _e5138 = alpha_2;
                                        local_140 = _e5138;
                                    } else {
                                        let _e5139 = alpha_2;
                                        local_140 = pow(clamp(_e5139, 0f, 1f), 2.2f);
                                    }
                                    let _e5146 = local_140;
                                    glass_premul = _e5146;
                                    let _e5148 = base;
                                    let _e5149 = diffuse_light;
                                    let _e5151 = glass_premul;
                                    let _e5153 = F_glass;
                                    let _e5154 = glass_refl;
                                    let _e5157 = glass_spec;
                                    let _e5159 = crack_scatter;
                                    let _e5161 = emissive;
                                    colour_2 = ((((((_e5148 * _e5149) * _e5151) + (_e5153 * _e5154)) + _e5157) + _e5159) + _e5161);
                                    let _e5163 = alpha_2;
                                    let _e5164 = F_glass;
                                    let _e5165 = cockpit_interior_glass_1;
                                    if _e5165 {
                                        local_141 = 0.18f;
                                    } else {
                                        local_141 = 0.65f;
                                    }
                                    let _e5169 = local_141;
                                    alpha_2 = clamp((_e5163 + (_e5164 * _e5169)), 0f, 0.96f);
                                }
                            }
                        }
                    }
                } else {
                    let _e5175 = kAllowOpaqueMats;
                    let _e5176 = is_clearcoat;
                    if (_e5175 && _e5176) {
                        {
                            let _e5178 = coat_uses_smooth_normal;
                            if _e5178 {
                                let _e5179 = n_smooth;
                                local_142 = _e5179;
                            } else {
                                let _e5180 = n_6;
                                local_142 = _e5180;
                            }
                            let _e5182 = local_142;
                            n_coat = _e5182;
                            let _e5186 = kIsInstPass;
                            let _e5189 = coat_uses_smooth_normal;
                            let _e5192 = frame;
                            let _e5198 = eye_dist;
                            let _e5202 = coat_mask;
                            if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e5186)) && !(_e5189)) && (_e5192.phase_b_params.x > 0.5f)) && (_e5198 < 4f)) && (_e5202 > 0.05f)) {
                                {
                                    let _e5209 = eye_dist;
                                    let _e5212 = coat_mask;
                                    peel_fade = ((1f - smoothstep(1.8f, 4f, _e5209)) * _e5212);
                                    let _e5215 = n_6;
                                    an_p = abs(_e5215);
                                    let _e5218 = an_p;
                                    let _e5220 = an_p;
                                    let _e5223 = an_p;
                                    let _e5225 = an_p;
                                    if ((_e5218.y >= _e5220.x) && (_e5223.y >= _e5225.z)) {
                                        let _e5229 = v_local_pos_1;
                                        local_144 = _e5229.xz;
                                    } else {
                                        let _e5231 = an_p;
                                        let _e5233 = an_p;
                                        if (_e5231.x >= _e5233.z) {
                                            let _e5236 = v_local_pos_1;
                                            local_143 = _e5236.zy;
                                        } else {
                                            let _e5238 = v_local_pos_1;
                                            local_143 = _e5238.xy;
                                        }
                                        let _e5241 = local_143;
                                        local_144 = _e5241;
                                    }
                                    let _e5243 = local_144;
                                    puv = _e5243;
                                    let _e5245 = puv;
                                    gp_1 = (_e5245 * 115f);
                                    let _e5249 = gp_1;
                                    let _e5250 = vnoise(_e5249);
                                    p0_ = _e5250;
                                    let _e5252 = gp_1;
                                    let _e5257 = vnoise((_e5252 + vec2<f32>(0.35f, 0f)));
                                    let _e5258 = p0_;
                                    let _e5260 = gp_1;
                                    let _e5265 = vnoise((_e5260 + vec2<f32>(0f, 0.35f)));
                                    let _e5266 = p0_;
                                    g_peel = vec2<f32>((_e5257 - _e5258), (_e5265 - _e5266));
                                    let _e5270 = n_6;
                                    let _e5271 = T_frame;
                                    let _e5272 = g_peel;
                                    let _e5275 = B_frame;
                                    let _e5276 = g_peel;
                                    let _e5281 = peel_fade;
                                    n_coat = normalize((_e5270 + (((_e5271 * _e5272.x) + (_e5275 * _e5276.y)) * (0.045f * _e5281))));
                                }
                            }
                            let _e5286 = view;
                            let _e5288 = n_coat;
                            r_coat = reflect(-(_e5286), _e5288);
                            let _e5291 = n_coat;
                            let _e5292 = view;
                            nv_c = clamp(dot(_e5291, _e5292), 0f, 1f);
                            let _e5298 = n_coat;
                            let _e5299 = key;
                            nl_c = clamp(dot(_e5298, _e5299), 0f, 1f);
                            let _e5305 = n_coat;
                            let _e5306 = h_6;
                            nh_c = clamp(dot(_e5305, _e5306), 0f, 1f);
                            let _e5312 = kIsInstPass;
                            let _e5313 = flags;
                            is_inst = (_e5312 || ((_e5313 & kFlagInstanced) != 0u));
                            let _e5319 = is_inst;
                            if _e5319 {
                                local_145 = 1.55f;
                            } else {
                                let _e5321 = frame;
                                local_145 = clamp(_e5321.paint_shader_a.x, 1f, 5f);
                            }
                            let _e5328 = local_145;
                            p_fidx = _e5328;
                            let _e5330 = is_inst;
                            if _e5330 {
                                local_146 = 0.9f;
                            } else {
                                let _e5332 = frame;
                                local_146 = clamp(_e5332.paint_shader_a.y, 0f, 1.5f);
                            }
                            let _e5339 = local_146;
                            p_fscl = _e5339;
                            let _e5341 = is_inst;
                            if _e5341 {
                                local_147 = 1f;
                            } else {
                                let _e5343 = frame;
                                local_147 = clamp(_e5343.paint_shader_a.z, 0.05f, 2f);
                            }
                            let _e5350 = local_147;
                            p_cube = _e5350;
                            let _e5352 = p_fidx;
                            let _e5355 = p_fidx;
                            f0_ratio = ((_e5352 - 1f) / (_e5355 + 1f));
                            let _e5360 = f0_ratio;
                            let _e5361 = f0_ratio;
                            F0_coat = clamp((_e5360 * _e5361), 0.02f, 0.35f);
                            let _e5368 = nv_c;
                            omv_c = (1f - _e5368);
                            let _e5371 = omv_c;
                            let _e5372 = omv_c;
                            omv_c2_ = (_e5371 * _e5372);
                            let _e5376 = nl_c;
                            oml_c = (1f - _e5376);
                            let _e5379 = oml_c;
                            let _e5380 = oml_c;
                            oml_c2_ = (_e5379 * _e5380);
                            let _e5383 = F0_coat;
                            let _e5385 = F0_coat;
                            let _e5387 = p_fscl;
                            let _e5389 = omv_c2_;
                            let _e5390 = omv_c2_;
                            let _e5392 = omv_c;
                            let _e5396 = F0_coat;
                            let _e5399 = coat_mask;
                            F_coat_v = (clamp((_e5383 + (((1f - _e5385) * _e5387) * ((_e5389 * _e5390) * _e5392))), _e5396, 0.9f) * _e5399);
                            let _e5402 = F0_coat;
                            let _e5404 = F0_coat;
                            let _e5406 = p_fscl;
                            let _e5408 = oml_c2_;
                            let _e5409 = oml_c2_;
                            let _e5411 = oml_c;
                            let _e5415 = F0_coat;
                            let _e5418 = coat_mask;
                            F_coat_l = (clamp((_e5402 + (((1f - _e5404) * _e5406) * ((_e5408 * _e5409) * _e5411))), _e5415, 0.9f) * _e5418);
                            let _e5421 = frame;
                            if (kDriveMode || (_e5421.drive.w > 0.5f)) {
                                local_148 = 0.58f;
                            } else {
                                local_148 = 0.72f;
                            }
                            let _e5430 = local_148;
                            let _e5431 = p_cube;
                            coat_env_scale = (_e5430 * _e5431);
                            let _e5434 = r_coat;
                            let _e5436 = env(_e5434, 0.65f);
                            let _e5437 = frame;
                            let _e5441 = occ_refl;
                            let _e5443 = coat_env_scale;
                            coat_refl = (((_e5436 * _e5437.reflect_tint.xyz) * _e5441) * _e5443);
                            let _e5446 = nh_c;
                            let _e5448 = ggx_d(_e5446, 0.065f);
                            coat_ggx = (f32(_e5448) * 0.022f);
                            let _e5453 = is_inst;
                            let _e5455 = frame;
                            if (!(_e5453) && (_e5455.paint_shader_a.w > 0.001f)) {
                                let _e5461 = nh_c;
                                let _e5462 = frame;
                                let _e5468 = safe_spec_pow(_e5461, clamp(_e5462.paint_shader_d.z, 8f, 256f));
                                let _e5470 = frame;
                                local_149 = ((f32(_e5468) * _e5470.paint_shader_a.w) * 0.35f);
                            } else {
                                local_149 = 0f;
                            }
                            let _e5478 = local_149;
                            xml_spec1_ = _e5478;
                            let _e5480 = direct_col;
                            let _e5481 = coat_ggx;
                            let _e5482 = xml_spec1_;
                            let _e5485 = nl_c;
                            let _e5487 = lit_2;
                            let _e5489 = dyn_spec_coat;
                            let _e5491 = coat_mask;
                            coat_spec = (((((_e5480 * (_e5481 + _e5482)) * _e5485) * _e5487) + _e5489) * _e5491);
                            let _e5495 = F_coat_v;
                            let _e5498 = F_coat_l;
                            base_atten_direct = ((1f - _e5495) * (1f - _e5498));
                            let _e5503 = F_coat_v;
                            base_atten_ibl = (1f - _e5503);
                            let _e5506 = base;
                            let _e5507 = paint_scale;
                            let _e5509 = diffuse_light;
                            let _e5511 = base_atten_ibl;
                            basecoat = (((_e5506 * _e5507) * _e5509) * _e5511);
                            let _e5514 = paint_metallic;
                            if (_e5514 > 0.01f) {
                                {
                                    let _e5517 = coat_uses_smooth_normal;
                                    if (kMobileFast && !(_e5517)) {
                                        let _e5520 = coat_refl;
                                        let _e5521 = p_cube;
                                        let _e5522 = coat_env_scale;
                                        local_150 = (_e5520 * (_e5521 / max(_e5522, 0.05f)));
                                    } else {
                                        let _e5527 = r;
                                        let _e5529 = env(_e5527, 3.4f);
                                        let _e5530 = frame;
                                        let _e5534 = occ_refl;
                                        let _e5536 = p_cube;
                                        local_150 = (((_e5529 * _e5530.reflect_tint.xyz) * _e5534) * _e5536);
                                    }
                                    let _e5539 = local_150;
                                    met_cube = _e5539;
                                    let _e5541 = is_inst;
                                    if _e5541 {
                                        local_151 = vec4<f32>(3f, 12f, 2f, 4f);
                                    } else {
                                        let _e5547 = frame;
                                        local_151 = _e5547.paint_shader_b;
                                    }
                                    let _e5550 = local_151;
                                    ps_b = _e5550;
                                    let _e5552 = ps_b;
                                    s2_gain = clamp((_e5552.x / 7f), 0.25f, 2.2f);
                                    let _e5561 = ps_b;
                                    s2_alpha = clamp((sqrt((2f / max((_e5561.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                    let _e5575 = nh_3;
                                    let _e5576 = s2_alpha;
                                    let _e5577 = ggx_d(_e5575, _e5576);
                                    let _e5581 = s2_gain;
                                    lobe_mid = ((f32(_e5577) * 0.15f) * _e5581);
                                    let _e5586 = is_inst;
                                    if !((kMobileFast && _e5586)) {
                                        {
                                            let _e5589 = ps_b;
                                            s3_gain = clamp((_e5589.z / 6f), 0.25f, 2.2f);
                                            let _e5598 = ps_b;
                                            s3_alpha = clamp((sqrt((2f / max((_e5598.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                            let _e5612 = nh_3;
                                            let _e5613 = s3_alpha;
                                            let _e5614 = ggx_d(_e5612, _e5613);
                                            let _e5618 = s3_gain;
                                            lobe_broad = ((f32(_e5614) * 0.24f) * _e5618);
                                        }
                                    }
                                    let _e5620 = base;
                                    flake_tint = mix(_e5620, vec3(0.95f), vec3(0.35f));
                                    let _e5627 = basecoat;
                                    let _e5628 = base;
                                    let _e5629 = met_cube;
                                    let _e5633 = paint_metallic;
                                    let _e5635 = base_atten_ibl;
                                    basecoat = (_e5627 + ((((_e5628 * _e5629) * 0.36f) * _e5633) * _e5635));
                                    let _e5638 = basecoat;
                                    let _e5639 = base;
                                    let _e5640 = direct_col;
                                    let _e5642 = lobe_mid;
                                    let _e5643 = lobe_broad;
                                    let _e5646 = ndl;
                                    let _e5648 = lit_2;
                                    let _e5650 = paint_metallic;
                                    let _e5652 = base_atten_direct;
                                    basecoat = (_e5638 + ((((((_e5639 * _e5640) * (_e5642 + _e5643)) * _e5646) * _e5648) * _e5650) * _e5652));
                                    let _e5659 = is_inst;
                                    let _e5662 = flake_boost;
                                    if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5659)) && (_e5662 > 0.01f)) {
                                        {
                                            let _e5666 = v_local_pos_1;
                                            let _e5667 = n_6;
                                            let _e5668 = h_6;
                                            let _e5669 = T_frame;
                                            let _e5670 = B_frame;
                                            let _e5672 = frame;
                                            let _e5675 = eval_multiscale_flake(_e5666, _e5667, _e5668, _e5669, _e5670, 220f, _e5672.phase_b_params.x);
                                            glint = _e5675;
                                            let _e5677 = basecoat;
                                            let _e5678 = flake_tint;
                                            let _e5679 = direct_col;
                                            let _e5681 = glint;
                                            let _e5683 = flake_boost;
                                            let _e5685 = ndl;
                                            let _e5687 = lit_2;
                                            let _e5689 = paint_metallic;
                                            let _e5691 = base_atten_direct;
                                            basecoat = (_e5677 + (((((((_e5678 * _e5679) * _e5681) * _e5683) * _e5685) * _e5687) * _e5689) * _e5691));
                                        }
                                    }
                                }
                            }
                            let _e5694 = basecoat;
                            let _e5695 = F_coat_v;
                            let _e5696 = coat_refl;
                            let _e5699 = coat_spec;
                            let _e5701 = emissive;
                            colour_2 = (((_e5694 + (_e5695 * _e5696)) + _e5699) + _e5701);
                        }
                    } else {
                        let _e5703 = kAllowOpaqueMats;
                        let _e5704 = kIsInstPass;
                        let _e5708 = klass;
                        let _e5711 = submat;
                        let _e5714 = submat;
                        if (((_e5703 && !((kMobileFast && _e5704))) && (_e5708 == kRim)) && ((_e5711 == 3u) || (_e5714 == 13u))) {
                            {
                                let _e5719 = v_hub_radial_1;
                                let _e5720 = n_6;
                                let _e5721 = v_hub_radial_1;
                                let _e5722 = n_6;
                                rad_v = (_e5719 - (_e5720 * dot(_e5721, _e5722)));
                                let _e5727 = rad_v;
                                rlen = length(_e5727);
                                let _e5730 = rlen;
                                if (_e5730 > 0.0001f) {
                                    let _e5733 = rad_v;
                                    let _e5734 = rlen;
                                    local_152 = (_e5733 / vec3(_e5734));
                                } else {
                                    let _e5737 = T_frame;
                                    local_152 = _e5737;
                                }
                                let _e5739 = local_152;
                                R_axis = _e5739;
                                let _e5741 = n_6;
                                let _e5742 = R_axis;
                                T_axis = normalize(cross(_e5741, _e5742));
                                let _e5746 = n_6;
                                let _e5747 = h_6;
                                let _e5748 = T_axis;
                                let _e5749 = R_axis;
                                let _e5752 = aniso_ggx_d(_e5746, _e5747, _e5748, _e5749, 0.09f, 0.45f);
                                d_aniso = _e5752;
                                let _e5756 = base;
                                let _e5759 = metal;
                                rotor_f0_ = mix(vec3(0.04f), (_e5756 * 1.15f), vec3(_e5759));
                                let _e5764 = nv;
                                omv_rot = (1f - _e5764);
                                let _e5767 = omv_rot;
                                let _e5768 = omv_rot;
                                omv_rot2_ = (_e5767 * _e5768);
                                let _e5771 = rotor_f0_;
                                let _e5774 = rotor_f0_;
                                let _e5776 = omv_rot2_;
                                let _e5777 = omv_rot2_;
                                let _e5779 = omv_rot;
                                rotor_f = (_e5771 + ((vec3(1f) - _e5774) * ((_e5776 * _e5777) * _e5779)));
                                let _e5784 = direct_col;
                                let _e5785 = rotor_f;
                                let _e5787 = d_aniso;
                                let _e5791 = ndl;
                                let _e5793 = lit_2;
                                let _e5795 = dyn_spec_std;
                                aniso_spec = (((((_e5784 * _e5785) * (_e5787 * 0.18f)) * _e5791) * _e5793) + (_e5795 * 0.45f));
                                let _e5803 = kIsInstPass;
                                if !(_e5803) {
                                    {
                                        let _e5807 = flags;
                                        if ((_e5807 & kFlagInstanced) == 0u) {
                                            {
                                                let _e5811 = v_local_pos_1;
                                                disc_r = length(_e5811.yz);
                                                let _e5815 = draw;
                                                let _e5820 = draw;
                                                if ((_e5815.params.w >= 0.08f) && (_e5820.params.w <= 0.3f)) {
                                                    let _e5826 = draw;
                                                    local_153 = _e5826.params.w;
                                                } else {
                                                    local_153 = 0.175f;
                                                }
                                                let _e5831 = local_153;
                                                rotor_r = _e5831;
                                                let _e5833 = rotor_r;
                                                let _e5836 = rotor_r;
                                                let _e5839 = disc_r;
                                                let _e5842 = rotor_r;
                                                let _e5845 = rotor_r;
                                                let _e5848 = disc_r;
                                                pad_ring = (smoothstep((_e5833 * 0.42f), (_e5836 * 0.64f), _e5839) * (1f - smoothstep((_e5842 * 0.94f), (_e5845 * 1.18f), _e5848)));
                                                let _e5853 = submat;
                                                let _e5856 = v_position_1;
                                                is_rear_rotor = ((_e5853 == 13u) || (_e5856.z > 0.15f));
                                                let _e5862 = frame;
                                                let _e5865 = frame;
                                                front_h = max(_e5862.dyn_light_meta.y, _e5865.phase_b_params.y);
                                                let _e5870 = frame;
                                                let _e5875 = frame;
                                                if ((_e5870.dyn_light_meta.y > 0.0001f) || (_e5875.dyn_light_meta.z > 0.0001f)) {
                                                    let _e5881 = frame;
                                                    local_154 = _e5881.dyn_light_meta.z;
                                                } else {
                                                    let _e5884 = frame;
                                                    local_154 = (_e5884.phase_b_params.y * 0.4286f);
                                                }
                                                let _e5890 = local_154;
                                                rear_h = _e5890;
                                                let _e5892 = is_rear_rotor;
                                                if _e5892 {
                                                    let _e5893 = rear_h;
                                                    local_155 = _e5893;
                                                } else {
                                                    let _e5894 = front_h;
                                                    local_155 = _e5894;
                                                }
                                                let _e5896 = local_155;
                                                rotor_heat = _e5896;
                                                let _e5897 = rotor_heat;
                                                let _e5898 = blackbody_rotor_rgb(_e5897);
                                                let _e5899 = pad_ring;
                                                thermal_glow = (_e5898 * _e5899);
                                            }
                                        }
                                    }
                                }
                                let _e5901 = r;
                                let _e5903 = gloss;
                                let _e5907 = env(_e5901, ((1f - _e5903) * 6f));
                                let _e5908 = frame;
                                let _e5912 = occ_refl;
                                reflection = ((_e5907 * _e5908.reflect_tint.xyz) * _e5912);
                                let _e5915 = base;
                                let _e5917 = metal;
                                let _e5920 = diffuse_light;
                                let _e5922 = rotor_f;
                                let _e5923 = reflection;
                                let _e5928 = aniso_spec;
                                let _e5930 = thermal_glow;
                                let _e5932 = emissive;
                                colour_2 = ((((((_e5915 * (1f - _e5917)) * _e5920) + ((_e5922 * _e5923) * 0.85f)) + _e5928) + _e5930) + _e5932);
                            }
                        } else {
                            {
                                let _e5935 = nv;
                                omv_std = (1f - _e5935);
                                let _e5938 = omv_std;
                                let _e5939 = omv_std;
                                omv_std2_ = (_e5938 * _e5939);
                                let _e5942 = reflectivity;
                                let _e5943 = gloss;
                                let _e5944 = reflectivity;
                                let _e5946 = reflectivity;
                                let _e5948 = omv_std2_;
                                let _e5949 = omv_std2_;
                                let _e5951 = omv_std;
                                fresnel = (_e5942 + ((max(_e5943, _e5944) - _e5946) * ((_e5948 * _e5949) * _e5951)));
                                let _e5956 = fresnel;
                                let _e5958 = base;
                                let _e5961 = fresnel;
                                let _e5964 = metal;
                                specular_colour = mix(vec3(_e5956), (_e5958 * mix(0.5f, 1f, _e5961)), vec3(_e5964));
                                let _e5970 = gloss;
                                let _e5971 = gloss;
                                env_gain = mix(0.12f, 1f, (_e5970 * _e5971));
                                let _e5975 = klass;
                                if (_e5975 == kInterior) {
                                    {
                                        let _e5977 = submat;
                                        if (_e5977 == 23u) {
                                            local_158 = 0f;
                                        } else {
                                            let _e5981 = submat;
                                            if (_e5981 == 19u) {
                                                local_157 = 0.18f;
                                            } else {
                                                let _e5985 = submat;
                                                if (_e5985 == 5u) {
                                                    local_156 = 0.1f;
                                                } else {
                                                    local_156 = 0.02f;
                                                }
                                                let _e5991 = local_156;
                                                local_157 = _e5991;
                                            }
                                            let _e5993 = local_157;
                                            local_158 = _e5993;
                                        }
                                        let _e5995 = local_158;
                                        env_gain = _e5995;
                                    }
                                } else {
                                    let _e5996 = klass;
                                    let _e5998 = submat;
                                    if ((_e5996 == kChrome) && (_e5998 == 24u)) {
                                        {
                                            env_gain = 0.3f;
                                        }
                                    } else {
                                        let _e6003 = is_matte_paint;
                                        let _e6004 = kIsInstPass;
                                        let _e6007 = flags;
                                        if ((_e6003 && !(_e6004)) && ((_e6007 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e6012 = frame;
                                                env_gain = clamp((_e6012.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                            }
                                        }
                                    }
                                }
                                let _e6020 = env_gain;
                                if (_e6020 > 0.01f) {
                                    let _e6023 = r;
                                    let _e6025 = gloss;
                                    let _e6029 = env(_e6023, ((1f - _e6025) * 6f));
                                    let _e6030 = frame;
                                    let _e6034 = occ_refl;
                                    let _e6036 = env_gain;
                                    local_159 = (((_e6029 * _e6030.reflect_tint.xyz) * _e6034) * _e6036);
                                } else {
                                    local_159 = vec3(0f);
                                }
                                let _e6041 = local_159;
                                reflection_1 = _e6041;
                                let _e6045 = gloss;
                                spec_exp = mix(8f, 400f, _e6045);
                                let _e6048 = gloss;
                                spec_gain = _e6048;
                                let _e6050 = klass;
                                if (_e6050 == kInterior) {
                                    {
                                        let _e6052 = submat;
                                        if (_e6052 == 23u) {
                                            {
                                                spec_gain = 0f;
                                            }
                                        } else {
                                            let _e6056 = submat;
                                            let _e6059 = submat;
                                            if ((_e6056 == 5u) || (_e6059 == 19u)) {
                                                {
                                                    let _e6065 = gloss;
                                                    spec_exp = mix(16f, 120f, _e6065);
                                                }
                                            } else {
                                                {
                                                    spec_exp = 10f;
                                                    spec_gain = 0.16f;
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e6069 = is_matte_paint;
                                    let _e6070 = kIsInstPass;
                                    let _e6073 = flags;
                                    if ((_e6069 && !(_e6070)) && ((_e6073 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e6078 = frame;
                                            spec_exp = clamp(_e6078.paint_shader_b.y, 4f, 64f);
                                            let _e6084 = frame;
                                            spec_gain = clamp((_e6084.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                        }
                                    }
                                }
                                let _e6092 = nh_3;
                                let _e6093 = spec_exp;
                                let _e6094 = safe_spec_pow(_e6092, _e6093);
                                spec_pow_v = f32(_e6094);
                                let _e6097 = frame;
                                if (kDriveMode || (_e6097.drive.w > 0.5f)) {
                                    let _e6103 = direct_col;
                                    let _e6104 = spec_pow_v;
                                    let _e6106 = spec_exp;
                                    let _e6114 = ndl;
                                    let _e6116 = lit_2;
                                    let _e6118 = spec_gain;
                                    let _e6120 = dyn_spec_std;
                                    let _e6121 = klass;
                                    if (_e6121 == kInterior) {
                                        let _e6123 = spec_gain;
                                        local_160 = _e6123;
                                    } else {
                                        local_160 = 1f;
                                    }
                                    let _e6126 = local_160;
                                    local_161 = ((((((_e6103 * _e6104) * min(((_e6106 + 8f) * 0.04f), 12f)) * _e6114) * _e6116) * _e6118) + (_e6120 * _e6126));
                                } else {
                                    let _e6129 = spec_pow_v;
                                    let _e6130 = direct_col;
                                    let _e6132 = spec_gain;
                                    local_161 = ((_e6129 * _e6130) * _e6132);
                                }
                                let _e6135 = local_161;
                                highlight = _e6135;
                                let _e6137 = base;
                                let _e6139 = metal;
                                let _e6142 = diffuse_light;
                                let _e6144 = specular_colour;
                                let _e6145 = reflection_1;
                                let _e6146 = highlight;
                                let _e6150 = emissive;
                                colour_2 = ((((_e6137 * (1f - _e6139)) * _e6142) + (_e6144 * (_e6145 + _e6146))) + _e6150);
                                let _e6152 = kAllowOpaqueMats;
                                let _e6153 = kIsInstPass;
                                let _e6157 = klass;
                                if ((_e6152 && !((kMobileFast && _e6153))) && (_e6157 == kTyre)) {
                                    {
                                        let _e6160 = nh_3;
                                        let _e6161 = nh_3;
                                        nh2_ = (_e6160 * _e6161);
                                        let _e6164 = nh2_;
                                        let _e6165 = nh2_;
                                        let _e6167 = nh_3;
                                        let _e6171 = ndl;
                                        let _e6173 = lit_2;
                                        rubber_spec = (((((_e6164 * _e6165) * _e6167) * 0.16f) * _e6171) * _e6173);
                                        let _e6176 = omv_std2_;
                                        let _e6177 = omv_std;
                                        rubber_rim = ((_e6176 * _e6177) * 0.06f);
                                        if kMobileFast {
                                            let _e6182 = diffuse_light;
                                            local_162 = _e6182;
                                        } else {
                                            let _e6183 = n_6;
                                            let _e6185 = env(_e6183, 5f);
                                            local_162 = _e6185;
                                        }
                                        let _e6187 = local_162;
                                        tyre_env = _e6187;
                                        let _e6189 = colour_2;
                                        let _e6190 = direct_col;
                                        let _e6191 = rubber_spec;
                                        let _e6193 = tyre_env;
                                        let _e6194 = rubber_rim;
                                        let _e6196 = occlusion;
                                        colour_2 = (_e6189 + ((_e6190 * _e6191) + ((_e6193 * _e6194) * _e6196)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e6200 = frame;
            let _e6208 = flags;
            if ((kDriveMode || (_e6200.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e6208 & kFlagMirror) == 0u))) {
                {
                    let _e6214 = kIsGlassAdd;
                    let _e6215 = klass;
                    let _e6217 = flags;
                    let _e6222 = submat;
                    is_add_pass = (_e6214 || (((_e6215 == kGlass) && ((_e6217 & kFlagCover) != 0u)) && (_e6222 == 8u)));
                    let _e6228 = is_add_pass;
                    let _e6230 = klass;
                    let _e6232 = is_fading_spoke;
                    if (!(_e6228) && ((_e6230 == kGlass) || _e6232)) {
                        let _e6235 = alpha_2;
                        local_163 = _e6235;
                    } else {
                        local_163 = 1f;
                    }
                    let _e6238 = local_163;
                    haze_alpha = _e6238;
                    let _e6240 = colour_2;
                    let _e6241 = eye_dist;
                    let _e6242 = view;
                    let _e6244 = up_3;
                    let _e6245 = key;
                    let _e6246 = haze_alpha;
                    let _e6247 = is_add_pass;
                    let _e6248 = apply_car_haze_dir(_e6240, _e6241, -(_e6242), _e6244, _e6245, _e6246, _e6247);
                    colour_2 = _e6248;
                }
            }
            let _e6249 = colour_2;
            let _e6250 = frame;
            colour_2 = (_e6249 * _e6250.options.x);
            let _e6254 = alpha_2;
            out_a = _e6254;
            let _e6258 = kIsGlassAdd;
            let _e6260 = flags;
            let _e6264 = is_fading_spoke;
            let _e6266 = klass;
            let _e6268 = submat;
            if (!(_e6258) && ((((_e6260 & kFlagBlurRim) != 0u) || _e6264) || ((_e6266 == kGlass) && (_e6268 == 6u)))) {
                {
                    post_premul = true;
                    let _e6275 = alpha_2;
                    out_a = _e6275;
                }
            } else {
                let _e6277 = kAllowOpaqueMats;
                let _e6279 = klass;
                let _e6282 = flags;
                let _e6289 = flags;
                if (((((kLinearOut && kEnableSsr) && _e6277) && (_e6279 != kGlass)) && ((_e6282 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e6289 & kFlagMirror) == 0u))) {
                    {
                        let _e6295 = is_clearcoat;
                        if _e6295 {
                            {
                                let _e6297 = coat_mask;
                                out_a = clamp((0.52f * _e6297), 0f, 0.58f);
                            }
                        } else {
                            let _e6302 = klass;
                            let _e6304 = submat;
                            if ((_e6302 == kChrome) && (_e6304 != 24u)) {
                                {
                                    out_a = 0.95f;
                                }
                            } else {
                                let _e6309 = klass;
                                if (_e6309 == kRim) {
                                    {
                                        let _e6311 = submat;
                                        if (_e6311 == 1u) {
                                            local_165 = 0.85f;
                                        } else {
                                            let _e6315 = submat;
                                            let _e6318 = submat;
                                            if ((_e6315 == 2u) || (_e6318 == 14u)) {
                                                local_164 = 0f;
                                            } else {
                                                local_164 = 0.45f;
                                            }
                                            let _e6325 = local_164;
                                            local_165 = _e6325;
                                        }
                                        let _e6327 = local_165;
                                        out_a = _e6327;
                                    }
                                } else {
                                    {
                                        out_a = 0f;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e6329 = colour_2;
            let _e6330 = out_rgb(_e6329);
            encoded_rgb = _e6330;
            let _e6332 = post_premul;
            if _e6332 {
                let _e6333 = encoded_rgb;
                let _e6334 = out_a;
                encoded_rgb = (_e6333 * _e6334);
            }
            let _e6336 = encoded_rgb;
            let _e6337 = out_a;
            out_color = vec4<f32>(_e6336.x, _e6336.y, _e6336.z, _e6337);
            return;
        }
    }
}

@fragment 
fn main(@location(0) v_position: vec3<f32>, @location(1) v_normal: vec3<f32>, @location(2) v_uv0_: vec2<f32>, @location(3) v_uv1_: vec2<f32>, @location(4) v_occlusion: f32, @location(5) @interpolate(flat) v_instance: u32, @location(6) v_tangent: vec3<f32>, @location(7) v_bitangent: vec3<f32>, @location(8) v_local_pos: vec3<f32>, @location(9) v_hub_radial: vec3<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_position_1 = v_position;
    v_normal_1 = v_normal;
    v_uv0_1 = v_uv0_;
    v_uv1_1 = v_uv1_;
    v_occlusion_1 = v_occlusion;
    v_instance_1 = v_instance;
    v_tangent_1 = v_tangent;
    v_bitangent_1 = v_bitangent;
    v_local_pos_1 = v_local_pos;
    v_hub_radial_1 = v_hub_radial;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e316 = out_color;
    return FragmentOutput(_e316);
}
