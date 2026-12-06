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
const kFlagRimPaint: u32 = 32u;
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
    let _e192 = c_1;
    c_1 = max(_e192, vec3(0f));
    let _e196 = c_1;
    let _e200 = c_1;
    let _e212 = c_1;
    return mix((_e196 * 12.92f), ((1.055f * pow(_e200, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e212));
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
    let _e214 = x_1;
    let _e215 = A;
    let _e216 = x_1;
    let _e218 = C;
    let _e219 = B;
    let _e224 = D;
    let _e225 = E;
    let _e229 = x_1;
    let _e230 = A;
    let _e231 = x_1;
    let _e233 = B;
    let _e237 = D;
    let _e238 = F;
    let _e243 = E;
    let _e244 = F;
    num = ((((_e214 * ((_e215 * _e216) + vec3((_e218 * _e219)))) + vec3((_e224 * _e225))) / ((_e229 * ((_e230 * _e231) + vec3(_e233))) + vec3((_e237 * _e238)))) - vec3((_e243 / _e244)));
    let _e251 = w;
    let _e252 = A;
    let _e253 = w;
    let _e255 = C;
    let _e256 = B;
    let _e260 = D;
    let _e261 = E;
    let _e264 = w;
    let _e265 = A;
    let _e266 = w;
    let _e268 = B;
    let _e271 = D;
    let _e272 = F;
    let _e276 = E;
    let _e277 = F;
    den = ((((_e251 * ((_e252 * _e253) + (_e255 * _e256))) + (_e260 * _e261)) / ((_e264 * ((_e265 * _e266) + _e268)) + (_e271 * _e272))) - (_e276 / _e277));
    let _e281 = num;
    let _e282 = den;
    return clamp((_e281 / vec3(_e282)), vec3(0f), vec3(1f));
}

fn sanitize_hdr(c_2: vec3<f32>, hi: f32) -> vec3<f32> {
    var c_3: vec3<f32>;
    var hi_1: f32;

    c_3 = c_2;
    hi_1 = hi;
    let _e206 = c_3;
    let _e207 = c_3;
    c_3 = select(vec3(0f), _e206, (_e207 >= vec3(0f)));
    let _e214 = c_3;
    let _e215 = hi_1;
    let _e218 = c_3;
    return select(vec3(0f), min(_e214, vec3(_e215)), (_e218 < vec3(32768f)));
}

fn safe_unit(v: vec3<f32>, fallback: vec3<f32>) -> vec3<f32> {
    var v_1: vec3<f32>;
    var fallback_1: vec3<f32>;
    var l2_: f32;
    var local: vec3<f32>;

    v_1 = v;
    fallback_1 = fallback;
    let _e204 = v_1;
    let _e205 = v_1;
    l2_ = dot(_e204, _e205);
    let _e208 = l2_;
    if (_e208 > 0.00000001f) {
        let _e211 = v_1;
        let _e212 = l2_;
        local = vec3<f32>((_e211 * inverseSqrt(_e212)));
    } else {
        let _e216 = fallback_1;
        local = _e216;
    }
    let _e218 = local;
    return _e218;
}

fn safe_half_vec(a: vec3<f32>, b: vec3<f32>) -> vec3<f32> {
    var a_1: vec3<f32>;
    var b_1: vec3<f32>;
    var s: vec3<f32>;
    var l2_1: f32;
    var local_1: vec3<f32>;

    a_1 = a;
    b_1 = b;
    let _e204 = a_1;
    let _e205 = b_1;
    s = (_e204 + _e205);
    let _e208 = s;
    let _e209 = s;
    l2_1 = dot(_e208, _e209);
    let _e212 = l2_1;
    if (_e212 > 0.000001f) {
        let _e215 = s;
        let _e216 = l2_1;
        local_1 = vec3<f32>((_e215 * inverseSqrt(_e216)));
    } else {
        local_1 = vec3(0f);
    }
    let _e223 = local_1;
    return _e223;
}

fn safe_spec_pow(x_2: f32, e: f32) -> f32 {
    var x_3: f32;
    var e_1: f32;
    var xc: f32;
    var local_2: f32;

    x_3 = x_2;
    e_1 = e;
    let _e204 = x_3;
    xc = clamp(_e204, 0f, 1f);
    let _e209 = xc;
    if (_e209 > 0.0001f) {
        let _e212 = xc;
        let _e213 = e_1;
        local_2 = pow(_e212, _e213);
    } else {
        local_2 = 0f;
    }
    let _e217 = local_2;
    return _e217;
}

fn out_rgb(c_4: vec3<f32>) -> vec3<f32> {
    var c_5: vec3<f32>;

    c_5 = c_4;
    if kLinearOut {
        let _e202 = c_5;
        let _e204 = sanitize_hdr(_e202, 64f);
        return _e204;
    }
    let _e205 = c_5;
    let _e207 = sanitize_hdr(_e205, 64f);
    c_5 = _e207;
    let _e209 = frame;
    if (!(kDriveMode) && (_e209.drive.w < 0.5f)) {
        let _e215 = c_5;
        let _e218 = filmic_showroom((_e215 * 1.65f));
        let _e219 = encode_srgb(_e218);
        return _e219;
    }
    let _e220 = c_5;
    let _e221 = encode_srgb(_e220);
    return _e221;
}

fn hash21_(p: vec2<f32>) -> f32 {
    var p_1: vec2<f32>;

    p_1 = p;
    let _e208 = p_1;
    p_1 = fract((_e208 * vec2<f32>(123.34f, 456.21f)));
    let _e214 = p_1;
    let _e215 = p_1;
    let _e216 = p_1;
    p_1 = (_e214 + vec2(dot(_e215, (_e216 + vec2(45.32f)))));
    let _e223 = p_1;
    let _e225 = p_1;
    return fract((_e223.x * _e225.y));
}

fn vnoise(p_2: vec2<f32>) -> f32 {
    var p_3: vec2<f32>;
    var i: vec2<f32>;
    var f: vec2<f32>;
    var u: vec2<f32>;

    p_3 = p_2;
    let _e208 = p_3;
    i = floor(_e208);
    let _e211 = p_3;
    f = fract(_e211);
    let _e214 = f;
    let _e215 = f;
    let _e219 = f;
    u = ((_e214 * _e215) * (vec2(3f) - (2f * _e219)));
    let _e225 = i;
    let _e226 = hash21_(_e225);
    let _e227 = i;
    let _e232 = hash21_((_e227 + vec2<f32>(1f, 0f)));
    let _e233 = u;
    let _e236 = i;
    let _e241 = hash21_((_e236 + vec2<f32>(0f, 1f)));
    let _e242 = i;
    let _e247 = hash21_((_e242 + vec2<f32>(1f, 1f)));
    let _e248 = u;
    let _e251 = u;
    return mix(mix(_e226, _e232, _e233.x), mix(_e241, _e247, _e248.x), _e251.y);
}

fn fbm(p_4: vec2<f32>) -> f32 {
    var p_5: vec2<f32>;
    var v_2: f32 = 0f;
    var a_2: f32 = 0.5f;
    var i_1: i32 = 0i;

    p_5 = p_4;
    loop {
        let _e214 = i_1;
        if !((_e214 < 4i)) {
            break;
        }
        {
            let _e221 = v_2;
            let _e222 = a_2;
            let _e223 = p_5;
            let _e224 = vnoise(_e223);
            v_2 = (_e221 + (_e222 * _e224));
            let _e227 = p_5;
            p_5 = (_e227 * 2.07f);
            let _e230 = a_2;
            a_2 = (_e230 * 0.5f);
        }
        continuing {
            let _e218 = i_1;
            i_1 = (_e218 + 1i);
        }
    }
    let _e233 = v_2;
    return _e233;
}

fn hash22_(p_6: vec2<f32>) -> vec2<f32> {
    var p_7: vec2<f32>;
    var p3_: vec3<f32>;

    p_7 = p_6;
    let _e208 = p_7;
    p3_ = fract((vec3<f32>(_e208.xyx) * vec3<f32>(0.1031f, 0.103f, 0.0973f)));
    let _e218 = p3_;
    let _e219 = p3_;
    let _e220 = p3_;
    p3_ = (_e218 + vec3(dot(_e219, (_e220.yzx + vec3(33.33f)))));
    let _e228 = p3_;
    let _e230 = p3_;
    let _e233 = p3_;
    return fract(((_e228.xx + _e230.yz) * _e233.zy));
}

fn ggx_d(nh: f32, alpha: f32) -> f32 {
    var nh_1: f32;
    var alpha_1: f32;
    var nhc: f32;
    var a2_: f32;
    var denom: f32;

    nh_1 = nh;
    alpha_1 = alpha;
    let _e210 = nh_1;
    nhc = clamp(_e210, 0f, 1f);
    let _e215 = alpha_1;
    let _e216 = alpha_1;
    a2_ = (_e215 * _e216);
    let _e219 = nhc;
    let _e220 = nhc;
    let _e222 = a2_;
    denom = (((_e219 * _e220) * (_e222 - 1f)) + 1f);
    let _e229 = a2_;
    let _e231 = denom;
    let _e233 = denom;
    return min((_e229 / max(((3.1415927f * _e231) * _e233), 0.00001f)), 120f);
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
    let _e218 = t_1;
    let _e219 = h_1;
    th = dot(_e218, _e219);
    let _e222 = b_3;
    let _e223 = h_1;
    bh = dot(_e222, _e223);
    let _e226 = n_1;
    let _e227 = h_1;
    nh_2 = clamp(dot(_e226, _e227), 0f, 1f);
    let _e233 = at_1;
    let _e234 = ab_1;
    a2_1 = (_e233 * _e234);
    let _e237 = ab_1;
    let _e238 = th;
    let _e240 = at_1;
    let _e241 = bh;
    let _e243 = a2_1;
    let _e244 = nh_2;
    d = vec3<f32>((_e237 * _e238), (_e240 * _e241), (_e243 * _e244));
    let _e248 = d;
    let _e249 = d;
    d2_ = dot(_e248, _e249);
    let _e252 = a2_1;
    let _e253 = d2_;
    s_1 = (_e252 / max(_e253, 0.000001f));
    let _e258 = a2_1;
    let _e259 = s_1;
    let _e261 = s_1;
    return min((((_e258 * _e259) * _e261) / 3.1415927f), 120f);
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
    let _e220 = n_3;
    an = abs(_e220);
    let _e223 = an;
    let _e225 = an;
    let _e228 = an;
    let _e230 = an;
    if ((_e223.y >= _e225.x) && (_e228.y >= _e230.z)) {
        let _e234 = local_pos_1;
        local_4 = _e234.xz;
    } else {
        let _e236 = an;
        let _e238 = an;
        if (_e236.x >= _e238.z) {
            let _e241 = local_pos_1;
            local_3 = _e241.zy;
        } else {
            let _e243 = local_pos_1;
            local_3 = _e243.xy;
        }
        let _e246 = local_3;
        local_4 = _e246;
    }
    let _e248 = local_4;
    fuv = _e248;
    let _e250 = fuv;
    let _e251 = dpdx(_e250);
    let _e253 = fuv;
    let _e254 = dpdy(_e253);
    duv = max(abs(_e251), abs(_e254));
    let _e258 = duv;
    let _e260 = duv;
    fp = max(_e258.x, _e260.y);
    let _e264 = fp;
    let _e265 = freq_1;
    lod = log2(max((_e264 * _e265), 1f));
    let _e274 = lod;
    vis = (1f - smoothstep(0.25f, 3.2f, _e274));
    let _e278 = vis;
    if (_e278 <= 0.002f) {
        return 0f;
    }
    let _e282 = lod;
    l0_ = floor(clamp(_e282, 0f, 3f));
    let _e288 = l0_;
    l1_ = min((_e288 + 1f), 3f);
    let _e294 = lod;
    let _e295 = l0_;
    frac_l = clamp((_e294 - _e295), 0f, 1f);
    let _e301 = freq_1;
    let _e302 = l0_;
    s0_ = (_e301 / exp2(_e302));
    let _e306 = freq_1;
    let _e307 = l1_;
    s1_ = (_e306 / exp2(_e307));
    let _e311 = fuv;
    let _e312 = s0_;
    let _e315 = hash22_(floor((_e311 * _e312)));
    h0_ = ((_e315 * 2f) - vec2(1f));
    let _e322 = n_3;
    let _e323 = T_1;
    let _e324 = h0_;
    let _e327 = B_2;
    let _e328 = h0_;
    nf0_ = normalize((_e322 + (((_e323 * _e324.x) + (_e327 * _e328.y)) * 0.22f)));
    let _e337 = nf0_;
    let _e338 = h_3;
    let _e343 = ggx_d(max(dot(_e337, _e338), 0f), 0.24f);
    g0_ = min((_e343 * 0.016f), 1.25f);
    let _e349 = detail_on_1;
    if (_e349 < 0.5f) {
        let _e352 = g0_;
        let _e353 = vis;
        return (_e352 * _e353);
    }
    let _e355 = fuv;
    let _e356 = s1_;
    let _e363 = hash22_((floor((_e355 * _e356)) + vec2<f32>(37.1f, 91.7f)));
    h1_ = ((_e363 * 2f) - vec2(1f));
    let _e370 = n_3;
    let _e371 = T_1;
    let _e372 = h1_;
    let _e375 = B_2;
    let _e376 = h1_;
    nf1_ = normalize((_e370 + (((_e371 * _e372.x) + (_e375 * _e376.y)) * 0.18f)));
    let _e385 = nf1_;
    let _e386 = h_3;
    let _e391 = ggx_d(max(dot(_e385, _e386), 0f), 0.28f);
    g1_ = min((_e391 * 0.016f), 1.15f);
    let _e397 = g0_;
    let _e398 = g1_;
    let _e399 = frac_l;
    let _e401 = vis;
    return (mix(_e397, _e398, _e399) * _e401);
}

fn blackbody_rotor_rgb(heat: f32) -> vec3<f32> {
    var heat_1: f32;
    var h_4: f32;
    var t_2: f32;
    var local_5: f32;
    var radiance: f32;
    var tint: vec3<f32>;

    heat_1 = heat;
    let _e208 = heat_1;
    h_4 = clamp(_e208, 0f, 1f);
    let _e213 = h_4;
    if (_e213 <= 0.02f) {
        return vec3(0f);
    }
    let _e218 = h_4;
    t_2 = ((_e218 - 0.02f) / 0.98f);
    let _e224 = t_2;
    let _e225 = t_2;
    if kLinearOut {
        local_5 = 11.5f;
    } else {
        local_5 = 3.2f;
    }
    let _e230 = local_5;
    radiance = ((_e224 * _e225) * _e230);
    let _e235 = t_2;
    let _e243 = t_2;
    let _e245 = t_2;
    let _e253 = t_2;
    let _e255 = t_2;
    let _e257 = t_2;
    tint = vec3<f32>(clamp((0.85f + (0.15f * _e235)), 0f, 1f), clamp((0.06f + ((0.54f * _e243) * _e245)), 0f, 1f), clamp((0.01f + (((0.22f * _e253) * _e255) * _e257)), 0f, 1f));
    let _e265 = tint;
    let _e266 = radiance;
    return (_e265 * _e266);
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
    let _e210 = frame;
    let _e213 = frame;
    if (dot(_e210.drive.xyz, _e213.drive.xyz) > 0.000001f) {
        let _e219 = frame;
        local_6 = normalize(_e219.drive.xyz);
    } else {
        local_6 = vec3<f32>(0f, 1f, 0f);
    }
    let _e228 = local_6;
    up = _e228;
    let _e230 = frame;
    let _e233 = frame;
    if (dot(_e230.key_light.xyz, _e233.key_light.xyz) > 0.000001f) {
        let _e239 = frame;
        local_7 = normalize(_e239.key_light.xyz);
    } else {
        local_7 = vec3<f32>(0f, 1f, 0f);
    }
    let _e248 = local_7;
    sun = _e248;
    let _e250 = lod_2;
    rough = (_e250 / 7f);
    let _e254 = dir_1;
    let _e255 = up;
    h_5 = dot(_e254, _e255);
    let _e258 = frame;
    if (_e258.sun_color.w >= 0f) {
        let _e266 = sun;
        let _e267 = up;
        local_8 = smoothstep(-0.08f, 0.14f, dot(_e266, _e267));
    } else {
        local_8 = 1f;
    }
    let _e272 = local_8;
    sun_vis = _e272;
    let _e274 = frame;
    if (_e274.sun_color.w >= 0f) {
        let _e279 = frame;
        local_9 = _e279.sun_color.xyz;
    } else {
        local_9 = kSunColour;
    }
    let _e283 = local_9;
    sun_col = _e283;
    let _e285 = frame;
    if (_e285.sun_color.w >= 0f) {
        let _e290 = frame;
        let _e295 = frame;
        local_10 = max((_e290.fog_color.xyz * 2f), (_e295.sky_color.xyz * 1.2f));
    } else {
        local_10 = kSkyHorizon;
    }
    let _e302 = local_10;
    hor_col = _e302;
    let _e304 = frame;
    if (_e304.sun_color.w >= 0f) {
        let _e309 = frame;
        local_11 = (_e309.sky_color.xyz * 0.75f);
    } else {
        local_11 = kSkyZenith;
    }
    let _e315 = local_11;
    zen_col = _e315;
    let _e317 = frame;
    if (_e317.sun_color.w >= 0f) {
        let _e322 = frame;
        local_12 = (_e322.ground_color.xyz * 1.6f);
    } else {
        local_12 = kDirtReflect;
    }
    let _e328 = local_12;
    gnd_col = _e328;
    let _e330 = hor_col;
    let _e331 = zen_col;
    let _e332 = h_5;
    sky = mix(_e330, _e331, vec3(pow(clamp(_e332, 0f, 1f), 0.55f)));
    let _e341 = dir_1;
    let _e342 = sun;
    toward = max(dot(_e341, _e342), 0f);
    let _e347 = frame;
    if (_e347.sun_color.w >= 0f) {
        let _e352 = frame;
        local_13 = _e352.fog_scatter.xyz;
    } else {
        local_13 = vec3<f32>(0.8f, 0.7f, 0.55f);
    }
    let _e360 = local_13;
    haze_c = _e360;
    let _e362 = sky;
    let _e363 = haze_c;
    let _e364 = toward;
    let _e368 = h_5;
    let _e376 = sun_vis;
    sky = mix(_e362, _e363, vec3((((pow(_e364, 6f) * (1f - clamp(_e368, 0f, 1f))) * 0.55f) * _e376)));
    let _e380 = sky;
    let _e381 = sun_col;
    let _e382 = toward;
    let _e385 = rough;
    let _e391 = rough;
    let _e394 = sun_vis;
    sky = (_e380 + (((_e381 * pow(_e382, mix(48f, 6f, _e385))) * mix(0.9f, 0.25f, _e391)) * _e394));
    let _e399 = rough;
    edge = mix(0.02f, 0.5f, _e399);
    let _e402 = gnd_col;
    let _e405 = h_5;
    let _e415 = sky;
    let _e416 = edge;
    let _e418 = edge;
    let _e419 = h_5;
    return mix((_e402 * (0.85f + (0.15f * clamp((-(_e405) * 3f), 0f, 1f)))), _e415, vec3(smoothstep(-(_e416), _e418, _e419)));
}

fn ign_shadow() -> f32 {
    var k: vec2<f32> = vec2<f32>(0.06711056f, 0.00583715f);

    let _e213 = gl_FragCoord_1;
    let _e215 = k;
    return fract((52.982918f * fract(dot(_e213.xy, _e215))));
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
    let _e212 = s_3;
    uv = ((_e212.xy * 0.5f) + vec2(0.5f));
    let _e220 = frame;
    if (_e220.shadow.w > 1.5f) {
        {
            let _e225 = frame;
            t_3 = (_e225.shadow.y * 0.75f);
            let _e231 = uv;
            let _e232 = t_3;
            let _e234 = t_3;
            uv0_ = clamp((_e231 + vec2<f32>(-(_e232), -(_e234))), vec2(0.0005f), vec2(0.9995f));
            let _e244 = uv;
            let _e245 = t_3;
            let _e246 = t_3;
            uv1_ = clamp((_e244 + vec2<f32>(_e245, -(_e246))), vec2(0.0005f), vec2(0.9995f));
            let _e256 = uv;
            let _e257 = t_3;
            let _e259 = t_3;
            uv2_ = clamp((_e256 + vec2<f32>(-(_e257), _e259)), vec2(0.0005f), vec2(0.9995f));
            let _e268 = uv;
            let _e269 = t_3;
            let _e270 = t_3;
            uv3_ = clamp((_e268 + vec2<f32>(_e269, _e270)), vec2(0.0005f), vec2(0.9995f));
            let _e280 = uv0_;
            let _e281 = layer_1;
            let _e282 = s_3;
            let _e286 = vec4<f32>(_e280.x, _e280.y, _e281, _e282.z);
            let _e291 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e286.xy, i32(_e286.z), _e286.w);
            let _e292 = uv1_;
            let _e293 = layer_1;
            let _e294 = s_3;
            let _e298 = vec4<f32>(_e292.x, _e292.y, _e293, _e294.z);
            let _e303 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e298.xy, i32(_e298.z), _e298.w);
            let _e305 = uv2_;
            let _e306 = layer_1;
            let _e307 = s_3;
            let _e311 = vec4<f32>(_e305.x, _e305.y, _e306, _e307.z);
            let _e316 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e311.xy, i32(_e311.z), _e311.w);
            let _e318 = uv3_;
            let _e319 = layer_1;
            let _e320 = s_3;
            let _e324 = vec4<f32>(_e318.x, _e318.y, _e319, _e320.z);
            let _e329 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e324.xy, i32(_e324.z), _e324.w);
            return (0.25f * (((_e291 + _e303) + _e316) + _e329));
        }
    }
    let _e332 = uv;
    uvc = clamp(_e332, vec2(0.0005f), vec2(0.9995f));
    let _e339 = uvc;
    let _e340 = layer_1;
    let _e341 = s_3;
    let _e345 = vec4<f32>(_e339.x, _e339.y, _e340, _e341.z);
    let _e350 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e345.xy, i32(_e345.z), _e345.w);
    return _e350;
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
    let _e216 = pcss_mode_1;
    if (kMobileFast || (_e216 < 0.5f)) {
        let _e220 = s_5;
        let _e221 = layer_3;
        let _e222 = sample_cascade_pcf(_e220, _e221);
        return _e222;
    }
    let _e223 = s_5;
    uv_1 = ((_e223.xy * 0.5f) + vec2(0.5f));
    let _e231 = pcss_mode_1;
    if (_e231 > 1.5f) {
        local_14 = 1.85f;
    } else {
        local_14 = 1.5f;
    }
    let _e237 = local_14;
    let _e238 = cascade_scale_1;
    radius = (_e237 * _e238);
    let _e241 = frame;
    let _e244 = radius;
    filter_uv = (_e241.shadow.y * _e244);
    let _e247 = pcss_mode_1;
    if (_e247 > 1.5f) {
        local_15 = 16i;
    } else {
        local_15 = 12i;
    }
    let _e253 = local_15;
    taps = _e253;
    loop {
        let _e261 = i_2;
        let _e262 = taps;
        if !((_e261 < _e262)) {
            break;
        }
        {
            let _e268 = i_2;
            if (_e268 < 4i) {
                local_17 = 1.35f;
            } else {
                let _e272 = i_2;
                if (_e272 < 12i) {
                    local_16 = 0.85f;
                } else {
                    local_16 = 1.05f;
                }
                let _e278 = local_16;
                local_17 = _e278;
            }
            let _e280 = local_17;
            w_1 = _e280;
            let _e282 = i_2;
            let _e286 = local_18[_e282];
            let _e288 = filter_uv;
            o = (vec2<f32>(_e286) * _e288);
            let _e291 = uv_1;
            let _e292 = o;
            suv = clamp((_e291 + _e292), vec2(0.0005f), vec2(0.9995f));
            let _e300 = lit;
            let _e301 = suv;
            let _e302 = layer_3;
            let _e303 = s_5;
            let _e307 = vec4<f32>(_e301.x, _e301.y, _e302, _e303.z);
            let _e312 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e307.xy, i32(_e307.z), _e307.w);
            let _e313 = w_1;
            lit = (_e300 + (_e312 * _e313));
            let _e316 = wsum;
            let _e317 = w_1;
            wsum = (_e316 + _e317);
        }
        continuing {
            let _e265 = i_2;
            i_2 = (_e265 + 1i);
        }
    }
    let _e319 = lit;
    let _e320 = wsum;
    return (_e319 / _e320);
}

fn decode_shadow_color() -> vec3<f32> {
    var bits: u32;

    let _e208 = frame;
    bits = bitcast<u32>(_e208.shadow_bias.w);
    let _e213 = bits;
    if ((_e213 >> 24u) != 63u) {
        return vec3(1f);
    }
    let _e220 = bits;
    let _e224 = bits;
    let _e230 = bits;
    return (vec3<f32>(f32((_e220 & 255u)), f32(((_e224 >> 8u) & 255u)), f32(((_e230 >> 16u) & 255u))) * 0.003921569f);
}

fn shadow_ambient_tint(occluded: f32) -> vec3<f32> {
    var occluded_1: f32;
    var sc: vec3<f32>;
    var luma: f32;
    var local_19: vec3<f32>;
    var chroma: vec3<f32>;
    var depth: f32;

    occluded_1 = occluded;
    let _e210 = occluded_1;
    if (_e210 <= 0.001f) {
        return vec3(1f);
    }
    let _e215 = decode_shadow_color();
    sc = _e215;
    let _e217 = sc;
    luma = dot(_e217, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e224 = luma;
    if (_e224 > 0.01f) {
        let _e227 = sc;
        let _e228 = luma;
        local_19 = clamp((_e227 / vec3(_e228)), vec3(0.65f), vec3(1.35f));
    } else {
        local_19 = vec3(1f);
    }
    let _e239 = local_19;
    chroma = _e239;
    let _e243 = luma;
    depth = mix(0.76f, 1f, clamp(_e243, 0f, 1f));
    let _e251 = chroma;
    let _e252 = depth;
    let _e254 = occluded_1;
    return mix(vec3(1f), (_e251 * _e252), vec3(clamp(_e254, 0f, 1f)));
}

fn sample_cascade_pcf_fast(s_6: vec4<f32>, layer_4: f32) -> f32 {
    var s_7: vec4<f32>;
    var layer_5: f32;
    var uvc_1: vec2<f32>;

    s_7 = s_6;
    layer_5 = layer_4;
    let _e212 = s_7;
    uvc_1 = clamp(((_e212.xy * 0.5f) + vec2(0.5f)), vec2(0.0005f), vec2(0.9995f));
    let _e225 = uvc_1;
    let _e226 = layer_5;
    let _e227 = s_7;
    let _e231 = vec4<f32>(_e225.x, _e225.y, _e226, _e227.z);
    let _e236 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e231.xy, i32(_e231.z), _e231.w);
    return _e236;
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
    let _e214 = frame;
    if (_e214.shadow.x < 0.5f) {
        return 1f;
    }
    if (kMobileFast && (kCarPassMode == 1i)) {
        {
            let _e223 = frame;
            let _e225 = p_9;
            let _e226 = n_5;
            let _e228 = frame;
            let _e236 = (_e225 + (vec3<f32>(_e226) * min((_e228.shadow_bias.x * 1.5f), 0.045f)));
            sn_f = (_e223.shadow_matrix * vec4<f32>(_e236.x, _e236.y, _e236.z, 1f));
            let _e244 = sn_f;
            let _e247 = sn_f;
            let _e253 = sn_f;
            let _e258 = sn_f;
            if (((max(abs(_e244.x), abs(_e247.y)) < 0.98f) && (_e253.z > 0f)) && (_e258.z < 1f)) {
                {
                    let _e263 = sn_f;
                    let _e265 = sample_cascade_pcf_fast(_e263, 0f);
                    return _e265;
                }
            }
            let _e266 = frame;
            if (_e266.shadow_far_bias.y > 0.5f) {
                {
                    let _e271 = frame;
                    let _e273 = p_9;
                    let _e274 = n_5;
                    let _e276 = frame;
                    let _e284 = (_e273 + (vec3<f32>(_e274) * min((_e276.shadow_far_bias.x * 1.5f), 0.24f)));
                    sf_f = (_e271.shadow_matrix_far * vec4<f32>(_e284.x, _e284.y, _e284.z, 1f));
                    let _e292 = sf_f;
                    let _e295 = sf_f;
                    let _e301 = sf_f;
                    let _e306 = sf_f;
                    if (((max(abs(_e292.x), abs(_e295.y)) < 0.98f) && (_e301.z > 0f)) && (_e306.z < 1f)) {
                        {
                            let _e311 = sf_f;
                            let _e313 = sample_cascade_pcf_fast(_e311, 1f);
                            return _e313;
                        }
                    }
                }
            }
            return 1f;
        }
    }
    let _e315 = frame;
    three_c = (kThreeCascades && (_e315.shadow_mid_bias.y > 0.5f));
    if kMobileFast {
        local_20 = 0f;
    } else {
        let _e323 = frame;
        local_20 = _e323.shadow_mid_bias.z;
    }
    let _e327 = local_20;
    pcss_mode_2 = _e327;
    let _e329 = frame;
    sun_dir = normalize(_e329.key_light.xyz);
    let _e334 = n_5;
    let _e335 = sun_dir;
    ndl_s = clamp(dot(_e334, _e335), 0f, 1f);
    let _e342 = ndl_s;
    let _e343 = ndl_s;
    sin_t = sqrt(max((1f - (_e342 * _e343)), 0f));
    let _e350 = n_5;
    let _e353 = sin_t;
    let _e357 = sun_dir;
    let _e361 = ndl_s;
    bias_dir = vec3<f32>(((_e350 * (0.95f + (1.35f * _e353))) + (_e357 * (0.85f + (1.25f * (1f - _e361))))));
    let _e369 = bias_dir;
    bias_len = max(length(_e369), 0.0001f);
    let _e374 = bias_dir;
    let _e375 = bias_len;
    bias_unit = (_e374 / vec3(_e375));
    let _e379 = bias_len;
    let _e380 = frame;
    off_n = min((_e379 * _e380.shadow_bias.x), 0.045f);
    let _e387 = bias_len;
    let _e388 = frame;
    off_m = min((_e387 * _e388.shadow_mid_bias.x), 0.1f);
    let _e395 = bias_len;
    let _e396 = frame;
    off_f = min((_e395 * _e396.shadow_far_bias.x), 0.24f);
    let _e403 = frame;
    let _e405 = p_9;
    let _e406 = bias_unit;
    let _e407 = off_n;
    let _e409 = (_e405 + (_e406 * _e407));
    sn = (_e403.shadow_matrix * vec4<f32>(_e409.x, _e409.y, _e409.z, 1f));
    let _e417 = sn;
    let _e420 = sn;
    edge_n = max(abs(_e417.x), abs(_e420.y));
    let _e425 = edge_n;
    let _e428 = sn;
    let _e433 = sn;
    near_ok = (((_e425 < 1f) && (_e428.z > 0f)) && (_e433.z < 1f));
    let _e439 = near_ok;
    if _e439 {
        let _e442 = fast_1tap_1;
        if ((kCarPassMode == 1i) || _e442) {
            let _e444 = sn;
            let _e446 = sample_cascade_pcf_fast(_e444, 0f);
            local_21 = _e446;
        } else {
            let _e447 = sn;
            let _e449 = pcss_mode_2;
            let _e451 = sample_cascade_car(_e447, 0f, _e449, 1f);
            local_21 = _e451;
        }
        let _e453 = local_21;
        local_22 = _e453;
    } else {
        local_22 = 1f;
    }
    let _e456 = local_22;
    lit_n = _e456;
    let _e458 = three_c;
    if (kThreeCascades && _e458) {
        {
            let _e460 = near_ok;
            let _e461 = edge_n;
            if (_e460 && (_e461 < 0.8f)) {
                let _e465 = lit_n;
                return clamp(_e465, 0f, 1f);
            }
            let _e469 = frame;
            let _e471 = p_9;
            let _e472 = bias_unit;
            let _e473 = off_m;
            let _e475 = (_e471 + (_e472 * _e473));
            sm = (_e469.shadow_matrix_mid * vec4<f32>(_e475.x, _e475.y, _e475.z, 1f));
            let _e483 = sm;
            let _e486 = sm;
            edge_m = max(abs(_e483.x), abs(_e486.y));
            let _e491 = edge_m;
            let _e494 = sm;
            let _e499 = sm;
            mid_ok = (((_e491 < 1f) && (_e494.z > 0f)) && (_e499.z < 1f));
            let _e505 = mid_ok;
            if _e505 {
                let _e506 = fast_1tap_1;
                if _e506 {
                    let _e507 = sm;
                    let _e509 = sample_cascade_pcf_fast(_e507, 1f);
                    local_23 = _e509;
                } else {
                    let _e510 = sm;
                    let _e512 = pcss_mode_2;
                    let _e514 = sample_cascade_car(_e510, 1f, _e512, 0.7f);
                    local_23 = _e514;
                }
                let _e516 = local_23;
                local_24 = _e516;
            } else {
                local_24 = 1f;
            }
            let _e519 = local_24;
            lit_m = _e519;
            let _e521 = near_ok;
            if _e521 {
                {
                    let _e524 = edge_n;
                    bn = smoothstep(0.8f, 0.98f, _e524);
                    let _e527 = lit_n;
                    let _e528 = lit_m;
                    let _e529 = bn;
                    return clamp(mix(_e527, _e528, _e529), 0f, 1f);
                }
            }
            let _e534 = mid_ok;
            let _e535 = edge_m;
            if (_e534 && (_e535 < 0.8f)) {
                let _e539 = lit_m;
                return clamp(_e539, 0f, 1f);
            }
            let _e543 = frame;
            let _e545 = p_9;
            let _e546 = bias_unit;
            let _e547 = off_f;
            let _e549 = (_e545 + (_e546 * _e547));
            sf = (_e543.shadow_matrix_far * vec4<f32>(_e549.x, _e549.y, _e549.z, 1f));
            let _e557 = sf;
            let _e560 = sf;
            edge_f = max(abs(_e557.x), abs(_e560.y));
            let _e567 = edge_f;
            let _e570 = sf;
            let _e575 = sf;
            if (((_e567 < 1f) && (_e570.z > 0f)) && (_e575.z < 1f)) {
                {
                    let _e580 = sf;
                    let _e582 = sample_cascade_pcf_fast(_e580, 2f);
                    let _e586 = edge_f;
                    lit_f = mix(_e582, 1f, smoothstep(0.84f, 1f, _e586));
                }
            }
            let _e589 = mid_ok;
            if _e589 {
                let _e592 = edge_m;
                local_25 = smoothstep(0.8f, 0.98f, _e592);
            } else {
                local_25 = 1f;
            }
            let _e596 = local_25;
            bm = _e596;
            let _e598 = lit_m;
            let _e599 = lit_f;
            let _e600 = bm;
            return clamp(mix(_e598, _e599, _e600), 0f, 1f);
        }
    }
    let _e605 = frame;
    if (_e605.shadow_far_bias.y > 0.5f) {
        {
            let _e610 = near_ok;
            let _e611 = edge_n;
            if (_e610 && (_e611 < 0.78f)) {
                let _e615 = lit_n;
                return clamp(_e615, 0f, 1f);
            }
            let _e619 = frame;
            let _e621 = p_9;
            let _e622 = bias_unit;
            let _e623 = off_f;
            let _e625 = (_e621 + (_e622 * _e623));
            sf_1 = (_e619.shadow_matrix_far * vec4<f32>(_e625.x, _e625.y, _e625.z, 1f));
            let _e633 = sf_1;
            let _e636 = sf_1;
            edge_f_1 = max(abs(_e633.x), abs(_e636.y));
            let _e643 = edge_f_1;
            let _e646 = sf_1;
            let _e651 = sf_1;
            if (((_e643 < 1f) && (_e646.z > 0f)) && (_e651.z < 1f)) {
                {
                    let _e656 = sf_1;
                    let _e658 = sample_cascade_pcf_fast(_e656, 1f);
                    let _e662 = edge_f_1;
                    lit_f_1 = mix(_e658, 1f, smoothstep(0.82f, 1f, _e662));
                }
            }
            let _e665 = near_ok;
            if _e665 {
                let _e668 = edge_n;
                local_26 = smoothstep(0.78f, 0.98f, _e668);
            } else {
                local_26 = 1f;
            }
            let _e672 = local_26;
            blend = _e672;
            let _e674 = lit_n;
            let _e675 = lit_f_1;
            let _e676 = blend;
            return clamp(mix(_e674, _e675, _e676), 0f, 1f);
        }
    }
    let _e681 = near_ok;
    if !(_e681) {
        return 1f;
    }
    let _e684 = lit_n;
    let _e688 = edge_n;
    return clamp(mix(_e684, 1f, smoothstep(0.8f, 1f, _e688)), 0f, 1f);
}

fn env(dir_2: vec3<f32>, lod_3: f32) -> vec3<f32> {
    var dir_3: vec3<f32>;
    var lod_4: f32;
    var gdir: vec3<f32>;

    dir_3 = dir_2;
    lod_4 = lod_3;
    let _e212 = frame;
    if (kDriveMode || (_e212.drive.w > 0.5f)) {
        {
            let _e224 = frame;
            if ((kMobileFast && ((kCarPassMode == 1i) || (kCarPassMode == 5i))) || (_e224.shadow_far_bias.z > 0.5f)) {
                {
                    let _e230 = dir_3;
                    let _e231 = frame;
                    let _e235 = dir_3;
                    let _e236 = frame;
                    let _e240 = dir_3;
                    let _e241 = frame;
                    gdir = vec3<f32>(dot(_e230, _e231.env_basis_x.xyz), dot(_e235, _e236.env_basis_y.xyz), dot(_e240, _e241.env_basis_z.xyz));
                    let _e247 = gdir;
                    let _e248 = lod_4;
                    let _e249 = textureSampleLevel(environment_tex, environment_smp, _e247, _e248);
                    let _e252 = sanitize_hdr(_e249.xyz, 32f);
                    return _e252;
                }
            }
            let _e253 = dir_3;
            let _e254 = lod_4;
            let _e255 = drive_env(_e253, _e254);
            let _e257 = sanitize_hdr(_e255, 32f);
            return _e257;
        }
    }
    let _e258 = dir_3;
    let _e259 = lod_4;
    let _e260 = textureSampleLevel(static_environment_tex, static_environment_smp, _e258, _e259);
    let _e262 = frame;
    let _e267 = sanitize_hdr((_e260.xyz * _e262.options.y), 32f);
    return _e267;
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
    let _e216 = p_11;
    let _e217 = c_7;
    d_1 = abs((_e216 - _e217));
    let _e222 = hh_1;
    let _e225 = hh_1;
    let _e226 = d_1;
    let _e231 = hw_1;
    let _e234 = hw_1;
    let _e235 = d_1;
    let _e237 = d_1;
    return ((1f - smoothstep((_e222 * 0.45f), _e225, _e226.y)) * (1f - smoothstep((_e231 * 0.72f), _e234, (_e235.x + (_e237.y * 0.75f)))));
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
    let _e216 = p_13;
    let _e217 = c_9;
    d_2 = abs((_e216 - _e217));
    let _e222 = hw_3;
    let _e225 = hw_3;
    let _e226 = d_2;
    let _e231 = hh_3;
    let _e234 = hh_3;
    let _e235 = d_2;
    let _e237 = d_2;
    return ((1f - smoothstep((_e222 * 0.45f), _e225, _e226.x)) * (1f - smoothstep((_e231 * 0.72f), _e234, (_e235.y + (_e237.x * 0.75f)))));
}

fn mfd_digit(p_14: vec2<f32>, digit: i32) -> f32 {
    var p_15: vec2<f32>;
    var digit_1: i32;
    var kMask: array<i32, 12> = array<i32, 12>(63i, 6i, 91i, 79i, 102i, 109i, 125i, 7i, 127i, 111i, 55i, 80i);
    var m: i32;
    var v_3: f32 = 0f;

    p_15 = p_14;
    digit_1 = digit;
    let _e226 = digit_1;
    let _e231 = kMask[clamp(_e226, 0i, 11i)];
    m = _e231;
    let _e235 = m;
    if ((_e235 & 1i) != 0i) {
        let _e240 = v_3;
        let _e241 = p_15;
        let _e247 = mfd_seg_h(_e241, vec2<f32>(0.5f, 0.88f), 0.34f, 0.075f);
        v_3 = max(_e240, _e247);
    }
    let _e249 = m;
    if ((_e249 & 2i) != 0i) {
        let _e254 = v_3;
        let _e255 = p_15;
        let _e261 = mfd_seg_v(_e255, vec2<f32>(0.84f, 0.69f), 0.09f, 0.21f);
        v_3 = max(_e254, _e261);
    }
    let _e263 = m;
    if ((_e263 & 4i) != 0i) {
        let _e268 = v_3;
        let _e269 = p_15;
        let _e275 = mfd_seg_v(_e269, vec2<f32>(0.84f, 0.31f), 0.09f, 0.21f);
        v_3 = max(_e268, _e275);
    }
    let _e277 = m;
    if ((_e277 & 8i) != 0i) {
        let _e282 = v_3;
        let _e283 = p_15;
        let _e289 = mfd_seg_h(_e283, vec2<f32>(0.5f, 0.12f), 0.34f, 0.075f);
        v_3 = max(_e282, _e289);
    }
    let _e291 = m;
    if ((_e291 & 16i) != 0i) {
        let _e296 = v_3;
        let _e297 = p_15;
        let _e303 = mfd_seg_v(_e297, vec2<f32>(0.16f, 0.31f), 0.09f, 0.21f);
        v_3 = max(_e296, _e303);
    }
    let _e305 = m;
    if ((_e305 & 32i) != 0i) {
        let _e310 = v_3;
        let _e311 = p_15;
        let _e317 = mfd_seg_v(_e311, vec2<f32>(0.16f, 0.69f), 0.09f, 0.21f);
        v_3 = max(_e310, _e317);
    }
    let _e319 = m;
    if ((_e319 & 64i) != 0i) {
        let _e324 = v_3;
        let _e325 = p_15;
        let _e331 = mfd_seg_h(_e325, vec2<f32>(0.5f, 0.5f), 0.34f, 0.075f);
        v_3 = max(_e324, _e331);
    }
    let _e333 = v_3;
    return _e333;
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
    let _e210 = frame;
    spd_n = clamp(_e210.cockpit_mfd.x, 0f, 1f);
    let _e217 = frame;
    rpm_n = clamp(_e217.cockpit_mfd.y, 0.08f, 1f);
    let _e224 = frame;
    fuel_n = clamp(_e224.cockpit_mfd.z, 0.05f, 1f);
    let _e231 = frame;
    boost_n = clamp(_e231.cockpit_mfd.w, 0f, 1f);
    let _e238 = frame;
    mfd_flags = u32((max(_e238.cockpit_mfd_ext.z, 0f) + 0.5f));
    let _e247 = mfd_flags;
    has_live = ((_e247 & 256u) != 0u);
    let _e253 = has_live;
    let _e255 = mfd_flags;
    is_metric = (!(_e253) || ((_e255 & 1u) != 0u));
    let _e262 = mfd_flags;
    warn_abs = ((_e262 & 2u) != 0u);
    let _e268 = mfd_flags;
    warn_tcs = ((_e268 & 4u) != 0u);
    let _e274 = mfd_flags;
    warn_hb = ((_e274 & 8u) != 0u);
    let _e280 = mfd_flags;
    ind_highbeam = ((_e280 & 16u) != 0u);
    let _e286 = mfd_flags;
    ind_turn_l = ((_e286 & 32u) != 0u);
    let _e292 = mfd_flags;
    ind_turn_r = ((_e292 & 64u) != 0u);
    let _e298 = mfd_flags;
    shift_led = ((_e298 & 128u) != 0u);
    let _e304 = muv_1;
    dc = (_e304 - vec2(0.5f));
    let _e309 = dc;
    let _e314 = dc;
    bg_glow = exp((-(dot((_e309 * vec2<f32>(1.4f, 2f)), (_e314 * vec2<f32>(1.4f, 2f)))) * 2.2f));
    let _e327 = muv_1;
    scan = (0.92f + (0.08f * sin((_e327.y * 140f))));
    let _e343 = bg_glow;
    let _e346 = scan;
    col = (mix(vec3<f32>(0.012f, 0.02f, 0.034f), vec3<f32>(0.032f, 0.068f, 0.115f), vec3(_e343)) * _e346);
    let _e349 = muv_1;
    let _e352 = muv_1;
    bx = min(_e349.x, (1f - _e352.x));
    let _e357 = muv_1;
    let _e360 = muv_1;
    by = min(_e357.y, (1f - _e360.y));
    let _e368 = bx;
    let _e369 = by;
    let _e374 = bx;
    let _e375 = by;
    frame_line = ((1f - smoothstep(0.012f, 0.028f, min(_e368, _e369))) * step(0.006f, min(_e374, _e375)));
    let _e380 = col;
    let _e385 = frame_line;
    col = (_e380 + ((vec3<f32>(0.1f, 0.34f, 0.52f) * _e385) * 0.65f));
    let _e393 = muv_1;
    let _e401 = muv_1;
    let _e405 = muv_1;
    div_top = (((1f - smoothstep(0.004f, 0.014f, abs((_e393.y - 0.72f)))) * step(0.05f, _e401.x)) * step(_e405.x, 0.95f));
    let _e414 = muv_1;
    let _e422 = muv_1;
    let _e426 = muv_1;
    div_bot = (((1f - smoothstep(0.004f, 0.014f, abs((_e414.y - 0.24f)))) * step(0.05f, _e422.x)) * step(_e426.x, 0.95f));
    let _e432 = col;
    let _e437 = div_top;
    let _e438 = div_bot;
    col = (_e432 + ((vec3<f32>(0.12f, 0.32f, 0.46f) * max(_e437, _e438)) * 0.55f));
    let _e444 = muv_1;
    let _e448 = muv_1;
    if ((_e444.y > 0.76f) && (_e448.y < 0.91f)) {
        {
            let _e453 = muv_1;
            let _e457 = muv_1;
            if ((_e453.x > 0.04f) && (_e457.x < 0.11f)) {
                {
                    let _e462 = muv_1;
                    let _e468 = muv_1;
                    ap = vec2<f32>(((_e462.x - 0.04f) / 0.07f), ((_e468.y - 0.76f) / 0.15f));
                    let _e476 = ap;
                    let _e483 = ap;
                    tri = step((abs((_e476.y - 0.5f)) * 1.4f), _e483.x);
                    let _e487 = col;
                    let _e488 = ind_turn_l;
                    if _e488 {
                        let _e493 = tri;
                        local_27 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e493) * 1.1f);
                    } else {
                        let _e501 = tri;
                        local_27 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e501);
                    }
                    let _e504 = local_27;
                    col = (_e487 + _e504);
                }
            } else {
                let _e506 = muv_1;
                let _e510 = muv_1;
                if ((_e506.x > 0.89f) && (_e510.x < 0.96f)) {
                    {
                        let _e515 = muv_1;
                        let _e521 = muv_1;
                        ap_1 = vec2<f32>(((_e515.x - 0.89f) / 0.07f), ((_e521.y - 0.76f) / 0.15f));
                        let _e529 = ap_1;
                        let _e537 = ap_1;
                        tri_1 = step((abs((_e529.y - 0.5f)) * 1.4f), (1f - _e537.x));
                        let _e542 = col;
                        let _e543 = ind_turn_r;
                        if _e543 {
                            let _e548 = tri_1;
                            local_28 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e548) * 1.1f);
                        } else {
                            let _e556 = tri_1;
                            local_28 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e556);
                        }
                        let _e559 = local_28;
                        col = (_e542 + _e559);
                    }
                } else {
                    let _e561 = muv_1;
                    let _e565 = muv_1;
                    if ((_e561.x > 0.12f) && (_e565.x < 0.88f)) {
                        {
                            let _e570 = muv_1;
                            tx = ((_e570.x - 0.12f) / 0.76f);
                            let _e577 = tx;
                            seg_f = (_e577 * 16f);
                            let _e581 = seg_f;
                            seg_idx = floor(_e581);
                            let _e584 = seg_f;
                            seg_loc = fract(_e584);
                            let _e588 = seg_loc;
                            let _e590 = seg_loc;
                            in_seg = (step(0.12f, _e588) * step(_e590, 0.88f));
                            let _e595 = seg_idx;
                            seg_t = ((_e595 + 0.5f) / 16f);
                            let _e603 = seg_t;
                            seg_h = mix(0.38f, 1f, _e603);
                            let _e606 = muv_1;
                            ty = ((_e606.y - 0.76f) / 0.15f);
                            let _e613 = in_seg;
                            let _e616 = ty;
                            let _e620 = ty;
                            let _e621 = seg_h;
                            if (((_e613 > 0.5f) && (_e616 >= 0f)) && (_e620 <= _e621)) {
                                {
                                    let _e624 = seg_t;
                                    let _e625 = rpm_n;
                                    lit_1 = (_e624 <= max(_e625, 0.12f));
                                    let _e630 = seg_t;
                                    if (_e630 > 0.84f) {
                                        local_30 = vec3<f32>(1.15f, 0.14f, 0.08f);
                                    } else {
                                        let _e637 = seg_t;
                                        if (_e637 > 0.68f) {
                                            local_29 = vec3<f32>(1.05f, 0.58f, 0.06f);
                                        } else {
                                            local_29 = vec3<f32>(0.24f, 0.86f, 1.08f);
                                        }
                                        let _e649 = local_29;
                                        local_30 = _e649;
                                    }
                                    let _e651 = local_30;
                                    seg_col = _e651;
                                    let _e653 = shift_led;
                                    if _e653 {
                                        {
                                            let _e656 = frame;
                                            pulse = (0.65f + (0.35f * sin((_e656.env_basis_x.w * 28f))));
                                            let _e665 = seg_col;
                                            let _e671 = pulse;
                                            seg_col = mix(_e665, vec3<f32>(1.25f, 0.12f, 0.1f), vec3((0.75f * _e671)));
                                            lit_1 = true;
                                        }
                                    }
                                    let _e676 = col;
                                    let _e677 = lit_1;
                                    if _e677 {
                                        let _e678 = seg_col;
                                        local_31 = (_e678 * 0.95f);
                                    } else {
                                        local_31 = vec3<f32>(0.04f, 0.08f, 0.11f);
                                    }
                                    let _e686 = local_31;
                                    col = (_e676 + _e686);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e688 = has_live;
    if _e688 {
        let _e689 = frame;
        local_32 = i32(clamp(floor((_e689.cockpit_mfd_ext.y + 0.5f)), 0f, 499f));
    } else {
        let _e699 = spd_n;
        local_32 = i32(clamp(floor(((_e699 * 260f) + 0.5f)), 0f, 499f));
    }
    let _e710 = local_32;
    spd_val = _e710;
    let _e712 = spd_val;
    d_h = ((_e712 / 100i) % 10i);
    let _e718 = spd_val;
    d_t = ((_e718 / 10i) % 10i);
    let _e724 = spd_val;
    d_o = (_e724 % 10i);
    let _e728 = muv_1;
    let _e732 = muv_1;
    let _e737 = muv_1;
    let _e742 = muv_1;
    if ((((_e728.y > 0.28f) && (_e732.y < 0.68f)) && (_e737.x > 0.08f)) && (_e742.x < 0.65f)) {
        {
            let _e747 = muv_1;
            ly = ((_e747.y - 0.32f) / 0.34f);
            let _e754 = ly;
            let _e757 = ly;
            if ((_e754 >= 0f) && (_e757 <= 1f)) {
                {
                    let _e765 = muv_1;
                    let _e769 = muv_1;
                    if ((_e765.x >= 0.1f) && (_e769.x <= 0.26f)) {
                        {
                            let _e774 = muv_1;
                            let _e780 = ly;
                            dp = vec2<f32>(((_e774.x - 0.1f) / 0.16f), _e780);
                            let _e783 = dp;
                            let _e785 = mfd_digit(_e783, 8i);
                            ghost = _e785;
                            let _e786 = d_h;
                            if (_e786 > 0i) {
                                let _e789 = dp;
                                let _e790 = d_h;
                                let _e791 = mfd_digit(_e789, _e790);
                                dig = _e791;
                            }
                        }
                    } else {
                        let _e792 = muv_1;
                        let _e796 = muv_1;
                        if ((_e792.x >= 0.28f) && (_e796.x <= 0.44f)) {
                            {
                                let _e801 = muv_1;
                                let _e807 = ly;
                                dp_1 = vec2<f32>(((_e801.x - 0.28f) / 0.16f), _e807);
                                let _e810 = dp_1;
                                let _e812 = mfd_digit(_e810, 8i);
                                ghost = _e812;
                                let _e813 = d_h;
                                let _e816 = d_t;
                                if ((_e813 > 0i) || (_e816 > 0i)) {
                                    let _e820 = dp_1;
                                    let _e821 = d_t;
                                    let _e822 = mfd_digit(_e820, _e821);
                                    dig = _e822;
                                }
                            }
                        } else {
                            let _e823 = muv_1;
                            let _e827 = muv_1;
                            if ((_e823.x >= 0.46f) && (_e827.x <= 0.62f)) {
                                {
                                    let _e832 = muv_1;
                                    let _e838 = ly;
                                    dp_2 = vec2<f32>(((_e832.x - 0.46f) / 0.16f), _e838);
                                    let _e841 = dp_2;
                                    let _e843 = mfd_digit(_e841, 8i);
                                    ghost = _e843;
                                    let _e844 = dp_2;
                                    let _e845 = d_o;
                                    let _e846 = mfd_digit(_e844, _e845);
                                    dig = _e846;
                                }
                            }
                        }
                    }
                    let _e847 = col;
                    let _e852 = ghost;
                    col = (_e847 + (vec3<f32>(0.025f, 0.05f, 0.07f) * _e852));
                    let _e855 = col;
                    let _e860 = dig;
                    col = (_e855 + ((vec3<f32>(0.76f, 0.94f, 1.05f) * _e860) * 1.15f));
                }
            } else {
                let _e865 = muv_1;
                let _e869 = muv_1;
                let _e874 = muv_1;
                let _e879 = muv_1;
                if ((((_e865.y > 0.285f) && (_e869.y < 0.312f)) && (_e874.x >= 0.44f)) && (_e879.x <= 0.62f)) {
                    {
                        let _e884 = col;
                        let _e885 = is_metric;
                        if _e885 {
                            local_33 = vec3<f32>(0.16499999f, 0.54f, 0.7125f);
                        } else {
                            local_33 = vec3<f32>(0.7125f, 0.555f, 0.27f);
                        }
                        let _e907 = local_33;
                        col = (_e884 + _e907);
                    }
                }
            }
        }
    }
    let _e909 = muv_1;
    let _e913 = muv_1;
    let _e918 = muv_1;
    let _e923 = muv_1;
    if ((((_e909.y > 0.28f) && (_e913.y < 0.68f)) && (_e918.x > 0.7f)) && (_e923.x < 0.92f)) {
        {
            let _e928 = muv_1;
            let _e934 = muv_1;
            gp = vec2<f32>(((_e928.x - 0.7f) / 0.22f), ((_e934.y - 0.28f) / 0.4f));
            let _e945 = gp;
            let _e948 = gp;
            let _e952 = gp;
            let _e955 = gp;
            g_box = (1f - smoothstep(0.04f, 0.09f, min(min(_e945.x, (1f - _e948.x)), min(_e952.y, (1f - _e955.y)))));
            let _e963 = shift_led;
            if _e963 {
                local_34 = vec3<f32>(1.15f, 0.12f, 0.08f);
            } else {
                local_34 = vec3<f32>(0.85f, 0.2f, 0.08f);
            }
            let _e973 = local_34;
            box_col = _e973;
            let _e975 = col;
            let _e976 = box_col;
            let _e977 = g_box;
            col = (_e975 + ((_e976 * _e977) * 0.55f));
            let _e982 = has_live;
            if _e982 {
                let _e983 = frame;
                local_35 = i32(round(_e983.cockpit_mfd_ext.x));
            } else {
                local_35 = 0i;
            }
            let _e990 = local_35;
            raw_gear = _e990;
            let _e992 = raw_gear;
            if (_e992 < 0i) {
                local_37 = 11i;
            } else {
                let _e996 = raw_gear;
                if (_e996 == 0i) {
                    local_36 = 10i;
                } else {
                    let _e1000 = raw_gear;
                    local_36 = clamp(_e1000, 1i, 9i);
                }
                let _e1005 = local_36;
                local_37 = _e1005;
            }
            let _e1007 = local_37;
            gear_glyph = _e1007;
            let _e1009 = gp;
            dp_3 = clamp(((_e1009 - vec2<f32>(0.16f, 0.12f)) / vec2<f32>(0.68f, 0.76f)), vec2(0f), vec2(1f));
            let _e1024 = gp;
            let _e1028 = gp;
            let _e1033 = gp;
            let _e1038 = gp;
            if ((((_e1024.x > 0.16f) && (_e1028.x < 0.84f)) && (_e1033.y > 0.12f)) && (_e1038.y < 0.88f)) {
                {
                    let _e1043 = dp_3;
                    let _e1044 = gear_glyph;
                    let _e1045 = mfd_digit(_e1043, _e1044);
                    gd = _e1045;
                    let _e1047 = raw_gear;
                    if (_e1047 < 0i) {
                        local_38 = vec3<f32>(1.1f, 0.82f, 0.18f);
                    } else {
                        local_38 = vec3<f32>(1.15f, 0.34f, 0.1f);
                    }
                    let _e1059 = local_38;
                    gcol = _e1059;
                    let _e1061 = col;
                    let _e1062 = gcol;
                    let _e1063 = gd;
                    col = (_e1061 + ((_e1062 * _e1063) * 1.25f));
                }
            }
        }
    }
    let _e1068 = muv_1;
    let _e1072 = muv_1;
    if ((_e1068.y > 0.13f) && (_e1072.y < 0.2f)) {
        {
            let _e1077 = muv_1;
            let _e1081 = muv_1;
            if ((_e1077.x > 0.08f) && (_e1081.x < 0.46f)) {
                {
                    let _e1086 = muv_1;
                    fx = ((_e1086.x - 0.08f) / 0.38f);
                    let _e1093 = col;
                    let _e1094 = fx;
                    let _e1095 = fuel_n;
                    if (_e1094 <= _e1095) {
                        local_39 = vec3<f32>(0.135f, 0.585f, 0.315f);
                    } else {
                        local_39 = vec3<f32>(0.03f, 0.06f, 0.08f);
                    }
                    let _e1112 = local_39;
                    col = (_e1093 + _e1112);
                }
            } else {
                let _e1114 = muv_1;
                let _e1118 = muv_1;
                if ((_e1114.x > 0.54f) && (_e1118.x < 0.92f)) {
                    {
                        let _e1123 = muv_1;
                        px = ((_e1123.x - 0.54f) / 0.38f);
                        let _e1130 = boost_n;
                        let _e1131 = rpm_n;
                        bar = max(_e1130, (_e1131 * 0.75f));
                        let _e1136 = col;
                        let _e1137 = px;
                        let _e1138 = bar;
                        if (_e1137 <= _e1138) {
                            local_40 = vec3<f32>(0.78400004f, 0.49600002f, 0.112f);
                        } else {
                            local_40 = vec3<f32>(0.03f, 0.06f, 0.08f);
                        }
                        let _e1155 = local_40;
                        col = (_e1136 + _e1155);
                    }
                }
            }
        }
    } else {
        let _e1157 = muv_1;
        let _e1161 = muv_1;
        if ((_e1157.y > 0.05f) && (_e1161.y < 0.11f)) {
            {
                let _e1166 = muv_1;
                let _e1170 = muv_1;
                if ((_e1166.x > 0.1f) && (_e1170.x < 0.26f)) {
                    {
                        let _e1175 = col;
                        let _e1176 = warn_abs;
                        if _e1176 {
                            local_41 = vec3<f32>(1.0925f, 0.684f, 0.076f);
                        } else {
                            local_41 = vec3<f32>(0.03f, 0.04f, 0.05f);
                        }
                        let _e1192 = local_41;
                        col = (_e1175 + _e1192);
                    }
                } else {
                    let _e1194 = muv_1;
                    let _e1198 = muv_1;
                    if ((_e1194.x > 0.32f) && (_e1198.x < 0.48f)) {
                        {
                            let _e1203 = col;
                            let _e1204 = warn_tcs;
                            if _e1204 {
                                local_42 = vec3<f32>(1.0925f, 0.62700003f, 0.056999996f);
                            } else {
                                local_42 = vec3<f32>(0.03f, 0.04f, 0.05f);
                            }
                            let _e1220 = local_42;
                            col = (_e1203 + _e1220);
                        }
                    } else {
                        let _e1222 = muv_1;
                        let _e1226 = muv_1;
                        if ((_e1222.x > 0.54f) && (_e1226.x < 0.7f)) {
                            {
                                let _e1231 = col;
                                let _e1232 = warn_hb;
                                if _e1232 {
                                    local_43 = vec3<f32>(1.26f, 0.12599999f, 0.105f);
                                } else {
                                    local_43 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                }
                                let _e1248 = local_43;
                                col = (_e1231 + _e1248);
                            }
                        } else {
                            let _e1250 = muv_1;
                            let _e1254 = muv_1;
                            if ((_e1250.x > 0.76f) && (_e1254.x < 0.92f)) {
                                {
                                    let _e1259 = col;
                                    let _e1260 = ind_highbeam;
                                    if _e1260 {
                                        local_44 = vec3<f32>(0.189f, 0.60899997f, 1.4175f);
                                    } else {
                                        local_44 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                    }
                                    let _e1276 = local_44;
                                    col = (_e1259 + _e1276);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1278 = col;
    return _e1278;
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
    let _e222 = d_4;
    if (_e222 < 12f) {
        let _e225 = colour_1;
        return _e225;
    }
    let _e233 = frame;
    if (_e233.sun_color.w >= 0f) {
        {
            let _e238 = frame;
            fog_start = _e238.fog_color.w;
            let _e242 = frame;
            fog_dens = max(_e242.fog_params.x, 0f);
            let _e249 = d_4;
            let _e250 = fog_start;
            let _e255 = fog_dens;
            fog_dist = (1f - exp2((-(max((_e249 - _e250), 0f)) * _e255)));
            let _e260 = view_dir_1;
            vd_hp = _e260;
            let _e262 = up_2;
            up_hp = _e262;
            let _e264 = vd_hp;
            let _e265 = up_hp;
            let _e267 = d_4;
            let _e269 = frame;
            world_y = ((dot(_e264, _e265) * _e267) + _e269.car_light_bot.w);
            let _e274 = frame;
            let _e277 = frame;
            h_span = max((_e274.fog_params.z - _e277.fog_params.y), 1f);
            let _e284 = world_y;
            let _e285 = frame;
            let _e289 = h_span;
            h_u = f32(clamp(((_e284 - _e285.fog_params.y) / _e289), 0f, 1f));
            let _e296 = h_u;
            let _e297 = h_u;
            let _e301 = h_u;
            h_smooth = ((_e296 * _e297) * (3f - (2f * _e301)));
            let _e306 = fog_dist;
            let _e308 = h_smooth;
            let _e309 = frame;
            fog_amt = clamp((_e306 * (1f - (_e308 * _e309.fog_params.w))), 0f, 1f);
            let _e318 = fog_amt;
            let _e321 = d_4;
            fog_amt = max(_e318, smoothstep(6500f, 11500f, _e321));
            let _e324 = d_4;
            sc_dist = clamp((_e324 / 6000f), 0f, 1f);
            let _e331 = frame;
            fog_col = _e331.fog_color.xyz;
            let _e335 = fog_amt;
            let _e338 = sc_dist;
            if (!(kMobileFast) || ((_e335 > 0.02f) && (_e338 > 0.02f))) {
                {
                    let _e343 = view_dir_1;
                    let _e344 = sun_2;
                    let _e349 = frame;
                    sc_ang = pow(clamp(dot(_e343, _e344), 0f, 1f), max(_e349.fog_scatter.w, 1f));
                    let _e356 = fog_col;
                    let _e357 = frame;
                    let _e360 = sc_dist;
                    let _e361 = sc_ang;
                    fog_col = mix(_e356, _e357.fog_scatter.xyz, vec3((_e360 * _e361)));
                }
            }
        }
    } else {
        {
            let _e367 = d_4;
            fog_amt = (0.78f * (1f - exp((-(max((_e367 - 60f), 0f)) / 1400f))));
            let _e378 = view_dir_1;
            let _e379 = sun_2;
            sc_ang_1 = pow(clamp(dot(_e378, _e379), 0f, 1f), 6f);
            let _e395 = sc_ang_1;
            fog_col = mix(vec3<f32>(0.46f, 0.54f, 0.66f), vec3<f32>(0.95f, 0.85f, 0.68f), vec3((_e395 * 0.5f)));
        }
    }
    let _e400 = is_additive_1;
    if _e400 {
        let _e401 = colour_1;
        let _e403 = fog_amt;
        return (_e401 * (1f - _e403));
    }
    let _e406 = colour_1;
    let _e408 = fog_amt;
    let _e411 = fog_amt;
    let _e412 = fog_col;
    let _e414 = alpha_w_1;
    return ((_e406 * (1f - _e408)) + ((_e411 * _e412) * _e414));
}

fn main_1() {
    var klass: u32;
    var flags: u32;
    var draw_tint: vec4<f32>;
    var tex1_: vec3<f32>;
    var opacity: f32;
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
    var local_49: f32;
    var cf_scale: f32;
    var local_50: vec2<f32>;
    var cf_uv_tex: vec2<f32>;
    var local_51: vec2<f32>;
    var uv1_s: vec2<f32>;
    var to_eye_car: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var local_52: f32;
    var flip_n: f32;
    var n_smooth: vec3<f32>;
    var n_6: vec3<f32>;
    var T_frame: vec3<f32> = vec3<f32>(1f, 0f, 0f);
    var B_frame: vec3<f32> = vec3<f32>(0f, 0f, 1f);
    var need_tb_nm: bool;
    var local_53: vec3<f32>;
    var up_ref: vec3<f32>;
    var T_fb: vec3<f32>;
    var B_fb: vec3<f32>;
    var local_54: vec2<f32>;
    var local_55: vec2<f32>;
    var nm_uv: vec2<f32>;
    var nm_xy: vec2<f32>;
    var local_56: f32;
    var local_57: f32;
    var nm_strength: f32;
    var nz: f32;
    var r: vec3<f32>;
    var nv: f32;
    var local_58: vec3<f32>;
    var base: vec3<f32>;
    var reflectivity: f32 = 0.04f;
    var gloss: f32 = 0.3f;
    var metal: f32 = 0f;
    var diffuse_scale: f32 = 1f;
    var alpha_2: f32 = 1f;
    var emissive: vec3<f32> = vec3(0f);
    var flake_boost: f32 = 0f;
    var is_clearcoat: bool = false;
    var coat_uses_smooth_normal: bool = false;
    var is_matte_paint: bool = false;
    var is_factory_matte: bool = false;
    var is_fading_spoke: bool = false;
    var coat_mask: f32 = 1f;
    var paint_metallic: f32 = 0f;
    var paint_scale: f32 = 1f;
    var glass_crack_vein: f32 = 0f;
    var paint_col: vec3<f32>;
    var is_inst_paint: bool;
    var local_59: f32;
    var inst_fin_enc: f32;
    var use_reg: bool;
    var local_60: vec4<f32>;
    var reg_fin: vec4<f32>;
    var local_61: vec4<f32>;
    var reg_tt: vec4<f32>;
    var local_62: i32;
    var local_63: i32;
    var local_64: i32;
    var local_65: i32;
    var local_66: i32;
    var local_67: i32;
    var local_68: i32;
    var local_69: i32;
    var local_70: i32;
    var finish: i32;
    var xml_paint_scale: f32;
    var use_matte_ubo: bool;
    var local_71: f32;
    var m_fidx: f32;
    var local_72: f32;
    var m_fscl: f32;
    var local_73: f32;
    var m_cube: f32;
    var m_f0_: f32;
    var local_74: f32;
    var m_p2_: f32;
    var sin2_t: f32;
    var cos_t: f32;
    var tt_scale: f32;
    var tt_bias: f32;
    var tt_pow: f32;
    var fres: f32;
    var an_c: vec3<f32>;
    var local_75: vec2<f32>;
    var local_76: vec2<f32>;
    var cuv: vec2<f32>;
    var cf_uv: vec2<f32>;
    var cf_tex: vec4<f32>;
    var cf_nm: vec2<f32>;
    var cf_nz: f32;
    var wuv: vec2<f32>;
    var weave: f32;
    var ring: f32;
    var c1_: f32;
    var c2_: f32;
    var dark_c: vec3<f32>;
    var mid_c: vec3<f32>;
    var local_77: vec3<f32>;
    var local_78: vec3<f32>;
    var m_scale: f32;
    var m_pow: f32;
    var m_bias: f32;
    var m_t: f32;
    var inst_flop: vec3<f32>;
    var m_t_1: f32;
    var local_79: vec3<f32>;
    var texel: vec3<f32>;
    var liv: vec4<f32>;
    var mask_a: f32;
    var is_red_1: bool;
    var is_amber_1: bool;
    var opacity_1: f32;
    var local_80: vec3<f32>;
    var lens_tex_1: vec3<f32>;
    var local_81: vec3<f32>;
    var local_82: vec3<f32>;
    var trans_1: vec3<f32>;
    var local_83: f32;
    var local_84: f32;
    var local_85: f32;
    var local_86: f32;
    var is_windshield: bool;
    var is_instrument_glass: bool;
    var cockpit_interior_glass: bool;
    var local_87: f32;
    var raw_wtint: f32;
    var local_88: f32;
    var local_89: f32;
    var wtint: f32;
    var local_90: f32;
    var local_91: f32;
    var local_92: f32;
    var local_93: f32;
    var win_dmg: f32 = 0f;
    var guv: vec2<f32>;
    var gt: vec4<f32>;
    var tempered: bool;
    var crack_rgb: f32;
    var spider_uv: vec2<f32>;
    var sp: vec3<f32>;
    var dmg_vis: f32;
    var vein: f32;
    var local_94: vec3<f32>;
    var lamp_emissive: bool;
    var local_95: f32;
    var local_96: f32;
    var local_97: f32;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_98: f32;
    var local_99: f32;
    var local_100: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_101: f32;
    var local_102: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var gauge_night_atten: f32;
    var local_103: f32;
    var needle_emit: f32;
    var local_104: f32;
    var local_105: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_106: f32;
    var mfd_gain: f32;
    var local_107: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_108: vec3<f32>;
    var mark: vec3<f32>;
    var local_109: f32;
    var dial_emit: f32;
    var local_110: f32;
    var local_111: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_112: vec3<f32>;
    var tyre_dirt_amt: f32 = 0f;
    var td_bits: u32;
    var local_113: f32;
    var mud_n: f32;
    var mud: f32;
    var local_114: vec3<f32>;
    var local_115: vec3<f32>;
    var local_116: vec3<f32>;
    var local_117: vec3<f32>;
    var local_118: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_119: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var is_brake_or_hub: bool;
    var is_rim_painted: bool;
    var local_120: vec3<f32>;
    var rim_paint: vec3<f32>;
    var wblur: f32;
    var blur_vis: f32;
    var local_121: vec4<f32>;
    var btex: vec4<f32>;
    var bluma: f32;
    var luma_ao: f32;
    var duv_1: vec2<f32>;
    var acc: vec3<f32>;
    var span: f32;
    var k_1: i32 = -3i;
    var a_3: f32;
    var ca: f32;
    var sa: f32;
    var ruv: vec2<f32>;
    var s0_1: vec4<f32>;
    var sluma: f32;
    var local_122: f32;
    var wblur_1: f32;
    var blur_vis_1: f32;
    var local_123: vec4<f32>;
    var btex_1: vec4<f32>;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_4: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_124: vec3<f32>;
    var local_125: f32;
    var cf_weave: f32;
    var local_126: f32;
    var local_127: f32;
    var local_128: f32;
    var local_129: vec3<f32>;
    var local_130: vec3<f32>;
    var local_131: vec3<f32>;
    var ao_r: vec3<f32>;
    var local_132: vec3<f32>;
    var ao: vec3<f32>;
    var local_133: vec3<f32>;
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
    var local_134: f32;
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
    var ext_cabin: bool;
    var local_135: f32;
    var key: vec3<f32>;
    var h_6: vec3<f32>;
    var nh_3: f32;
    var ndl: f32;
    var diffuse_light: vec3<f32> = vec3(0f);
    var direct_col: vec3<f32> = vec3(0f);
    var dyn_spec_coat: vec3<f32> = vec3(0f);
    var dyn_spec_std: vec3<f32> = vec3(0f);
    var lit_2: f32 = 1f;
    var sun_hemi: f32 = 1f;
    var occ_refl: f32;
    var up_3: vec3<f32> = vec3<f32>(0f, 1f, 0f);
    var local_136: vec3<f32>;
    var local_137: vec3<f32>;
    var local_138: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_139: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_140: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_141: vec3<f32>;
    var world_gnd_bounce: vec3<f32>;
    var local_142: f32;
    var shadow_scale: f32;
    var fast_car_sh: bool;
    var local_143: f32;
    var raw_lit: f32;
    var term_w: f32;
    var sh_t: f32;
    var sh_amb_tint: vec3<f32>;
    var skip_inst_glass_lights: bool;
    var local_144: i32;
    var local_145: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_146: f32;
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
    var local_147: i32;
    var dyn_cap: i32;
    var dyn_count: i32;
    var dyn_diff: vec3<f32> = vec3(0f);
    var std_pow: f32;
    var local_148: f32;
    var day_sun_k: f32;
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
    var raw_lc: vec3<f32>;
    var is_red_brake: bool;
    var local_149: f32;
    var dyn_day_atten: f32;
    var lcol: vec3<f32>;
    var spec_s: f32;
    var H_l: vec3<f32>;
    var nh_l: f32;
    var local_150: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo: f32 = 0.338f;
    var u_hi: f32 = 0.662f;
    var mir_mode: u32;
    var u_loc: f32 = 0.5f;
    var v_loc: f32 = 0.5f;
    var muv_3: vec2<f32>;
    var cov_occ: f32;
    var cov_refl: vec3<f32>;
    var cov_spec: vec3<f32>;
    var F_cov: f32;
    var local_151: f32;
    var lens_ps: f32;
    var lens_diff: vec3<f32>;
    var cov_emit: vec3<f32> = vec3(0f);
    var peak_1: f32;
    var lens_detail_1: f32;
    var ang_1: f32;
    var local_152: f32;
    var is_red_2: bool;
    var is_amber_2: bool;
    var F_cov_1: f32;
    var local_153: vec3<f32>;
    var local_154: vec3<f32>;
    var lens_diff_1: vec3<f32>;
    var cockpit_interior_glass_1: bool;
    var drive_ext_glass: bool;
    var local_155: f32;
    var F_glass: f32;
    var local_156: f32;
    var local_157: f32;
    var glass_refl_damp: f32;
    var raw_glass_env: vec3<f32>;
    var glass_occ: f32;
    var glass_refl: vec3<f32>;
    var local_158: f32;
    var sun_glass_spec: vec3<f32>;
    var glass_spec: vec3<f32>;
    var crack_scatter: vec3<f32>;
    var local_159: f32;
    var glass_premul: f32;
    var local_160: f32;
    var local_161: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_162: vec2<f32>;
    var local_163: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var p_fidx: f32 = 1.55f;
    var p_fscl: f32 = 0.9f;
    var p_cube: f32 = 1f;
    var local_164: f32;
    var f0_ratio: f32;
    var local_165: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var local_166: f32;
    var coat_fres_v: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var up_coat: f32;
    var local_167: f32;
    var local_168: f32;
    var coat_env_scale: f32;
    var local_169: f32;
    var local_170: f32;
    var coat_env_lod: f32;
    var coat_refl: vec3<f32>;
    var local_171: f32;
    var local_172: f32;
    var coat_rough: f32;
    var coat_spec_scale: f32;
    var coat_ggx: f32;
    var local_173: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var paint_drive_atten: f32 = 1f;
    var lower_ao: f32;
    var sun_face: f32;
    var basecoat: vec3<f32>;
    var local_174: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_175: vec4<f32>;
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
    var local_176: vec3<f32>;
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
    var local_177: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_178: f32;
    var rear_h: f32;
    var local_179: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_180: f32;
    var local_181: f32;
    var local_182: f32;
    var local_183: vec3<f32>;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_184: f32;
    var local_185: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var local_186: vec3<f32>;
    var tyre_env: vec3<f32>;
    var is_add_pass: bool;
    var local_187: f32;
    var haze_alpha: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_188: f32;
    var local_189: f32;
    var local_190: f32;
    var encoded_rgb: vec3<f32>;

    let _e208 = draw;
    klass = u32(round(_e208.params.x));
    let _e214 = draw;
    flags = u32(round(_e214.params.y));
    let _e220 = draw;
    draw_tint = _e220.tint;
    if (kCarPassMode == 2i) {
        {
            let _e225 = flags;
            let _e229 = draw;
            if (((_e225 & kFlagSlot1_) != 0u) && (_e229.params.w > 0.01f)) {
                {
                    let _e235 = v_uv0_1;
                    let _e236 = textureSample(slot1_tex, slot1_smp, _e235);
                    tex1_ = _e236.xyz;
                    let _e239 = draw;
                    opacity = clamp(_e239.params.w, 0f, 1f);
                    let _e246 = tex1_;
                    let _e249 = opacity;
                    let _e256 = clamp((_e246 * mix(1f, 0.28f, _e249)), vec3(0.02f), vec3(1f));
                    out_color = vec4<f32>(_e256.x, _e256.y, _e256.z, 1f);
                    return;
                }
            } else {
                {
                    let _e262 = flags;
                    if ((_e262 & kFlagSlot1_) != 0u) {
                        let _e268 = v_uv0_1;
                        let _e269 = textureSample(slot1_tex, slot1_smp, _e268);
                        local_45 = mix(vec3(1f), _e269.xyz, vec3(0.25f));
                    } else {
                        local_45 = vec3(1f);
                    }
                    let _e277 = local_45;
                    lens_tex = _e277;
                    let _e279 = draw_tint;
                    let _e283 = draw_tint;
                    is_red = ((_e279.x > 0.15f) && (_e283.y < 0.05f));
                    let _e289 = draw_tint;
                    let _e293 = draw_tint;
                    let _e298 = draw_tint;
                    is_amber = (((_e289.x > 0.35f) && (_e293.y > 0.1f)) && (_e298.z < 0.05f));
                    let _e304 = is_red;
                    if _e304 {
                        local_47 = vec3<f32>(0.62f, 0.06f, 0.04f);
                    } else {
                        let _e309 = is_amber;
                        if _e309 {
                            local_46 = vec3<f32>(0.76f, 0.38f, 0.06f);
                        } else {
                            local_46 = vec3<f32>(0.88f, 0.9f, 0.93f);
                        }
                        let _e319 = local_46;
                        local_47 = _e319;
                    }
                    let _e321 = local_47;
                    trans = _e321;
                    let _e323 = trans;
                    let _e324 = lens_tex;
                    let _e330 = clamp((_e323 * _e324), vec3(0.03f), vec3(1f));
                    out_color = vec4<f32>(_e330.x, _e330.y, _e330.z, 1f);
                    return;
                }
            }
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
            let _e369 = frame;
            stripe_rgb = _e369.stripe.xyz;
            let _e373 = draw;
            submat = u32((max(_e373.params.z, 0f) + 0.5f));
            let _e382 = kIsInstPass;
            let _e383 = kIsPlayerDrive;
            let _e385 = flags;
            if (_e382 || (!(_e383) && ((_e385 & kFlagInstanced) != 0u))) {
                {
                    let _e391 = v_instance_1;
                    let _e393 = global.car_instances[_e391];
                    stripe_rgb = _e393.stripe.xyz;
                    let _e396 = flags;
                    ch = ((_e396 >> 14u) & 31u);
                    let _e402 = ch;
                    let _e405 = ch;
                    if ((_e402 > 0u) && (_e405 < 30u)) {
                        {
                            let _e409 = ch;
                            let _e410 = v_instance_1;
                            let _e414 = global.car_instances[_e410].lamp_rgb[_e409];
                            lrgb = _e414.xyz;
                            let _e417 = lrgb;
                            let _e419 = lrgb;
                            let _e421 = lrgb;
                            if (max(_e417.x, max(_e419.y, _e421.z)) > 0.0001f) {
                                {
                                    let _e427 = draw_tint;
                                    let _e429 = lrgb;
                                    draw_tint.x = _e429.x;
                                    draw_tint.y = _e429.y;
                                    draw_tint.z = _e429.z;
                                    let _e436 = flags;
                                    flags = (_e436 | kFlagLampEmissive);
                                }
                            }
                        }
                    }
                }
            }
            let _e438 = kIsGlassAdd;
            let _e439 = flags;
            if (_e438 || ((_e439 & kFlagNoSlot0_) != 0u)) {
                local_48 = vec4<f32>(1f, 1f, 1f, 0f);
            } else {
                let _e449 = v_uv0_1;
                let _e450 = textureSample(slot0_tex, slot0_smp, _e449);
                local_48 = _e450;
            }
            let _e452 = local_48;
            t0_ = _e452;
            let _e457 = submat;
            if (_e457 == 25u) {
                local_49 = 1f;
            } else {
                local_49 = 1.5f;
            }
            let _e463 = local_49;
            cf_scale = _e463;
            let _e465 = flags;
            if ((_e465 & kFlagNormalUv1_) != 0u) {
                let _e469 = v_uv1_1;
                local_50 = _e469;
            } else {
                let _e470 = v_uv0_1;
                local_50 = _e470;
            }
            let _e472 = local_50;
            let _e473 = cf_scale;
            cf_uv_tex = (_e472 * _e473);
            let _e476 = kIsGlassAdd;
            let _e478 = draw;
            let _e484 = flags;
            if ((!(_e476) || (_e478.params.w > 0.01f)) && ((_e484 & kFlagSlot1_) != 0u)) {
                {
                    let _e489 = kAllowOpaqueMats;
                    let _e490 = klass;
                    if (_e489 && (_e490 == kCarbon)) {
                        let _e493 = cf_uv_tex;
                        local_51 = _e493;
                    } else {
                        let _e494 = v_uv0_1;
                        local_51 = _e494;
                    }
                    let _e496 = local_51;
                    uv1_s = _e496;
                    let _e498 = uv1_s;
                    let _e499 = textureSample(slot1_tex, slot1_smp, _e498);
                    t1_ = _e499;
                }
            }
            let _e500 = frame;
            let _e503 = v_position_1;
            to_eye_car = (_e500.eye.xyz - _e503);
            let _e506 = to_eye_car;
            eye_dist = length(_e506);
            let _e509 = to_eye_car;
            let _e510 = eye_dist;
            view = vec3<f32>((_e509 / vec3(max(_e510, 0.0001f))));
            let _e517 = v_normal_1;
            let _e522 = safe_unit(_e517, vec3<f32>(0f, 1f, 0f));
            n_geom = _e522;
            let _e524 = n_geom;
            let _e525 = view;
            if (dot(_e524, _e525) < 0f) {
                local_52 = -1f;
            } else {
                local_52 = 1f;
            }
            let _e533 = local_52;
            flip_n = _e533;
            let _e535 = n_geom;
            let _e536 = flip_n;
            n_smooth = (_e535 * _e536);
            let _e539 = n_smooth;
            n_6 = _e539;
            let _e551 = flags;
            let _e555 = kIsInstPass;
            need_tb_nm = (((_e551 & kFlagNormalMap) != 0u) && !((kMobileFast && _e555)));
            let _e560 = kAllowOpaqueMats;
            let _e561 = kIsInstPass;
            let _e565 = need_tb_nm;
            let _e566 = klass;
            let _e570 = kIsInstPass;
            let _e572 = flags;
            let _e580 = klass;
            let _e583 = klass;
            let _e585 = submat;
            let _e588 = submat;
            if ((_e560 && !((kMobileFast && _e561))) && (((_e565 || ((_e566 == kPaint) && ((!(kMobileFast) && kEnableCarDetail) || (!(_e570) && ((_e572 & kFlagCarbonTex) != 0u))))) || (_e580 == kCarbon)) || ((_e583 == kRim) && ((_e585 == 3u) || (_e588 == 13u))))) {
                {
                    let _e595 = n_6;
                    if (abs(_e595.y) < 0.95f) {
                        local_53 = vec3<f32>(0f, 1f, 0f);
                    } else {
                        local_53 = vec3<f32>(1f, 0f, 0f);
                    }
                    let _e609 = local_53;
                    up_ref = _e609;
                    let _e611 = up_ref;
                    let _e612 = n_6;
                    let _e618 = safe_unit(cross(_e611, _e612), vec3<f32>(1f, 0f, 0f));
                    T_fb = _e618;
                    let _e620 = n_6;
                    let _e621 = T_fb;
                    B_fb = cross(_e620, _e621);
                    let _e624 = v_tangent_1;
                    let _e625 = v_tangent_1;
                    let _e629 = v_bitangent_1;
                    let _e630 = v_bitangent_1;
                    if ((dot(_e624, _e625) > 0.0001f) && (dot(_e629, _e630) > 0.0001f)) {
                        {
                            let _e635 = v_tangent_1;
                            let _e636 = n_6;
                            let _e637 = v_tangent_1;
                            let _e638 = n_6;
                            let _e642 = T_fb;
                            let _e643 = safe_unit((_e635 - (_e636 * dot(_e637, _e638))), _e642);
                            T_frame = _e643;
                            let _e644 = v_bitangent_1;
                            let _e645 = n_6;
                            let _e646 = v_bitangent_1;
                            let _e647 = n_6;
                            let _e651 = B_fb;
                            let _e652 = safe_unit((_e644 - (_e645 * dot(_e646, _e647))), _e651);
                            B_frame = _e652;
                        }
                    } else {
                        {
                            let _e653 = T_fb;
                            T_frame = _e653;
                            let _e654 = B_fb;
                            B_frame = _e654;
                        }
                    }
                }
            }
            let _e655 = kAllowOpaqueMats;
            let _e658 = need_tb_nm;
            if ((_e655 && !(kEnvProbe)) && _e658) {
                {
                    let _e660 = klass;
                    if (_e660 == kCarbon) {
                        let _e662 = cf_uv_tex;
                        local_55 = _e662;
                    } else {
                        let _e663 = flags;
                        if ((_e663 & kFlagNormalUv1_) != 0u) {
                            let _e667 = v_uv1_1;
                            local_54 = _e667;
                        } else {
                            let _e668 = v_uv0_1;
                            local_54 = _e668;
                        }
                        let _e670 = local_54;
                        local_55 = _e670;
                    }
                    let _e672 = local_55;
                    nm_uv = _e672;
                    let _e674 = nm_uv;
                    let _e675 = textureSample(normal_map_tex, normal_map_smp, _e674);
                    nm_xy = ((_e675.xy * 2f) - vec2(1f));
                    let _e683 = klass;
                    if (_e683 == kInterior) {
                        local_57 = 0.5f;
                    } else {
                        let _e686 = klass;
                        if (_e686 == kTyre) {
                            local_56 = 1.15f;
                        } else {
                            local_56 = 1f;
                        }
                        let _e691 = local_56;
                        local_57 = _e691;
                    }
                    let _e693 = local_57;
                    nm_strength = _e693;
                    let _e695 = nm_xy;
                    let _e696 = nm_strength;
                    nm_xy = (_e695 * _e696);
                    let _e699 = nm_xy;
                    let _e700 = nm_xy;
                    nz = sqrt(max((1f - dot(_e699, _e700)), 0.04f));
                    let _e707 = T_frame;
                    let _e708 = nm_xy;
                    let _e711 = B_frame;
                    let _e712 = nm_xy;
                    let _e716 = n_6;
                    let _e717 = nz;
                    n_6 = normalize((((_e707 * _e708.x) + (_e711 * _e712.y)) + (_e716 * _e717)));
                }
            }
            let _e721 = view;
            let _e723 = n_6;
            r = reflect(-(_e721), _e723);
            let _e726 = n_6;
            let _e727 = view;
            nv = clamp(dot(_e726, _e727), 0f, 1f);
            let _e733 = flags;
            if ((_e733 & kFlagFlat) != 0u) {
                let _e737 = draw_tint;
                local_58 = _e737.xyz;
            } else {
                let _e739 = t0_;
                local_58 = _e739.xyz;
            }
            let _e742 = local_58;
            base = _e742;
            let _e777 = kAllowOpaqueMats;
            let _e778 = flags;
            if (_e777 && ((_e778 & kFlagGrille) != 0u)) {
                {
                    let _e783 = flags;
                    if ((_e783 & kFlagCutout) != 0u) {
                        {
                            let _e787 = t1_;
                            if (_e787.w < 0.35f) {
                                discard;
                            }
                            let _e791 = t1_;
                            alpha_2 = _e791.w;
                        }
                    }
                    let _e793 = t1_;
                    base = _e793.xyz;
                }
            }
            let _e795 = kAllowOpaqueMats;
            let _e796 = klass;
            if (_e795 && (_e796 == kPaint)) {
                {
                    let _e799 = draw_tint;
                    paint_col = _e799.xyz;
                    let _e802 = kIsInstPass;
                    let _e803 = flags;
                    is_inst_paint = (_e802 || ((_e803 & kFlagInstanced) != 0u));
                    let _e809 = is_inst_paint;
                    let _e811 = v_instance_1;
                    let _e815 = global.car_instances[_e811].lamp_rgb[0];
                    if (_e809 && (_e815.w > 0.5f)) {
                        {
                            let _e821 = v_instance_1;
                            let _e825 = global.car_instances[_e821].lamp_rgb[0];
                            paint_col = _e825.xyz;
                        }
                    }
                    let _e827 = is_inst_paint;
                    if _e827 {
                        let _e828 = v_instance_1;
                        let _e830 = global.car_instances[_e828];
                        local_59 = _e830.stripe.w;
                    } else {
                        local_59 = 0f;
                    }
                    let _e835 = local_59;
                    inst_fin_enc = _e835;
                    let _e837 = kIsInstPass;
                    let _e839 = flags;
                    let _e844 = frame;
                    let _e852 = submat;
                    let _e856 = submat;
                    let _e860 = submat;
                    let _e865 = frame.region_finish[(_e860 - 1u)];
                    use_reg = ((((!(_e837) && (((_e839 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e844.drive.w < 0.5f)))) && (_e852 >= 1u)) && (_e856 <= 3u)) && (_e865.w > 0.5f));
                    let _e871 = use_reg;
                    if _e871 {
                        let _e872 = submat;
                        let _e877 = frame.region_finish[(_e872 - 1u)];
                        local_60 = _e877;
                    } else {
                        let _e878 = frame;
                        local_60 = _e878.paint_finish;
                    }
                    let _e881 = local_60;
                    reg_fin = _e881;
                    let _e883 = use_reg;
                    if _e883 {
                        let _e884 = submat;
                        let _e889 = frame.region_two_tone[(_e884 - 1u)];
                        local_61 = _e889;
                    } else {
                        let _e890 = frame;
                        local_61 = _e890.paint_two_tone;
                    }
                    let _e893 = local_61;
                    reg_tt = _e893;
                    let _e895 = kIsInstPass;
                    if _e895 {
                        let _e896 = inst_fin_enc;
                        if (_e896 > 0.5f) {
                            let _e899 = inst_fin_enc;
                            local_64 = (i32((_e899 + 0.5f)) - 1i);
                        } else {
                            let _e905 = draw;
                            if (_e905.params.w > 0.5f) {
                                let _e910 = draw;
                                local_63 = (i32((_e910.params.w + 0.5f)) - 1i);
                            } else {
                                let _e918 = flags;
                                if ((_e918 & kFlagMetallic) != 0u) {
                                    local_62 = 1i;
                                } else {
                                    local_62 = 0i;
                                }
                                let _e925 = local_62;
                                local_63 = _e925;
                            }
                            let _e927 = local_63;
                            local_64 = _e927;
                        }
                        let _e929 = local_64;
                        local_70 = _e929;
                    } else {
                        let _e930 = use_reg;
                        if _e930 {
                            let _e931 = reg_fin;
                            local_69 = i32((_e931.x + 0.5f));
                        } else {
                            let _e936 = draw;
                            if (_e936.params.w > 0.5f) {
                                let _e941 = draw;
                                local_68 = (i32((_e941.params.w + 0.5f)) - 1i);
                            } else {
                                let _e949 = flags;
                                let _e954 = frame;
                                if (((_e949 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e954.drive.w < 0.5f))) {
                                    let _e961 = frame;
                                    local_67 = i32((_e961.paint_finish.x + 0.5f));
                                } else {
                                    let _e967 = inst_fin_enc;
                                    if (_e967 > 0.5f) {
                                        let _e970 = inst_fin_enc;
                                        local_66 = (i32((_e970 + 0.5f)) - 1i);
                                    } else {
                                        let _e976 = flags;
                                        if ((_e976 & kFlagMetallic) != 0u) {
                                            local_65 = 1i;
                                        } else {
                                            local_65 = 0i;
                                        }
                                        let _e983 = local_65;
                                        local_66 = _e983;
                                    }
                                    let _e985 = local_66;
                                    local_67 = _e985;
                                }
                                let _e987 = local_67;
                                local_68 = _e987;
                            }
                            let _e989 = local_68;
                            local_69 = _e989;
                        }
                        let _e991 = local_69;
                        local_70 = _e991;
                    }
                    let _e993 = local_70;
                    finish = _e993;
                    let _e995 = draw_tint;
                    xml_paint_scale = clamp(_e995.w, 0.15f, 1.85f);
                    let _e1001 = finish;
                    if (_e1001 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e1010 = finish;
                        if (_e1010 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e1014 = is_inst_paint;
                                let _e1016 = use_reg;
                                use_matte_ubo = (!(_e1014) && !(_e1016));
                                let _e1020 = use_matte_ubo;
                                if _e1020 {
                                    let _e1021 = frame;
                                    local_71 = clamp(_e1021.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_71 = 1.32f;
                                }
                                let _e1029 = local_71;
                                m_fidx = _e1029;
                                let _e1031 = use_matte_ubo;
                                if _e1031 {
                                    let _e1032 = frame;
                                    local_72 = clamp(_e1032.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_72 = 0.3f;
                                }
                                let _e1040 = local_72;
                                m_fscl = _e1040;
                                let _e1042 = use_matte_ubo;
                                if _e1042 {
                                    let _e1043 = frame;
                                    local_73 = clamp(_e1043.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_73 = 0.25f;
                                }
                                let _e1051 = local_73;
                                m_cube = _e1051;
                                let _e1053 = m_fidx;
                                let _e1056 = m_fidx;
                                m_f0_ = ((_e1053 - 1f) / (_e1056 + 1f));
                                let _e1061 = use_matte_ubo;
                                if _e1061 {
                                    let _e1062 = frame;
                                    local_74 = clamp(_e1062.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_74 = 12f;
                                }
                                let _e1070 = local_74;
                                m_p2_ = _e1070;
                                metal = 0.04f;
                                let _e1074 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e1074) * 0.032f)), 0.14f, 0.42f);
                                let _e1082 = m_f0_;
                                let _e1083 = m_f0_;
                                let _e1085 = m_fscl;
                                let _e1089 = m_cube;
                                reflectivity = clamp(((((_e1082 * _e1083) * max(_e1085, 0.18f)) * max(_e1089, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1098 = kIsInstPass;
                            let _e1100 = finish;
                            if (!(_e1098) && (_e1100 == 3i)) {
                                {
                                    let _e1105 = nv;
                                    let _e1106 = nv;
                                    sin2_t = (max((1f - (_e1105 * _e1106)), 0f) / 2.4025f);
                                    let _e1117 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1117), 0f));
                                    let _e1123 = reg_fin;
                                    tt_scale = max(_e1123.y, 0.15f);
                                    let _e1128 = reg_fin;
                                    tt_bias = _e1128.z;
                                    let _e1131 = reg_tt;
                                    tt_pow = max(_e1131.w, 1f);
                                    let _e1137 = cos_t;
                                    let _e1139 = tt_pow;
                                    let _e1147 = tt_scale;
                                    let _e1152 = tt_bias;
                                    fres = clamp(((pow((1f - _e1137), clamp((_e1139 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1147 * 2.2f))) + _e1152), 0f, 1f);
                                    let _e1158 = paint_col;
                                    let _e1159 = reg_tt;
                                    let _e1161 = fres;
                                    paint_col = mix(_e1158, _e1159.xyz, vec3(_e1161));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1170 = finish;
                                if (_e1170 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1176 = kIsInstPass;
                                    let _e1178 = finish;
                                    if (!(_e1176) && (_e1178 == 5i)) {
                                        {
                                            let _e1182 = n_6;
                                            an_c = abs(_e1182);
                                            let _e1185 = an_c;
                                            let _e1187 = an_c;
                                            let _e1190 = an_c;
                                            let _e1192 = an_c;
                                            if ((_e1185.y >= _e1187.x) && (_e1190.y >= _e1192.z)) {
                                                let _e1196 = v_local_pos_1;
                                                local_76 = _e1196.xz;
                                            } else {
                                                let _e1198 = an_c;
                                                let _e1200 = an_c;
                                                if (_e1198.x >= _e1200.z) {
                                                    let _e1203 = v_local_pos_1;
                                                    local_75 = _e1203.zy;
                                                } else {
                                                    let _e1205 = v_local_pos_1;
                                                    local_75 = _e1205.xy;
                                                }
                                                let _e1208 = local_75;
                                                local_76 = _e1208;
                                            }
                                            let _e1210 = local_76;
                                            cuv = _e1210;
                                            let _e1212 = flags;
                                            if ((_e1212 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1216 = cuv;
                                                    cf_uv = (_e1216 * 12f);
                                                    let _e1220 = cf_uv;
                                                    let _e1221 = textureSample(slot1_tex, slot1_smp, _e1220);
                                                    cf_tex = _e1221;
                                                    let _e1223 = cf_uv;
                                                    let _e1224 = textureSample(normal_map_tex, normal_map_smp, _e1223);
                                                    cf_nm = (((_e1224.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1235 = cf_nm;
                                                    let _e1236 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1235, _e1236)), 0.04f));
                                                    let _e1243 = T_frame;
                                                    let _e1244 = cf_nm;
                                                    let _e1247 = B_frame;
                                                    let _e1248 = cf_nm;
                                                    let _e1252 = n_6;
                                                    let _e1253 = cf_nz;
                                                    n_6 = normalize((((_e1243 * _e1244.x) + (_e1247 * _e1248.y)) + (_e1252 * _e1253)));
                                                    let _e1257 = view;
                                                    let _e1259 = n_6;
                                                    r = reflect(-(_e1257), _e1259);
                                                    let _e1261 = n_6;
                                                    let _e1262 = view;
                                                    nv = clamp(dot(_e1261, _e1262), 0f, 1f);
                                                    let _e1267 = paint_col;
                                                    let _e1270 = paint_col;
                                                    let _e1273 = cf_tex;
                                                    paint_col = mix((_e1267 * 0.22f), (_e1270 * 0.62f), vec3(_e1273.w));
                                                }
                                            } else {
                                                {
                                                    let _e1277 = v_local_pos_1;
                                                    let _e1281 = v_local_pos_1;
                                                    wuv = ((_e1277.xz * 55f) + (_e1281.yy * 55f));
                                                    let _e1287 = wuv;
                                                    let _e1290 = wuv;
                                                    weave = (sin(_e1287.x) * cos(_e1290.y));
                                                    let _e1295 = paint_col;
                                                    let _e1298 = paint_col;
                                                    let _e1303 = weave;
                                                    paint_col = mix((_e1295 * 0.22f), (_e1298 * 0.52f), vec3((0.5f + (0.5f * _e1303))));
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
                                        let _e1314 = kAllowFullSpecial;
                                        let _e1315 = finish;
                                        if (_e1314 && (_e1315 == 6i)) {
                                            {
                                                let _e1319 = v_local_pos_1;
                                                let _e1323 = v_local_pos_1;
                                                let _e1327 = fbm((_e1323.xz * 6f));
                                                ring = sin((((_e1319.z * 16f) + (_e1327 * 4f)) * 3.14159f));
                                                let _e1335 = paint_col;
                                                let _e1338 = paint_col;
                                                let _e1343 = ring;
                                                paint_col = mix((_e1335 * 0.45f), (_e1338 * 1.05f), vec3((0.5f + (0.5f * _e1343))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1353 = kAllowFullSpecial;
                                            let _e1354 = finish;
                                            if (_e1353 && (_e1354 == 7i)) {
                                                {
                                                    let _e1358 = v_local_pos_1;
                                                    let _e1362 = v_local_pos_1;
                                                    let _e1368 = fbm(((_e1358.xz * 3.2f) + vec2((_e1362.y * 2.4f))));
                                                    c1_ = _e1368;
                                                    let _e1370 = v_local_pos_1;
                                                    let _e1374 = v_local_pos_1;
                                                    let _e1383 = fbm((((_e1370.xz * 5.8f) - vec2((_e1374.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1383;
                                                    let _e1385 = paint_col;
                                                    dark_c = (_e1385 * 0.3f);
                                                    let _e1389 = paint_col;
                                                    let _e1390 = reg_tt;
                                                    mid_c = mix(_e1389, _e1390.xyz, vec3(0.6f));
                                                    let _e1396 = c1_;
                                                    if (_e1396 < 0.42f) {
                                                        let _e1399 = dark_c;
                                                        local_78 = _e1399;
                                                    } else {
                                                        let _e1400 = c2_;
                                                        if (_e1400 > 0.56f) {
                                                            let _e1403 = mid_c;
                                                            local_77 = _e1403;
                                                        } else {
                                                            let _e1404 = paint_col;
                                                            local_77 = _e1404;
                                                        }
                                                        let _e1406 = local_77;
                                                        local_78 = _e1406;
                                                    }
                                                    let _e1408 = local_78;
                                                    paint_col = _e1408;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1415 = flags;
                                                    if ((_e1415 & kFlagMetallic) != 0u) {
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
                    let _e1422 = use_reg;
                    let _e1424 = finish;
                    let _e1427 = finish;
                    let _e1431 = finish;
                    if (!(_e1422) && (((_e1424 == 0i) || (_e1427 == 1i)) || (_e1431 == 2i))) {
                        {
                            let _e1436 = kIsInstPass;
                            let _e1438 = flags;
                            if (!(_e1436) && ((_e1438 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1443 = frame;
                                    m_scale = _e1443.paint_shader_d.y;
                                    let _e1447 = m_scale;
                                    if (_e1447 > 0.001f) {
                                        {
                                            let _e1450 = frame;
                                            m_pow = clamp(_e1450.paint_shader_c.w, 0.25f, 16f);
                                            let _e1457 = frame;
                                            m_bias = _e1457.paint_shader_d.x;
                                            let _e1462 = nv;
                                            let _e1464 = m_pow;
                                            let _e1466 = m_scale;
                                            let _e1468 = m_bias;
                                            m_t = clamp(((pow((1f - _e1462), _e1464) * _e1466) + _e1468), 0f, 1f);
                                            let _e1474 = paint_col;
                                            let _e1475 = frame;
                                            let _e1478 = m_t;
                                            let _e1480 = t0_;
                                            paint_col = mix(_e1474, _e1475.paint_shader_c.xyz, vec3((_e1478 * (1f - _e1480.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1486 = finish;
                                if (_e1486 == 1i) {
                                    {
                                        let _e1489 = paint_col;
                                        inst_flop = (_e1489 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1497 = nv;
                                        m_t_1 = clamp((pow((1f - _e1497), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1507 = paint_col;
                                        let _e1508 = inst_flop;
                                        let _e1509 = m_t_1;
                                        let _e1511 = t0_;
                                        paint_col = mix(_e1507, _e1508, vec3((_e1509 * (1f - _e1511.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1517 = flags;
                    if ((_e1517 & kFlagStripe) != 0u) {
                        let _e1521 = t0_;
                        let _e1523 = stripe_rgb;
                        local_79 = (_e1521.xyz * _e1523);
                    } else {
                        let _e1525 = t0_;
                        local_79 = _e1525.xyz;
                    }
                    let _e1528 = local_79;
                    texel = _e1528;
                    let _e1530 = paint_col;
                    let _e1531 = texel;
                    let _e1532 = t0_;
                    base = mix(_e1530, _e1531, vec3(_e1532.w));
                    let _e1536 = use_reg;
                    let _e1538 = draw;
                    let _e1544 = finish;
                    let _e1547 = finish;
                    let _e1551 = finish;
                    let _e1556 = xml_paint_scale;
                    if (((!(_e1536) && (_e1538.params.w <= 0.5f)) && (((_e1544 == 0i) || (_e1547 == 1i)) || (_e1551 == 2i))) && (abs((_e1556 - 1f)) > 0.01f)) {
                        {
                            let _e1563 = xml_paint_scale;
                            paint_scale = _e1563;
                        }
                    }
                    let _e1564 = paint_metallic;
                    let _e1566 = t0_;
                    paint_metallic = (_e1564 * (1f - _e1566.w));
                    let _e1570 = paint_scale;
                    let _e1572 = t0_;
                    paint_scale = mix(_e1570, 1f, _e1572.w);
                    let _e1575 = flags;
                    if ((_e1575 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1579 = t0_;
                            base = _e1579.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1583 = kIsInstPass;
                    if !(_e1583) {
                        {
                            let _e1585 = flags;
                            let _e1589 = frame;
                            if (((_e1585 & kFlagLivery) != 0u) && (_e1589.options.z > 1.5f)) {
                                {
                                    let _e1595 = v_uv0_1;
                                    let _e1596 = textureSample(livery_tex, livery_smp, _e1595);
                                    liv = _e1596;
                                    let _e1598 = liv;
                                    let _e1601 = t0_;
                                    mask_a = (_e1598.w * (1f - _e1601.w));
                                    let _e1606 = base;
                                    let _e1607 = liv;
                                    let _e1609 = mask_a;
                                    base = mix(_e1606, _e1607.xyz, vec3(_e1609));
                                    let _e1612 = paint_metallic;
                                    let _e1614 = mask_a;
                                    paint_metallic = (_e1612 * (1f - (_e1614 * 0.85f)));
                                    let _e1619 = paint_scale;
                                    let _e1621 = mask_a;
                                    paint_scale = mix(_e1619, 1f, _e1621);
                                    let _e1623 = metal;
                                    let _e1625 = mask_a;
                                    metal = mix(_e1623, 0.04f, (_e1625 * 0.85f));
                                    let _e1629 = gloss;
                                    let _e1631 = mask_a;
                                    gloss = mix(_e1629, 0.9f, (_e1631 * 0.75f));
                                }
                            } else {
                                let _e1635 = flags;
                                let _e1639 = frame;
                                if (((_e1635 & kFlagLivery) != 0u) && (_e1639.options.z > 0.5f)) {
                                    {
                                        let _e1645 = base;
                                        let _e1651 = v_uv0_1;
                                        let _e1652 = textureSample(livery_tex, livery_smp, _e1651);
                                        let _e1656 = t0_;
                                        base = mix(_e1645, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1652.x) * (1f - _e1656.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1662 = kAllowOpaqueMats;
                let _e1663 = klass;
                if (_e1662 && (_e1663 == kCaliper)) {
                    {
                        let _e1666 = draw_tint;
                        let _e1668 = t0_;
                        let _e1670 = t0_;
                        base = mix(_e1666.xyz, _e1668.xyz, vec3(_e1670.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1675 = kIsGlassAdd;
                    let _e1676 = kIsGlassBlend;
                    let _e1681 = klass;
                    if (((_e1675 || _e1676) || (kCarPassMode == 0i)) && (_e1681 == kGlass)) {
                        {
                            let _e1684 = kIsGlassAdd;
                            if _e1684 {
                                {
                                    let _e1685 = draw_tint;
                                    base = _e1685.xyz;
                                    gloss = 0.98f;
                                    alpha_2 = 1f;
                                }
                            } else {
                                let _e1689 = submat;
                                if (_e1689 == 6u) {
                                    {
                                        base = vec3<f32>(0.24f, 0.08f, 0.02f);
                                        reflectivity = 0.02f;
                                        gloss = 0.35f;
                                        alpha_2 = 0.24f;
                                    }
                                } else {
                                    let _e1699 = flags;
                                    if ((_e1699 & kFlagCover) != 0u) {
                                        {
                                            let _e1703 = draw_tint;
                                            let _e1707 = draw_tint;
                                            is_red_1 = ((_e1703.x > 0.15f) && (_e1707.y < 0.05f));
                                            let _e1713 = draw_tint;
                                            let _e1717 = draw_tint;
                                            let _e1722 = draw_tint;
                                            is_amber_1 = (((_e1713.x > 0.35f) && (_e1717.y > 0.1f)) && (_e1722.z < 0.05f));
                                            let _e1728 = submat;
                                            if (_e1728 == 7u) {
                                                {
                                                    let _e1731 = flags;
                                                    let _e1735 = draw;
                                                    if (((_e1731 & kFlagSlot1_) != 0u) && (_e1735.params.w > 0.01f)) {
                                                        {
                                                            let _e1741 = draw;
                                                            opacity_1 = clamp(_e1741.params.w, 0f, 1f);
                                                            let _e1748 = t1_;
                                                            let _e1752 = opacity_1;
                                                            let _e1759 = clamp((_e1748.xyz * mix(1f, 0.16f, _e1752)), vec3(0.02f), vec3(1f));
                                                            out_color = vec4<f32>(_e1759.x, _e1759.y, _e1759.z, 1f);
                                                            return;
                                                        }
                                                    }
                                                    let _e1765 = flags;
                                                    if ((_e1765 & kFlagSlot1_) != 0u) {
                                                        let _e1771 = t1_;
                                                        local_80 = mix(vec3(1f), _e1771.xyz, vec3(0.25f));
                                                    } else {
                                                        local_80 = vec3(1f);
                                                    }
                                                    let _e1779 = local_80;
                                                    lens_tex_1 = _e1779;
                                                    let _e1781 = is_red_1;
                                                    if _e1781 {
                                                        local_82 = vec3<f32>(0.62f, 0.06f, 0.04f);
                                                    } else {
                                                        let _e1786 = is_amber_1;
                                                        if _e1786 {
                                                            local_81 = vec3<f32>(0.76f, 0.38f, 0.06f);
                                                        } else {
                                                            local_81 = vec3<f32>(0.88f, 0.9f, 0.93f);
                                                        }
                                                        let _e1796 = local_81;
                                                        local_82 = _e1796;
                                                    }
                                                    let _e1798 = local_82;
                                                    trans_1 = _e1798;
                                                    let _e1800 = trans_1;
                                                    let _e1801 = lens_tex_1;
                                                    trans_1 = clamp((_e1800 * _e1801), vec3(0.03f), vec3(1f));
                                                    let _e1808 = trans_1;
                                                    out_color = vec4<f32>(_e1808.x, _e1808.y, _e1808.z, 1f);
                                                    return;
                                                }
                                            }
                                            let _e1814 = draw_tint;
                                            base = _e1814.xyz;
                                            let _e1816 = is_red_1;
                                            if _e1816 {
                                                local_84 = 0.06f;
                                            } else {
                                                let _e1818 = is_amber_1;
                                                if _e1818 {
                                                    local_83 = 0.05f;
                                                } else {
                                                    local_83 = 0.08f;
                                                }
                                                let _e1822 = local_83;
                                                local_84 = _e1822;
                                            }
                                            let _e1824 = local_84;
                                            reflectivity = _e1824;
                                            gloss = 0.98f;
                                            let _e1826 = is_red_1;
                                            if _e1826 {
                                                local_86 = 0.65f;
                                            } else {
                                                let _e1828 = is_amber_1;
                                                if _e1828 {
                                                    local_85 = 0.45f;
                                                } else {
                                                    local_85 = 0.16f;
                                                }
                                                let _e1832 = local_85;
                                                local_86 = _e1832;
                                            }
                                            let _e1834 = local_86;
                                            alpha_2 = _e1834;
                                        }
                                    } else {
                                        {
                                            let _e1835 = submat;
                                            is_windshield = (_e1835 == 20u);
                                            let _e1839 = submat;
                                            is_instrument_glass = (_e1839 == 9u);
                                            let _e1843 = frame;
                                            let _e1848 = flags;
                                            cockpit_interior_glass = ((_e1843.shadow_bias.y > 0.5f) && ((_e1848 & kFlagInstanced) == 0u));
                                            let _e1854 = flags;
                                            if ((_e1854 & kFlagInstanced) == 0u) {
                                                let _e1858 = frame;
                                                local_87 = clamp(_e1858.paint_finish.w, 0f, 1f);
                                            } else {
                                                local_87 = 0f;
                                            }
                                            let _e1866 = local_87;
                                            raw_wtint = _e1866;
                                            let _e1868 = is_instrument_glass;
                                            if _e1868 {
                                                local_89 = 0f;
                                            } else {
                                                let _e1870 = is_windshield;
                                                if _e1870 {
                                                    let _e1871 = raw_wtint;
                                                    local_88 = (_e1871 * 0.15f);
                                                } else {
                                                    let _e1874 = raw_wtint;
                                                    local_88 = _e1874;
                                                }
                                                let _e1876 = local_88;
                                                local_89 = _e1876;
                                            }
                                            let _e1878 = local_89;
                                            wtint = _e1878;
                                            let _e1880 = cockpit_interior_glass;
                                            if _e1880 {
                                                {
                                                    let _e1881 = wtint;
                                                    wtint = (_e1881 * 0.25f);
                                                }
                                            }
                                            let _e1892 = wtint;
                                            base = mix(vec3<f32>(0f, 0.01f, 0.0072f), vec3<f32>(0.001f, 0.003f, 0.0025f), vec3(_e1892));
                                            let _e1895 = cockpit_interior_glass;
                                            if _e1895 {
                                                local_90 = 0.018f;
                                            } else {
                                                local_90 = 0.047f;
                                            }
                                            let _e1899 = local_90;
                                            reflectivity = _e1899;
                                            gloss = 0.97f;
                                            let _e1901 = is_instrument_glass;
                                            if _e1901 {
                                                local_92 = 0.1f;
                                            } else {
                                                let _e1903 = is_windshield;
                                                if _e1903 {
                                                    let _e1906 = raw_wtint;
                                                    local_91 = mix(0.14f, 0.22f, _e1906);
                                                } else {
                                                    let _e1910 = wtint;
                                                    local_91 = mix(0.36f, 0.88f, _e1910);
                                                }
                                                let _e1913 = local_91;
                                                local_92 = _e1913;
                                            }
                                            let _e1915 = local_92;
                                            alpha_2 = _e1915;
                                            let _e1916 = cockpit_interior_glass;
                                            if _e1916 {
                                                {
                                                    let _e1917 = alpha_2;
                                                    let _e1918 = is_windshield;
                                                    if _e1918 {
                                                        local_93 = 0.35f;
                                                    } else {
                                                        local_93 = 0.45f;
                                                    }
                                                    let _e1922 = local_93;
                                                    alpha_2 = (_e1917 * _e1922);
                                                }
                                            }
                                            let _e1924 = flags;
                                            if ((_e1924 & kFlagLampEmissive) != 0u) {
                                                {
                                                    let _e1928 = draw_tint;
                                                    emissive = _e1928.xyz;
                                                }
                                            }
                                            let _e1930 = flags;
                                            let _e1934 = submat;
                                            if (((_e1930 & kFlagInstanced) == 0u) && (_e1934 != 9u)) {
                                                {
                                                    let _e1940 = submat;
                                                    if (_e1940 == 20u) {
                                                        {
                                                            let _e1943 = frame;
                                                            let _e1948 = frame;
                                                            win_dmg = max(_e1943.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1948.damage_zones.x));
                                                        }
                                                    } else {
                                                        let _e1953 = submat;
                                                        if (_e1953 == 21u) {
                                                            {
                                                                let _e1958 = frame;
                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1958.damage_zones.y);
                                                            }
                                                        } else {
                                                            let _e1962 = submat;
                                                            if (_e1962 == 22u) {
                                                                {
                                                                    let _e1967 = frame;
                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1967.damage_zones.z);
                                                                }
                                                            } else {
                                                                let _e1971 = submat;
                                                                if (_e1971 == 23u) {
                                                                    {
                                                                        let _e1976 = frame;
                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1976.damage_zones.w);
                                                                    }
                                                                } else {
                                                                    let _e1980 = v_uv0_1;
                                                                    if (_e1980.x < 0.5f) {
                                                                        {
                                                                            let _e1984 = frame;
                                                                            let _e1989 = frame;
                                                                            win_dmg = max(_e1984.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1989.damage_zones.x));
                                                                        }
                                                                    } else {
                                                                        let _e1994 = v_local_pos_1;
                                                                        let _e1998 = v_local_pos_1;
                                                                        if ((_e1994.z > 0.55f) && (abs(_e1998.x) < 0.65f)) {
                                                                            {
                                                                                let _e2006 = frame;
                                                                                win_dmg = smoothstep(0.22f, 0.92f, _e2006.damage_zones.y);
                                                                            }
                                                                        } else {
                                                                            let _e2010 = v_local_pos_1;
                                                                            if (_e2010.x < -0.4f) {
                                                                                {
                                                                                    let _e2017 = frame;
                                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e2017.damage_zones.z);
                                                                                }
                                                                            } else {
                                                                                let _e2021 = v_local_pos_1;
                                                                                if (_e2021.x > 0.4f) {
                                                                                    {
                                                                                        let _e2027 = frame;
                                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e2027.damage_zones.w);
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e2031 = win_dmg;
                                                    if (_e2031 > 0.04f) {
                                                        {
                                                            let _e2034 = v_uv0_1;
                                                            guv = clamp(_e2034, vec2(0.002f), vec2(0.998f));
                                                            let _e2041 = guv;
                                                            let _e2042 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e2041);
                                                            gt = _e2042;
                                                            let _e2044 = submat;
                                                            let _e2047 = submat;
                                                            let _e2051 = submat;
                                                            let _e2055 = guv;
                                                            tempered = ((((_e2044 == 21u) || (_e2047 == 22u)) || (_e2051 == 23u)) || (_e2055.x >= 0.5f));
                                                            let _e2061 = tempered;
                                                            let _e2062 = win_dmg;
                                                            let _e2066 = gt;
                                                            if ((_e2061 && (_e2062 > 0.72f)) && (_e2066.w < 0.5f)) {
                                                                {
                                                                    discard;
                                                                }
                                                            }
                                                            let _e2071 = gt;
                                                            let _e2073 = gt;
                                                            let _e2075 = gt;
                                                            crack_rgb = max(_e2071.x, max(_e2073.y, _e2075.z));
                                                            let _e2080 = tempered;
                                                            let _e2081 = win_dmg;
                                                            if (_e2080 && (_e2081 <= 0.72f)) {
                                                                {
                                                                    let _e2085 = guv;
                                                                    let _e2096 = guv;
                                                                    spider_uv = vec2<f32>(clamp((((_e2085.x - 0.5f) * 0.96f) + 0.02f), 0.004f, 0.496f), _e2096.y);
                                                                    let _e2100 = spider_uv;
                                                                    let _e2101 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e2100);
                                                                    sp = _e2101.xyz;
                                                                    let _e2104 = crack_rgb;
                                                                    let _e2105 = sp;
                                                                    let _e2107 = sp;
                                                                    let _e2109 = sp;
                                                                    crack_rgb = max(_e2104, max(_e2105.x, max(_e2107.y, _e2109.z)));
                                                                }
                                                            }
                                                            let _e2116 = win_dmg;
                                                            dmg_vis = smoothstep(0.04f, 0.85f, _e2116);
                                                            let _e2121 = dmg_vis;
                                                            let _e2124 = crack_rgb;
                                                            let _e2126 = dmg_vis;
                                                            vein = (smoothstep(mix(0.3f, 0.08f, _e2121), 0.6f, _e2124) * _e2126);
                                                            let _e2129 = vein;
                                                            glass_crack_vein = _e2129;
                                                            let _e2130 = base;
                                                            let _e2135 = vein;
                                                            base = mix(_e2130, vec3<f32>(0.46f, 0.54f, 0.52f), vec3((_e2135 * 0.7f)));
                                                            let _e2140 = alpha_2;
                                                            let _e2141 = vein;
                                                            alpha_2 = clamp((_e2140 + (_e2141 * 0.36f)), 0f, 0.88f);
                                                            let _e2148 = gloss;
                                                            let _e2150 = vein;
                                                            gloss = mix(_e2148, 0.3f, _e2150);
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
                        let _e2152 = kAllowOpaqueMats;
                        let _e2153 = klass;
                        if (_e2152 && (_e2153 == kLamp)) {
                            {
                                let _e2156 = flags;
                                if ((_e2156 & kFlagSlot1_) != 0u) {
                                    let _e2160 = t1_;
                                    local_94 = _e2160.xyz;
                                } else {
                                    let _e2162 = t0_;
                                    local_94 = _e2162.xyz;
                                }
                                let _e2165 = local_94;
                                base = _e2165;
                                let _e2166 = flags;
                                lamp_emissive = ((_e2166 & kFlagLampEmissive) != 0u);
                                let _e2171 = lamp_emissive;
                                if _e2171 {
                                    local_95 = 0.3f;
                                } else {
                                    local_95 = 0.14f;
                                }
                                let _e2175 = local_95;
                                reflectivity = _e2175;
                                let _e2176 = lamp_emissive;
                                if _e2176 {
                                    local_96 = 0.85f;
                                } else {
                                    local_96 = 0.62f;
                                }
                                let _e2180 = local_96;
                                gloss = _e2180;
                                let _e2181 = lamp_emissive;
                                if _e2181 {
                                    local_97 = 0.5f;
                                } else {
                                    local_97 = 0.35f;
                                }
                                let _e2185 = local_97;
                                metal = _e2185;
                                let _e2186 = lamp_emissive;
                                if !(_e2186) {
                                    {
                                        let _e2188 = base;
                                        base = (_e2188 * 0.28f);
                                    }
                                }
                                let _e2193 = kIsInstPass;
                                let _e2195 = flags;
                                if (!(_e2193) && ((_e2195 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e2200 = v_local_pos_1;
                                        is_front = (_e2200.z < 0f);
                                        let _e2205 = v_local_pos_1;
                                        is_left = (_e2205.x < 0f);
                                        let _e2210 = is_front;
                                        if _e2210 {
                                            let _e2211 = is_left;
                                            if _e2211 {
                                                let _e2212 = frame;
                                                local_98 = _e2212.damage_corners.x;
                                            } else {
                                                let _e2215 = frame;
                                                local_98 = _e2215.damage_corners.y;
                                            }
                                            let _e2219 = local_98;
                                            local_100 = _e2219;
                                        } else {
                                            let _e2220 = is_left;
                                            if _e2220 {
                                                let _e2221 = frame;
                                                local_99 = _e2221.damage_corners.z;
                                            } else {
                                                let _e2224 = frame;
                                                local_99 = _e2224.damage_corners.w;
                                            }
                                            let _e2228 = local_99;
                                            local_100 = _e2228;
                                        }
                                        let _e2230 = local_100;
                                        corner_dmg = _e2230;
                                        let _e2232 = corner_dmg;
                                        let _e2235 = frame;
                                        if ((_e2232 <= 0.001f) && (_e2235.damage_dirt.w > 0.01f)) {
                                            {
                                                let _e2243 = v_local_pos_1;
                                                let _e2247 = frame;
                                                lf = (smoothstep(0.55f, 1.75f, -(_e2243.z)) * _e2247.damage_zones.x);
                                                let _e2254 = v_local_pos_1;
                                                let _e2257 = frame;
                                                lr = (smoothstep(0.55f, 1.75f, _e2254.z) * _e2257.damage_zones.y);
                                                let _e2264 = v_local_pos_1;
                                                let _e2268 = frame;
                                                ll = (smoothstep(0.35f, 0.88f, -(_e2264.x)) * _e2268.damage_zones.z);
                                                let _e2275 = v_local_pos_1;
                                                let _e2278 = frame;
                                                lri = (smoothstep(0.35f, 0.88f, _e2275.x) * _e2278.damage_zones.w);
                                                let _e2283 = lf;
                                                let _e2284 = lr;
                                                let _e2288 = ll;
                                                let _e2289 = lri;
                                                let _e2297 = frame;
                                                corner_dmg = (clamp(((max(_e2283, _e2284) * 0.72f) + (max(_e2288, _e2289) * 0.35f)), 0f, 1f) * _e2297.damage_dirt.w);
                                            }
                                        }
                                        let _e2301 = corner_dmg;
                                        if (_e2301 >= 0.45f) {
                                            {
                                                let _e2306 = corner_dmg;
                                                shatter = smoothstep(0.45f, 0.78f, _e2306);
                                                lamp_alive = 0f;
                                                let _e2310 = base;
                                                let _e2313 = shatter;
                                                base = (_e2310 * mix(0.55f, 0.25f, _e2313));
                                                let _e2316 = gloss;
                                                let _e2319 = shatter;
                                                gloss = (_e2316 * mix(0.45f, 0.18f, _e2319));
                                            }
                                        } else {
                                            let _e2322 = corner_dmg;
                                            if (_e2322 > 0.22f) {
                                                {
                                                    let _e2329 = corner_dmg;
                                                    lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e2329));
                                                }
                                            }
                                        }
                                    }
                                }
                                let _e2332 = flags;
                                if ((_e2332 & kFlagLampEmissive) != 0u) {
                                    {
                                        let _e2336 = base;
                                        let _e2338 = base;
                                        let _e2340 = base;
                                        peak = max(_e2336.x, max(_e2338.y, _e2340.z));
                                        let _e2349 = peak;
                                        lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e2349));
                                        let _e2355 = nv;
                                        ang = (0.65f + (0.35f * pow(_e2355, 0.85f)));
                                        let _e2361 = draw_tint;
                                        let _e2363 = lens_detail;
                                        let _e2365 = ang;
                                        if kLinearOut {
                                            local_101 = 1.85f;
                                        } else {
                                            local_101 = 0.95f;
                                        }
                                        let _e2370 = local_101;
                                        let _e2372 = lamp_alive;
                                        emissive = ((((_e2361.xyz * _e2363) * _e2365) * _e2370) * _e2372);
                                    }
                                }
                            }
                        } else {
                            let _e2374 = kAllowOpaqueMats;
                            let _e2375 = klass;
                            let _e2377 = kAllowFullSpecial;
                            let _e2378 = klass;
                            if (_e2374 && ((_e2375 == kInterior) || (_e2377 && (_e2378 == kGauge)))) {
                                {
                                    let _e2383 = flags;
                                    let _e2387 = flags;
                                    let _e2392 = t1_;
                                    if ((((_e2383 & kFlagCutout) != 0u) && ((_e2387 & kFlagSlot1_) != 0u)) && (_e2392.w < 0.5f)) {
                                        discard;
                                    }
                                    let _e2397 = flags;
                                    if ((_e2397 & kFlagSlot1_) != 0u) {
                                        let _e2401 = t1_;
                                        local_102 = _e2401.xyz;
                                    } else {
                                        let _e2403 = t0_;
                                        local_102 = _e2403.xyz;
                                    }
                                    let _e2406 = local_102;
                                    base = _e2406;
                                    let _e2407 = frame;
                                    head_amt = clamp(_e2407.cockpit_mfd_ext.w, 0f, 1f);
                                    let _e2414 = frame;
                                    gauge_scale = clamp((_e2414.paint_shader_d.w / 3f), 0f, 3f);
                                    let _e2425 = frame;
                                    let _e2428 = frame;
                                    gauge_night_atten = mix(1f, 0.12f, clamp(max(_e2425.sky_color.w, _e2428.ground_color.w), 0f, 1f));
                                    let _e2437 = kAllowFullSpecial;
                                    let _e2438 = submat;
                                    if (_e2437 && (_e2438 == 15u)) {
                                        {
                                            let _e2446 = base;
                                            base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e2446, vec3(0.25f));
                                            let _e2450 = flags;
                                            if ((_e2450 & kFlagLampEmissive) != 0u) {
                                                let _e2454 = draw_tint;
                                                let _e2456 = draw_tint;
                                                let _e2458 = draw_tint;
                                                local_103 = (max(_e2454.x, max(_e2456.y, _e2458.z)) * 0.35f);
                                            } else {
                                                let _e2464 = head_amt;
                                                let _e2465 = gauge_scale;
                                                local_103 = (_e2464 * _e2465);
                                            }
                                            let _e2468 = local_103;
                                            needle_emit = _e2468;
                                            let _e2474 = needle_emit;
                                            if kLinearOut {
                                                local_104 = 0.85f;
                                            } else {
                                                local_104 = 0.65f;
                                            }
                                            let _e2479 = local_104;
                                            let _e2481 = gauge_night_atten;
                                            emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e2474) * _e2479) * _e2481);
                                            gloss = 0.35f;
                                        }
                                    } else {
                                        let _e2484 = kAllowFullSpecial;
                                        let _e2485 = submat;
                                        if (_e2484 && (_e2485 == 16u)) {
                                            {
                                                let _e2489 = draw;
                                                let _e2494 = draw;
                                                if ((_e2489.uv1_.y > 0.01f) && (_e2494.uv1_.w > 0.01f)) {
                                                    let _e2500 = v_local_pos_1;
                                                    let _e2502 = draw;
                                                    let _e2506 = draw;
                                                    local_105 = clamp(((_e2500.xy - _e2502.uv1_.xz) * _e2506.uv1_.yw), vec2(0f), vec2(1f));
                                                } else {
                                                    let _e2515 = v_uv0_1;
                                                    local_105 = clamp(_e2515, vec2(0f), vec2(1f));
                                                }
                                                let _e2522 = local_105;
                                                muv_2 = _e2522;
                                                let _e2524 = muv_2;
                                                let _e2525 = eval_cockpit_mfd(_e2524);
                                                mfd_lit = _e2525;
                                                let _e2531 = mfd_lit;
                                                base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2531 * 0.15f));
                                                if kLinearOut {
                                                    local_106 = 0.72f;
                                                } else {
                                                    local_106 = 0.65f;
                                                }
                                                let _e2538 = local_106;
                                                let _e2539 = gauge_night_atten;
                                                mfd_gain = (_e2538 * _e2539);
                                                let _e2542 = mfd_lit;
                                                let _e2543 = mfd_gain;
                                                emissive = (_e2542 * _e2543);
                                                gloss = 0.88f;
                                                reflectivity = 0.06f;
                                            }
                                        } else {
                                            let _e2547 = kAllowFullSpecial;
                                            let _e2548 = submat;
                                            if (_e2547 && (_e2548 == 17u)) {
                                                {
                                                    let _e2552 = flags;
                                                    if ((_e2552 & kFlagNoSlot0_) == 0u) {
                                                        let _e2556 = t0_;
                                                        local_107 = (_e2556.xyz * 0.35f);
                                                    } else {
                                                        local_107 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                    }
                                                    let _e2565 = local_107;
                                                    dial_bg = _e2565;
                                                    let _e2567 = flags;
                                                    if ((_e2567 & kFlagSlot1_) != 0u) {
                                                        let _e2571 = t1_;
                                                        local_108 = _e2571.xyz;
                                                    } else {
                                                        local_108 = vec3(0f);
                                                    }
                                                    let _e2576 = local_108;
                                                    mark = _e2576;
                                                    let _e2578 = dial_bg;
                                                    let _e2579 = mark;
                                                    base = max(_e2578, (_e2579 * 0.58f));
                                                    let _e2583 = flags;
                                                    if ((_e2583 & kFlagLampEmissive) != 0u) {
                                                        let _e2587 = draw_tint;
                                                        let _e2589 = draw_tint;
                                                        let _e2591 = draw_tint;
                                                        local_109 = (max(_e2587.x, max(_e2589.y, _e2591.z)) * 0.38f);
                                                    } else {
                                                        let _e2597 = head_amt;
                                                        let _e2598 = gauge_scale;
                                                        local_109 = (_e2597 * _e2598);
                                                    }
                                                    let _e2601 = local_109;
                                                    dial_emit = _e2601;
                                                    let _e2603 = mark;
                                                    let _e2604 = dial_emit;
                                                    if kLinearOut {
                                                        local_110 = 1.15f;
                                                    } else {
                                                        local_110 = 0.9f;
                                                    }
                                                    let _e2609 = local_110;
                                                    let _e2611 = gauge_night_atten;
                                                    emissive = (((_e2603 * _e2604) * _e2609) * _e2611);
                                                    gloss = 0.32f;
                                                }
                                            } else {
                                                let _e2614 = kAllowFullSpecial;
                                                let _e2616 = klass;
                                                if (!(_e2614) || (_e2616 == kInterior)) {
                                                    {
                                                        let _e2619 = flags;
                                                        if ((_e2619 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2623 = t1_;
                                                                let _e2625 = draw_tint;
                                                                base = (_e2623.xyz * _e2625.xyz);
                                                            }
                                                        } else {
                                                            {
                                                                let _e2628 = submat;
                                                                if (_e2628 == 5u) {
                                                                    local_111 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                                } else {
                                                                    local_111 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                                }
                                                                let _e2640 = local_111;
                                                                fallback_col = _e2640;
                                                                let _e2642 = fallback_col;
                                                                let _e2643 = draw_tint;
                                                                base = (_e2642 * _e2643.xyz);
                                                            }
                                                        }
                                                        let _e2646 = submat;
                                                        if (_e2646 == 5u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.4f;
                                                                reflectivity = 0.08f;
                                                            }
                                                        } else {
                                                            let _e2652 = submat;
                                                            if (_e2652 == 19u) {
                                                                {
                                                                    gloss = 0.62f;
                                                                    reflectivity = 0.05f;
                                                                }
                                                            } else {
                                                                let _e2657 = submat;
                                                                if (_e2657 == 23u) {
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
                                                        let _e2664 = flags;
                                                        if ((_e2664 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2670 = t1_;
                                                                surround_a = smoothstep(0.15f, 0.55f, _e2670.w);
                                                                let _e2676 = t1_;
                                                                let _e2678 = t1_;
                                                                let _e2686 = t1_;
                                                                let _e2692 = t1_;
                                                                mint_excess = ((smoothstep(0.04f, 0.16f, (_e2676.y - (_e2678.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2686.y)) * smoothstep(0.08f, 0.22f, _e2692.z));
                                                                let _e2697 = surround_a;
                                                                let _e2699 = mint_excess;
                                                                keep_dial = (_e2697 * (1f - (_e2699 * 0.94f)));
                                                                let _e2709 = base;
                                                                let _e2710 = keep_dial;
                                                                base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2709, vec3(_e2710));
                                                                let _e2713 = flags;
                                                                if ((_e2713 & kFlagLampEmissive) != 0u) {
                                                                    {
                                                                        let _e2717 = base;
                                                                        let _e2718 = draw_tint;
                                                                        let _e2721 = keep_dial;
                                                                        let _e2723 = gauge_night_atten;
                                                                        emissive = (((_e2717 * _e2718.xyz) * _e2721) * _e2723);
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            let _e2725 = flags;
                                                            if ((_e2725 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2729 = base;
                                                                    let _e2730 = draw_tint;
                                                                    let _e2733 = gauge_night_atten;
                                                                    emissive = ((_e2729 * _e2730.xyz) * _e2733);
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
                                let _e2736 = kAllowOpaqueMats;
                                let _e2737 = klass;
                                if (_e2736 && (_e2737 == kTyre)) {
                                    {
                                        let _e2740 = flags;
                                        if ((_e2740 & kFlagSlot1_) != 0u) {
                                            let _e2744 = t1_;
                                            local_112 = _e2744.xyz;
                                        } else {
                                            local_112 = vec3(0.035f);
                                        }
                                        let _e2749 = local_112;
                                        base = _e2749;
                                        let _e2752 = kIsInstPass;
                                        let _e2754 = flags;
                                        if (!(_e2752) && ((_e2754 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e2759 = frame;
                                                tyre_dirt_amt = _e2759.damage_dirt.y;
                                            }
                                        } else {
                                            let _e2762 = kIsInstPass;
                                            let _e2763 = flags;
                                            if (_e2762 || ((_e2763 & kFlagInstanced) != 0u)) {
                                                {
                                                    let _e2768 = v_instance_1;
                                                    let _e2770 = global.car_instances[_e2768];
                                                    td_bits = u32(round(max(_e2770.pad.w, 0f)));
                                                    let _e2778 = td_bits;
                                                    tyre_dirt_amt = (f32(((_e2778 >> 8u) & 255u)) * 0.003921569f);
                                                }
                                            }
                                        }
                                        let _e2788 = tyre_dirt_amt;
                                        if (_e2788 > 0.01f) {
                                            {
                                                let _e2791 = kIsPlayerDrive;
                                                let _e2792 = kIsInstPass;
                                                if (_e2791 || _e2792) {
                                                    let _e2796 = v_local_pos_1;
                                                    let _e2800 = v_local_pos_1;
                                                    let _e2807 = v_local_pos_1;
                                                    local_113 = (0.5f + ((0.5f * sin(((_e2796.y * 34f) + (_e2800.z * 29f)))) * cos((_e2807.x * 23f))));
                                                } else {
                                                    let _e2814 = v_local_pos_1;
                                                    let _e2818 = v_local_pos_1;
                                                    let _e2822 = v_local_pos_1;
                                                    let _e2829 = fbm(((_e2814.yz * 18f) + vec2<f32>((_e2818.x * 14f), (-(_e2822.x) * 11f))));
                                                    local_113 = _e2829;
                                                }
                                                let _e2831 = local_113;
                                                mud_n = _e2831;
                                                let _e2833 = tyre_dirt_amt;
                                                let _e2836 = mud_n;
                                                mud = clamp((_e2833 * (0.55f + (0.65f * _e2836))), 0f, 0.88f);
                                                let _e2844 = base;
                                                let _e2849 = mud;
                                                base = mix(_e2844, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2849));
                                            }
                                        }
                                        reflectivity = 0.035f;
                                        gloss = 0.18f;
                                    }
                                } else {
                                    let _e2854 = kAllowOpaqueMats;
                                    let _e2855 = kIsGlassBlend;
                                    let _e2857 = klass;
                                    if ((_e2854 || _e2855) && (_e2857 == kRim)) {
                                        {
                                            let _e2860 = submat;
                                            if (_e2860 == 1u) {
                                                local_118 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                            } else {
                                                let _e2867 = submat;
                                                if (_e2867 == 2u) {
                                                    local_117 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                                } else {
                                                    let _e2874 = submat;
                                                    let _e2877 = submat;
                                                    if ((_e2874 == 3u) || (_e2877 == 13u)) {
                                                        local_116 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                    } else {
                                                        let _e2885 = submat;
                                                        if (_e2885 == 14u) {
                                                            local_115 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                        } else {
                                                            let _e2892 = submat;
                                                            if (_e2892 == 4u) {
                                                                local_114 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                            } else {
                                                                local_114 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                            }
                                                            let _e2904 = local_114;
                                                            local_115 = _e2904;
                                                        }
                                                        let _e2906 = local_115;
                                                        local_116 = _e2906;
                                                    }
                                                    let _e2908 = local_116;
                                                    local_117 = _e2908;
                                                }
                                                let _e2910 = local_117;
                                                local_118 = _e2910;
                                            }
                                            let _e2912 = local_118;
                                            rim_default = _e2912;
                                            let _e2914 = kIsInstPass;
                                            let _e2916 = frame;
                                            let _e2922 = flags;
                                            if ((!(_e2914) && (_e2916.rim_shader.w > 0.5f)) && ((_e2922 & kFlagInstanced) == 0u)) {
                                                let _e2927 = frame;
                                                local_119 = _e2927.rim_tint_dirt.xyz;
                                            } else {
                                                local_119 = vec3(1f);
                                            }
                                            let _e2933 = local_119;
                                            rim_xml_tint = _e2933;
                                            let _e2935 = submat;
                                            let _e2938 = submat;
                                            let _e2942 = submat;
                                            let _e2946 = submat;
                                            is_brake_or_hub = ((((_e2935 == 3u) || (_e2938 == 4u)) || (_e2942 == 13u)) || (_e2946 == 14u));
                                            let _e2951 = is_brake_or_hub;
                                            let _e2953 = submat;
                                            let _e2957 = flags;
                                            is_rim_painted = ((!(_e2951) && (_e2953 != 2u)) && ((_e2957 & kFlagRimPaint) != 0u));
                                            let _e2963 = is_rim_painted;
                                            if _e2963 {
                                                let _e2964 = draw_tint;
                                                let _e2966 = rim_xml_tint;
                                                local_120 = (_e2964.xyz * _e2966);
                                            } else {
                                                let _e2968 = rim_default;
                                                local_120 = _e2968;
                                            }
                                            let _e2970 = local_120;
                                            rim_paint = _e2970;
                                            let _e2972 = draw;
                                            wblur = clamp(_e2972.params.w, 0f, 1f);
                                            let _e2979 = flags;
                                            if ((_e2979 & kFlagBlurRim) != 0u) {
                                                {
                                                    let _e2985 = wblur;
                                                    let _e2987 = draw_tint;
                                                    blur_vis = (smoothstep(0.05f, 0.55f, _e2985) * clamp(_e2987.w, 0f, 1f));
                                                    let _e2994 = blur_vis;
                                                    if (_e2994 <= 0.004f) {
                                                        discard;
                                                    }
                                                    let _e2997 = flags;
                                                    if ((_e2997 & kFlagSlot1_) != 0u) {
                                                        let _e3001 = t1_;
                                                        local_121 = _e3001;
                                                    } else {
                                                        let _e3002 = t0_;
                                                        local_121 = _e3002;
                                                    }
                                                    let _e3004 = local_121;
                                                    btex = _e3004;
                                                    let _e3006 = is_rim_painted;
                                                    if _e3006 {
                                                        {
                                                            let _e3007 = btex;
                                                            bluma = clamp(((dot(_e3007.xyz, vec3<f32>(0.2126f, 0.7152f, 0.0722f)) * 1.45f) + 0.12f), 0.2f, 1.15f);
                                                            let _e3022 = rim_paint;
                                                            let _e3023 = bluma;
                                                            let _e3025 = btex;
                                                            let _e3027 = rim_xml_tint;
                                                            base = mix((_e3022 * _e3023), (_e3025.xyz * _e3027), vec3(0.15f));
                                                        }
                                                    } else {
                                                        {
                                                            let _e3032 = btex;
                                                            let _e3034 = rim_xml_tint;
                                                            base = (_e3032.xyz * _e3034);
                                                        }
                                                    }
                                                    let _e3036 = btex;
                                                    let _e3038 = blur_vis;
                                                    alpha_2 = clamp((_e3036.w * _e3038), 0f, 1f);
                                                    let _e3043 = alpha_2;
                                                    if (_e3043 <= 0.01f) {
                                                        discard;
                                                    }
                                                }
                                            } else {
                                                let _e3046 = kAllowOpaqueMats;
                                                let _e3047 = kIsGlassBlend;
                                                if (_e3046 || _e3047) {
                                                    {
                                                        let _e3049 = flags;
                                                        if ((_e3049 & kFlagNoSlot0_) == 0u) {
                                                            {
                                                                let _e3053 = is_brake_or_hub;
                                                                if _e3053 {
                                                                    {
                                                                        let _e3054 = rim_default;
                                                                        let _e3055 = t0_;
                                                                        let _e3057 = t0_;
                                                                        base = mix(_e3054, _e3055.xyz, vec3(_e3057.w));
                                                                    }
                                                                } else {
                                                                    let _e3061 = is_rim_painted;
                                                                    if _e3061 {
                                                                        {
                                                                            let _e3062 = t0_;
                                                                            luma_ao = clamp(((dot(_e3062.xyz, vec3<f32>(0.2126f, 0.7152f, 0.0722f)) * 1.45f) + 0.12f), 0.2f, 1.15f);
                                                                            let _e3077 = rim_paint;
                                                                            let _e3078 = luma_ao;
                                                                            let _e3080 = t0_;
                                                                            let _e3082 = t0_;
                                                                            base = mix((_e3077 * _e3078), _e3080.xyz, vec3(_e3082.w));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e3086 = t0_;
                                                                            let _e3088 = rim_xml_tint;
                                                                            base = (_e3086.xyz * _e3088);
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            {
                                                                let _e3090 = rim_paint;
                                                                base = _e3090;
                                                            }
                                                        }
                                                        let _e3091 = kIsGlassBlend;
                                                        let _e3092 = flags;
                                                        let _e3097 = wblur;
                                                        if ((_e3091 && ((_e3092 & kFlagHasBlurMesh) != 0u)) && (_e3097 > 0.35f)) {
                                                            {
                                                                let _e3104 = wblur;
                                                                alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e3104)), 0f, 1f);
                                                                is_fading_spoke = true;
                                                            }
                                                        }
                                                        let _e3111 = kAllowOpaqueMats;
                                                        let _e3114 = kIsInstPass;
                                                        let _e3117 = flags;
                                                        let _e3122 = wblur;
                                                        let _e3126 = flags;
                                                        if (((((_e3111 && !(kMobileFast)) && !(_e3114)) && ((_e3117 & kFlagHasBlurMesh) == 0u)) && (_e3122 > 0.01f)) && ((_e3126 & kFlagNoSlot0_) == 0u)) {
                                                            {
                                                                let _e3131 = v_uv0_1;
                                                                duv_1 = (_e3131 - vec2(0.5f));
                                                                let _e3136 = base;
                                                                acc = _e3136;
                                                                let _e3138 = wblur;
                                                                span = (_e3138 * 0.52f);
                                                                loop {
                                                                    let _e3145 = k_1;
                                                                    if !((_e3145 <= 3i)) {
                                                                        break;
                                                                    }
                                                                    {
                                                                        let _e3152 = k_1;
                                                                        if (_e3152 == 0i) {
                                                                            continue;
                                                                        }
                                                                        let _e3155 = k_1;
                                                                        let _e3157 = span;
                                                                        a_3 = (f32(_e3155) * (_e3157 / 3f));
                                                                        let _e3162 = a_3;
                                                                        ca = cos(_e3162);
                                                                        let _e3165 = a_3;
                                                                        sa = sin(_e3165);
                                                                        let _e3170 = ca;
                                                                        let _e3171 = duv_1;
                                                                        let _e3174 = sa;
                                                                        let _e3175 = duv_1;
                                                                        let _e3179 = sa;
                                                                        let _e3180 = duv_1;
                                                                        let _e3183 = ca;
                                                                        let _e3184 = duv_1;
                                                                        ruv = (vec2(0.5f) + vec2<f32>(((_e3170 * _e3171.x) - (_e3174 * _e3175.y)), ((_e3179 * _e3180.x) + (_e3183 * _e3184.y))));
                                                                        let _e3191 = ruv;
                                                                        let _e3192 = textureSample(slot0_tex, slot0_smp, _e3191);
                                                                        s0_1 = _e3192;
                                                                        let _e3194 = is_brake_or_hub;
                                                                        if _e3194 {
                                                                            {
                                                                                let _e3195 = acc;
                                                                                let _e3196 = rim_default;
                                                                                let _e3197 = s0_1;
                                                                                let _e3199 = s0_1;
                                                                                acc = (_e3195 + mix(_e3196, _e3197.xyz, vec3(_e3199.w)));
                                                                            }
                                                                        } else {
                                                                            let _e3204 = is_rim_painted;
                                                                            if _e3204 {
                                                                                {
                                                                                    let _e3205 = s0_1;
                                                                                    sluma = clamp(((dot(_e3205.xyz, vec3<f32>(0.2126f, 0.7152f, 0.0722f)) * 1.45f) + 0.12f), 0.2f, 1.15f);
                                                                                    let _e3220 = acc;
                                                                                    let _e3221 = rim_paint;
                                                                                    let _e3222 = sluma;
                                                                                    let _e3224 = s0_1;
                                                                                    let _e3226 = s0_1;
                                                                                    acc = (_e3220 + mix((_e3221 * _e3222), _e3224.xyz, vec3(_e3226.w)));
                                                                                }
                                                                            } else {
                                                                                {
                                                                                    let _e3231 = acc;
                                                                                    let _e3232 = s0_1;
                                                                                    let _e3234 = rim_xml_tint;
                                                                                    acc = (_e3231 + (_e3232.xyz * _e3234));
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                    continuing {
                                                                        let _e3149 = k_1;
                                                                        k_1 = (_e3149 + 1i);
                                                                    }
                                                                }
                                                                let _e3237 = base;
                                                                let _e3238 = acc;
                                                                let _e3242 = wblur;
                                                                base = mix(_e3237, (_e3238 / vec3(7f)), vec3((_e3242 * 0.92f)));
                                                                let _e3247 = base;
                                                                let _e3248 = base;
                                                                let _e3257 = wblur;
                                                                base = mix(_e3247, (vec3(dot(_e3248, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e3257 * 0.22f)));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            let _e3262 = submat;
                                            if (_e3262 == 1u) {
                                                {
                                                    metal = 0.94f;
                                                    gloss = 0.96f;
                                                    reflectivity = 0.72f;
                                                }
                                            } else {
                                                let _e3268 = submat;
                                                if (_e3268 == 2u) {
                                                    {
                                                        metal = 0.2f;
                                                        gloss = 0.28f;
                                                        reflectivity = 0.04f;
                                                    }
                                                } else {
                                                    let _e3274 = submat;
                                                    let _e3277 = submat;
                                                    if ((_e3274 == 3u) || (_e3277 == 13u)) {
                                                        {
                                                            metal = 0.65f;
                                                            gloss = 0.52f;
                                                            reflectivity = 0.24f;
                                                        }
                                                    } else {
                                                        let _e3284 = submat;
                                                        if (_e3284 == 14u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.24f;
                                                                reflectivity = 0.06f;
                                                            }
                                                        } else {
                                                            let _e3290 = submat;
                                                            if (_e3290 == 4u) {
                                                                {
                                                                    metal = 0.72f;
                                                                    gloss = 0.7f;
                                                                    reflectivity = 0.35f;
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3298 = wblur;
                                                                    gloss = mix(0.8f, 0.9f, _e3298);
                                                                    metal = 0.66f;
                                                                    let _e3301 = kIsInstPass;
                                                                    let _e3303 = frame;
                                                                    let _e3309 = flags;
                                                                    if ((!(_e3301) && (_e3303.rim_shader.w > 0.5f)) && ((_e3309 & kFlagInstanced) == 0u)) {
                                                                        let _e3315 = frame;
                                                                        let _e3319 = frame;
                                                                        local_122 = clamp(((0.42f * _e3315.rim_shader.y) * _e3319.rim_shader.z), 0.08f, 0.9f);
                                                                    } else {
                                                                        local_122 = 0.42f;
                                                                    }
                                                                    let _e3328 = local_122;
                                                                    reflectivity = _e3328;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    } else {
                                        let _e3329 = kAllowOpaqueMats;
                                        let _e3330 = kIsGlassBlend;
                                        let _e3332 = klass;
                                        if ((_e3329 || _e3330) && (_e3332 == kChrome)) {
                                            {
                                                let _e3335 = draw;
                                                wblur_1 = clamp(_e3335.params.w, 0f, 1f);
                                                let _e3342 = flags;
                                                let _e3346 = flags;
                                                if (((_e3342 & kFlagCutout) != 0u) && ((_e3346 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e3351 = t0_;
                                                        if (_e3351.w < 0.35f) {
                                                            discard;
                                                        }
                                                        let _e3355 = t0_;
                                                        alpha_2 = _e3355.w;
                                                    }
                                                }
                                                let _e3357 = flags;
                                                if ((_e3357 & kFlagBlurRim) != 0u) {
                                                    {
                                                        let _e3363 = wblur_1;
                                                        let _e3365 = draw_tint;
                                                        blur_vis_1 = (smoothstep(0.05f, 0.55f, _e3363) * clamp(_e3365.w, 0f, 1f));
                                                        let _e3372 = blur_vis_1;
                                                        if (_e3372 <= 0.004f) {
                                                            discard;
                                                        }
                                                        let _e3375 = flags;
                                                        if ((_e3375 & kFlagSlot1_) != 0u) {
                                                            let _e3379 = t1_;
                                                            local_123 = _e3379;
                                                        } else {
                                                            let _e3380 = t0_;
                                                            local_123 = _e3380;
                                                        }
                                                        let _e3382 = local_123;
                                                        btex_1 = _e3382;
                                                        let _e3388 = btex_1;
                                                        base = mix(vec3<f32>(0.76f, 0.78f, 0.82f), _e3388.xyz, vec3(0.75f));
                                                        let _e3393 = btex_1;
                                                        let _e3395 = blur_vis_1;
                                                        alpha_2 = clamp((_e3393.w * _e3395), 0f, 1f);
                                                        let _e3400 = alpha_2;
                                                        if (_e3400 <= 0.01f) {
                                                            discard;
                                                        }
                                                    }
                                                } else {
                                                    let _e3403 = kAllowOpaqueMats;
                                                    let _e3404 = kIsGlassBlend;
                                                    if (_e3403 || _e3404) {
                                                        {
                                                            let _e3406 = kIsGlassBlend;
                                                            let _e3407 = flags;
                                                            let _e3412 = wblur_1;
                                                            if ((_e3406 && ((_e3407 & kFlagHasBlurMesh) != 0u)) && (_e3412 > 0.35f)) {
                                                                {
                                                                    let _e3419 = wblur_1;
                                                                    alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e3419)), 0f, 1f);
                                                                    is_fading_spoke = true;
                                                                }
                                                            }
                                                            let _e3426 = kAllowOpaqueMats;
                                                            let _e3429 = kIsInstPass;
                                                            let _e3432 = flags;
                                                            let _e3437 = wblur_1;
                                                            let _e3441 = flags;
                                                            if (((((_e3426 && !(kMobileFast)) && !(_e3429)) && ((_e3432 & kFlagHasBlurMesh) == 0u)) && (_e3437 > 0.01f)) && ((_e3441 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3446 = v_uv0_1;
                                                                    duv_2 = (_e3446 - vec2(0.5f));
                                                                    let _e3451 = t0_;
                                                                    acc_1 = _e3451.xyz;
                                                                    let _e3454 = wblur_1;
                                                                    span_1 = (_e3454 * 0.52f);
                                                                    loop {
                                                                        let _e3461 = k_2;
                                                                        if !((_e3461 <= 3i)) {
                                                                            break;
                                                                        }
                                                                        {
                                                                            let _e3468 = k_2;
                                                                            if (_e3468 == 0i) {
                                                                                continue;
                                                                            }
                                                                            let _e3471 = k_2;
                                                                            let _e3473 = span_1;
                                                                            a_4 = (f32(_e3471) * (_e3473 / 3f));
                                                                            let _e3478 = a_4;
                                                                            ca_1 = cos(_e3478);
                                                                            let _e3481 = a_4;
                                                                            sa_1 = sin(_e3481);
                                                                            let _e3486 = ca_1;
                                                                            let _e3487 = duv_2;
                                                                            let _e3490 = sa_1;
                                                                            let _e3491 = duv_2;
                                                                            let _e3495 = sa_1;
                                                                            let _e3496 = duv_2;
                                                                            let _e3499 = ca_1;
                                                                            let _e3500 = duv_2;
                                                                            ruv_1 = (vec2(0.5f) + vec2<f32>(((_e3486 * _e3487.x) - (_e3490 * _e3491.y)), ((_e3495 * _e3496.x) + (_e3499 * _e3500.y))));
                                                                            let _e3507 = acc_1;
                                                                            let _e3508 = ruv_1;
                                                                            let _e3509 = textureSample(slot0_tex, slot0_smp, _e3508);
                                                                            acc_1 = (_e3507 + _e3509.xyz);
                                                                        }
                                                                        continuing {
                                                                            let _e3465 = k_2;
                                                                            k_2 = (_e3465 + 1i);
                                                                        }
                                                                    }
                                                                    let _e3512 = base;
                                                                    let _e3513 = acc_1;
                                                                    let _e3517 = wblur_1;
                                                                    base = mix(_e3512, (_e3513 / vec3(7f)), vec3((_e3517 * 0.88f)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3522 = submat;
                                                if (_e3522 == 24u) {
                                                    {
                                                        let _e3525 = flags;
                                                        if ((_e3525 & kFlagSlot1_) != 0u) {
                                                            let _e3529 = t1_;
                                                            local_124 = (_e3529.xyz * 0.55f);
                                                        } else {
                                                            local_124 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                        }
                                                        let _e3538 = local_124;
                                                        base = _e3538;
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
                                            let _e3545 = kAllowOpaqueMats;
                                            let _e3546 = klass;
                                            if (_e3545 && (_e3546 == kWorld)) {
                                                {
                                                    let _e3549 = draw_tint;
                                                    base = _e3549.xyz;
                                                    reflectivity = 0.02f;
                                                    gloss = 0.05f;
                                                }
                                            } else {
                                                let _e3553 = kAllowOpaqueMats;
                                                let _e3554 = klass;
                                                if (_e3553 && (_e3554 == kCarbon)) {
                                                    {
                                                        let _e3557 = flags;
                                                        if ((_e3557 & kFlagSlot1_) != 0u) {
                                                            let _e3561 = t1_;
                                                            local_125 = _e3561.w;
                                                        } else {
                                                            local_125 = 0.5f;
                                                        }
                                                        let _e3565 = local_125;
                                                        cf_weave = _e3565;
                                                        let _e3571 = cf_weave;
                                                        base = mix(vec3(0.015f), vec3(0.055f), vec3(_e3571));
                                                        is_clearcoat = true;
                                                        coat_uses_smooth_normal = true;
                                                        let _e3576 = submat;
                                                        if (_e3576 == 25u) {
                                                            local_126 = 0.05f;
                                                        } else {
                                                            local_126 = 0.12f;
                                                        }
                                                        let _e3582 = local_126;
                                                        paint_metallic = _e3582;
                                                        paint_scale = 1f;
                                                        let _e3584 = submat;
                                                        if (_e3584 == 25u) {
                                                            local_127 = 0.03f;
                                                        } else {
                                                            local_127 = 0.06f;
                                                        }
                                                        let _e3590 = local_127;
                                                        reflectivity = _e3590;
                                                        let _e3591 = submat;
                                                        if (_e3591 == 25u) {
                                                            local_128 = 0.65f;
                                                        } else {
                                                            local_128 = 0.9f;
                                                        }
                                                        let _e3597 = local_128;
                                                        gloss = _e3597;
                                                    }
                                                } else {
                                                    let _e3598 = kAllowOpaqueMats;
                                                    let _e3599 = klass;
                                                    if (_e3598 && (_e3599 == kOpaque)) {
                                                        {
                                                            let _e3602 = flags;
                                                            let _e3606 = flags;
                                                            let _e3611 = flags;
                                                            if ((((_e3602 & kFlagCutout) != 0u) && ((_e3606 & kFlagGrille) == 0u)) && ((_e3611 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3616 = t0_;
                                                                    if (_e3616.w < 0.35f) {
                                                                        discard;
                                                                    }
                                                                    let _e3620 = t0_;
                                                                    alpha_2 = _e3620.w;
                                                                }
                                                            }
                                                            let _e3622 = flags;
                                                            if ((_e3622 & kFlagGrille) != 0u) {
                                                                {
                                                                    gloss = 0.25f;
                                                                    reflectivity = 0.04f;
                                                                }
                                                            } else {
                                                                let _e3628 = flags;
                                                                if ((_e3628 & kFlagFlat) != 0u) {
                                                                    {
                                                                        gloss = 0.15f;
                                                                        reflectivity = 0.03f;
                                                                    }
                                                                } else {
                                                                    let _e3634 = submat;
                                                                    if (_e3634 == 26u) {
                                                                        {
                                                                            let _e3637 = flags;
                                                                            if ((_e3637 & kFlagNoSlot0_) == 0u) {
                                                                                let _e3641 = t0_;
                                                                                local_129 = _e3641.xyz;
                                                                            } else {
                                                                                local_129 = vec3(0.75f);
                                                                            }
                                                                            let _e3646 = local_129;
                                                                            base = _e3646;
                                                                            metal = 0.82f;
                                                                            gloss = 0.9f;
                                                                            reflectivity = 0.65f;
                                                                            diffuse_scale = 0.3f;
                                                                        }
                                                                    } else {
                                                                        let _e3651 = submat;
                                                                        if (_e3651 == 27u) {
                                                                            {
                                                                                let _e3654 = flags;
                                                                                if ((_e3654 & kFlagNoSlot0_) == 0u) {
                                                                                    let _e3658 = t0_;
                                                                                    local_130 = _e3658.xyz;
                                                                                } else {
                                                                                    local_130 = vec3(0.4f);
                                                                                }
                                                                                let _e3663 = local_130;
                                                                                base = (_e3663 * 0.3f);
                                                                                metal = 0.45f;
                                                                                gloss = 0.5f;
                                                                                reflectivity = 0.12f;
                                                                            }
                                                                        } else {
                                                                            let _e3669 = submat;
                                                                            if (_e3669 == 28u) {
                                                                                {
                                                                                    let _e3672 = flags;
                                                                                    if ((_e3672 & kFlagNoSlot0_) != 0u) {
                                                                                        base = vec3<f32>(0.045f, 0.047f, 0.05f);
                                                                                    } else {
                                                                                        let _e3682 = t0_;
                                                                                        let _e3684 = t0_;
                                                                                        let _e3688 = draw;
                                                                                        base = (mix(vec3(0f), _e3682.xyz, vec3(_e3684.w)) * _e3688.tint.xyz);
                                                                                    }
                                                                                    gloss = 0.18f;
                                                                                    reflectivity = 0.03f;
                                                                                }
                                                                            } else {
                                                                                let _e3694 = submat;
                                                                                if (_e3694 == 29u) {
                                                                                    {
                                                                                        let _e3697 = flags;
                                                                                        if ((_e3697 & kFlagNoSlot0_) == 0u) {
                                                                                            let _e3703 = t0_;
                                                                                            local_131 = mix(vec3(0.45f), clamp(_e3703.xyz, vec3(0f), vec3(1f)), vec3(0.55f));
                                                                                        } else {
                                                                                            local_131 = vec3(1f);
                                                                                        }
                                                                                        let _e3716 = local_131;
                                                                                        ao_r = _e3716;
                                                                                        let _e3722 = ao_r;
                                                                                        base = (vec3<f32>(0.55f, 0.02f, 0.02f) * _e3722);
                                                                                        gloss = 0.62f;
                                                                                        reflectivity = 0.045f;
                                                                                    }
                                                                                } else {
                                                                                    let _e3726 = submat;
                                                                                    if (_e3726 == 18u) {
                                                                                        {
                                                                                            let _e3729 = flags;
                                                                                            if ((_e3729 & kFlagNoSlot0_) == 0u) {
                                                                                                let _e3735 = t0_;
                                                                                                local_132 = mix(vec3(0.35f), clamp(_e3735.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                                            } else {
                                                                                                local_132 = vec3(1f);
                                                                                            }
                                                                                            let _e3748 = local_132;
                                                                                            ao = _e3748;
                                                                                            let _e3750 = flags;
                                                                                            if ((_e3750 & kFlagSlot1_) != 0u) {
                                                                                                let _e3758 = t1_;
                                                                                                local_133 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3758.xyz * 0.35f), vec3(0.7f));
                                                                                            } else {
                                                                                                local_133 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                                            }
                                                                                            let _e3770 = local_133;
                                                                                            uc = _e3770;
                                                                                            let _e3772 = uc;
                                                                                            let _e3773 = ao;
                                                                                            base = (_e3772 * _e3773);
                                                                                            gloss = 0.1f;
                                                                                            reflectivity = 0.02f;
                                                                                        }
                                                                                    } else {
                                                                                        let _e3777 = flags;
                                                                                        if ((_e3777 & kFlagNoSlot0_) != 0u) {
                                                                                            {
                                                                                                base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                                gloss = 0.15f;
                                                                                                reflectivity = 0.025f;
                                                                                            }
                                                                                        } else {
                                                                                            let _e3787 = t0_;
                                                                                            let _e3791 = n_geom;
                                                                                            if ((_e3787.w < 0.1f) && (_e3791.y < -0.45f)) {
                                                                                                {
                                                                                                    let _e3803 = t0_;
                                                                                                    base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3803.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
                        }
                    }
                }
            }
            let _e3816 = kAllowOpaqueMats;
            let _e3819 = kIsInstPass;
            let _e3823 = klass;
            let _e3825 = klass;
            let _e3828 = klass;
            let _e3831 = klass;
            let _e3834 = klass;
            let _e3836 = flags;
            if (((_e3816 && !(kCarClean)) && !((kMobileFast && _e3819))) && (((((_e3823 == kPaint) || (_e3825 == kOpaque)) || (_e3828 == kCarbon)) || (_e3831 == kRim)) || ((_e3834 == kLamp) && ((_e3836 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3843 = kIsInstPass;
                    let _e3844 = flags;
                    inst_dd = (_e3843 || ((_e3844 & kFlagInstanced) != 0u));
                    let _e3850 = frame;
                    dmg_zones_v = _e3850.damage_zones;
                    let _e3853 = frame;
                    dmg_scratch_v = _e3853.damage_dirt.w;
                    let _e3857 = frame;
                    body_dirt_v = _e3857.damage_dirt.x;
                    let _e3861 = inst_dd;
                    if _e3861 {
                        {
                            let _e3862 = v_instance_1;
                            let _e3864 = global.car_instances[_e3862];
                            zbits = u32(round(max(_e3864.pad.y, 0f)));
                            let _e3872 = zbits;
                            let _e3876 = zbits;
                            let _e3882 = zbits;
                            let _e3888 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e3872 & 63u)), f32(((_e3876 >> 6u) & 63u)), f32(((_e3882 >> 12u) & 63u)), f32(((_e3888 >> 18u) & 63u))) * 0.015873017f);
                            let _e3899 = v_instance_1;
                            let _e3901 = global.car_instances[_e3899];
                            dmg_scratch_v = clamp(_e3901.pad.z, 0f, 1f);
                            let _e3907 = v_instance_1;
                            let _e3909 = global.car_instances[_e3907];
                            dbits = u32(round(max(_e3909.pad.w, 0f)));
                            let _e3917 = dbits;
                            body_dirt_v = (f32((_e3917 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3927 = v_local_pos_1;
                    let _e3931 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3927.z)) * _e3931.x);
                    let _e3937 = v_local_pos_1;
                    let _e3940 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3937.z) * _e3940.y);
                    let _e3946 = v_local_pos_1;
                    let _e3950 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3946.x)) * _e3950.z);
                    let _e3956 = v_local_pos_1;
                    let _e3959 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3956.x) * _e3959.w);
                    let _e3963 = z_front;
                    let _e3964 = z_rear;
                    let _e3966 = x_left;
                    let _e3967 = x_right;
                    local_dmg = clamp(max(max(_e3963, _e3964), max(_e3966, _e3967)), 0f, 1f);
                    let _e3974 = local_dmg;
                    let _e3977 = dmg_scratch_v;
                    if ((_e3974 > 0.02f) && (_e3977 > 0.01f)) {
                        {
                            let _e3981 = local_dmg;
                            let _e3982 = dmg_scratch_v;
                            dmg_amt = clamp((_e3981 * _e3982), 0f, 1f);
                            let _e3988 = kIsPlayerDrive;
                            let _e3990 = inst_dd;
                            if ((kMobileFast || _e3988) || _e3990) {
                                local_134 = 0.55f;
                            } else {
                                let _e3995 = v_local_pos_1;
                                let _e3999 = v_local_pos_1;
                                let _e4004 = v_local_pos_1;
                                let _e4009 = fbm(vec2<f32>(((_e3995.z * 7.5f) + (_e3999.x * 3f)), (_e4004.y * 22f)));
                                local_134 = smoothstep(0.48f, 0.84f, _e4009);
                            }
                            let _e4012 = local_134;
                            streak = _e4012;
                            let _e4021 = flags;
                            if ((_e4021 & kFlagDamageMap) != 0u) {
                                {
                                    let _e4025 = v_uv0_1;
                                    let _e4026 = textureSample(damage_map_tex, damage_map_smp, _e4025);
                                    dm = _e4026;
                                    let _e4028 = dm;
                                    let _e4030 = t0_;
                                    alpha_delta = clamp((_e4028.w - _e4030.w), 0f, 1f);
                                    let _e4039 = dm;
                                    let _e4041 = t0_;
                                    let _e4047 = t0_;
                                    let _e4049 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e4039.xyz - _e4041.xyz))) * step(0.95f, min(_e4047.w, _e4049.w)));
                                    let _e4055 = alpha_delta;
                                    let _e4056 = opaque_delta;
                                    tex_dmg = max(_e4055, _e4056);
                                    let _e4059 = tex_dmg;
                                    let _e4062 = dmg_amt;
                                    let _e4067 = dmg_amt;
                                    scratch_mask = clamp(((_e4059 * smoothstep(0.02f, 0.55f, _e4062)) * (0.45f + (0.55f * _e4067))), 0f, 0.92f);
                                    let _e4074 = dm;
                                    dm_safe = min(_e4074.xyz, vec3(0.36f));
                                    let _e4090 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e4090)));
                                    let _e4095 = dm_safe;
                                    let _e4096 = bare_metal;
                                    let _e4099 = tex_dmg;
                                    dmg_col = mix(_e4095, _e4096, vec3((smoothstep(0.5f, 0.9f, _e4099) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e4105 = v_uv0_1;
                                    let _e4108 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e4105 * 4f));
                                    dp_4 = _e4108.xyz;
                                    let _e4111 = streak;
                                    let _e4112 = dmg_amt;
                                    scratch_mask = clamp(((_e4111 * _e4112) * 0.65f), 0f, 0.65f);
                                    let _e4123 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e4123, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e4130 = base;
                            let _e4131 = dmg_col;
                            let _e4132 = scratch_mask;
                            base = mix(_e4130, _e4131, vec3(_e4132));
                            let _e4135 = gloss;
                            let _e4137 = scratch_mask;
                            gloss = mix(_e4135, 0.14f, (_e4137 * 0.85f));
                            let _e4141 = metal;
                            let _e4145 = scratch_mask;
                            metal = mix(_e4141, 0.45f, smoothstep(0.5f, 0.88f, _e4145));
                            let _e4148 = coat_mask;
                            let _e4150 = scratch_mask;
                            coat_mask = (_e4148 * (1f - (_e4150 * 0.92f)));
                        }
                    }
                    let _e4155 = body_dirt_v;
                    if (_e4155 > 0.01f) {
                        {
                            let _e4161 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e4161.y));
                            let _e4166 = v_local_pos_1;
                            let _e4170 = v_local_pos_1;
                            let _e4174 = v_local_pos_1;
                            dirt_uv = ((_e4166.xz * 0.75f) + vec2<f32>((_e4170.y * 0.9f), (_e4174.y * 0.6f)));
                            let _e4181 = dirt_uv;
                            let _e4184 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e4181 * 2.5f));
                            dpat = _e4184;
                            let _e4186 = inst_dd;
                            let _e4188 = frame;
                            has_car_dirt = (!(_e4186) && ((u32((max(_e4188.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e4206 = has_car_dirt;
                            let _e4207 = flags;
                            let _e4212 = klass;
                            let _e4215 = klass;
                            if (((_e4206 && ((_e4207 & kFlagNoSlot0_) == 0u)) && (_e4212 != kRim)) && (_e4215 != kCarbon)) {
                                {
                                    let _e4218 = v_uv0_1;
                                    let _e4219 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e4218);
                                    dmsk = _e4219;
                                    let _e4221 = dmsk;
                                    let _e4223 = dmsk;
                                    let _e4225 = dmsk;
                                    m_1 = clamp(max(_e4221.x, max(_e4223.y, _e4225.w)), 0.05f, 1f);
                                    let _e4232 = body_dirt_v;
                                    let _e4235 = low_mask;
                                    let _e4238 = m_1;
                                    dirt = clamp(((_e4232 * mix(0.45f, 1.05f, _e4235)) * _e4238), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e4243 = dirt_uv;
                                    let _e4246 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e4243 * 1.2f));
                                    dmsk_1 = _e4246;
                                    let _e4248 = dmsk_1;
                                    let _e4250 = dmsk_1;
                                    m_1 = clamp(max(_e4248.x, _e4250.w), 0.15f, 1f);
                                    let _e4256 = body_dirt_v;
                                    let _e4257 = low_mask;
                                    let _e4263 = m_1;
                                    dirt = clamp(((_e4256 * ((_e4257 * 0.85f) + 0.2f)) * _e4263), 0f, 0.88f);
                                }
                            }
                            let _e4272 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e4272.xyz * 0.45f), vec3(0.65f));
                            let _e4280 = base;
                            let _e4281 = mud_col;
                            let _e4282 = dirt;
                            base = mix(_e4280, _e4281, vec3(_e4282));
                            let _e4285 = gloss;
                            let _e4287 = dirt;
                            gloss = mix(_e4285, 0.08f, (_e4287 * 0.92f));
                            let _e4291 = metal;
                            let _e4293 = dirt;
                            metal = mix(_e4291, 0f, (_e4293 * 0.95f));
                            let _e4297 = coat_mask;
                            let _e4299 = dirt;
                            coat_mask = (_e4297 * (1f - (_e4299 * 0.95f)));
                        }
                    }
                }
            }
            let _e4306 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e4306);
            let _e4309 = klass;
            let _e4311 = frame;
            ext_cabin = ((_e4309 == kInterior) && (_e4311.shadow_bias.y < 0.5f));
            let _e4318 = klass;
            let _e4320 = klass;
            let _e4323 = klass;
            let _e4325 = submat;
            if (((_e4318 == kInterior) || (_e4320 == kGauge)) || ((_e4323 == kChrome) && (_e4325 == 24u))) {
                {
                    let _e4330 = occlusion;
                    let _e4331 = ext_cabin;
                    if _e4331 {
                        local_135 = 0.64f;
                    } else {
                        local_135 = 0.72f;
                    }
                    let _e4335 = local_135;
                    occlusion = (_e4330 * _e4335);
                }
            }
            let _e4337 = frame;
            let _e4344 = safe_unit(_e4337.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e4344;
            let _e4346 = view;
            let _e4347 = key;
            let _e4348 = safe_half_vec(_e4346, _e4347);
            h_6 = _e4348;
            let _e4350 = n_6;
            let _e4351 = h_6;
            nh_3 = clamp(dot(_e4350, _e4351), 0f, 1f);
            let _e4357 = n_6;
            let _e4358 = key;
            ndl = clamp(dot(_e4357, _e4358), 0f, 1f);
            let _e4364 = ext_cabin;
            if _e4364 {
                let _e4365 = ndl;
                ndl = (_e4365 * 0.34f);
            }
            let _e4384 = occlusion;
            occ_refl = _e4384;
            let _e4391 = frame;
            if (kDriveMode || (_e4391.drive.w > 0.5f)) {
                {
                    let _e4397 = frame;
                    let _e4400 = frame;
                    if (dot(_e4397.drive.xyz, _e4400.drive.xyz) > 0.000001f) {
                        let _e4406 = frame;
                        local_136 = normalize(_e4406.drive.xyz);
                    } else {
                        local_136 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e4415 = local_136;
                    up_3 = _e4415;
                    let _e4416 = frame;
                    if (_e4416.car_sun_color.w >= 0f) {
                        let _e4421 = frame;
                        local_138 = _e4421.car_sun_color.xyz;
                    } else {
                        let _e4424 = frame;
                        if (_e4424.sun_color.w >= 0f) {
                            let _e4429 = frame;
                            local_137 = (_e4429.sun_color.xyz * 0.48f);
                        } else {
                            local_137 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e4445 = local_137;
                        local_138 = _e4445;
                    }
                    let _e4447 = local_138;
                    sun_col_1 = _e4447;
                    let _e4449 = frame;
                    if (_e4449.sun_color.w >= 0f) {
                        let _e4454 = frame;
                        local_139 = _e4454.car_light_top.xyz;
                    } else {
                        local_139 = kSkyColour;
                    }
                    let _e4458 = local_139;
                    sky_col = _e4458;
                    let _e4460 = frame;
                    if (_e4460.sun_color.w >= 0f) {
                        let _e4465 = frame;
                        local_140 = _e4465.car_light_bot.xyz;
                    } else {
                        local_140 = kGroundColour;
                    }
                    let _e4469 = local_140;
                    gnd_col_1 = _e4469;
                    let _e4471 = frame;
                    if (_e4471.ground_color.w >= -0.5f) {
                        let _e4477 = frame;
                        local_141 = (_e4477.ground_color.xyz * 0.16f);
                    } else {
                        local_141 = vec3(0f);
                    }
                    let _e4485 = local_141;
                    world_gnd_bounce = _e4485;
                    let _e4487 = gnd_col_1;
                    let _e4488 = world_gnd_bounce;
                    let _e4489 = sky_col;
                    gnd_col_1 = max(_e4487, max(_e4488, min((_e4489 * 0.08f), vec3(0.018f))));
                    let _e4497 = frame;
                    if (_e4497.sun_color.w >= 0f) {
                        let _e4502 = frame;
                        local_142 = clamp(_e4502.sun_color.w, 0f, 1f);
                    } else {
                        let _e4508 = frame;
                        local_142 = clamp(_e4508.shadow.z, 0f, 1f);
                    }
                    let _e4515 = local_142;
                    shadow_scale = _e4515;
                    let _e4517 = kIsInstPass;
                    let _e4518 = kIsGlassBlend;
                    let _e4520 = flags;
                    fast_car_sh = (_e4517 || ((kMobileFast && _e4518) && ((_e4520 & kFlagInstanced) != 0u)));
                    let _e4527 = shadow_scale;
                    let _e4530 = ndl;
                    if ((_e4527 > 0.001f) && (_e4530 > 0f)) {
                        let _e4534 = v_position_1;
                        let _e4535 = n_geom;
                        let _e4536 = fast_car_sh;
                        let _e4537 = drive_shadow(_e4534, _e4535, _e4536);
                        local_143 = _e4537;
                    } else {
                        local_143 = 1f;
                    }
                    let _e4540 = local_143;
                    raw_lit = _e4540;
                    let _e4544 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e4544);
                    let _e4549 = raw_lit;
                    let _e4550 = term_w;
                    let _e4552 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e4549, _e4550), _e4552);
                    let _e4560 = n_6;
                    let _e4561 = key;
                    let _e4565 = shadow_scale;
                    sun_hemi = mix(1f, mix(0.56f, 1f, smoothstep(-0.25f, 0.25f, dot(_e4560, _e4561))), _e4565);
                    let _e4569 = n_6;
                    let _e4570 = up_3;
                    sh_t = (pow(clamp((0.5f + (0.5f * dot(_e4569, _e4570))), 0f, 1f), 1.85f) * 0.56f);
                    let _e4583 = lit_2;
                    let _e4584 = sun_hemi;
                    let _e4587 = shadow_scale;
                    let _e4589 = shadow_ambient_tint(((1f - (_e4583 * _e4584)) * _e4587));
                    sh_amb_tint = _e4589;
                    let _e4591 = sun_col_1;
                    let _e4592 = ndl;
                    let _e4594 = lit_2;
                    let _e4598 = occlusion;
                    let _e4601 = gnd_col_1;
                    let _e4602 = sky_col;
                    let _e4603 = sh_t;
                    let _e4606 = occlusion;
                    let _e4608 = sh_amb_tint;
                    let _e4610 = sun_hemi;
                    diffuse_light = ((((_e4591 * _e4592) * _e4594) * mix(0.6f, 1f, _e4598)) + (((mix(_e4601, _e4602, vec3(_e4603)) * _e4606) * _e4608) * _e4610));
                    let _e4613 = kIsGlassBlend;
                    let _e4615 = flags;
                    skip_inst_glass_lights = ((kMobileFast && _e4613) && ((_e4615 & kFlagInstanced) != 0u));
                    if kMobileFast {
                        let _e4621 = kIsInstPass;
                        if _e4621 {
                            local_144 = 2i;
                        } else {
                            local_144 = 4i;
                        }
                        let _e4625 = local_144;
                        local_145 = _e4625;
                    } else {
                        local_145 = 24i;
                    }
                    let _e4628 = local_145;
                    hl_cap = _e4628;
                    let _e4630 = headlights;
                    let _e4636 = hl_cap;
                    hl_count = min(i32((_e4630.count_night.x + 0.5f)), _e4636);
                    let _e4639 = headlights;
                    hl_night = _e4639.count_night.y;
                    let _e4644 = skip_inst_glass_lights;
                    let _e4647 = hl_count;
                    let _e4651 = hl_night;
                    if kMobileFast {
                        local_146 = 0.02f;
                    } else {
                        local_146 = 0.004f;
                    }
                    let _e4655 = local_146;
                    let _e4659 = kIsInstPass;
                    let _e4662 = eye_dist;
                    if ((((!(kCarDayOnly) && !(_e4644)) && (_e4647 > 0i)) && (_e4651 > _e4655)) && ((!(kMobileFast) || !(_e4659)) || (_e4662 < 36f))) {
                        {
                            loop {
                                let _e4672 = i_3;
                                let _e4673 = hl_count;
                                if !((_e4672 < _e4673)) {
                                    break;
                                }
                                {
                                    let _e4679 = i_3;
                                    let _e4682 = headlights.beams[_e4679];
                                    origin = _e4682.origin_range.xyz;
                                    let _e4686 = i_3;
                                    let _e4689 = headlights.beams[_e4686];
                                    range = _e4689.origin_range.w;
                                    let _e4693 = v_position_1;
                                    let _e4694 = origin;
                                    to_p = (_e4693 - _e4694);
                                    let _e4697 = to_p;
                                    let _e4698 = to_p;
                                    d2_1 = dot(_e4697, _e4698);
                                    let _e4701 = d2_1;
                                    let _e4702 = range;
                                    let _e4703 = range;
                                    let _e4706 = d2_1;
                                    if ((_e4701 >= (_e4702 * _e4703)) || (_e4706 < 1.2f)) {
                                        continue;
                                    }
                                    let _e4710 = i_3;
                                    let _e4713 = headlights.beams[_e4710];
                                    bdir = _e4713.dir_power.xyz;
                                    let _e4717 = to_p;
                                    let _e4718 = bdir;
                                    if (dot(_e4717, _e4718) <= 0.35f) {
                                        continue;
                                    }
                                    let _e4722 = i_3;
                                    let _e4725 = headlights.beams[_e4722];
                                    let _e4727 = v_position_1;
                                    c_10 = (_e4725.proj * vec4<f32>(_e4727.x, _e4727.y, _e4727.z, 1f));
                                    let _e4735 = c_10;
                                    if (_e4735.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e4739 = c_10;
                                    let _e4741 = c_10;
                                    buv = (((_e4739.xy / vec2(_e4741.w)) * 0.5f) + vec2(0.5f));
                                    let _e4751 = buv;
                                    let _e4755 = buv;
                                    let _e4760 = buv;
                                    let _e4765 = buv;
                                    if ((((_e4751.x <= 0f) || (_e4755.x >= 1f)) || (_e4760.y <= 0f)) || (_e4765.y >= 1f)) {
                                        continue;
                                    }
                                    let _e4770 = buv;
                                    let _e4771 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4770);
                                    ck = _e4771;
                                    let _e4773 = ck;
                                    let _e4775 = ck;
                                    let _e4778 = ck;
                                    let _e4781 = ck;
                                    pattern = (max(max(_e4773.x, _e4775.y), _e4778.z) * max(_e4781.w, 0.25f));
                                    let _e4787 = d2_1;
                                    dist = sqrt(_e4787);
                                    let _e4791 = dist;
                                    let _e4792 = range;
                                    att = pow(clamp(f32((1f - (_e4791 / _e4792))), 0f, 1f), 1.45f);
                                    let _e4804 = buv;
                                    let _e4811 = buv;
                                    let _e4819 = buv;
                                    let _e4827 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4804.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4811.x)))) * smoothstep(0f, 0.08f, f32(_e4819.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4827.y))));
                                    let _e4834 = n_6;
                                    let _e4835 = to_p;
                                    let _e4837 = dist;
                                    facing = max(dot(_e4834, vec3<f32>((-(_e4835) / vec3(_e4837)))), 0f);
                                    let _e4845 = hl_sum;
                                    let _e4846 = i_3;
                                    let _e4849 = headlights.beams[_e4846];
                                    let _e4852 = pattern;
                                    let _e4854 = att;
                                    let _e4856 = edge_1;
                                    let _e4858 = facing;
                                    let _e4860 = i_3;
                                    let _e4863 = headlights.beams[_e4860];
                                    hl_sum = (_e4845 + (((((_e4849.color.xyz * _e4852) * _e4854) * _e4856) * _e4858) * _e4863.dir_power.w));
                                }
                                continuing {
                                    let _e4676 = i_3;
                                    i_3 = (_e4676 + 1i);
                                }
                            }
                            let _e4868 = diffuse_light;
                            let _e4869 = hl_sum;
                            let _e4870 = hl_night;
                            diffuse_light = (_e4868 + ((_e4869 * _e4870) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_147 = 2i;
                    } else {
                        local_147 = 6i;
                    }
                    let _e4878 = local_147;
                    dyn_cap = _e4878;
                    let _e4880 = frame;
                    let _e4887 = dyn_cap;
                    dyn_count = clamp(i32((_e4880.dyn_light_meta.x + 0.5f)), 0i, _e4887);
                    let _e4891 = skip_inst_glass_lights;
                    let _e4894 = dyn_count;
                    if ((!(kCarDayOnly) && !(_e4891)) && (_e4894 > 0i)) {
                        {
                            let _e4903 = gloss;
                            std_pow = mix(12f, 220f, _e4903);
                            let _e4906 = frame;
                            if (_e4906.ground_color.w >= -0.5f) {
                                local_148 = 1f;
                            } else {
                                local_148 = 0f;
                            }
                            let _e4915 = local_148;
                            let _e4918 = up_3;
                            let _e4919 = key;
                            let _e4924 = frame;
                            day_sun_k = ((_e4915 * smoothstep(0.06f, 0.3f, dot(_e4918, _e4919))) * (1f - clamp(_e4924.sky_color.w, 0f, 1f)));
                            loop {
                                let _e4935 = i_4;
                                let _e4936 = dyn_count;
                                if !((_e4935 < _e4936)) {
                                    break;
                                }
                                {
                                    let _e4942 = i_4;
                                    let _e4945 = frame.dyn_light_pos[_e4942];
                                    lpos = _e4945.xyz;
                                    let _e4948 = i_4;
                                    let _e4951 = frame.dyn_light_pos[_e4948];
                                    radius_1 = max(_e4951.w, 0.5f);
                                    let _e4956 = lpos;
                                    let _e4957 = v_position_1;
                                    to_l = (_e4956 - _e4957);
                                    let _e4960 = to_l;
                                    let _e4961 = to_l;
                                    d2_2 = dot(_e4960, _e4961);
                                    let _e4964 = radius_1;
                                    let _e4965 = radius_1;
                                    r2_ = (_e4964 * _e4965);
                                    let _e4968 = d2_2;
                                    let _e4969 = r2_;
                                    let _e4971 = d2_2;
                                    if ((_e4968 >= _e4969) || (_e4971 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4975 = d2_2;
                                    dist_1 = sqrt(_e4975);
                                    let _e4978 = to_l;
                                    let _e4979 = dist_1;
                                    L = vec3<f32>((_e4978 / vec3(_e4979)));
                                    let _e4984 = n_6;
                                    let _e4985 = L;
                                    ndl_l = max(dot(_e4984, _e4985), 0f);
                                    let _e4990 = ndl_l;
                                    if (_e4990 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4993 = d2_2;
                                    let _e4994 = r2_;
                                    ratio = f32((_e4993 / _e4994));
                                    let _e4999 = ratio;
                                    let _e5000 = ratio;
                                    win = clamp((1f - (_e4999 * _e5000)), 0f, 1f);
                                    let _e5007 = win;
                                    let _e5008 = win;
                                    let _e5012 = d2_2;
                                    att_1 = ((_e5007 * _e5008) / f32((1f + (0.28f * _e5012))));
                                    let _e5018 = i_4;
                                    let _e5021 = frame.dyn_light_col[_e5018];
                                    raw_lc = _e5021.xyz;
                                    let _e5024 = raw_lc;
                                    let _e5026 = raw_lc;
                                    let _e5031 = raw_lc;
                                    let _e5033 = raw_lc;
                                    is_red_brake = ((_e5024.x > (_e5026.y * 4.5f)) && (_e5031.x > (_e5033.z * 6f)));
                                    let _e5040 = is_red_brake;
                                    if _e5040 {
                                        let _e5043 = day_sun_k;
                                        local_149 = mix(1f, 0.05f, _e5043);
                                    } else {
                                        let _e5047 = day_sun_k;
                                        local_149 = mix(1f, 0.65f, _e5047);
                                    }
                                    let _e5050 = local_149;
                                    dyn_day_atten = _e5050;
                                    let _e5052 = raw_lc;
                                    let _e5053 = att_1;
                                    let _e5054 = dyn_day_atten;
                                    lcol = (_e5052 * (_e5053 * _e5054));
                                    let _e5058 = i_4;
                                    let _e5061 = frame.dyn_light_col[_e5058];
                                    spec_s = max(_e5061.w, 0f);
                                    let _e5066 = dyn_diff;
                                    let _e5067 = lcol;
                                    let _e5068 = ndl_l;
                                    dyn_diff = (_e5066 + (_e5067 * _e5068));
                                    if !(kMobileFast) {
                                        {
                                            let _e5072 = L;
                                            let _e5073 = view;
                                            let _e5074 = safe_half_vec(_e5072, _e5073);
                                            H_l = _e5074;
                                            let _e5076 = n_6;
                                            let _e5077 = H_l;
                                            nh_l = clamp(dot(_e5076, _e5077), 0f, 1f);
                                            let _e5083 = dyn_spec_coat;
                                            let _e5084 = lcol;
                                            let _e5085 = nh_l;
                                            let _e5087 = ggx_d(_e5085, 0.09f);
                                            let _e5091 = ndl_l;
                                            let _e5093 = spec_s;
                                            dyn_spec_coat = (_e5083 + (((_e5084 * (_e5087 * 0.045f)) * _e5091) * _e5093));
                                            let _e5096 = dyn_spec_std;
                                            let _e5097 = lcol;
                                            let _e5098 = nh_l;
                                            let _e5099 = std_pow;
                                            let _e5100 = safe_spec_pow(_e5098, _e5099);
                                            let _e5103 = std_pow;
                                            let _e5109 = ndl_l;
                                            let _e5111 = gloss;
                                            let _e5113 = spec_s;
                                            dyn_spec_std = (_e5096 + (((((_e5097 * f32(_e5100)) * ((_e5103 + 8f) * 0.035f)) * _e5109) * _e5111) * _e5113));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4939 = i_4;
                                    i_4 = (_e4939 + 1i);
                                }
                            }
                            let _e5116 = diffuse_light;
                            let _e5117 = dyn_diff;
                            diffuse_light = (_e5116 + _e5117);
                        }
                    }
                    let _e5119 = sun_col_1;
                    direct_col = _e5119;
                    let _e5120 = klass;
                    let _e5122 = submat;
                    if ((_e5120 == kChrome) && (_e5122 != 24u)) {
                        local_150 = 0.5f;
                    } else {
                        local_150 = 0.3f;
                    }
                    let _e5129 = local_150;
                    damp = _e5129;
                    let _e5131 = occlusion;
                    let _e5132 = damp;
                    let _e5134 = lit_2;
                    let _e5135 = sun_hemi;
                    occ_refl = (_e5131 * mix(_e5132, 1f, (_e5134 * _e5135)));
                }
            } else {
                {
                    let _e5139 = frame;
                    fill = normalize(_e5139.fill_light.xyz);
                    let _e5144 = n_6;
                    let _e5146 = env(_e5144, 6f);
                    let _e5147 = frame;
                    let _e5151 = occlusion;
                    let _e5153 = frame;
                    let _e5156 = ndl;
                    let _e5160 = occlusion;
                    let _e5163 = frame;
                    let _e5166 = n_6;
                    let _e5167 = fill;
                    let _e5172 = occlusion;
                    let _e5175 = frame;
                    diffuse_light = (((_e5146 * _e5147.tint_light.xyz) * _e5151) + ((((_e5153.key_light.w * _e5156) * mix(0.5f, 1f, _e5160)) + ((_e5163.fill_light.w * max(dot(_e5166, _e5167), 0f)) * _e5172)) * _e5175.tint_light.xyz));
                    let _e5180 = frame;
                    let _e5183 = frame;
                    direct_col = (_e5180.key_light.w * _e5183.tint_light.xyz);
                }
            }
            let _e5190 = flags;
            if ((kCarPassMode == 0i) && ((_e5190 & kFlagMirror) != 0u)) {
                {
                    let _e5195 = frame;
                    let _e5200 = draw;
                    let _e5206 = draw;
                    if (((_e5195.shadow_far_bias.w > 0.5f) && (_e5200.uv1_.y > 0f)) && (_e5206.uv1_.w > 0f)) {
                        {
                            let _e5216 = submat;
                            if (_e5216 == 10u) {
                                {
                                    u_lo = 0.004f;
                                    u_hi = 0.329f;
                                }
                            } else {
                                let _e5221 = submat;
                                if (_e5221 == 12u) {
                                    {
                                        u_lo = 0.671f;
                                        u_hi = 0.996f;
                                    }
                                }
                            }
                            let _e5226 = draw;
                            mir_mode = u32((max(_e5226.params.w, 0f) + 0.5f));
                            let _e5239 = mir_mode;
                            if ((_e5239 & 1u) != 0u) {
                                {
                                    let _e5244 = v_uv0_1;
                                    let _e5246 = draw;
                                    let _e5250 = draw;
                                    u_loc = clamp(((_e5244.x - _e5246.uv1_.x) * _e5250.uv1_.y), 0f, 1f);
                                    let _e5257 = mir_mode;
                                    if ((_e5257 & 2u) != 0u) {
                                        let _e5263 = u_loc;
                                        u_loc = (1f - _e5263);
                                    }
                                    let _e5265 = v_uv0_1;
                                    let _e5267 = draw;
                                    let _e5271 = draw;
                                    v_loc = clamp(((_e5265.y - _e5267.uv1_.z) * _e5271.uv1_.w), 0f, 1f);
                                    let _e5278 = mir_mode;
                                    if ((_e5278 & 4u) != 0u) {
                                        let _e5284 = v_loc;
                                        v_loc = (1f - _e5284);
                                    }
                                }
                            } else {
                                {
                                    let _e5286 = v_position_1;
                                    let _e5288 = draw;
                                    let _e5292 = draw;
                                    u_loc = clamp(((_e5286.x - _e5288.uv1_.x) * _e5292.uv1_.y), 0f, 1f);
                                    let _e5300 = v_position_1;
                                    let _e5302 = draw;
                                    let _e5306 = draw;
                                    v_loc = clamp((1f - ((_e5300.y - _e5302.uv1_.z) * _e5306.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e5314 = u_lo;
                            let _e5315 = u_hi;
                            let _e5317 = u_loc;
                            let _e5320 = v_loc;
                            muv_3 = vec2<f32>(mix(_e5314, _e5315, (1f - _e5317)), clamp(_e5320, 0.01f, 0.99f));
                            let _e5326 = muv_3;
                            let _e5327 = textureSample(mirror_map_tex, mirror_map_smp, _e5326);
                            colour_2 = (_e5327.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e5331 = r;
                            let _e5333 = env(_e5331, 0.25f);
                            colour_2 = (_e5333 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e5337 = kIsGlassAdd;
                let _e5338 = kIsGlassBlend;
                let _e5342 = klass;
                if (_e5337 || ((_e5338 || (kCarPassMode == 0i)) && (_e5342 == kGlass))) {
                    {
                        let _e5346 = kIsGlassAdd;
                        let _e5347 = flags;
                        let _e5351 = submat;
                        if (_e5346 || (((_e5347 & kFlagCover) != 0u) && (_e5351 == 8u))) {
                            {
                                let _e5356 = occlusion;
                                let _e5359 = lit_2;
                                let _e5360 = sun_hemi;
                                cov_occ = (_e5356 * mix(0.24f, 1f, (_e5359 * _e5360)));
                                let _e5365 = r;
                                let _e5367 = env(_e5365, 0f);
                                let _e5368 = frame;
                                let _e5372 = cov_occ;
                                cov_refl = ((_e5367 * _e5368.reflect_tint.xyz) * _e5372);
                                let _e5375 = direct_col;
                                let _e5376 = nh_3;
                                let _e5378 = safe_spec_pow(_e5376, 128f);
                                let _e5383 = ndl;
                                let _e5385 = lit_2;
                                let _e5387 = dyn_spec_coat;
                                cov_spec = (((((_e5375 * f32(_e5378)) * 1.4f) * _e5383) * _e5385) + (_e5387 * 0.65f));
                                let _e5392 = flags;
                                let _e5396 = draw;
                                if (((_e5392 & kFlagSlot1_) != 0u) && (_e5396.params.w > 0.01f)) {
                                    {
                                        let _e5409 = nv;
                                        F_cov = clamp((0.038f + (0.8177f * pow((1f - _e5409), 5f))), 0.038f, 0.9f);
                                        let _e5419 = draw_tint;
                                        if (_e5419.w > 0.01f) {
                                            let _e5423 = draw_tint;
                                            local_151 = _e5423.w;
                                        } else {
                                            local_151 = 0.7f;
                                        }
                                        let _e5427 = local_151;
                                        lens_ps = _e5427;
                                        let _e5429 = t1_;
                                        let _e5431 = lens_ps;
                                        let _e5433 = diffuse_light;
                                        lens_diff = (((_e5429.xyz * _e5431) * _e5433) * 0.15f);
                                        let _e5441 = flags;
                                        if ((_e5441 & kFlagLampEmissive) != 0u) {
                                            {
                                                let _e5445 = t1_;
                                                let _e5447 = t1_;
                                                let _e5449 = t1_;
                                                peak_1 = max(_e5445.x, max(_e5447.y, _e5449.z));
                                                let _e5458 = peak_1;
                                                lens_detail_1 = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e5458));
                                                let _e5464 = nv;
                                                ang_1 = (0.65f + (0.35f * pow(_e5464, 0.85f)));
                                                let _e5470 = draw_tint;
                                                let _e5472 = lens_detail_1;
                                                let _e5474 = ang_1;
                                                if kLinearOut {
                                                    local_152 = 1.85f;
                                                } else {
                                                    local_152 = 0.95f;
                                                }
                                                let _e5479 = local_152;
                                                cov_emit = (((_e5470.xyz * _e5472) * _e5474) * _e5479);
                                            }
                                        }
                                        let _e5481 = lens_diff;
                                        let _e5482 = F_cov;
                                        let _e5483 = cov_refl;
                                        let _e5486 = cov_spec;
                                        let _e5488 = cov_emit;
                                        colour_2 = (((_e5481 + (_e5482 * _e5483)) + _e5486) + _e5488);
                                    }
                                } else {
                                    {
                                        let _e5490 = draw_tint;
                                        let _e5494 = draw_tint;
                                        is_red_2 = ((_e5490.x > 0.15f) && (_e5494.y < 0.05f));
                                        let _e5500 = draw_tint;
                                        let _e5504 = draw_tint;
                                        let _e5509 = draw_tint;
                                        is_amber_2 = (((_e5500.x > 0.35f) && (_e5504.y > 0.1f)) && (_e5509.z < 0.05f));
                                        let _e5518 = nv;
                                        F_cov_1 = mix(0.1f, 0.4f, pow((1f - _e5518), 5f));
                                        let _e5524 = is_red_2;
                                        if _e5524 {
                                            let _e5529 = diffuse_light;
                                            local_154 = (vec3<f32>(0.032f, 0.001f, 0.001f) * _e5529);
                                        } else {
                                            let _e5531 = is_amber_2;
                                            if _e5531 {
                                                let _e5536 = diffuse_light;
                                                local_153 = (vec3<f32>(0.095f, 0.036f, 0.003f) * _e5536);
                                            } else {
                                                local_153 = vec3(0f);
                                            }
                                            let _e5541 = local_153;
                                            local_154 = _e5541;
                                        }
                                        let _e5543 = local_154;
                                        lens_diff_1 = _e5543;
                                        let _e5545 = lens_diff_1;
                                        let _e5546 = F_cov_1;
                                        let _e5547 = cov_refl;
                                        let _e5550 = cov_spec;
                                        colour_2 = ((_e5545 + (_e5546 * _e5547)) + _e5550);
                                    }
                                }
                                alpha_2 = 1f;
                            }
                        } else {
                            let _e5553 = submat;
                            if (_e5553 == 6u) {
                                {
                                    let _e5556 = base;
                                    let _e5557 = diffuse_light;
                                    colour_2 = (_e5556 * (_e5557 + vec3(0.02f)));
                                }
                            } else {
                                {
                                    let _e5562 = frame;
                                    let _e5567 = flags;
                                    cockpit_interior_glass_1 = ((_e5562.shadow_bias.y > 0.5f) && ((_e5567 & kFlagInstanced) == 0u));
                                    let _e5573 = cockpit_interior_glass_1;
                                    let _e5575 = frame;
                                    drive_ext_glass = (!(_e5573) && (kDriveMode || (_e5575.drive.w > 0.5f)));
                                    let _e5583 = cockpit_interior_glass_1;
                                    if _e5583 {
                                        let _e5587 = nv;
                                        local_155 = clamp((0.047f + (0.7f * pow((1f - _e5587), 4.35f))), 0.047f, 0.92f);
                                    } else {
                                        let _e5599 = nv;
                                        local_155 = clamp((0.045f + (0.76f * pow((1f - _e5599), 4.35f))), 0.045f, 0.86f);
                                    }
                                    let _e5609 = local_155;
                                    F_glass = _e5609;
                                    let _e5611 = cockpit_interior_glass_1;
                                    if _e5611 {
                                        local_157 = 0.18f;
                                    } else {
                                        let _e5613 = drive_ext_glass;
                                        if _e5613 {
                                            local_156 = 0.56f;
                                        } else {
                                            local_156 = 0.78f;
                                        }
                                        let _e5617 = local_156;
                                        local_157 = _e5617;
                                    }
                                    let _e5619 = local_157;
                                    glass_refl_damp = _e5619;
                                    let _e5621 = r;
                                    let _e5623 = env(_e5621, 0f);
                                    raw_glass_env = _e5623;
                                    let _e5625 = drive_ext_glass;
                                    if _e5625 {
                                        {
                                            let _e5626 = raw_glass_env;
                                            let _e5629 = raw_glass_env;
                                            raw_glass_env = (_e5626 / (vec3(1f) + (_e5629 * 0.1f)));
                                        }
                                    }
                                    let _e5636 = occlusion;
                                    let _e5640 = lit_2;
                                    glass_occ = (mix(0.72f, 1f, _e5636) * mix(0.75f, 1f, _e5640));
                                    let _e5644 = raw_glass_env;
                                    let _e5645 = frame;
                                    let _e5649 = glass_occ;
                                    let _e5652 = glass_crack_vein;
                                    let _e5657 = glass_refl_damp;
                                    glass_refl = ((((_e5644 * _e5645.reflect_tint.xyz) * _e5649) * (1f - (_e5652 * 0.55f))) * _e5657);
                                    let _e5660 = direct_col;
                                    let _e5661 = nh_3;
                                    let _e5663 = safe_spec_pow(_e5661, 280f);
                                    let _e5668 = ndl;
                                    let _e5670 = lit_2;
                                    let _e5673 = glass_crack_vein;
                                    let _e5678 = cockpit_interior_glass_1;
                                    if _e5678 {
                                        local_158 = 0.35f;
                                    } else {
                                        local_158 = 1f;
                                    }
                                    let _e5682 = local_158;
                                    sun_glass_spec = ((((((_e5660 * f32(_e5663)) * 0.45f) * _e5668) * _e5670) * (1f - (_e5673 * 0.6f))) * _e5682);
                                    let _e5685 = sun_glass_spec;
                                    let _e5686 = dyn_spec_coat;
                                    let _e5688 = glass_crack_vein;
                                    glass_spec = (_e5685 + (_e5686 * (1f - (_e5688 * 0.5f))));
                                    let _e5699 = diffuse_light;
                                    let _e5700 = direct_col;
                                    let _e5705 = glass_crack_vein;
                                    crack_scatter = (((vec3<f32>(0.48f, 0.56f, 0.54f) * (_e5699 + (_e5700 * 0.25f))) * _e5705) * 0.42f);
                                    if kLinearOut {
                                        let _e5710 = alpha_2;
                                        local_159 = _e5710;
                                    } else {
                                        let _e5711 = alpha_2;
                                        local_159 = pow(clamp(_e5711, 0f, 1f), 2.2f);
                                    }
                                    let _e5718 = local_159;
                                    glass_premul = _e5718;
                                    let _e5720 = base;
                                    let _e5721 = diffuse_light;
                                    let _e5723 = glass_premul;
                                    let _e5725 = F_glass;
                                    let _e5726 = glass_refl;
                                    let _e5729 = glass_spec;
                                    let _e5731 = crack_scatter;
                                    let _e5733 = emissive;
                                    colour_2 = ((((((_e5720 * _e5721) * _e5723) + (_e5725 * _e5726)) + _e5729) + _e5731) + _e5733);
                                    let _e5735 = alpha_2;
                                    let _e5736 = F_glass;
                                    let _e5737 = cockpit_interior_glass_1;
                                    if _e5737 {
                                        local_160 = 0.18f;
                                    } else {
                                        local_160 = 0.16f;
                                    }
                                    let _e5741 = local_160;
                                    alpha_2 = clamp((_e5735 + (_e5736 * _e5741)), 0f, 0.88f);
                                }
                            }
                        }
                    }
                } else {
                    let _e5747 = kAllowOpaqueMats;
                    let _e5748 = is_clearcoat;
                    if (_e5747 && _e5748) {
                        {
                            let _e5750 = coat_uses_smooth_normal;
                            if _e5750 {
                                let _e5751 = n_smooth;
                                local_161 = _e5751;
                            } else {
                                let _e5752 = n_6;
                                local_161 = _e5752;
                            }
                            let _e5754 = local_161;
                            n_coat = _e5754;
                            let _e5758 = kIsInstPass;
                            let _e5761 = coat_uses_smooth_normal;
                            let _e5764 = frame;
                            let _e5770 = eye_dist;
                            let _e5774 = coat_mask;
                            if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e5758)) && !(_e5761)) && (_e5764.phase_b_params.x > 0.5f)) && (_e5770 < 4f)) && (_e5774 > 0.05f)) {
                                {
                                    let _e5781 = eye_dist;
                                    let _e5784 = coat_mask;
                                    peel_fade = ((1f - smoothstep(1.8f, 4f, _e5781)) * _e5784);
                                    let _e5787 = n_6;
                                    an_p = abs(_e5787);
                                    let _e5790 = an_p;
                                    let _e5792 = an_p;
                                    let _e5795 = an_p;
                                    let _e5797 = an_p;
                                    if ((_e5790.y >= _e5792.x) && (_e5795.y >= _e5797.z)) {
                                        let _e5801 = v_local_pos_1;
                                        local_163 = _e5801.xz;
                                    } else {
                                        let _e5803 = an_p;
                                        let _e5805 = an_p;
                                        if (_e5803.x >= _e5805.z) {
                                            let _e5808 = v_local_pos_1;
                                            local_162 = _e5808.zy;
                                        } else {
                                            let _e5810 = v_local_pos_1;
                                            local_162 = _e5810.xy;
                                        }
                                        let _e5813 = local_162;
                                        local_163 = _e5813;
                                    }
                                    let _e5815 = local_163;
                                    puv = _e5815;
                                    let _e5817 = puv;
                                    gp_1 = (_e5817 * 115f);
                                    let _e5821 = gp_1;
                                    let _e5822 = vnoise(_e5821);
                                    p0_ = _e5822;
                                    let _e5824 = gp_1;
                                    let _e5829 = vnoise((_e5824 + vec2<f32>(0.35f, 0f)));
                                    let _e5830 = p0_;
                                    let _e5832 = gp_1;
                                    let _e5837 = vnoise((_e5832 + vec2<f32>(0f, 0.35f)));
                                    let _e5838 = p0_;
                                    g_peel = vec2<f32>((_e5829 - _e5830), (_e5837 - _e5838));
                                    let _e5842 = n_6;
                                    let _e5843 = T_frame;
                                    let _e5844 = g_peel;
                                    let _e5847 = B_frame;
                                    let _e5848 = g_peel;
                                    let _e5853 = peel_fade;
                                    n_coat = normalize((_e5842 + (((_e5843 * _e5844.x) + (_e5847 * _e5848.y)) * (0.045f * _e5853))));
                                }
                            }
                            let _e5858 = view;
                            let _e5860 = n_coat;
                            r_coat = reflect(-(_e5858), _e5860);
                            let _e5863 = n_coat;
                            let _e5864 = view;
                            nv_c = clamp(dot(_e5863, _e5864), 0f, 1f);
                            let _e5870 = n_coat;
                            let _e5871 = key;
                            nl_c = clamp(dot(_e5870, _e5871), 0f, 1f);
                            let _e5877 = n_coat;
                            let _e5878 = h_6;
                            nh_c = clamp(dot(_e5877, _e5878), 0f, 1f);
                            let _e5884 = kIsInstPass;
                            let _e5885 = flags;
                            is_inst = (_e5884 || ((_e5885 & kFlagInstanced) != 0u));
                            let _e5897 = klass;
                            if (_e5897 == kCarbon) {
                                {
                                    p_fidx = 1.95f;
                                    let _e5900 = submat;
                                    if (_e5900 == 25u) {
                                        local_164 = 0.25f;
                                    } else {
                                        local_164 = 0.85f;
                                    }
                                    let _e5906 = local_164;
                                    p_fscl = _e5906;
                                    p_cube = 1f;
                                }
                            } else {
                                let _e5908 = is_inst;
                                if !(_e5908) {
                                    {
                                        let _e5910 = frame;
                                        p_fidx = clamp(_e5910.paint_shader_a.x, 1f, 5f);
                                        let _e5916 = frame;
                                        p_fscl = clamp(_e5916.paint_shader_a.y, 0f, 1.5f);
                                        let _e5922 = frame;
                                        p_cube = clamp(_e5922.paint_shader_a.z, 0f, 2f);
                                    }
                                }
                            }
                            let _e5928 = klass;
                            let _e5930 = p_fidx;
                            let _e5933 = p_fscl;
                            is_factory_matte = ((_e5928 != kCarbon) && ((_e5930 <= 1.25f) && (_e5933 <= 0.3f)));
                            let _e5938 = p_fidx;
                            let _e5941 = p_fidx;
                            f0_ratio = ((_e5938 - 1f) / (_e5941 + 1f));
                            let _e5946 = f0_ratio;
                            let _e5947 = f0_ratio;
                            let _e5949 = is_factory_matte;
                            if _e5949 {
                                local_165 = 0.004f;
                            } else {
                                local_165 = 0.038f;
                            }
                            let _e5953 = local_165;
                            F0_coat = clamp((_e5946 * _e5947), _e5953, 0.35f);
                            let _e5958 = nv_c;
                            omv_c = (1f - _e5958);
                            let _e5961 = omv_c;
                            let _e5962 = omv_c;
                            omv_c2_ = (_e5961 * _e5962);
                            let _e5966 = nl_c;
                            oml_c = (1f - _e5966);
                            let _e5969 = oml_c;
                            let _e5970 = oml_c;
                            oml_c2_ = (_e5969 * _e5970);
                            let _e5973 = is_factory_matte;
                            let _e5975 = frame;
                            if (!(_e5973) && (kDriveMode || (_e5975.drive.w > 0.5f))) {
                                let _e5982 = omv_c;
                                local_166 = pow(max(_e5982, 0f), 4.5f);
                            } else {
                                let _e5987 = omv_c2_;
                                let _e5988 = omv_c2_;
                                let _e5990 = omv_c;
                                local_166 = ((_e5987 * _e5988) * _e5990);
                            }
                            let _e5993 = local_166;
                            coat_fres_v = _e5993;
                            let _e5995 = F0_coat;
                            let _e5997 = F0_coat;
                            let _e5999 = p_fscl;
                            let _e6001 = coat_fres_v;
                            let _e6004 = F0_coat;
                            let _e6007 = coat_mask;
                            F_coat_v = (clamp((_e5995 + (((1f - _e5997) * _e5999) * _e6001)), _e6004, 0.9f) * _e6007);
                            let _e6010 = F0_coat;
                            let _e6012 = F0_coat;
                            let _e6014 = p_fscl;
                            let _e6016 = oml_c2_;
                            let _e6017 = oml_c2_;
                            let _e6019 = oml_c;
                            let _e6023 = F0_coat;
                            let _e6026 = coat_mask;
                            F_coat_l = (clamp((_e6010 + (((1f - _e6012) * _e6014) * ((_e6016 * _e6017) * _e6019))), _e6023, 0.9f) * _e6026);
                            let _e6031 = n_coat;
                            let _e6032 = up_3;
                            up_coat = smoothstep(0f, 0.6f, dot(_e6031, _e6032));
                            let _e6036 = frame;
                            if (kDriveMode || (_e6036.drive.w > 0.5f)) {
                                let _e6044 = up_coat;
                                local_167 = mix(0.56f, 1.24f, _e6044);
                            } else {
                                local_167 = 0.72f;
                            }
                            let _e6048 = local_167;
                            let _e6049 = is_factory_matte;
                            if _e6049 {
                                let _e6052 = p_fscl;
                                local_168 = mix(0.18f, 0.65f, clamp((_e6052 / 0.3f), 0f, 1f));
                            } else {
                                local_168 = 1f;
                            }
                            let _e6061 = local_168;
                            coat_env_scale = (_e6048 * _e6061);
                            let _e6064 = is_factory_matte;
                            if _e6064 {
                                local_170 = 3.8f;
                            } else {
                                let _e6066 = klass;
                                let _e6068 = submat;
                                if ((_e6066 == kCarbon) && (_e6068 == 25u)) {
                                    local_169 = 2.2f;
                                } else {
                                    local_169 = 0.2f;
                                }
                                let _e6075 = local_169;
                                local_170 = _e6075;
                            }
                            let _e6077 = local_170;
                            coat_env_lod = _e6077;
                            let _e6079 = r_coat;
                            let _e6080 = coat_env_lod;
                            let _e6081 = env(_e6079, _e6080);
                            let _e6082 = frame;
                            let _e6086 = occ_refl;
                            let _e6088 = coat_env_scale;
                            coat_refl = (((_e6081 * _e6082.reflect_tint.xyz) * _e6086) * _e6088);
                            let _e6091 = is_factory_matte;
                            if _e6091 {
                                local_172 = 0.32f;
                            } else {
                                let _e6093 = klass;
                                let _e6095 = submat;
                                if ((_e6093 == kCarbon) && (_e6095 == 25u)) {
                                    local_171 = 0.16f;
                                } else {
                                    local_171 = 0.065f;
                                }
                                let _e6102 = local_171;
                                local_172 = _e6102;
                            }
                            let _e6104 = local_172;
                            coat_rough = _e6104;
                            let _e6106 = p_fscl;
                            coat_spec_scale = clamp(_e6106, 0f, 1f);
                            let _e6111 = nh_c;
                            let _e6112 = coat_rough;
                            let _e6113 = ggx_d(_e6111, _e6112);
                            let _e6117 = coat_spec_scale;
                            coat_ggx = ((f32(_e6113) * 0.022f) * _e6117);
                            let _e6120 = is_inst;
                            let _e6122 = klass;
                            let _e6125 = frame;
                            if ((!(_e6120) && (_e6122 != kCarbon)) && (_e6125.paint_shader_a.w > 0.001f)) {
                                let _e6131 = nh_c;
                                let _e6132 = frame;
                                let _e6138 = safe_spec_pow(_e6131, clamp(_e6132.paint_shader_d.z, 8f, 256f));
                                let _e6140 = frame;
                                local_173 = ((f32(_e6138) * _e6140.paint_shader_a.w) * 0.35f);
                            } else {
                                local_173 = 0f;
                            }
                            let _e6148 = local_173;
                            xml_spec1_ = _e6148;
                            let _e6150 = direct_col;
                            let _e6151 = coat_ggx;
                            let _e6152 = xml_spec1_;
                            let _e6155 = nl_c;
                            let _e6157 = lit_2;
                            let _e6159 = dyn_spec_coat;
                            let _e6160 = coat_spec_scale;
                            let _e6163 = coat_mask;
                            coat_spec = (((((_e6150 * (_e6151 + _e6152)) * _e6155) * _e6157) + (_e6159 * _e6160)) * _e6163);
                            let _e6167 = F_coat_v;
                            let _e6170 = F_coat_l;
                            base_atten_direct = ((1f - _e6167) * (1f - _e6170));
                            let _e6175 = F_coat_v;
                            base_atten_ibl = (1f - _e6175);
                            let _e6180 = frame;
                            let _e6186 = klass;
                            if ((kDriveMode || (_e6180.drive.w > 0.5f)) && (_e6186 == kPaint)) {
                                {
                                    let _e6193 = v_local_pos_1;
                                    lower_ao = mix(0.62f, 1f, smoothstep(0.05f, 0.78f, _e6193.y));
                                    let _e6200 = ndl;
                                    let _e6201 = lit_2;
                                    sun_face = mix(0.76f, 0.96f, clamp((_e6200 * _e6201), 0f, 1f));
                                    let _e6208 = sun_face;
                                    let _e6209 = lower_ao;
                                    paint_drive_atten = (_e6208 * _e6209);
                                }
                            }
                            let _e6211 = base;
                            let _e6212 = paint_scale;
                            let _e6214 = paint_drive_atten;
                            let _e6216 = diffuse_light;
                            let _e6218 = base_atten_ibl;
                            basecoat = ((((_e6211 * _e6212) * _e6214) * _e6216) * _e6218);
                            let _e6221 = paint_metallic;
                            if (_e6221 > 0.01f) {
                                {
                                    let _e6224 = coat_uses_smooth_normal;
                                    if (kMobileFast && !(_e6224)) {
                                        let _e6227 = coat_refl;
                                        let _e6228 = p_cube;
                                        let _e6229 = coat_env_scale;
                                        local_174 = (_e6227 * (_e6228 / max(_e6229, 0.05f)));
                                    } else {
                                        let _e6234 = r;
                                        let _e6236 = env(_e6234, 3.4f);
                                        let _e6237 = frame;
                                        let _e6241 = occ_refl;
                                        let _e6243 = p_cube;
                                        local_174 = (((_e6236 * _e6237.reflect_tint.xyz) * _e6241) * _e6243);
                                    }
                                    let _e6246 = local_174;
                                    met_cube = _e6246;
                                    let _e6248 = is_inst;
                                    if _e6248 {
                                        local_175 = vec4<f32>(3f, 12f, 2f, 4f);
                                    } else {
                                        let _e6254 = frame;
                                        local_175 = _e6254.paint_shader_b;
                                    }
                                    let _e6257 = local_175;
                                    ps_b = _e6257;
                                    let _e6259 = ps_b;
                                    s2_gain = clamp((_e6259.x / 7f), 0.25f, 2.2f);
                                    let _e6268 = ps_b;
                                    s2_alpha = clamp((sqrt((2f / max((_e6268.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                    let _e6282 = nh_3;
                                    let _e6283 = s2_alpha;
                                    let _e6284 = ggx_d(_e6282, _e6283);
                                    let _e6288 = s2_gain;
                                    lobe_mid = ((f32(_e6284) * 0.15f) * _e6288);
                                    let _e6293 = is_inst;
                                    if !((kMobileFast && _e6293)) {
                                        {
                                            let _e6296 = ps_b;
                                            s3_gain = clamp((_e6296.z / 6f), 0.25f, 2.2f);
                                            let _e6305 = ps_b;
                                            s3_alpha = clamp((sqrt((2f / max((_e6305.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                            let _e6319 = nh_3;
                                            let _e6320 = s3_alpha;
                                            let _e6321 = ggx_d(_e6319, _e6320);
                                            let _e6325 = s3_gain;
                                            lobe_broad = ((f32(_e6321) * 0.24f) * _e6325);
                                        }
                                    }
                                    let _e6327 = base;
                                    flake_tint = mix(_e6327, vec3(0.95f), vec3(0.35f));
                                    let _e6334 = basecoat;
                                    let _e6335 = base;
                                    let _e6336 = met_cube;
                                    let _e6339 = paint_drive_atten;
                                    let _e6342 = paint_metallic;
                                    let _e6344 = base_atten_ibl;
                                    basecoat = (_e6334 + ((((_e6335 * _e6336) * (0.36f * _e6339)) * _e6342) * _e6344));
                                    let _e6347 = basecoat;
                                    let _e6348 = base;
                                    let _e6349 = direct_col;
                                    let _e6351 = lobe_mid;
                                    let _e6352 = lobe_broad;
                                    let _e6355 = ndl;
                                    let _e6357 = lit_2;
                                    let _e6359 = paint_metallic;
                                    let _e6361 = base_atten_direct;
                                    basecoat = (_e6347 + ((((((_e6348 * _e6349) * (_e6351 + _e6352)) * _e6355) * _e6357) * _e6359) * _e6361));
                                    let _e6368 = is_inst;
                                    let _e6371 = flake_boost;
                                    if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e6368)) && (_e6371 > 0.01f)) {
                                        {
                                            let _e6375 = v_local_pos_1;
                                            let _e6376 = n_6;
                                            let _e6377 = h_6;
                                            let _e6378 = T_frame;
                                            let _e6379 = B_frame;
                                            let _e6381 = frame;
                                            let _e6384 = eval_multiscale_flake(_e6375, _e6376, _e6377, _e6378, _e6379, 220f, _e6381.phase_b_params.x);
                                            glint = _e6384;
                                            let _e6386 = basecoat;
                                            let _e6387 = flake_tint;
                                            let _e6388 = direct_col;
                                            let _e6390 = glint;
                                            let _e6392 = flake_boost;
                                            let _e6394 = ndl;
                                            let _e6396 = lit_2;
                                            let _e6398 = paint_metallic;
                                            let _e6400 = base_atten_direct;
                                            basecoat = (_e6386 + (((((((_e6387 * _e6388) * _e6390) * _e6392) * _e6394) * _e6396) * _e6398) * _e6400));
                                        }
                                    }
                                }
                            }
                            let _e6403 = basecoat;
                            let _e6404 = F_coat_v;
                            let _e6405 = coat_refl;
                            let _e6408 = coat_spec;
                            let _e6410 = emissive;
                            colour_2 = (((_e6403 + (_e6404 * _e6405)) + _e6408) + _e6410);
                        }
                    } else {
                        let _e6412 = kAllowOpaqueMats;
                        let _e6413 = kIsInstPass;
                        let _e6417 = klass;
                        let _e6420 = submat;
                        let _e6423 = submat;
                        if (((_e6412 && !((kMobileFast && _e6413))) && (_e6417 == kRim)) && ((_e6420 == 3u) || (_e6423 == 13u))) {
                            {
                                let _e6428 = v_hub_radial_1;
                                let _e6429 = n_6;
                                let _e6430 = v_hub_radial_1;
                                let _e6431 = n_6;
                                rad_v = (_e6428 - (_e6429 * dot(_e6430, _e6431)));
                                let _e6436 = rad_v;
                                rlen = length(_e6436);
                                let _e6439 = rlen;
                                if (_e6439 > 0.0001f) {
                                    let _e6442 = rad_v;
                                    let _e6443 = rlen;
                                    local_176 = (_e6442 / vec3(_e6443));
                                } else {
                                    let _e6446 = T_frame;
                                    local_176 = _e6446;
                                }
                                let _e6448 = local_176;
                                R_axis = _e6448;
                                let _e6450 = n_6;
                                let _e6451 = R_axis;
                                T_axis = normalize(cross(_e6450, _e6451));
                                let _e6455 = n_6;
                                let _e6456 = h_6;
                                let _e6457 = T_axis;
                                let _e6458 = R_axis;
                                let _e6461 = aniso_ggx_d(_e6455, _e6456, _e6457, _e6458, 0.09f, 0.45f);
                                d_aniso = _e6461;
                                let _e6465 = base;
                                let _e6468 = metal;
                                rotor_f0_ = mix(vec3(0.04f), (_e6465 * 1.15f), vec3(_e6468));
                                let _e6473 = nv;
                                omv_rot = (1f - _e6473);
                                let _e6476 = omv_rot;
                                let _e6477 = omv_rot;
                                omv_rot2_ = (_e6476 * _e6477);
                                let _e6480 = rotor_f0_;
                                let _e6483 = rotor_f0_;
                                let _e6485 = omv_rot2_;
                                let _e6486 = omv_rot2_;
                                let _e6488 = omv_rot;
                                rotor_f = (_e6480 + ((vec3(1f) - _e6483) * ((_e6485 * _e6486) * _e6488)));
                                let _e6493 = direct_col;
                                let _e6494 = rotor_f;
                                let _e6496 = d_aniso;
                                let _e6500 = ndl;
                                let _e6502 = lit_2;
                                let _e6504 = dyn_spec_std;
                                aniso_spec = (((((_e6493 * _e6494) * (_e6496 * 0.18f)) * _e6500) * _e6502) + (_e6504 * 0.45f));
                                let _e6512 = kIsInstPass;
                                if !(_e6512) {
                                    {
                                        let _e6516 = flags;
                                        if ((_e6516 & kFlagInstanced) == 0u) {
                                            {
                                                let _e6520 = v_local_pos_1;
                                                disc_r = length(_e6520.yz);
                                                let _e6524 = draw;
                                                let _e6529 = draw;
                                                if ((_e6524.params.w >= 0.08f) && (_e6529.params.w <= 0.3f)) {
                                                    let _e6535 = draw;
                                                    local_177 = _e6535.params.w;
                                                } else {
                                                    local_177 = 0.175f;
                                                }
                                                let _e6540 = local_177;
                                                rotor_r = _e6540;
                                                let _e6542 = rotor_r;
                                                let _e6545 = rotor_r;
                                                let _e6548 = disc_r;
                                                let _e6551 = rotor_r;
                                                let _e6554 = rotor_r;
                                                let _e6557 = disc_r;
                                                pad_ring = (smoothstep((_e6542 * 0.42f), (_e6545 * 0.64f), _e6548) * (1f - smoothstep((_e6551 * 0.94f), (_e6554 * 1.18f), _e6557)));
                                                let _e6562 = submat;
                                                let _e6565 = v_position_1;
                                                is_rear_rotor = ((_e6562 == 13u) || (_e6565.z > 0.15f));
                                                let _e6571 = frame;
                                                let _e6574 = frame;
                                                front_h = max(_e6571.dyn_light_meta.y, _e6574.phase_b_params.y);
                                                let _e6579 = frame;
                                                let _e6584 = frame;
                                                if ((_e6579.dyn_light_meta.y > 0.0001f) || (_e6584.dyn_light_meta.z > 0.0001f)) {
                                                    let _e6590 = frame;
                                                    local_178 = _e6590.dyn_light_meta.z;
                                                } else {
                                                    let _e6593 = frame;
                                                    local_178 = (_e6593.phase_b_params.y * 0.4286f);
                                                }
                                                let _e6599 = local_178;
                                                rear_h = _e6599;
                                                let _e6601 = is_rear_rotor;
                                                if _e6601 {
                                                    let _e6602 = rear_h;
                                                    local_179 = _e6602;
                                                } else {
                                                    let _e6603 = front_h;
                                                    local_179 = _e6603;
                                                }
                                                let _e6605 = local_179;
                                                rotor_heat = _e6605;
                                                let _e6606 = rotor_heat;
                                                let _e6607 = blackbody_rotor_rgb(_e6606);
                                                let _e6608 = pad_ring;
                                                thermal_glow = (_e6607 * _e6608);
                                            }
                                        }
                                    }
                                }
                                let _e6610 = r;
                                let _e6612 = gloss;
                                let _e6616 = env(_e6610, ((1f - _e6612) * 6f));
                                let _e6617 = frame;
                                let _e6621 = occ_refl;
                                reflection = ((_e6616 * _e6617.reflect_tint.xyz) * _e6621);
                                let _e6624 = base;
                                let _e6626 = metal;
                                let _e6629 = diffuse_light;
                                let _e6631 = rotor_f;
                                let _e6632 = reflection;
                                let _e6637 = aniso_spec;
                                let _e6639 = thermal_glow;
                                let _e6641 = emissive;
                                colour_2 = ((((((_e6624 * (1f - _e6626)) * _e6629) + ((_e6631 * _e6632) * 0.85f)) + _e6637) + _e6639) + _e6641);
                            }
                        } else {
                            {
                                let _e6644 = nv;
                                omv_std = (1f - _e6644);
                                let _e6647 = omv_std;
                                let _e6648 = omv_std;
                                omv_std2_ = (_e6647 * _e6648);
                                let _e6651 = reflectivity;
                                let _e6652 = gloss;
                                let _e6653 = reflectivity;
                                let _e6655 = reflectivity;
                                let _e6657 = omv_std2_;
                                let _e6658 = omv_std2_;
                                let _e6660 = omv_std;
                                fresnel = (_e6651 + ((max(_e6652, _e6653) - _e6655) * ((_e6657 * _e6658) * _e6660)));
                                let _e6665 = fresnel;
                                let _e6667 = base;
                                let _e6670 = fresnel;
                                let _e6673 = metal;
                                specular_colour = mix(vec3(_e6665), (_e6667 * mix(0.5f, 1f, _e6670)), vec3(_e6673));
                                let _e6679 = gloss;
                                let _e6680 = gloss;
                                env_gain = mix(0.12f, 1f, (_e6679 * _e6680));
                                let _e6684 = klass;
                                if (_e6684 == kInterior) {
                                    {
                                        let _e6686 = submat;
                                        if (_e6686 == 23u) {
                                            local_182 = 0f;
                                        } else {
                                            let _e6690 = submat;
                                            if (_e6690 == 19u) {
                                                local_181 = 0.18f;
                                            } else {
                                                let _e6694 = submat;
                                                if (_e6694 == 5u) {
                                                    local_180 = 0.1f;
                                                } else {
                                                    local_180 = 0.02f;
                                                }
                                                let _e6700 = local_180;
                                                local_181 = _e6700;
                                            }
                                            let _e6702 = local_181;
                                            local_182 = _e6702;
                                        }
                                        let _e6704 = local_182;
                                        env_gain = _e6704;
                                    }
                                } else {
                                    let _e6705 = klass;
                                    let _e6707 = submat;
                                    if ((_e6705 == kChrome) && (_e6707 == 24u)) {
                                        {
                                            env_gain = 0.3f;
                                        }
                                    } else {
                                        let _e6712 = is_matte_paint;
                                        let _e6713 = kIsInstPass;
                                        let _e6716 = flags;
                                        if ((_e6712 && !(_e6713)) && ((_e6716 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e6721 = frame;
                                                env_gain = clamp((_e6721.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                            }
                                        }
                                    }
                                }
                                let _e6729 = env_gain;
                                if (_e6729 > 0.01f) {
                                    let _e6732 = r;
                                    let _e6734 = gloss;
                                    let _e6738 = env(_e6732, ((1f - _e6734) * 6f));
                                    let _e6739 = frame;
                                    let _e6743 = occ_refl;
                                    let _e6745 = env_gain;
                                    local_183 = (((_e6738 * _e6739.reflect_tint.xyz) * _e6743) * _e6745);
                                } else {
                                    local_183 = vec3(0f);
                                }
                                let _e6750 = local_183;
                                reflection_1 = _e6750;
                                let _e6754 = gloss;
                                spec_exp = mix(8f, 400f, _e6754);
                                let _e6757 = gloss;
                                spec_gain = _e6757;
                                let _e6759 = klass;
                                if (_e6759 == kInterior) {
                                    {
                                        let _e6761 = submat;
                                        if (_e6761 == 23u) {
                                            {
                                                spec_gain = 0f;
                                            }
                                        } else {
                                            let _e6765 = submat;
                                            let _e6768 = submat;
                                            if ((_e6765 == 5u) || (_e6768 == 19u)) {
                                                {
                                                    let _e6774 = gloss;
                                                    spec_exp = mix(16f, 120f, _e6774);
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
                                    let _e6778 = is_matte_paint;
                                    let _e6779 = kIsInstPass;
                                    let _e6782 = flags;
                                    if ((_e6778 && !(_e6779)) && ((_e6782 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e6787 = frame;
                                            spec_exp = clamp(_e6787.paint_shader_b.y, 4f, 64f);
                                            let _e6793 = frame;
                                            spec_gain = clamp((_e6793.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                        }
                                    }
                                }
                                let _e6801 = nh_3;
                                let _e6802 = spec_exp;
                                let _e6803 = safe_spec_pow(_e6801, _e6802);
                                spec_pow_v = f32(_e6803);
                                let _e6806 = frame;
                                if (kDriveMode || (_e6806.drive.w > 0.5f)) {
                                    let _e6812 = direct_col;
                                    let _e6813 = spec_pow_v;
                                    let _e6815 = spec_exp;
                                    let _e6823 = ndl;
                                    let _e6825 = lit_2;
                                    let _e6827 = spec_gain;
                                    let _e6829 = dyn_spec_std;
                                    let _e6830 = klass;
                                    if (_e6830 == kInterior) {
                                        let _e6832 = spec_gain;
                                        local_184 = _e6832;
                                    } else {
                                        local_184 = 1f;
                                    }
                                    let _e6835 = local_184;
                                    local_185 = ((((((_e6812 * _e6813) * min(((_e6815 + 8f) * 0.04f), 12f)) * _e6823) * _e6825) * _e6827) + (_e6829 * _e6835));
                                } else {
                                    let _e6838 = spec_pow_v;
                                    let _e6839 = direct_col;
                                    let _e6841 = spec_gain;
                                    local_185 = ((_e6838 * _e6839) * _e6841);
                                }
                                let _e6844 = local_185;
                                highlight = _e6844;
                                let _e6846 = base;
                                let _e6848 = metal;
                                let _e6851 = diffuse_scale;
                                let _e6853 = diffuse_light;
                                let _e6855 = specular_colour;
                                let _e6856 = reflection_1;
                                let _e6857 = highlight;
                                let _e6861 = emissive;
                                colour_2 = (((((_e6846 * (1f - _e6848)) * _e6851) * _e6853) + (_e6855 * (_e6856 + _e6857))) + _e6861);
                                let _e6863 = kAllowOpaqueMats;
                                let _e6864 = kIsInstPass;
                                let _e6868 = klass;
                                if ((_e6863 && !((kMobileFast && _e6864))) && (_e6868 == kTyre)) {
                                    {
                                        let _e6871 = nh_3;
                                        let _e6872 = nh_3;
                                        nh2_ = (_e6871 * _e6872);
                                        let _e6875 = nh2_;
                                        let _e6876 = nh2_;
                                        let _e6878 = nh_3;
                                        let _e6882 = ndl;
                                        let _e6884 = lit_2;
                                        rubber_spec = (((((_e6875 * _e6876) * _e6878) * 0.16f) * _e6882) * _e6884);
                                        let _e6887 = omv_std2_;
                                        let _e6888 = omv_std;
                                        rubber_rim = ((_e6887 * _e6888) * 0.06f);
                                        if kMobileFast {
                                            let _e6893 = diffuse_light;
                                            local_186 = _e6893;
                                        } else {
                                            let _e6894 = n_6;
                                            let _e6896 = env(_e6894, 5f);
                                            local_186 = _e6896;
                                        }
                                        let _e6898 = local_186;
                                        tyre_env = _e6898;
                                        let _e6900 = colour_2;
                                        let _e6901 = direct_col;
                                        let _e6902 = rubber_spec;
                                        let _e6904 = tyre_env;
                                        let _e6905 = rubber_rim;
                                        let _e6907 = occlusion;
                                        colour_2 = (_e6900 + ((_e6901 * _e6902) + ((_e6904 * _e6905) * _e6907)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e6911 = frame;
            let _e6919 = flags;
            if ((kDriveMode || (_e6911.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e6919 & kFlagMirror) == 0u))) {
                {
                    let _e6925 = kIsGlassAdd;
                    let _e6926 = klass;
                    let _e6928 = flags;
                    let _e6933 = submat;
                    is_add_pass = (_e6925 || (((_e6926 == kGlass) && ((_e6928 & kFlagCover) != 0u)) && (_e6933 == 8u)));
                    let _e6939 = is_add_pass;
                    let _e6941 = klass;
                    let _e6943 = is_fading_spoke;
                    if (!(_e6939) && ((_e6941 == kGlass) || _e6943)) {
                        let _e6946 = alpha_2;
                        local_187 = _e6946;
                    } else {
                        local_187 = 1f;
                    }
                    let _e6949 = local_187;
                    haze_alpha = _e6949;
                    let _e6951 = colour_2;
                    let _e6952 = eye_dist;
                    let _e6953 = view;
                    let _e6955 = up_3;
                    let _e6956 = key;
                    let _e6957 = haze_alpha;
                    let _e6958 = is_add_pass;
                    let _e6959 = apply_car_haze_dir(_e6951, _e6952, -(_e6953), _e6955, _e6956, _e6957, _e6958);
                    colour_2 = _e6959;
                }
            }
            let _e6960 = colour_2;
            let _e6961 = frame;
            colour_2 = (_e6960 * _e6961.options.x);
            let _e6965 = alpha_2;
            out_a = _e6965;
            let _e6969 = kIsGlassAdd;
            let _e6971 = flags;
            let _e6975 = is_fading_spoke;
            let _e6977 = klass;
            let _e6979 = submat;
            if (!(_e6969) && ((((_e6971 & kFlagBlurRim) != 0u) || _e6975) || ((_e6977 == kGlass) && (_e6979 == 6u)))) {
                {
                    post_premul = true;
                    let _e6986 = alpha_2;
                    out_a = _e6986;
                }
            } else {
                let _e6988 = kAllowOpaqueMats;
                let _e6990 = klass;
                let _e6993 = flags;
                let _e7000 = flags;
                if (((((kLinearOut && kEnableSsr) && _e6988) && (_e6990 != kGlass)) && ((_e6993 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e7000 & kFlagMirror) == 0u))) {
                    {
                        let _e7006 = is_clearcoat;
                        if _e7006 {
                            {
                                let _e7007 = is_factory_matte;
                                if _e7007 {
                                    local_188 = 0f;
                                } else {
                                    let _e7010 = coat_mask;
                                    local_188 = clamp((0.52f * _e7010), 0f, 0.58f);
                                }
                                let _e7016 = local_188;
                                out_a = _e7016;
                            }
                        } else {
                            let _e7017 = klass;
                            let _e7019 = submat;
                            if ((_e7017 == kChrome) && (_e7019 != 24u)) {
                                {
                                    out_a = 0.95f;
                                }
                            } else {
                                let _e7024 = klass;
                                let _e7026 = submat;
                                if ((_e7024 == kOpaque) && (_e7026 == 26u)) {
                                    {
                                        out_a = 0.7f;
                                    }
                                } else {
                                    let _e7031 = klass;
                                    if (_e7031 == kRim) {
                                        {
                                            let _e7033 = submat;
                                            if (_e7033 == 1u) {
                                                local_190 = 0.85f;
                                            } else {
                                                let _e7037 = submat;
                                                let _e7040 = submat;
                                                if ((_e7037 == 2u) || (_e7040 == 14u)) {
                                                    local_189 = 0f;
                                                } else {
                                                    local_189 = 0.45f;
                                                }
                                                let _e7047 = local_189;
                                                local_190 = _e7047;
                                            }
                                            let _e7049 = local_190;
                                            out_a = _e7049;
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
            }
            let _e7051 = colour_2;
            let _e7052 = out_rgb(_e7051);
            encoded_rgb = _e7052;
            let _e7054 = post_premul;
            if _e7054 {
                let _e7055 = encoded_rgb;
                let _e7056 = out_a;
                encoded_rgb = (_e7055 * _e7056);
            }
            let _e7058 = encoded_rgb;
            let _e7059 = out_a;
            out_color = vec4<f32>(_e7058.x, _e7058.y, _e7058.z, _e7059);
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
    let _e318 = out_color;
    return FragmentOutput(_e318);
}
