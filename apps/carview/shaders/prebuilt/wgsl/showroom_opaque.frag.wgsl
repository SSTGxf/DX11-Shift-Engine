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
    var local_80: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_81: f32;
    var local_82: f32;
    var local_83: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_84: f32;
    var local_85: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var gauge_night_atten: f32;
    var local_86: f32;
    var needle_emit: f32;
    var local_87: f32;
    var local_88: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_89: f32;
    var mfd_gain: f32;
    var local_90: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_91: vec3<f32>;
    var mark: vec3<f32>;
    var local_92: f32;
    var dial_emit: f32;
    var local_93: f32;
    var local_94: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_95: vec3<f32>;
    var tyre_dirt_amt: f32 = 0f;
    var td_bits: u32;
    var local_96: f32;
    var mud_n: f32;
    var mud: f32;
    var local_97: vec3<f32>;
    var local_98: vec3<f32>;
    var local_99: vec3<f32>;
    var local_100: vec3<f32>;
    var local_101: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_102: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var is_brake_or_hub: bool;
    var is_rim_painted: bool;
    var local_103: vec3<f32>;
    var rim_paint: vec3<f32>;
    var wblur: f32;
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
    var local_104: f32;
    var wblur_1: f32;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_4: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_105: vec3<f32>;
    var local_106: f32;
    var cf_weave: f32;
    var local_107: f32;
    var local_108: f32;
    var local_109: f32;
    var local_110: vec3<f32>;
    var local_111: vec3<f32>;
    var local_112: vec3<f32>;
    var ao_r: vec3<f32>;
    var local_113: vec3<f32>;
    var ao: vec3<f32>;
    var local_114: vec3<f32>;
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
    var local_115: f32;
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
    var local_116: f32;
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
    var local_117: vec3<f32>;
    var local_118: vec3<f32>;
    var local_119: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_120: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_121: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_122: f32;
    var shadow_scale: f32;
    var fast_car_sh: bool;
    var local_123: f32;
    var raw_lit: f32;
    var term_w: f32;
    var sh_t: f32;
    var sh_amb_tint: vec3<f32>;
    var skip_inst_glass_lights: bool;
    var local_124: i32;
    var local_125: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_126: f32;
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
    var local_127: i32;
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
    var local_128: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo: f32 = 0.338f;
    var u_hi: f32 = 0.662f;
    var mir_mode: u32;
    var u_loc: f32 = 0.5f;
    var v_loc: f32 = 0.5f;
    var muv_3: vec2<f32>;
    var local_129: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_130: vec2<f32>;
    var local_131: vec2<f32>;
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
    var local_132: f32;
    var f0_ratio: f32;
    var local_133: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_134: f32;
    var local_135: f32;
    var coat_env_scale: f32;
    var local_136: f32;
    var local_137: f32;
    var coat_env_lod: f32;
    var coat_refl: vec3<f32>;
    var local_138: f32;
    var local_139: f32;
    var coat_rough: f32;
    var coat_spec_scale: f32;
    var coat_ggx: f32;
    var local_140: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var paint_drive_atten: f32 = 1f;
    var lower_ao: f32;
    var sun_face: f32;
    var basecoat: vec3<f32>;
    var local_141: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_142: vec4<f32>;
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
    var local_143: vec3<f32>;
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
    var local_144: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_145: f32;
    var rear_h: f32;
    var local_146: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_147: f32;
    var local_148: f32;
    var local_149: f32;
    var local_150: vec3<f32>;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_151: f32;
    var local_152: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var local_153: vec3<f32>;
    var tyre_env: vec3<f32>;
    var out_a: f32;
    var post_premul: bool = false;
    var local_154: f32;
    var local_155: f32;
    var local_156: f32;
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
                    let _e256 = clamp((_e246 * mix(1f, 0.35f, _e249)), vec3(0.02f), vec3(1f));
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
                        local_47 = vec3<f32>(0.92f, 0.1f, 0.07f);
                    } else {
                        let _e309 = is_amber;
                        if _e309 {
                            local_46 = vec3<f32>(0.95f, 0.54f, 0.09f);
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
                    let _e783 = t1_;
                    base = _e783.xyz;
                }
            }
            let _e785 = kAllowOpaqueMats;
            let _e786 = klass;
            if (_e785 && (_e786 == kPaint)) {
                {
                    let _e789 = draw_tint;
                    paint_col = _e789.xyz;
                    let _e792 = kIsInstPass;
                    let _e793 = flags;
                    is_inst_paint = (_e792 || ((_e793 & kFlagInstanced) != 0u));
                    let _e799 = is_inst_paint;
                    let _e801 = v_instance_1;
                    let _e805 = global.car_instances[_e801].lamp_rgb[0];
                    if (_e799 && (_e805.w > 0.5f)) {
                        {
                            let _e811 = v_instance_1;
                            let _e815 = global.car_instances[_e811].lamp_rgb[0];
                            paint_col = _e815.xyz;
                        }
                    }
                    let _e817 = is_inst_paint;
                    if _e817 {
                        let _e818 = v_instance_1;
                        let _e820 = global.car_instances[_e818];
                        local_59 = _e820.stripe.w;
                    } else {
                        local_59 = 0f;
                    }
                    let _e825 = local_59;
                    inst_fin_enc = _e825;
                    let _e827 = kIsInstPass;
                    let _e829 = flags;
                    let _e834 = frame;
                    let _e842 = submat;
                    let _e846 = submat;
                    let _e850 = submat;
                    let _e855 = frame.region_finish[(_e850 - 1u)];
                    use_reg = ((((!(_e827) && (((_e829 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e834.drive.w < 0.5f)))) && (_e842 >= 1u)) && (_e846 <= 3u)) && (_e855.w > 0.5f));
                    let _e861 = use_reg;
                    if _e861 {
                        let _e862 = submat;
                        let _e867 = frame.region_finish[(_e862 - 1u)];
                        local_60 = _e867;
                    } else {
                        let _e868 = frame;
                        local_60 = _e868.paint_finish;
                    }
                    let _e871 = local_60;
                    reg_fin = _e871;
                    let _e873 = use_reg;
                    if _e873 {
                        let _e874 = submat;
                        let _e879 = frame.region_two_tone[(_e874 - 1u)];
                        local_61 = _e879;
                    } else {
                        let _e880 = frame;
                        local_61 = _e880.paint_two_tone;
                    }
                    let _e883 = local_61;
                    reg_tt = _e883;
                    let _e885 = kIsInstPass;
                    if _e885 {
                        let _e886 = inst_fin_enc;
                        if (_e886 > 0.5f) {
                            let _e889 = inst_fin_enc;
                            local_64 = (i32((_e889 + 0.5f)) - 1i);
                        } else {
                            let _e895 = draw;
                            if (_e895.params.w > 0.5f) {
                                let _e900 = draw;
                                local_63 = (i32((_e900.params.w + 0.5f)) - 1i);
                            } else {
                                let _e908 = flags;
                                if ((_e908 & kFlagMetallic) != 0u) {
                                    local_62 = 1i;
                                } else {
                                    local_62 = 0i;
                                }
                                let _e915 = local_62;
                                local_63 = _e915;
                            }
                            let _e917 = local_63;
                            local_64 = _e917;
                        }
                        let _e919 = local_64;
                        local_70 = _e919;
                    } else {
                        let _e920 = use_reg;
                        if _e920 {
                            let _e921 = reg_fin;
                            local_69 = i32((_e921.x + 0.5f));
                        } else {
                            let _e926 = draw;
                            if (_e926.params.w > 0.5f) {
                                let _e931 = draw;
                                local_68 = (i32((_e931.params.w + 0.5f)) - 1i);
                            } else {
                                let _e939 = flags;
                                let _e944 = frame;
                                if (((_e939 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e944.drive.w < 0.5f))) {
                                    let _e951 = frame;
                                    local_67 = i32((_e951.paint_finish.x + 0.5f));
                                } else {
                                    let _e957 = inst_fin_enc;
                                    if (_e957 > 0.5f) {
                                        let _e960 = inst_fin_enc;
                                        local_66 = (i32((_e960 + 0.5f)) - 1i);
                                    } else {
                                        let _e966 = flags;
                                        if ((_e966 & kFlagMetallic) != 0u) {
                                            local_65 = 1i;
                                        } else {
                                            local_65 = 0i;
                                        }
                                        let _e973 = local_65;
                                        local_66 = _e973;
                                    }
                                    let _e975 = local_66;
                                    local_67 = _e975;
                                }
                                let _e977 = local_67;
                                local_68 = _e977;
                            }
                            let _e979 = local_68;
                            local_69 = _e979;
                        }
                        let _e981 = local_69;
                        local_70 = _e981;
                    }
                    let _e983 = local_70;
                    finish = _e983;
                    let _e985 = draw_tint;
                    xml_paint_scale = clamp(_e985.w, 0.15f, 1.85f);
                    let _e991 = finish;
                    if (_e991 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e1000 = finish;
                        if (_e1000 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e1004 = is_inst_paint;
                                let _e1006 = use_reg;
                                use_matte_ubo = (!(_e1004) && !(_e1006));
                                let _e1010 = use_matte_ubo;
                                if _e1010 {
                                    let _e1011 = frame;
                                    local_71 = clamp(_e1011.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_71 = 1.32f;
                                }
                                let _e1019 = local_71;
                                m_fidx = _e1019;
                                let _e1021 = use_matte_ubo;
                                if _e1021 {
                                    let _e1022 = frame;
                                    local_72 = clamp(_e1022.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_72 = 0.3f;
                                }
                                let _e1030 = local_72;
                                m_fscl = _e1030;
                                let _e1032 = use_matte_ubo;
                                if _e1032 {
                                    let _e1033 = frame;
                                    local_73 = clamp(_e1033.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_73 = 0.25f;
                                }
                                let _e1041 = local_73;
                                m_cube = _e1041;
                                let _e1043 = m_fidx;
                                let _e1046 = m_fidx;
                                m_f0_ = ((_e1043 - 1f) / (_e1046 + 1f));
                                let _e1051 = use_matte_ubo;
                                if _e1051 {
                                    let _e1052 = frame;
                                    local_74 = clamp(_e1052.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_74 = 12f;
                                }
                                let _e1060 = local_74;
                                m_p2_ = _e1060;
                                metal = 0.04f;
                                let _e1064 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e1064) * 0.032f)), 0.14f, 0.42f);
                                let _e1072 = m_f0_;
                                let _e1073 = m_f0_;
                                let _e1075 = m_fscl;
                                let _e1079 = m_cube;
                                reflectivity = clamp(((((_e1072 * _e1073) * max(_e1075, 0.18f)) * max(_e1079, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1088 = kIsInstPass;
                            let _e1090 = finish;
                            if (!(_e1088) && (_e1090 == 3i)) {
                                {
                                    let _e1095 = nv;
                                    let _e1096 = nv;
                                    sin2_t = (max((1f - (_e1095 * _e1096)), 0f) / 2.4025f);
                                    let _e1107 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1107), 0f));
                                    let _e1113 = reg_fin;
                                    tt_scale = max(_e1113.y, 0.15f);
                                    let _e1118 = reg_fin;
                                    tt_bias = _e1118.z;
                                    let _e1121 = reg_tt;
                                    tt_pow = max(_e1121.w, 1f);
                                    let _e1127 = cos_t;
                                    let _e1129 = tt_pow;
                                    let _e1137 = tt_scale;
                                    let _e1142 = tt_bias;
                                    fres = clamp(((pow((1f - _e1127), clamp((_e1129 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1137 * 2.2f))) + _e1142), 0f, 1f);
                                    let _e1148 = paint_col;
                                    let _e1149 = reg_tt;
                                    let _e1151 = fres;
                                    paint_col = mix(_e1148, _e1149.xyz, vec3(_e1151));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1160 = finish;
                                if (_e1160 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1166 = kIsInstPass;
                                    let _e1168 = finish;
                                    if (!(_e1166) && (_e1168 == 5i)) {
                                        {
                                            let _e1172 = n_6;
                                            an_c = abs(_e1172);
                                            let _e1175 = an_c;
                                            let _e1177 = an_c;
                                            let _e1180 = an_c;
                                            let _e1182 = an_c;
                                            if ((_e1175.y >= _e1177.x) && (_e1180.y >= _e1182.z)) {
                                                let _e1186 = v_local_pos_1;
                                                local_76 = _e1186.xz;
                                            } else {
                                                let _e1188 = an_c;
                                                let _e1190 = an_c;
                                                if (_e1188.x >= _e1190.z) {
                                                    let _e1193 = v_local_pos_1;
                                                    local_75 = _e1193.zy;
                                                } else {
                                                    let _e1195 = v_local_pos_1;
                                                    local_75 = _e1195.xy;
                                                }
                                                let _e1198 = local_75;
                                                local_76 = _e1198;
                                            }
                                            let _e1200 = local_76;
                                            cuv = _e1200;
                                            let _e1202 = flags;
                                            if ((_e1202 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1206 = cuv;
                                                    cf_uv = (_e1206 * 12f);
                                                    let _e1210 = cf_uv;
                                                    let _e1211 = textureSample(slot1_tex, slot1_smp, _e1210);
                                                    cf_tex = _e1211;
                                                    let _e1213 = cf_uv;
                                                    let _e1214 = textureSample(normal_map_tex, normal_map_smp, _e1213);
                                                    cf_nm = (((_e1214.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1225 = cf_nm;
                                                    let _e1226 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1225, _e1226)), 0.04f));
                                                    let _e1233 = T_frame;
                                                    let _e1234 = cf_nm;
                                                    let _e1237 = B_frame;
                                                    let _e1238 = cf_nm;
                                                    let _e1242 = n_6;
                                                    let _e1243 = cf_nz;
                                                    n_6 = normalize((((_e1233 * _e1234.x) + (_e1237 * _e1238.y)) + (_e1242 * _e1243)));
                                                    let _e1247 = view;
                                                    let _e1249 = n_6;
                                                    r = reflect(-(_e1247), _e1249);
                                                    let _e1251 = n_6;
                                                    let _e1252 = view;
                                                    nv = clamp(dot(_e1251, _e1252), 0f, 1f);
                                                    let _e1257 = paint_col;
                                                    let _e1260 = paint_col;
                                                    let _e1263 = cf_tex;
                                                    paint_col = mix((_e1257 * 0.22f), (_e1260 * 0.62f), vec3(_e1263.w));
                                                }
                                            } else {
                                                {
                                                    let _e1267 = v_local_pos_1;
                                                    let _e1271 = v_local_pos_1;
                                                    wuv = ((_e1267.xz * 55f) + (_e1271.yy * 55f));
                                                    let _e1277 = wuv;
                                                    let _e1280 = wuv;
                                                    weave = (sin(_e1277.x) * cos(_e1280.y));
                                                    let _e1285 = paint_col;
                                                    let _e1288 = paint_col;
                                                    let _e1293 = weave;
                                                    paint_col = mix((_e1285 * 0.22f), (_e1288 * 0.52f), vec3((0.5f + (0.5f * _e1293))));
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
                                        let _e1304 = kAllowFullSpecial;
                                        let _e1305 = finish;
                                        if (_e1304 && (_e1305 == 6i)) {
                                            {
                                                let _e1309 = v_local_pos_1;
                                                let _e1313 = v_local_pos_1;
                                                let _e1317 = fbm((_e1313.xz * 6f));
                                                ring = sin((((_e1309.z * 16f) + (_e1317 * 4f)) * 3.14159f));
                                                let _e1325 = paint_col;
                                                let _e1328 = paint_col;
                                                let _e1333 = ring;
                                                paint_col = mix((_e1325 * 0.45f), (_e1328 * 1.05f), vec3((0.5f + (0.5f * _e1333))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1343 = kAllowFullSpecial;
                                            let _e1344 = finish;
                                            if (_e1343 && (_e1344 == 7i)) {
                                                {
                                                    let _e1348 = v_local_pos_1;
                                                    let _e1352 = v_local_pos_1;
                                                    let _e1358 = fbm(((_e1348.xz * 3.2f) + vec2((_e1352.y * 2.4f))));
                                                    c1_ = _e1358;
                                                    let _e1360 = v_local_pos_1;
                                                    let _e1364 = v_local_pos_1;
                                                    let _e1373 = fbm((((_e1360.xz * 5.8f) - vec2((_e1364.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1373;
                                                    let _e1375 = paint_col;
                                                    dark_c = (_e1375 * 0.3f);
                                                    let _e1379 = paint_col;
                                                    let _e1380 = reg_tt;
                                                    mid_c = mix(_e1379, _e1380.xyz, vec3(0.6f));
                                                    let _e1386 = c1_;
                                                    if (_e1386 < 0.42f) {
                                                        let _e1389 = dark_c;
                                                        local_78 = _e1389;
                                                    } else {
                                                        let _e1390 = c2_;
                                                        if (_e1390 > 0.56f) {
                                                            let _e1393 = mid_c;
                                                            local_77 = _e1393;
                                                        } else {
                                                            let _e1394 = paint_col;
                                                            local_77 = _e1394;
                                                        }
                                                        let _e1396 = local_77;
                                                        local_78 = _e1396;
                                                    }
                                                    let _e1398 = local_78;
                                                    paint_col = _e1398;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1405 = flags;
                                                    if ((_e1405 & kFlagMetallic) != 0u) {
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
                    let _e1412 = use_reg;
                    let _e1414 = finish;
                    let _e1417 = finish;
                    let _e1421 = finish;
                    if (!(_e1412) && (((_e1414 == 0i) || (_e1417 == 1i)) || (_e1421 == 2i))) {
                        {
                            let _e1426 = kIsInstPass;
                            let _e1428 = flags;
                            if (!(_e1426) && ((_e1428 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1433 = frame;
                                    m_scale = _e1433.paint_shader_d.y;
                                    let _e1437 = m_scale;
                                    if (_e1437 > 0.001f) {
                                        {
                                            let _e1440 = frame;
                                            m_pow = clamp(_e1440.paint_shader_c.w, 0.25f, 16f);
                                            let _e1447 = frame;
                                            m_bias = _e1447.paint_shader_d.x;
                                            let _e1452 = nv;
                                            let _e1454 = m_pow;
                                            let _e1456 = m_scale;
                                            let _e1458 = m_bias;
                                            m_t = clamp(((pow((1f - _e1452), _e1454) * _e1456) + _e1458), 0f, 1f);
                                            let _e1464 = paint_col;
                                            let _e1465 = frame;
                                            let _e1468 = m_t;
                                            let _e1470 = t0_;
                                            paint_col = mix(_e1464, _e1465.paint_shader_c.xyz, vec3((_e1468 * (1f - _e1470.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1476 = finish;
                                if (_e1476 == 1i) {
                                    {
                                        let _e1479 = paint_col;
                                        inst_flop = (_e1479 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1487 = nv;
                                        m_t_1 = clamp((pow((1f - _e1487), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1497 = paint_col;
                                        let _e1498 = inst_flop;
                                        let _e1499 = m_t_1;
                                        let _e1501 = t0_;
                                        paint_col = mix(_e1497, _e1498, vec3((_e1499 * (1f - _e1501.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1507 = flags;
                    if ((_e1507 & kFlagStripe) != 0u) {
                        let _e1511 = t0_;
                        let _e1513 = stripe_rgb;
                        local_79 = (_e1511.xyz * _e1513);
                    } else {
                        let _e1515 = t0_;
                        local_79 = _e1515.xyz;
                    }
                    let _e1518 = local_79;
                    texel = _e1518;
                    let _e1520 = paint_col;
                    let _e1521 = texel;
                    let _e1522 = t0_;
                    base = mix(_e1520, _e1521, vec3(_e1522.w));
                    let _e1526 = use_reg;
                    let _e1528 = draw;
                    let _e1534 = finish;
                    let _e1537 = finish;
                    let _e1541 = finish;
                    let _e1546 = xml_paint_scale;
                    if (((!(_e1526) && (_e1528.params.w <= 0.5f)) && (((_e1534 == 0i) || (_e1537 == 1i)) || (_e1541 == 2i))) && (abs((_e1546 - 1f)) > 0.01f)) {
                        {
                            let _e1553 = xml_paint_scale;
                            paint_scale = _e1553;
                        }
                    }
                    let _e1554 = paint_metallic;
                    let _e1556 = t0_;
                    paint_metallic = (_e1554 * (1f - _e1556.w));
                    let _e1560 = paint_scale;
                    let _e1562 = t0_;
                    paint_scale = mix(_e1560, 1f, _e1562.w);
                    let _e1565 = flags;
                    if ((_e1565 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1569 = t0_;
                            base = _e1569.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1573 = kIsInstPass;
                    if !(_e1573) {
                        {
                            let _e1575 = flags;
                            let _e1579 = frame;
                            if (((_e1575 & kFlagLivery) != 0u) && (_e1579.options.z > 1.5f)) {
                                {
                                    let _e1585 = v_uv0_1;
                                    let _e1586 = textureSample(livery_tex, livery_smp, _e1585);
                                    liv = _e1586;
                                    let _e1588 = liv;
                                    let _e1591 = t0_;
                                    mask_a = (_e1588.w * (1f - _e1591.w));
                                    let _e1596 = base;
                                    let _e1597 = liv;
                                    let _e1599 = mask_a;
                                    base = mix(_e1596, _e1597.xyz, vec3(_e1599));
                                    let _e1602 = paint_metallic;
                                    let _e1604 = mask_a;
                                    paint_metallic = (_e1602 * (1f - (_e1604 * 0.85f)));
                                    let _e1609 = paint_scale;
                                    let _e1611 = mask_a;
                                    paint_scale = mix(_e1609, 1f, _e1611);
                                    let _e1613 = metal;
                                    let _e1615 = mask_a;
                                    metal = mix(_e1613, 0.04f, (_e1615 * 0.85f));
                                    let _e1619 = gloss;
                                    let _e1621 = mask_a;
                                    gloss = mix(_e1619, 0.9f, (_e1621 * 0.75f));
                                }
                            } else {
                                let _e1625 = flags;
                                let _e1629 = frame;
                                if (((_e1625 & kFlagLivery) != 0u) && (_e1629.options.z > 0.5f)) {
                                    {
                                        let _e1635 = base;
                                        let _e1641 = v_uv0_1;
                                        let _e1642 = textureSample(livery_tex, livery_smp, _e1641);
                                        let _e1646 = t0_;
                                        base = mix(_e1635, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1642.x) * (1f - _e1646.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1652 = kAllowOpaqueMats;
                let _e1653 = klass;
                if (_e1652 && (_e1653 == kCaliper)) {
                    {
                        let _e1656 = draw_tint;
                        let _e1658 = t0_;
                        let _e1660 = t0_;
                        base = mix(_e1656.xyz, _e1658.xyz, vec3(_e1660.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1665 = kAllowOpaqueMats;
                    let _e1666 = klass;
                    if (_e1665 && (_e1666 == kLamp)) {
                        {
                            let _e1669 = flags;
                            if ((_e1669 & kFlagSlot1_) != 0u) {
                                let _e1673 = t1_;
                                local_80 = _e1673.xyz;
                            } else {
                                let _e1675 = t0_;
                                local_80 = _e1675.xyz;
                            }
                            let _e1678 = local_80;
                            base = _e1678;
                            reflectivity = 0.3f;
                            gloss = 0.85f;
                            metal = 0.5f;
                            let _e1684 = kIsInstPass;
                            let _e1686 = flags;
                            if (!(_e1684) && ((_e1686 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1691 = v_local_pos_1;
                                    is_front = (_e1691.z < 0f);
                                    let _e1696 = v_local_pos_1;
                                    is_left = (_e1696.x < 0f);
                                    let _e1701 = is_front;
                                    if _e1701 {
                                        let _e1702 = is_left;
                                        if _e1702 {
                                            let _e1703 = frame;
                                            local_81 = _e1703.damage_corners.x;
                                        } else {
                                            let _e1706 = frame;
                                            local_81 = _e1706.damage_corners.y;
                                        }
                                        let _e1710 = local_81;
                                        local_83 = _e1710;
                                    } else {
                                        let _e1711 = is_left;
                                        if _e1711 {
                                            let _e1712 = frame;
                                            local_82 = _e1712.damage_corners.z;
                                        } else {
                                            let _e1715 = frame;
                                            local_82 = _e1715.damage_corners.w;
                                        }
                                        let _e1719 = local_82;
                                        local_83 = _e1719;
                                    }
                                    let _e1721 = local_83;
                                    corner_dmg = _e1721;
                                    let _e1723 = corner_dmg;
                                    let _e1726 = frame;
                                    if ((_e1723 <= 0.001f) && (_e1726.damage_dirt.w > 0.01f)) {
                                        {
                                            let _e1734 = v_local_pos_1;
                                            let _e1738 = frame;
                                            lf = (smoothstep(0.55f, 1.75f, -(_e1734.z)) * _e1738.damage_zones.x);
                                            let _e1745 = v_local_pos_1;
                                            let _e1748 = frame;
                                            lr = (smoothstep(0.55f, 1.75f, _e1745.z) * _e1748.damage_zones.y);
                                            let _e1755 = v_local_pos_1;
                                            let _e1759 = frame;
                                            ll = (smoothstep(0.35f, 0.88f, -(_e1755.x)) * _e1759.damage_zones.z);
                                            let _e1766 = v_local_pos_1;
                                            let _e1769 = frame;
                                            lri = (smoothstep(0.35f, 0.88f, _e1766.x) * _e1769.damage_zones.w);
                                            let _e1774 = lf;
                                            let _e1775 = lr;
                                            let _e1779 = ll;
                                            let _e1780 = lri;
                                            let _e1788 = frame;
                                            corner_dmg = (clamp(((max(_e1774, _e1775) * 0.72f) + (max(_e1779, _e1780) * 0.35f)), 0f, 1f) * _e1788.damage_dirt.w);
                                        }
                                    }
                                    let _e1792 = corner_dmg;
                                    if (_e1792 >= 0.45f) {
                                        {
                                            let _e1797 = corner_dmg;
                                            shatter = smoothstep(0.45f, 0.78f, _e1797);
                                            lamp_alive = 0f;
                                            let _e1801 = base;
                                            let _e1804 = shatter;
                                            base = (_e1801 * mix(0.55f, 0.25f, _e1804));
                                            let _e1807 = gloss;
                                            let _e1810 = shatter;
                                            gloss = (_e1807 * mix(0.45f, 0.18f, _e1810));
                                        }
                                    } else {
                                        let _e1813 = corner_dmg;
                                        if (_e1813 > 0.22f) {
                                            {
                                                let _e1820 = corner_dmg;
                                                lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e1820));
                                            }
                                        }
                                    }
                                }
                            }
                            let _e1823 = flags;
                            if ((_e1823 & kFlagLampEmissive) != 0u) {
                                {
                                    let _e1827 = base;
                                    let _e1829 = base;
                                    let _e1831 = base;
                                    peak = max(_e1827.x, max(_e1829.y, _e1831.z));
                                    let _e1840 = peak;
                                    lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e1840));
                                    let _e1846 = nv;
                                    ang = (0.65f + (0.35f * pow(_e1846, 0.85f)));
                                    let _e1852 = draw_tint;
                                    let _e1854 = lens_detail;
                                    let _e1856 = ang;
                                    if kLinearOut {
                                        local_84 = 1.85f;
                                    } else {
                                        local_84 = 0.95f;
                                    }
                                    let _e1861 = local_84;
                                    let _e1863 = lamp_alive;
                                    emissive = ((((_e1852.xyz * _e1854) * _e1856) * _e1861) * _e1863);
                                }
                            }
                        }
                    } else {
                        let _e1865 = kAllowOpaqueMats;
                        let _e1866 = klass;
                        let _e1868 = kAllowFullSpecial;
                        let _e1869 = klass;
                        if (_e1865 && ((_e1866 == kInterior) || (_e1868 && (_e1869 == kGauge)))) {
                            {
                                let _e1874 = flags;
                                if ((_e1874 & kFlagSlot1_) != 0u) {
                                    let _e1878 = t1_;
                                    local_85 = _e1878.xyz;
                                } else {
                                    let _e1880 = t0_;
                                    local_85 = _e1880.xyz;
                                }
                                let _e1883 = local_85;
                                base = _e1883;
                                let _e1884 = frame;
                                head_amt = clamp(_e1884.cockpit_mfd_ext.w, 0f, 1f);
                                let _e1891 = frame;
                                gauge_scale = clamp((_e1891.paint_shader_d.w / 3f), 0f, 3f);
                                let _e1902 = frame;
                                let _e1905 = frame;
                                gauge_night_atten = mix(1f, 0.12f, clamp(max(_e1902.sky_color.w, _e1905.ground_color.w), 0f, 1f));
                                let _e1914 = kAllowFullSpecial;
                                let _e1915 = submat;
                                if (_e1914 && (_e1915 == 15u)) {
                                    {
                                        let _e1923 = base;
                                        base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e1923, vec3(0.25f));
                                        let _e1927 = flags;
                                        if ((_e1927 & kFlagLampEmissive) != 0u) {
                                            let _e1931 = draw_tint;
                                            let _e1933 = draw_tint;
                                            let _e1935 = draw_tint;
                                            local_86 = (max(_e1931.x, max(_e1933.y, _e1935.z)) * 0.35f);
                                        } else {
                                            let _e1941 = head_amt;
                                            let _e1942 = gauge_scale;
                                            local_86 = (_e1941 * _e1942);
                                        }
                                        let _e1945 = local_86;
                                        needle_emit = _e1945;
                                        let _e1951 = needle_emit;
                                        if kLinearOut {
                                            local_87 = 0.85f;
                                        } else {
                                            local_87 = 0.65f;
                                        }
                                        let _e1956 = local_87;
                                        let _e1958 = gauge_night_atten;
                                        emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e1951) * _e1956) * _e1958);
                                        gloss = 0.35f;
                                    }
                                } else {
                                    let _e1961 = kAllowFullSpecial;
                                    let _e1962 = submat;
                                    if (_e1961 && (_e1962 == 16u)) {
                                        {
                                            let _e1966 = draw;
                                            let _e1971 = draw;
                                            if ((_e1966.uv1_.y > 0.01f) && (_e1971.uv1_.w > 0.01f)) {
                                                let _e1977 = v_local_pos_1;
                                                let _e1979 = draw;
                                                let _e1983 = draw;
                                                local_88 = clamp(((_e1977.xy - _e1979.uv1_.xz) * _e1983.uv1_.yw), vec2(0f), vec2(1f));
                                            } else {
                                                let _e1992 = v_uv0_1;
                                                local_88 = clamp(_e1992, vec2(0f), vec2(1f));
                                            }
                                            let _e1999 = local_88;
                                            muv_2 = _e1999;
                                            let _e2001 = muv_2;
                                            let _e2002 = eval_cockpit_mfd(_e2001);
                                            mfd_lit = _e2002;
                                            let _e2008 = mfd_lit;
                                            base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2008 * 0.15f));
                                            if kLinearOut {
                                                local_89 = 0.72f;
                                            } else {
                                                local_89 = 0.65f;
                                            }
                                            let _e2015 = local_89;
                                            let _e2016 = gauge_night_atten;
                                            mfd_gain = (_e2015 * _e2016);
                                            let _e2019 = mfd_lit;
                                            let _e2020 = mfd_gain;
                                            emissive = (_e2019 * _e2020);
                                            gloss = 0.88f;
                                            reflectivity = 0.06f;
                                        }
                                    } else {
                                        let _e2024 = kAllowFullSpecial;
                                        let _e2025 = submat;
                                        if (_e2024 && (_e2025 == 17u)) {
                                            {
                                                let _e2029 = flags;
                                                if ((_e2029 & kFlagNoSlot0_) == 0u) {
                                                    let _e2033 = t0_;
                                                    local_90 = (_e2033.xyz * 0.35f);
                                                } else {
                                                    local_90 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                }
                                                let _e2042 = local_90;
                                                dial_bg = _e2042;
                                                let _e2044 = flags;
                                                if ((_e2044 & kFlagSlot1_) != 0u) {
                                                    let _e2048 = t1_;
                                                    local_91 = _e2048.xyz;
                                                } else {
                                                    local_91 = vec3(0f);
                                                }
                                                let _e2053 = local_91;
                                                mark = _e2053;
                                                let _e2055 = dial_bg;
                                                let _e2056 = mark;
                                                base = max(_e2055, (_e2056 * 0.58f));
                                                let _e2060 = flags;
                                                if ((_e2060 & kFlagLampEmissive) != 0u) {
                                                    let _e2064 = draw_tint;
                                                    let _e2066 = draw_tint;
                                                    let _e2068 = draw_tint;
                                                    local_92 = (max(_e2064.x, max(_e2066.y, _e2068.z)) * 0.38f);
                                                } else {
                                                    let _e2074 = head_amt;
                                                    let _e2075 = gauge_scale;
                                                    local_92 = (_e2074 * _e2075);
                                                }
                                                let _e2078 = local_92;
                                                dial_emit = _e2078;
                                                let _e2080 = mark;
                                                let _e2081 = dial_emit;
                                                if kLinearOut {
                                                    local_93 = 1.15f;
                                                } else {
                                                    local_93 = 0.9f;
                                                }
                                                let _e2086 = local_93;
                                                let _e2088 = gauge_night_atten;
                                                emissive = (((_e2080 * _e2081) * _e2086) * _e2088);
                                                gloss = 0.32f;
                                            }
                                        } else {
                                            let _e2091 = kAllowFullSpecial;
                                            let _e2093 = klass;
                                            if (!(_e2091) || (_e2093 == kInterior)) {
                                                {
                                                    let _e2096 = flags;
                                                    if ((_e2096 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2100 = t1_;
                                                            let _e2102 = draw_tint;
                                                            base = (_e2100.xyz * _e2102.xyz);
                                                        }
                                                    } else {
                                                        {
                                                            let _e2105 = submat;
                                                            if (_e2105 == 5u) {
                                                                local_94 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                            } else {
                                                                local_94 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                            }
                                                            let _e2117 = local_94;
                                                            fallback_col = _e2117;
                                                            let _e2119 = fallback_col;
                                                            let _e2120 = draw_tint;
                                                            base = (_e2119 * _e2120.xyz);
                                                        }
                                                    }
                                                    let _e2123 = submat;
                                                    if (_e2123 == 5u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.4f;
                                                            reflectivity = 0.08f;
                                                        }
                                                    } else {
                                                        let _e2129 = submat;
                                                        if (_e2129 == 19u) {
                                                            {
                                                                gloss = 0.62f;
                                                                reflectivity = 0.05f;
                                                            }
                                                        } else {
                                                            let _e2134 = submat;
                                                            if (_e2134 == 23u) {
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
                                                    let _e2141 = flags;
                                                    if ((_e2141 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2147 = t1_;
                                                            surround_a = smoothstep(0.15f, 0.55f, _e2147.w);
                                                            let _e2153 = t1_;
                                                            let _e2155 = t1_;
                                                            let _e2163 = t1_;
                                                            let _e2169 = t1_;
                                                            mint_excess = ((smoothstep(0.04f, 0.16f, (_e2153.y - (_e2155.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2163.y)) * smoothstep(0.08f, 0.22f, _e2169.z));
                                                            let _e2174 = surround_a;
                                                            let _e2176 = mint_excess;
                                                            keep_dial = (_e2174 * (1f - (_e2176 * 0.94f)));
                                                            let _e2186 = base;
                                                            let _e2187 = keep_dial;
                                                            base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2186, vec3(_e2187));
                                                            let _e2190 = flags;
                                                            if ((_e2190 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2194 = base;
                                                                    let _e2195 = draw_tint;
                                                                    let _e2198 = keep_dial;
                                                                    let _e2200 = gauge_night_atten;
                                                                    emissive = (((_e2194 * _e2195.xyz) * _e2198) * _e2200);
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        let _e2202 = flags;
                                                        if ((_e2202 & kFlagLampEmissive) != 0u) {
                                                            {
                                                                let _e2206 = base;
                                                                let _e2207 = draw_tint;
                                                                let _e2210 = gauge_night_atten;
                                                                emissive = ((_e2206 * _e2207.xyz) * _e2210);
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
                            let _e2213 = kAllowOpaqueMats;
                            let _e2214 = klass;
                            if (_e2213 && (_e2214 == kTyre)) {
                                {
                                    let _e2217 = flags;
                                    if ((_e2217 & kFlagSlot1_) != 0u) {
                                        let _e2221 = t1_;
                                        local_95 = _e2221.xyz;
                                    } else {
                                        local_95 = vec3(0.035f);
                                    }
                                    let _e2226 = local_95;
                                    base = _e2226;
                                    let _e2229 = kIsInstPass;
                                    let _e2231 = flags;
                                    if (!(_e2229) && ((_e2231 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e2236 = frame;
                                            tyre_dirt_amt = _e2236.damage_dirt.y;
                                        }
                                    } else {
                                        let _e2239 = kIsInstPass;
                                        let _e2240 = flags;
                                        if (_e2239 || ((_e2240 & kFlagInstanced) != 0u)) {
                                            {
                                                let _e2245 = v_instance_1;
                                                let _e2247 = global.car_instances[_e2245];
                                                td_bits = u32(round(max(_e2247.pad.w, 0f)));
                                                let _e2255 = td_bits;
                                                tyre_dirt_amt = (f32(((_e2255 >> 8u) & 255u)) * 0.003921569f);
                                            }
                                        }
                                    }
                                    let _e2265 = tyre_dirt_amt;
                                    if (_e2265 > 0.01f) {
                                        {
                                            let _e2268 = kIsPlayerDrive;
                                            let _e2269 = kIsInstPass;
                                            if (_e2268 || _e2269) {
                                                let _e2273 = v_local_pos_1;
                                                let _e2277 = v_local_pos_1;
                                                let _e2284 = v_local_pos_1;
                                                local_96 = (0.5f + ((0.5f * sin(((_e2273.y * 34f) + (_e2277.z * 29f)))) * cos((_e2284.x * 23f))));
                                            } else {
                                                let _e2291 = v_local_pos_1;
                                                let _e2295 = v_local_pos_1;
                                                let _e2299 = v_local_pos_1;
                                                let _e2306 = fbm(((_e2291.yz * 18f) + vec2<f32>((_e2295.x * 14f), (-(_e2299.x) * 11f))));
                                                local_96 = _e2306;
                                            }
                                            let _e2308 = local_96;
                                            mud_n = _e2308;
                                            let _e2310 = tyre_dirt_amt;
                                            let _e2313 = mud_n;
                                            mud = clamp((_e2310 * (0.55f + (0.65f * _e2313))), 0f, 0.88f);
                                            let _e2321 = base;
                                            let _e2326 = mud;
                                            base = mix(_e2321, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2326));
                                        }
                                    }
                                    reflectivity = 0.035f;
                                    gloss = 0.18f;
                                }
                            } else {
                                let _e2331 = kAllowOpaqueMats;
                                let _e2332 = kIsGlassBlend;
                                let _e2334 = klass;
                                if ((_e2331 || _e2332) && (_e2334 == kRim)) {
                                    {
                                        let _e2337 = submat;
                                        if (_e2337 == 1u) {
                                            local_101 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                        } else {
                                            let _e2344 = submat;
                                            if (_e2344 == 2u) {
                                                local_100 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                            } else {
                                                let _e2351 = submat;
                                                let _e2354 = submat;
                                                if ((_e2351 == 3u) || (_e2354 == 13u)) {
                                                    local_99 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                } else {
                                                    let _e2362 = submat;
                                                    if (_e2362 == 14u) {
                                                        local_98 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                    } else {
                                                        let _e2369 = submat;
                                                        if (_e2369 == 4u) {
                                                            local_97 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                        } else {
                                                            local_97 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                        }
                                                        let _e2381 = local_97;
                                                        local_98 = _e2381;
                                                    }
                                                    let _e2383 = local_98;
                                                    local_99 = _e2383;
                                                }
                                                let _e2385 = local_99;
                                                local_100 = _e2385;
                                            }
                                            let _e2387 = local_100;
                                            local_101 = _e2387;
                                        }
                                        let _e2389 = local_101;
                                        rim_default = _e2389;
                                        let _e2391 = kIsInstPass;
                                        let _e2393 = frame;
                                        let _e2399 = flags;
                                        if ((!(_e2391) && (_e2393.rim_shader.w > 0.5f)) && ((_e2399 & kFlagInstanced) == 0u)) {
                                            let _e2404 = frame;
                                            local_102 = _e2404.rim_tint_dirt.xyz;
                                        } else {
                                            local_102 = vec3(1f);
                                        }
                                        let _e2410 = local_102;
                                        rim_xml_tint = _e2410;
                                        let _e2412 = submat;
                                        let _e2415 = submat;
                                        let _e2419 = submat;
                                        let _e2423 = submat;
                                        is_brake_or_hub = ((((_e2412 == 3u) || (_e2415 == 4u)) || (_e2419 == 13u)) || (_e2423 == 14u));
                                        let _e2428 = is_brake_or_hub;
                                        let _e2430 = submat;
                                        let _e2434 = flags;
                                        is_rim_painted = ((!(_e2428) && (_e2430 != 2u)) && ((_e2434 & kFlagRimPaint) != 0u));
                                        let _e2440 = is_rim_painted;
                                        if _e2440 {
                                            let _e2441 = draw_tint;
                                            let _e2443 = rim_xml_tint;
                                            local_103 = (_e2441.xyz * _e2443);
                                        } else {
                                            let _e2445 = rim_default;
                                            local_103 = _e2445;
                                        }
                                        let _e2447 = local_103;
                                        rim_paint = _e2447;
                                        let _e2449 = draw;
                                        wblur = clamp(_e2449.params.w, 0f, 1f);
                                        let _e2456 = kAllowOpaqueMats;
                                        let _e2457 = kIsGlassBlend;
                                        if (_e2456 || _e2457) {
                                            {
                                                let _e2459 = flags;
                                                if ((_e2459 & kFlagNoSlot0_) == 0u) {
                                                    {
                                                        let _e2463 = is_brake_or_hub;
                                                        if _e2463 {
                                                            {
                                                                let _e2464 = rim_default;
                                                                let _e2465 = t0_;
                                                                let _e2467 = t0_;
                                                                base = mix(_e2464, _e2465.xyz, vec3(_e2467.w));
                                                            }
                                                        } else {
                                                            let _e2471 = is_rim_painted;
                                                            if _e2471 {
                                                                {
                                                                    let _e2472 = t0_;
                                                                    luma_ao = clamp(((dot(_e2472.xyz, vec3<f32>(0.2126f, 0.7152f, 0.0722f)) * 1.45f) + 0.12f), 0.2f, 1.15f);
                                                                    let _e2487 = rim_paint;
                                                                    let _e2488 = luma_ao;
                                                                    let _e2490 = t0_;
                                                                    let _e2492 = t0_;
                                                                    base = mix((_e2487 * _e2488), _e2490.xyz, vec3(_e2492.w));
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2496 = t0_;
                                                                    let _e2498 = rim_xml_tint;
                                                                    base = (_e2496.xyz * _e2498);
                                                                }
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    {
                                                        let _e2500 = rim_paint;
                                                        base = _e2500;
                                                    }
                                                }
                                                let _e2501 = kIsGlassBlend;
                                                let _e2502 = flags;
                                                let _e2507 = wblur;
                                                if ((_e2501 && ((_e2502 & kFlagHasBlurMesh) != 0u)) && (_e2507 > 0.35f)) {
                                                    {
                                                        let _e2514 = wblur;
                                                        alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2514)), 0f, 1f);
                                                        is_fading_spoke = true;
                                                    }
                                                }
                                                let _e2521 = kAllowOpaqueMats;
                                                let _e2524 = kIsInstPass;
                                                let _e2527 = flags;
                                                let _e2532 = wblur;
                                                let _e2536 = flags;
                                                if (((((_e2521 && !(kMobileFast)) && !(_e2524)) && ((_e2527 & kFlagHasBlurMesh) == 0u)) && (_e2532 > 0.01f)) && ((_e2536 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e2541 = v_uv0_1;
                                                        duv_1 = (_e2541 - vec2(0.5f));
                                                        let _e2546 = base;
                                                        acc = _e2546;
                                                        let _e2548 = wblur;
                                                        span = (_e2548 * 0.52f);
                                                        loop {
                                                            let _e2555 = k_1;
                                                            if !((_e2555 <= 3i)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e2562 = k_1;
                                                                if (_e2562 == 0i) {
                                                                    continue;
                                                                }
                                                                let _e2565 = k_1;
                                                                let _e2567 = span;
                                                                a_3 = (f32(_e2565) * (_e2567 / 3f));
                                                                let _e2572 = a_3;
                                                                ca = cos(_e2572);
                                                                let _e2575 = a_3;
                                                                sa = sin(_e2575);
                                                                let _e2580 = ca;
                                                                let _e2581 = duv_1;
                                                                let _e2584 = sa;
                                                                let _e2585 = duv_1;
                                                                let _e2589 = sa;
                                                                let _e2590 = duv_1;
                                                                let _e2593 = ca;
                                                                let _e2594 = duv_1;
                                                                ruv = (vec2(0.5f) + vec2<f32>(((_e2580 * _e2581.x) - (_e2584 * _e2585.y)), ((_e2589 * _e2590.x) + (_e2593 * _e2594.y))));
                                                                let _e2601 = ruv;
                                                                let _e2602 = textureSample(slot0_tex, slot0_smp, _e2601);
                                                                s0_1 = _e2602;
                                                                let _e2604 = is_brake_or_hub;
                                                                if _e2604 {
                                                                    {
                                                                        let _e2605 = acc;
                                                                        let _e2606 = rim_default;
                                                                        let _e2607 = s0_1;
                                                                        let _e2609 = s0_1;
                                                                        acc = (_e2605 + mix(_e2606, _e2607.xyz, vec3(_e2609.w)));
                                                                    }
                                                                } else {
                                                                    let _e2614 = is_rim_painted;
                                                                    if _e2614 {
                                                                        {
                                                                            let _e2615 = s0_1;
                                                                            sluma = clamp(((dot(_e2615.xyz, vec3<f32>(0.2126f, 0.7152f, 0.0722f)) * 1.45f) + 0.12f), 0.2f, 1.15f);
                                                                            let _e2630 = acc;
                                                                            let _e2631 = rim_paint;
                                                                            let _e2632 = sluma;
                                                                            let _e2634 = s0_1;
                                                                            let _e2636 = s0_1;
                                                                            acc = (_e2630 + mix((_e2631 * _e2632), _e2634.xyz, vec3(_e2636.w)));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2641 = acc;
                                                                            let _e2642 = s0_1;
                                                                            let _e2644 = rim_xml_tint;
                                                                            acc = (_e2641 + (_e2642.xyz * _e2644));
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                            continuing {
                                                                let _e2559 = k_1;
                                                                k_1 = (_e2559 + 1i);
                                                            }
                                                        }
                                                        let _e2647 = base;
                                                        let _e2648 = acc;
                                                        let _e2652 = wblur;
                                                        base = mix(_e2647, (_e2648 / vec3(7f)), vec3((_e2652 * 0.92f)));
                                                        let _e2657 = base;
                                                        let _e2658 = base;
                                                        let _e2667 = wblur;
                                                        base = mix(_e2657, (vec3(dot(_e2658, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2667 * 0.22f)));
                                                    }
                                                }
                                            }
                                        }
                                        let _e2672 = submat;
                                        if (_e2672 == 1u) {
                                            {
                                                metal = 0.94f;
                                                gloss = 0.96f;
                                                reflectivity = 0.72f;
                                            }
                                        } else {
                                            let _e2678 = submat;
                                            if (_e2678 == 2u) {
                                                {
                                                    metal = 0.2f;
                                                    gloss = 0.28f;
                                                    reflectivity = 0.04f;
                                                }
                                            } else {
                                                let _e2684 = submat;
                                                let _e2687 = submat;
                                                if ((_e2684 == 3u) || (_e2687 == 13u)) {
                                                    {
                                                        metal = 0.65f;
                                                        gloss = 0.52f;
                                                        reflectivity = 0.24f;
                                                    }
                                                } else {
                                                    let _e2694 = submat;
                                                    if (_e2694 == 14u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.24f;
                                                            reflectivity = 0.06f;
                                                        }
                                                    } else {
                                                        let _e2700 = submat;
                                                        if (_e2700 == 4u) {
                                                            {
                                                                metal = 0.72f;
                                                                gloss = 0.7f;
                                                                reflectivity = 0.35f;
                                                            }
                                                        } else {
                                                            {
                                                                let _e2708 = wblur;
                                                                gloss = mix(0.8f, 0.9f, _e2708);
                                                                metal = 0.66f;
                                                                let _e2711 = kIsInstPass;
                                                                let _e2713 = frame;
                                                                let _e2719 = flags;
                                                                if ((!(_e2711) && (_e2713.rim_shader.w > 0.5f)) && ((_e2719 & kFlagInstanced) == 0u)) {
                                                                    let _e2725 = frame;
                                                                    let _e2729 = frame;
                                                                    local_104 = clamp(((0.42f * _e2725.rim_shader.y) * _e2729.rim_shader.z), 0.08f, 0.9f);
                                                                } else {
                                                                    local_104 = 0.42f;
                                                                }
                                                                let _e2738 = local_104;
                                                                reflectivity = _e2738;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e2739 = kAllowOpaqueMats;
                                    let _e2740 = kIsGlassBlend;
                                    let _e2742 = klass;
                                    if ((_e2739 || _e2740) && (_e2742 == kChrome)) {
                                        {
                                            let _e2745 = draw;
                                            wblur_1 = clamp(_e2745.params.w, 0f, 1f);
                                            let _e2752 = kAllowOpaqueMats;
                                            let _e2753 = kIsGlassBlend;
                                            if (_e2752 || _e2753) {
                                                {
                                                    let _e2755 = kIsGlassBlend;
                                                    let _e2756 = flags;
                                                    let _e2761 = wblur_1;
                                                    if ((_e2755 && ((_e2756 & kFlagHasBlurMesh) != 0u)) && (_e2761 > 0.35f)) {
                                                        {
                                                            let _e2768 = wblur_1;
                                                            alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2768)), 0f, 1f);
                                                            is_fading_spoke = true;
                                                        }
                                                    }
                                                    let _e2775 = kAllowOpaqueMats;
                                                    let _e2778 = kIsInstPass;
                                                    let _e2781 = flags;
                                                    let _e2786 = wblur_1;
                                                    let _e2790 = flags;
                                                    if (((((_e2775 && !(kMobileFast)) && !(_e2778)) && ((_e2781 & kFlagHasBlurMesh) == 0u)) && (_e2786 > 0.01f)) && ((_e2790 & kFlagNoSlot0_) == 0u)) {
                                                        {
                                                            let _e2795 = v_uv0_1;
                                                            duv_2 = (_e2795 - vec2(0.5f));
                                                            let _e2800 = t0_;
                                                            acc_1 = _e2800.xyz;
                                                            let _e2803 = wblur_1;
                                                            span_1 = (_e2803 * 0.52f);
                                                            loop {
                                                                let _e2810 = k_2;
                                                                if !((_e2810 <= 3i)) {
                                                                    break;
                                                                }
                                                                {
                                                                    let _e2817 = k_2;
                                                                    if (_e2817 == 0i) {
                                                                        continue;
                                                                    }
                                                                    let _e2820 = k_2;
                                                                    let _e2822 = span_1;
                                                                    a_4 = (f32(_e2820) * (_e2822 / 3f));
                                                                    let _e2827 = a_4;
                                                                    ca_1 = cos(_e2827);
                                                                    let _e2830 = a_4;
                                                                    sa_1 = sin(_e2830);
                                                                    let _e2835 = ca_1;
                                                                    let _e2836 = duv_2;
                                                                    let _e2839 = sa_1;
                                                                    let _e2840 = duv_2;
                                                                    let _e2844 = sa_1;
                                                                    let _e2845 = duv_2;
                                                                    let _e2848 = ca_1;
                                                                    let _e2849 = duv_2;
                                                                    ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2835 * _e2836.x) - (_e2839 * _e2840.y)), ((_e2844 * _e2845.x) + (_e2848 * _e2849.y))));
                                                                    let _e2856 = acc_1;
                                                                    let _e2857 = ruv_1;
                                                                    let _e2858 = textureSample(slot0_tex, slot0_smp, _e2857);
                                                                    acc_1 = (_e2856 + _e2858.xyz);
                                                                }
                                                                continuing {
                                                                    let _e2814 = k_2;
                                                                    k_2 = (_e2814 + 1i);
                                                                }
                                                            }
                                                            let _e2861 = base;
                                                            let _e2862 = acc_1;
                                                            let _e2866 = wblur_1;
                                                            base = mix(_e2861, (_e2862 / vec3(7f)), vec3((_e2866 * 0.88f)));
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2871 = submat;
                                            if (_e2871 == 24u) {
                                                {
                                                    let _e2874 = flags;
                                                    if ((_e2874 & kFlagSlot1_) != 0u) {
                                                        let _e2878 = t1_;
                                                        local_105 = (_e2878.xyz * 0.55f);
                                                    } else {
                                                        local_105 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                    }
                                                    let _e2887 = local_105;
                                                    base = _e2887;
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
                                        let _e2894 = kAllowOpaqueMats;
                                        let _e2895 = klass;
                                        if (_e2894 && (_e2895 == kWorld)) {
                                            {
                                                let _e2898 = draw_tint;
                                                base = _e2898.xyz;
                                                reflectivity = 0.02f;
                                                gloss = 0.05f;
                                            }
                                        } else {
                                            let _e2902 = kAllowOpaqueMats;
                                            let _e2903 = klass;
                                            if (_e2902 && (_e2903 == kCarbon)) {
                                                {
                                                    let _e2906 = flags;
                                                    if ((_e2906 & kFlagSlot1_) != 0u) {
                                                        let _e2910 = t1_;
                                                        local_106 = _e2910.w;
                                                    } else {
                                                        local_106 = 0.5f;
                                                    }
                                                    let _e2914 = local_106;
                                                    cf_weave = _e2914;
                                                    let _e2920 = cf_weave;
                                                    base = mix(vec3(0.015f), vec3(0.055f), vec3(_e2920));
                                                    is_clearcoat = true;
                                                    coat_uses_smooth_normal = true;
                                                    let _e2925 = submat;
                                                    if (_e2925 == 25u) {
                                                        local_107 = 0.05f;
                                                    } else {
                                                        local_107 = 0.12f;
                                                    }
                                                    let _e2931 = local_107;
                                                    paint_metallic = _e2931;
                                                    paint_scale = 1f;
                                                    let _e2933 = submat;
                                                    if (_e2933 == 25u) {
                                                        local_108 = 0.03f;
                                                    } else {
                                                        local_108 = 0.06f;
                                                    }
                                                    let _e2939 = local_108;
                                                    reflectivity = _e2939;
                                                    let _e2940 = submat;
                                                    if (_e2940 == 25u) {
                                                        local_109 = 0.65f;
                                                    } else {
                                                        local_109 = 0.9f;
                                                    }
                                                    let _e2946 = local_109;
                                                    gloss = _e2946;
                                                }
                                            } else {
                                                let _e2947 = kAllowOpaqueMats;
                                                let _e2948 = klass;
                                                if (_e2947 && (_e2948 == kOpaque)) {
                                                    {
                                                        let _e2951 = flags;
                                                        if ((_e2951 & kFlagGrille) != 0u) {
                                                            {
                                                                gloss = 0.25f;
                                                                reflectivity = 0.04f;
                                                            }
                                                        } else {
                                                            let _e2957 = flags;
                                                            if ((_e2957 & kFlagFlat) != 0u) {
                                                                {
                                                                    gloss = 0.15f;
                                                                    reflectivity = 0.03f;
                                                                }
                                                            } else {
                                                                let _e2963 = submat;
                                                                if (_e2963 == 26u) {
                                                                    {
                                                                        let _e2966 = flags;
                                                                        if ((_e2966 & kFlagNoSlot0_) == 0u) {
                                                                            let _e2970 = t0_;
                                                                            local_110 = _e2970.xyz;
                                                                        } else {
                                                                            local_110 = vec3(0.75f);
                                                                        }
                                                                        let _e2975 = local_110;
                                                                        base = _e2975;
                                                                        metal = 0.82f;
                                                                        gloss = 0.9f;
                                                                        reflectivity = 0.65f;
                                                                        diffuse_scale = 0.3f;
                                                                    }
                                                                } else {
                                                                    let _e2980 = submat;
                                                                    if (_e2980 == 27u) {
                                                                        {
                                                                            let _e2983 = flags;
                                                                            if ((_e2983 & kFlagNoSlot0_) == 0u) {
                                                                                let _e2987 = t0_;
                                                                                local_111 = _e2987.xyz;
                                                                            } else {
                                                                                local_111 = vec3(0.4f);
                                                                            }
                                                                            let _e2992 = local_111;
                                                                            base = (_e2992 * 0.3f);
                                                                            metal = 0.45f;
                                                                            gloss = 0.5f;
                                                                            reflectivity = 0.12f;
                                                                        }
                                                                    } else {
                                                                        let _e2998 = submat;
                                                                        if (_e2998 == 28u) {
                                                                            {
                                                                                let _e3001 = flags;
                                                                                if ((_e3001 & kFlagNoSlot0_) != 0u) {
                                                                                    base = vec3<f32>(0.045f, 0.047f, 0.05f);
                                                                                } else {
                                                                                    let _e3011 = t0_;
                                                                                    let _e3013 = t0_;
                                                                                    let _e3017 = draw;
                                                                                    base = (mix(vec3(0f), _e3011.xyz, vec3(_e3013.w)) * _e3017.tint.xyz);
                                                                                }
                                                                                gloss = 0.18f;
                                                                                reflectivity = 0.03f;
                                                                            }
                                                                        } else {
                                                                            let _e3023 = submat;
                                                                            if (_e3023 == 29u) {
                                                                                {
                                                                                    let _e3026 = flags;
                                                                                    if ((_e3026 & kFlagNoSlot0_) == 0u) {
                                                                                        let _e3032 = t0_;
                                                                                        local_112 = mix(vec3(0.45f), clamp(_e3032.xyz, vec3(0f), vec3(1f)), vec3(0.55f));
                                                                                    } else {
                                                                                        local_112 = vec3(1f);
                                                                                    }
                                                                                    let _e3045 = local_112;
                                                                                    ao_r = _e3045;
                                                                                    let _e3051 = ao_r;
                                                                                    base = (vec3<f32>(0.55f, 0.02f, 0.02f) * _e3051);
                                                                                    gloss = 0.62f;
                                                                                    reflectivity = 0.045f;
                                                                                }
                                                                            } else {
                                                                                let _e3055 = submat;
                                                                                if (_e3055 == 18u) {
                                                                                    {
                                                                                        let _e3058 = flags;
                                                                                        if ((_e3058 & kFlagNoSlot0_) == 0u) {
                                                                                            let _e3064 = t0_;
                                                                                            local_113 = mix(vec3(0.35f), clamp(_e3064.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                                        } else {
                                                                                            local_113 = vec3(1f);
                                                                                        }
                                                                                        let _e3077 = local_113;
                                                                                        ao = _e3077;
                                                                                        let _e3079 = flags;
                                                                                        if ((_e3079 & kFlagSlot1_) != 0u) {
                                                                                            let _e3087 = t1_;
                                                                                            local_114 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3087.xyz * 0.35f), vec3(0.7f));
                                                                                        } else {
                                                                                            local_114 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                                        }
                                                                                        let _e3099 = local_114;
                                                                                        uc = _e3099;
                                                                                        let _e3101 = uc;
                                                                                        let _e3102 = ao;
                                                                                        base = (_e3101 * _e3102);
                                                                                        gloss = 0.1f;
                                                                                        reflectivity = 0.02f;
                                                                                    }
                                                                                } else {
                                                                                    let _e3106 = flags;
                                                                                    if ((_e3106 & kFlagNoSlot0_) != 0u) {
                                                                                        {
                                                                                            base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                            gloss = 0.15f;
                                                                                            reflectivity = 0.025f;
                                                                                        }
                                                                                    } else {
                                                                                        let _e3116 = t0_;
                                                                                        let _e3120 = n_geom;
                                                                                        if ((_e3116.w < 0.1f) && (_e3120.y < -0.45f)) {
                                                                                            {
                                                                                                let _e3132 = t0_;
                                                                                                base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3132.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e3145 = kAllowOpaqueMats;
            let _e3148 = kIsInstPass;
            let _e3152 = klass;
            let _e3154 = klass;
            let _e3157 = klass;
            let _e3160 = klass;
            let _e3163 = klass;
            let _e3165 = flags;
            if (((_e3145 && !(kCarClean)) && !((kMobileFast && _e3148))) && (((((_e3152 == kPaint) || (_e3154 == kOpaque)) || (_e3157 == kCarbon)) || (_e3160 == kRim)) || ((_e3163 == kLamp) && ((_e3165 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3172 = kIsInstPass;
                    let _e3173 = flags;
                    inst_dd = (_e3172 || ((_e3173 & kFlagInstanced) != 0u));
                    let _e3179 = frame;
                    dmg_zones_v = _e3179.damage_zones;
                    let _e3182 = frame;
                    dmg_scratch_v = _e3182.damage_dirt.w;
                    let _e3186 = frame;
                    body_dirt_v = _e3186.damage_dirt.x;
                    let _e3190 = inst_dd;
                    if _e3190 {
                        {
                            let _e3191 = v_instance_1;
                            let _e3193 = global.car_instances[_e3191];
                            zbits = u32(round(max(_e3193.pad.y, 0f)));
                            let _e3201 = zbits;
                            let _e3205 = zbits;
                            let _e3211 = zbits;
                            let _e3217 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e3201 & 63u)), f32(((_e3205 >> 6u) & 63u)), f32(((_e3211 >> 12u) & 63u)), f32(((_e3217 >> 18u) & 63u))) * 0.015873017f);
                            let _e3228 = v_instance_1;
                            let _e3230 = global.car_instances[_e3228];
                            dmg_scratch_v = clamp(_e3230.pad.z, 0f, 1f);
                            let _e3236 = v_instance_1;
                            let _e3238 = global.car_instances[_e3236];
                            dbits = u32(round(max(_e3238.pad.w, 0f)));
                            let _e3246 = dbits;
                            body_dirt_v = (f32((_e3246 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3256 = v_local_pos_1;
                    let _e3260 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3256.z)) * _e3260.x);
                    let _e3266 = v_local_pos_1;
                    let _e3269 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3266.z) * _e3269.y);
                    let _e3275 = v_local_pos_1;
                    let _e3279 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3275.x)) * _e3279.z);
                    let _e3285 = v_local_pos_1;
                    let _e3288 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3285.x) * _e3288.w);
                    let _e3292 = z_front;
                    let _e3293 = z_rear;
                    let _e3295 = x_left;
                    let _e3296 = x_right;
                    local_dmg = clamp(max(max(_e3292, _e3293), max(_e3295, _e3296)), 0f, 1f);
                    let _e3303 = local_dmg;
                    let _e3306 = dmg_scratch_v;
                    if ((_e3303 > 0.02f) && (_e3306 > 0.01f)) {
                        {
                            let _e3310 = local_dmg;
                            let _e3311 = dmg_scratch_v;
                            dmg_amt = clamp((_e3310 * _e3311), 0f, 1f);
                            let _e3317 = kIsPlayerDrive;
                            let _e3319 = inst_dd;
                            if ((kMobileFast || _e3317) || _e3319) {
                                local_115 = 0.55f;
                            } else {
                                let _e3324 = v_local_pos_1;
                                let _e3328 = v_local_pos_1;
                                let _e3333 = v_local_pos_1;
                                let _e3338 = fbm(vec2<f32>(((_e3324.z * 7.5f) + (_e3328.x * 3f)), (_e3333.y * 22f)));
                                local_115 = smoothstep(0.48f, 0.84f, _e3338);
                            }
                            let _e3341 = local_115;
                            streak = _e3341;
                            let _e3350 = flags;
                            if ((_e3350 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3354 = v_uv0_1;
                                    let _e3355 = textureSample(damage_map_tex, damage_map_smp, _e3354);
                                    dm = _e3355;
                                    let _e3357 = dm;
                                    let _e3359 = t0_;
                                    alpha_delta = clamp((_e3357.w - _e3359.w), 0f, 1f);
                                    let _e3368 = dm;
                                    let _e3370 = t0_;
                                    let _e3376 = t0_;
                                    let _e3378 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3368.xyz - _e3370.xyz))) * step(0.95f, min(_e3376.w, _e3378.w)));
                                    let _e3384 = alpha_delta;
                                    let _e3385 = opaque_delta;
                                    tex_dmg = max(_e3384, _e3385);
                                    let _e3388 = tex_dmg;
                                    let _e3391 = dmg_amt;
                                    let _e3396 = dmg_amt;
                                    scratch_mask = clamp(((_e3388 * smoothstep(0.02f, 0.55f, _e3391)) * (0.45f + (0.55f * _e3396))), 0f, 0.92f);
                                    let _e3403 = dm;
                                    dm_safe = min(_e3403.xyz, vec3(0.36f));
                                    let _e3419 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3419)));
                                    let _e3424 = dm_safe;
                                    let _e3425 = bare_metal;
                                    let _e3428 = tex_dmg;
                                    dmg_col = mix(_e3424, _e3425, vec3((smoothstep(0.5f, 0.9f, _e3428) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3434 = v_uv0_1;
                                    let _e3437 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3434 * 4f));
                                    dp_4 = _e3437.xyz;
                                    let _e3440 = streak;
                                    let _e3441 = dmg_amt;
                                    scratch_mask = clamp(((_e3440 * _e3441) * 0.65f), 0f, 0.65f);
                                    let _e3452 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3452, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3459 = base;
                            let _e3460 = dmg_col;
                            let _e3461 = scratch_mask;
                            base = mix(_e3459, _e3460, vec3(_e3461));
                            let _e3464 = gloss;
                            let _e3466 = scratch_mask;
                            gloss = mix(_e3464, 0.14f, (_e3466 * 0.85f));
                            let _e3470 = metal;
                            let _e3474 = scratch_mask;
                            metal = mix(_e3470, 0.45f, smoothstep(0.5f, 0.88f, _e3474));
                            let _e3477 = coat_mask;
                            let _e3479 = scratch_mask;
                            coat_mask = (_e3477 * (1f - (_e3479 * 0.92f)));
                        }
                    }
                    let _e3484 = body_dirt_v;
                    if (_e3484 > 0.01f) {
                        {
                            let _e3490 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3490.y));
                            let _e3495 = v_local_pos_1;
                            let _e3499 = v_local_pos_1;
                            let _e3503 = v_local_pos_1;
                            dirt_uv = ((_e3495.xz * 0.75f) + vec2<f32>((_e3499.y * 0.9f), (_e3503.y * 0.6f)));
                            let _e3510 = dirt_uv;
                            let _e3513 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3510 * 2.5f));
                            dpat = _e3513;
                            let _e3515 = inst_dd;
                            let _e3517 = frame;
                            has_car_dirt = (!(_e3515) && ((u32((max(_e3517.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3535 = has_car_dirt;
                            let _e3536 = flags;
                            let _e3541 = klass;
                            let _e3544 = klass;
                            if (((_e3535 && ((_e3536 & kFlagNoSlot0_) == 0u)) && (_e3541 != kRim)) && (_e3544 != kCarbon)) {
                                {
                                    let _e3547 = v_uv0_1;
                                    let _e3548 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3547);
                                    dmsk = _e3548;
                                    let _e3550 = dmsk;
                                    let _e3552 = dmsk;
                                    let _e3554 = dmsk;
                                    m_1 = clamp(max(_e3550.x, max(_e3552.y, _e3554.w)), 0.05f, 1f);
                                    let _e3561 = body_dirt_v;
                                    let _e3564 = low_mask;
                                    let _e3567 = m_1;
                                    dirt = clamp(((_e3561 * mix(0.45f, 1.05f, _e3564)) * _e3567), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3572 = dirt_uv;
                                    let _e3575 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3572 * 1.2f));
                                    dmsk_1 = _e3575;
                                    let _e3577 = dmsk_1;
                                    let _e3579 = dmsk_1;
                                    m_1 = clamp(max(_e3577.x, _e3579.w), 0.15f, 1f);
                                    let _e3585 = body_dirt_v;
                                    let _e3586 = low_mask;
                                    let _e3592 = m_1;
                                    dirt = clamp(((_e3585 * ((_e3586 * 0.85f) + 0.2f)) * _e3592), 0f, 0.88f);
                                }
                            }
                            let _e3601 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3601.xyz * 0.45f), vec3(0.65f));
                            let _e3609 = base;
                            let _e3610 = mud_col;
                            let _e3611 = dirt;
                            base = mix(_e3609, _e3610, vec3(_e3611));
                            let _e3614 = gloss;
                            let _e3616 = dirt;
                            gloss = mix(_e3614, 0.08f, (_e3616 * 0.92f));
                            let _e3620 = metal;
                            let _e3622 = dirt;
                            metal = mix(_e3620, 0f, (_e3622 * 0.95f));
                            let _e3626 = coat_mask;
                            let _e3628 = dirt;
                            coat_mask = (_e3626 * (1f - (_e3628 * 0.95f)));
                        }
                    }
                }
            }
            let _e3635 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3635);
            let _e3638 = klass;
            let _e3640 = frame;
            ext_cabin = ((_e3638 == kInterior) && (_e3640.shadow_bias.y < 0.5f));
            let _e3647 = klass;
            let _e3649 = klass;
            let _e3652 = klass;
            let _e3654 = submat;
            if (((_e3647 == kInterior) || (_e3649 == kGauge)) || ((_e3652 == kChrome) && (_e3654 == 24u))) {
                {
                    let _e3659 = occlusion;
                    let _e3660 = ext_cabin;
                    if _e3660 {
                        local_116 = 0.45f;
                    } else {
                        local_116 = 0.72f;
                    }
                    let _e3664 = local_116;
                    occlusion = (_e3659 * _e3664);
                }
            }
            let _e3666 = frame;
            let _e3673 = safe_unit(_e3666.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e3673;
            let _e3675 = view;
            let _e3676 = key;
            let _e3677 = safe_half_vec(_e3675, _e3676);
            h_6 = _e3677;
            let _e3679 = n_6;
            let _e3680 = h_6;
            nh_3 = clamp(dot(_e3679, _e3680), 0f, 1f);
            let _e3686 = n_6;
            let _e3687 = key;
            ndl = clamp(dot(_e3686, _e3687), 0f, 1f);
            let _e3693 = ext_cabin;
            if _e3693 {
                let _e3694 = ndl;
                ndl = (_e3694 * 0.35f);
            }
            let _e3711 = occlusion;
            occ_refl = _e3711;
            let _e3718 = frame;
            if (kDriveMode || (_e3718.drive.w > 0.5f)) {
                {
                    let _e3724 = frame;
                    let _e3727 = frame;
                    if (dot(_e3724.drive.xyz, _e3727.drive.xyz) > 0.000001f) {
                        let _e3733 = frame;
                        local_117 = normalize(_e3733.drive.xyz);
                    } else {
                        local_117 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e3742 = local_117;
                    up_3 = _e3742;
                    let _e3743 = frame;
                    if (_e3743.car_sun_color.w >= 0f) {
                        let _e3748 = frame;
                        local_119 = _e3748.car_sun_color.xyz;
                    } else {
                        let _e3751 = frame;
                        if (_e3751.sun_color.w >= 0f) {
                            let _e3756 = frame;
                            local_118 = (_e3756.sun_color.xyz * 0.48f);
                        } else {
                            local_118 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3772 = local_118;
                        local_119 = _e3772;
                    }
                    let _e3774 = local_119;
                    sun_col_1 = _e3774;
                    let _e3776 = frame;
                    if (_e3776.sun_color.w >= 0f) {
                        let _e3781 = frame;
                        local_120 = _e3781.car_light_top.xyz;
                    } else {
                        local_120 = kSkyColour;
                    }
                    let _e3785 = local_120;
                    sky_col = _e3785;
                    let _e3787 = frame;
                    if (_e3787.sun_color.w >= 0f) {
                        let _e3792 = frame;
                        local_121 = _e3792.car_light_bot.xyz;
                    } else {
                        local_121 = kGroundColour;
                    }
                    let _e3796 = local_121;
                    gnd_col_1 = _e3796;
                    let _e3798 = gnd_col_1;
                    let _e3799 = sky_col;
                    gnd_col_1 = max(_e3798, min((_e3799 * 0.15f), vec3(0.015f)));
                    let _e3806 = frame;
                    if (_e3806.sun_color.w >= 0f) {
                        let _e3811 = frame;
                        local_122 = clamp(_e3811.sun_color.w, 0f, 1f);
                    } else {
                        let _e3817 = frame;
                        local_122 = clamp(_e3817.shadow.z, 0f, 1f);
                    }
                    let _e3824 = local_122;
                    shadow_scale = _e3824;
                    let _e3826 = kIsInstPass;
                    let _e3827 = kIsGlassBlend;
                    let _e3829 = flags;
                    fast_car_sh = (_e3826 || ((kMobileFast && _e3827) && ((_e3829 & kFlagInstanced) != 0u)));
                    let _e3836 = shadow_scale;
                    let _e3839 = ndl;
                    if ((_e3836 > 0.001f) && (_e3839 > 0f)) {
                        let _e3843 = v_position_1;
                        let _e3844 = n_geom;
                        let _e3845 = fast_car_sh;
                        let _e3846 = drive_shadow(_e3843, _e3844, _e3845);
                        local_123 = _e3846;
                    } else {
                        local_123 = 1f;
                    }
                    let _e3849 = local_123;
                    raw_lit = _e3849;
                    let _e3853 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3853);
                    let _e3858 = raw_lit;
                    let _e3859 = term_w;
                    let _e3861 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3858, _e3859), _e3861);
                    let _e3865 = n_6;
                    let _e3866 = up_3;
                    sh_t = (pow(clamp((0.5f + (0.5f * dot(_e3865, _e3866))), 0f, 1f), 1.65f) * 0.55f);
                    let _e3879 = lit_2;
                    let _e3881 = shadow_scale;
                    let _e3883 = shadow_ambient_tint(((1f - _e3879) * _e3881));
                    sh_amb_tint = _e3883;
                    let _e3885 = sun_col_1;
                    let _e3886 = ndl;
                    let _e3888 = lit_2;
                    let _e3892 = occlusion;
                    let _e3895 = gnd_col_1;
                    let _e3896 = sky_col;
                    let _e3897 = sh_t;
                    let _e3900 = occlusion;
                    let _e3902 = sh_amb_tint;
                    diffuse_light = ((((_e3885 * _e3886) * _e3888) * mix(0.6f, 1f, _e3892)) + ((mix(_e3895, _e3896, vec3(_e3897)) * _e3900) * _e3902));
                    let _e3905 = kIsGlassBlend;
                    let _e3907 = flags;
                    skip_inst_glass_lights = ((kMobileFast && _e3905) && ((_e3907 & kFlagInstanced) != 0u));
                    if kMobileFast {
                        let _e3913 = kIsInstPass;
                        if _e3913 {
                            local_124 = 2i;
                        } else {
                            local_124 = 4i;
                        }
                        let _e3917 = local_124;
                        local_125 = _e3917;
                    } else {
                        local_125 = 24i;
                    }
                    let _e3920 = local_125;
                    hl_cap = _e3920;
                    let _e3922 = headlights;
                    let _e3928 = hl_cap;
                    hl_count = min(i32((_e3922.count_night.x + 0.5f)), _e3928);
                    let _e3931 = headlights;
                    hl_night = _e3931.count_night.y;
                    let _e3936 = skip_inst_glass_lights;
                    let _e3939 = hl_count;
                    let _e3943 = hl_night;
                    if kMobileFast {
                        local_126 = 0.02f;
                    } else {
                        local_126 = 0.004f;
                    }
                    let _e3947 = local_126;
                    let _e3951 = kIsInstPass;
                    let _e3954 = eye_dist;
                    if ((((!(kCarDayOnly) && !(_e3936)) && (_e3939 > 0i)) && (_e3943 > _e3947)) && ((!(kMobileFast) || !(_e3951)) || (_e3954 < 36f))) {
                        {
                            loop {
                                let _e3964 = i_3;
                                let _e3965 = hl_count;
                                if !((_e3964 < _e3965)) {
                                    break;
                                }
                                {
                                    let _e3971 = i_3;
                                    let _e3974 = headlights.beams[_e3971];
                                    origin = _e3974.origin_range.xyz;
                                    let _e3978 = i_3;
                                    let _e3981 = headlights.beams[_e3978];
                                    range = _e3981.origin_range.w;
                                    let _e3985 = v_position_1;
                                    let _e3986 = origin;
                                    to_p = (_e3985 - _e3986);
                                    let _e3989 = to_p;
                                    let _e3990 = to_p;
                                    d2_1 = dot(_e3989, _e3990);
                                    let _e3993 = d2_1;
                                    let _e3994 = range;
                                    let _e3995 = range;
                                    let _e3998 = d2_1;
                                    if ((_e3993 >= (_e3994 * _e3995)) || (_e3998 < 1.2f)) {
                                        continue;
                                    }
                                    let _e4002 = i_3;
                                    let _e4005 = headlights.beams[_e4002];
                                    bdir = _e4005.dir_power.xyz;
                                    let _e4009 = to_p;
                                    let _e4010 = bdir;
                                    if (dot(_e4009, _e4010) <= 0.35f) {
                                        continue;
                                    }
                                    let _e4014 = i_3;
                                    let _e4017 = headlights.beams[_e4014];
                                    let _e4019 = v_position_1;
                                    c_10 = (_e4017.proj * vec4<f32>(_e4019.x, _e4019.y, _e4019.z, 1f));
                                    let _e4027 = c_10;
                                    if (_e4027.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e4031 = c_10;
                                    let _e4033 = c_10;
                                    buv = (((_e4031.xy / vec2(_e4033.w)) * 0.5f) + vec2(0.5f));
                                    let _e4043 = buv;
                                    let _e4047 = buv;
                                    let _e4052 = buv;
                                    let _e4057 = buv;
                                    if ((((_e4043.x <= 0f) || (_e4047.x >= 1f)) || (_e4052.y <= 0f)) || (_e4057.y >= 1f)) {
                                        continue;
                                    }
                                    let _e4062 = buv;
                                    let _e4063 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4062);
                                    ck = _e4063;
                                    let _e4065 = ck;
                                    let _e4067 = ck;
                                    let _e4070 = ck;
                                    let _e4073 = ck;
                                    pattern = (max(max(_e4065.x, _e4067.y), _e4070.z) * max(_e4073.w, 0.25f));
                                    let _e4079 = d2_1;
                                    dist = sqrt(_e4079);
                                    let _e4083 = dist;
                                    let _e4084 = range;
                                    att = pow(clamp(f32((1f - (_e4083 / _e4084))), 0f, 1f), 1.45f);
                                    let _e4096 = buv;
                                    let _e4103 = buv;
                                    let _e4111 = buv;
                                    let _e4119 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4096.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4103.x)))) * smoothstep(0f, 0.08f, f32(_e4111.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4119.y))));
                                    let _e4126 = n_6;
                                    let _e4127 = to_p;
                                    let _e4129 = dist;
                                    facing = max(dot(_e4126, vec3<f32>((-(_e4127) / vec3(_e4129)))), 0f);
                                    let _e4137 = hl_sum;
                                    let _e4138 = i_3;
                                    let _e4141 = headlights.beams[_e4138];
                                    let _e4144 = pattern;
                                    let _e4146 = att;
                                    let _e4148 = edge_1;
                                    let _e4150 = facing;
                                    let _e4152 = i_3;
                                    let _e4155 = headlights.beams[_e4152];
                                    hl_sum = (_e4137 + (((((_e4141.color.xyz * _e4144) * _e4146) * _e4148) * _e4150) * _e4155.dir_power.w));
                                }
                                continuing {
                                    let _e3968 = i_3;
                                    i_3 = (_e3968 + 1i);
                                }
                            }
                            let _e4160 = diffuse_light;
                            let _e4161 = hl_sum;
                            let _e4162 = hl_night;
                            diffuse_light = (_e4160 + ((_e4161 * _e4162) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_127 = 2i;
                    } else {
                        local_127 = 6i;
                    }
                    let _e4170 = local_127;
                    dyn_cap = _e4170;
                    let _e4172 = frame;
                    let _e4179 = dyn_cap;
                    dyn_count = clamp(i32((_e4172.dyn_light_meta.x + 0.5f)), 0i, _e4179);
                    let _e4183 = skip_inst_glass_lights;
                    let _e4186 = dyn_count;
                    if ((!(kCarDayOnly) && !(_e4183)) && (_e4186 > 0i)) {
                        {
                            let _e4195 = gloss;
                            std_pow = mix(12f, 220f, _e4195);
                            loop {
                                let _e4200 = i_4;
                                let _e4201 = dyn_count;
                                if !((_e4200 < _e4201)) {
                                    break;
                                }
                                {
                                    let _e4207 = i_4;
                                    let _e4210 = frame.dyn_light_pos[_e4207];
                                    lpos = _e4210.xyz;
                                    let _e4213 = i_4;
                                    let _e4216 = frame.dyn_light_pos[_e4213];
                                    radius_1 = max(_e4216.w, 0.5f);
                                    let _e4221 = lpos;
                                    let _e4222 = v_position_1;
                                    to_l = (_e4221 - _e4222);
                                    let _e4225 = to_l;
                                    let _e4226 = to_l;
                                    d2_2 = dot(_e4225, _e4226);
                                    let _e4229 = radius_1;
                                    let _e4230 = radius_1;
                                    r2_ = (_e4229 * _e4230);
                                    let _e4233 = d2_2;
                                    let _e4234 = r2_;
                                    let _e4236 = d2_2;
                                    if ((_e4233 >= _e4234) || (_e4236 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4240 = d2_2;
                                    dist_1 = sqrt(_e4240);
                                    let _e4243 = to_l;
                                    let _e4244 = dist_1;
                                    L = vec3<f32>((_e4243 / vec3(_e4244)));
                                    let _e4249 = n_6;
                                    let _e4250 = L;
                                    ndl_l = max(dot(_e4249, _e4250), 0f);
                                    let _e4255 = ndl_l;
                                    if (_e4255 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4258 = d2_2;
                                    let _e4259 = r2_;
                                    ratio = f32((_e4258 / _e4259));
                                    let _e4264 = ratio;
                                    let _e4265 = ratio;
                                    win = clamp((1f - (_e4264 * _e4265)), 0f, 1f);
                                    let _e4272 = win;
                                    let _e4273 = win;
                                    let _e4277 = d2_2;
                                    att_1 = ((_e4272 * _e4273) / f32((1f + (0.28f * _e4277))));
                                    let _e4283 = i_4;
                                    let _e4286 = frame.dyn_light_col[_e4283];
                                    let _e4288 = att_1;
                                    lcol = (_e4286.xyz * _e4288);
                                    let _e4291 = i_4;
                                    let _e4294 = frame.dyn_light_col[_e4291];
                                    spec_s = max(_e4294.w, 0f);
                                    let _e4299 = dyn_diff;
                                    let _e4300 = lcol;
                                    let _e4301 = ndl_l;
                                    dyn_diff = (_e4299 + (_e4300 * _e4301));
                                    if !(kMobileFast) {
                                        {
                                            let _e4305 = L;
                                            let _e4306 = view;
                                            let _e4307 = safe_half_vec(_e4305, _e4306);
                                            H_l = _e4307;
                                            let _e4309 = n_6;
                                            let _e4310 = H_l;
                                            nh_l = clamp(dot(_e4309, _e4310), 0f, 1f);
                                            let _e4316 = dyn_spec_coat;
                                            let _e4317 = lcol;
                                            let _e4318 = nh_l;
                                            let _e4320 = ggx_d(_e4318, 0.09f);
                                            let _e4324 = ndl_l;
                                            let _e4326 = spec_s;
                                            dyn_spec_coat = (_e4316 + (((_e4317 * (_e4320 * 0.045f)) * _e4324) * _e4326));
                                            let _e4329 = dyn_spec_std;
                                            let _e4330 = lcol;
                                            let _e4331 = nh_l;
                                            let _e4332 = std_pow;
                                            let _e4333 = safe_spec_pow(_e4331, _e4332);
                                            let _e4336 = std_pow;
                                            let _e4342 = ndl_l;
                                            let _e4344 = gloss;
                                            let _e4346 = spec_s;
                                            dyn_spec_std = (_e4329 + (((((_e4330 * f32(_e4333)) * ((_e4336 + 8f) * 0.035f)) * _e4342) * _e4344) * _e4346));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4204 = i_4;
                                    i_4 = (_e4204 + 1i);
                                }
                            }
                            let _e4349 = diffuse_light;
                            let _e4350 = dyn_diff;
                            diffuse_light = (_e4349 + _e4350);
                        }
                    }
                    let _e4352 = sun_col_1;
                    direct_col = _e4352;
                    let _e4353 = klass;
                    let _e4355 = submat;
                    if ((_e4353 == kChrome) && (_e4355 != 24u)) {
                        local_128 = 0.5f;
                    } else {
                        local_128 = 0.3f;
                    }
                    let _e4362 = local_128;
                    damp = _e4362;
                    let _e4364 = occlusion;
                    let _e4365 = damp;
                    let _e4367 = lit_2;
                    occ_refl = (_e4364 * mix(_e4365, 1f, _e4367));
                }
            } else {
                {
                    let _e4370 = frame;
                    fill = normalize(_e4370.fill_light.xyz);
                    let _e4375 = n_6;
                    let _e4377 = env(_e4375, 6f);
                    let _e4378 = frame;
                    let _e4382 = occlusion;
                    let _e4384 = frame;
                    let _e4387 = ndl;
                    let _e4391 = occlusion;
                    let _e4394 = frame;
                    let _e4397 = n_6;
                    let _e4398 = fill;
                    let _e4403 = occlusion;
                    let _e4406 = frame;
                    diffuse_light = (((_e4377 * _e4378.tint_light.xyz) * _e4382) + ((((_e4384.key_light.w * _e4387) * mix(0.5f, 1f, _e4391)) + ((_e4394.fill_light.w * max(dot(_e4397, _e4398), 0f)) * _e4403)) * _e4406.tint_light.xyz));
                    let _e4411 = frame;
                    let _e4414 = frame;
                    direct_col = (_e4411.key_light.w * _e4414.tint_light.xyz);
                }
            }
            let _e4421 = flags;
            if ((kCarPassMode == 0i) && ((_e4421 & kFlagMirror) != 0u)) {
                {
                    let _e4426 = frame;
                    let _e4431 = draw;
                    let _e4437 = draw;
                    if (((_e4426.shadow_far_bias.w > 0.5f) && (_e4431.uv1_.y > 0f)) && (_e4437.uv1_.w > 0f)) {
                        {
                            let _e4447 = submat;
                            if (_e4447 == 10u) {
                                {
                                    u_lo = 0.004f;
                                    u_hi = 0.329f;
                                }
                            } else {
                                let _e4452 = submat;
                                if (_e4452 == 12u) {
                                    {
                                        u_lo = 0.671f;
                                        u_hi = 0.996f;
                                    }
                                }
                            }
                            let _e4457 = draw;
                            mir_mode = u32((max(_e4457.params.w, 0f) + 0.5f));
                            let _e4470 = mir_mode;
                            if ((_e4470 & 1u) != 0u) {
                                {
                                    let _e4475 = v_uv0_1;
                                    let _e4477 = draw;
                                    let _e4481 = draw;
                                    u_loc = clamp(((_e4475.x - _e4477.uv1_.x) * _e4481.uv1_.y), 0f, 1f);
                                    let _e4488 = mir_mode;
                                    if ((_e4488 & 2u) != 0u) {
                                        let _e4494 = u_loc;
                                        u_loc = (1f - _e4494);
                                    }
                                    let _e4496 = v_uv0_1;
                                    let _e4498 = draw;
                                    let _e4502 = draw;
                                    v_loc = clamp(((_e4496.y - _e4498.uv1_.z) * _e4502.uv1_.w), 0f, 1f);
                                    let _e4509 = mir_mode;
                                    if ((_e4509 & 4u) != 0u) {
                                        let _e4515 = v_loc;
                                        v_loc = (1f - _e4515);
                                    }
                                }
                            } else {
                                {
                                    let _e4517 = v_position_1;
                                    let _e4519 = draw;
                                    let _e4523 = draw;
                                    u_loc = clamp(((_e4517.x - _e4519.uv1_.x) * _e4523.uv1_.y), 0f, 1f);
                                    let _e4531 = v_position_1;
                                    let _e4533 = draw;
                                    let _e4537 = draw;
                                    v_loc = clamp((1f - ((_e4531.y - _e4533.uv1_.z) * _e4537.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4545 = u_lo;
                            let _e4546 = u_hi;
                            let _e4548 = u_loc;
                            let _e4551 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4545, _e4546, (1f - _e4548)), clamp(_e4551, 0.01f, 0.99f));
                            let _e4557 = muv_3;
                            let _e4558 = textureSample(mirror_map_tex, mirror_map_smp, _e4557);
                            colour_2 = (_e4558.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4562 = r;
                            let _e4564 = env(_e4562, 0.25f);
                            colour_2 = (_e4564 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4568 = kAllowOpaqueMats;
                let _e4569 = is_clearcoat;
                if (_e4568 && _e4569) {
                    {
                        let _e4571 = coat_uses_smooth_normal;
                        if _e4571 {
                            let _e4572 = n_smooth;
                            local_129 = _e4572;
                        } else {
                            let _e4573 = n_6;
                            local_129 = _e4573;
                        }
                        let _e4575 = local_129;
                        n_coat = _e4575;
                        let _e4579 = kIsInstPass;
                        let _e4582 = coat_uses_smooth_normal;
                        let _e4585 = frame;
                        let _e4591 = eye_dist;
                        let _e4595 = coat_mask;
                        if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e4579)) && !(_e4582)) && (_e4585.phase_b_params.x > 0.5f)) && (_e4591 < 4f)) && (_e4595 > 0.05f)) {
                            {
                                let _e4602 = eye_dist;
                                let _e4605 = coat_mask;
                                peel_fade = ((1f - smoothstep(1.8f, 4f, _e4602)) * _e4605);
                                let _e4608 = n_6;
                                an_p = abs(_e4608);
                                let _e4611 = an_p;
                                let _e4613 = an_p;
                                let _e4616 = an_p;
                                let _e4618 = an_p;
                                if ((_e4611.y >= _e4613.x) && (_e4616.y >= _e4618.z)) {
                                    let _e4622 = v_local_pos_1;
                                    local_131 = _e4622.xz;
                                } else {
                                    let _e4624 = an_p;
                                    let _e4626 = an_p;
                                    if (_e4624.x >= _e4626.z) {
                                        let _e4629 = v_local_pos_1;
                                        local_130 = _e4629.zy;
                                    } else {
                                        let _e4631 = v_local_pos_1;
                                        local_130 = _e4631.xy;
                                    }
                                    let _e4634 = local_130;
                                    local_131 = _e4634;
                                }
                                let _e4636 = local_131;
                                puv = _e4636;
                                let _e4638 = puv;
                                gp_1 = (_e4638 * 115f);
                                let _e4642 = gp_1;
                                let _e4643 = vnoise(_e4642);
                                p0_ = _e4643;
                                let _e4645 = gp_1;
                                let _e4650 = vnoise((_e4645 + vec2<f32>(0.35f, 0f)));
                                let _e4651 = p0_;
                                let _e4653 = gp_1;
                                let _e4658 = vnoise((_e4653 + vec2<f32>(0f, 0.35f)));
                                let _e4659 = p0_;
                                g_peel = vec2<f32>((_e4650 - _e4651), (_e4658 - _e4659));
                                let _e4663 = n_6;
                                let _e4664 = T_frame;
                                let _e4665 = g_peel;
                                let _e4668 = B_frame;
                                let _e4669 = g_peel;
                                let _e4674 = peel_fade;
                                n_coat = normalize((_e4663 + (((_e4664 * _e4665.x) + (_e4668 * _e4669.y)) * (0.045f * _e4674))));
                            }
                        }
                        let _e4679 = view;
                        let _e4681 = n_coat;
                        r_coat = reflect(-(_e4679), _e4681);
                        let _e4684 = n_coat;
                        let _e4685 = view;
                        nv_c = clamp(dot(_e4684, _e4685), 0f, 1f);
                        let _e4691 = n_coat;
                        let _e4692 = key;
                        nl_c = clamp(dot(_e4691, _e4692), 0f, 1f);
                        let _e4698 = n_coat;
                        let _e4699 = h_6;
                        nh_c = clamp(dot(_e4698, _e4699), 0f, 1f);
                        let _e4705 = kIsInstPass;
                        let _e4706 = flags;
                        is_inst = (_e4705 || ((_e4706 & kFlagInstanced) != 0u));
                        let _e4718 = klass;
                        if (_e4718 == kCarbon) {
                            {
                                p_fidx = 1.95f;
                                let _e4721 = submat;
                                if (_e4721 == 25u) {
                                    local_132 = 0.25f;
                                } else {
                                    local_132 = 0.85f;
                                }
                                let _e4727 = local_132;
                                p_fscl = _e4727;
                                p_cube = 1f;
                            }
                        } else {
                            let _e4729 = is_inst;
                            if !(_e4729) {
                                {
                                    let _e4731 = frame;
                                    p_fidx = clamp(_e4731.paint_shader_a.x, 1f, 5f);
                                    let _e4737 = frame;
                                    p_fscl = clamp(_e4737.paint_shader_a.y, 0f, 1.5f);
                                    let _e4743 = frame;
                                    p_cube = clamp(_e4743.paint_shader_a.z, 0f, 2f);
                                }
                            }
                        }
                        let _e4749 = klass;
                        let _e4751 = p_fidx;
                        let _e4754 = p_fscl;
                        is_factory_matte = ((_e4749 != kCarbon) && ((_e4751 <= 1.25f) && (_e4754 <= 0.3f)));
                        let _e4759 = p_fidx;
                        let _e4762 = p_fidx;
                        f0_ratio = ((_e4759 - 1f) / (_e4762 + 1f));
                        let _e4767 = f0_ratio;
                        let _e4768 = f0_ratio;
                        let _e4770 = is_factory_matte;
                        if _e4770 {
                            local_133 = 0.004f;
                        } else {
                            local_133 = 0.04f;
                        }
                        let _e4774 = local_133;
                        F0_coat = clamp((_e4767 * _e4768), _e4774, 0.35f);
                        let _e4779 = nv_c;
                        omv_c = (1f - _e4779);
                        let _e4782 = omv_c;
                        let _e4783 = omv_c;
                        omv_c2_ = (_e4782 * _e4783);
                        let _e4787 = nl_c;
                        oml_c = (1f - _e4787);
                        let _e4790 = oml_c;
                        let _e4791 = oml_c;
                        oml_c2_ = (_e4790 * _e4791);
                        let _e4794 = F0_coat;
                        let _e4796 = F0_coat;
                        let _e4798 = p_fscl;
                        let _e4800 = omv_c2_;
                        let _e4801 = omv_c2_;
                        let _e4803 = omv_c;
                        let _e4807 = F0_coat;
                        let _e4810 = coat_mask;
                        F_coat_v = (clamp((_e4794 + (((1f - _e4796) * _e4798) * ((_e4800 * _e4801) * _e4803))), _e4807, 0.9f) * _e4810);
                        let _e4813 = F0_coat;
                        let _e4815 = F0_coat;
                        let _e4817 = p_fscl;
                        let _e4819 = oml_c2_;
                        let _e4820 = oml_c2_;
                        let _e4822 = oml_c;
                        let _e4826 = F0_coat;
                        let _e4829 = coat_mask;
                        F_coat_l = (clamp((_e4813 + (((1f - _e4815) * _e4817) * ((_e4819 * _e4820) * _e4822))), _e4826, 0.9f) * _e4829);
                        let _e4832 = frame;
                        if (kDriveMode || (_e4832.drive.w > 0.5f)) {
                            local_134 = 0.96f;
                        } else {
                            local_134 = 0.72f;
                        }
                        let _e4841 = local_134;
                        let _e4842 = is_factory_matte;
                        if _e4842 {
                            let _e4845 = p_fscl;
                            local_135 = mix(0.18f, 0.65f, clamp((_e4845 / 0.3f), 0f, 1f));
                        } else {
                            local_135 = 1f;
                        }
                        let _e4854 = local_135;
                        coat_env_scale = (_e4841 * _e4854);
                        let _e4857 = is_factory_matte;
                        if _e4857 {
                            local_137 = 3.8f;
                        } else {
                            let _e4859 = klass;
                            let _e4861 = submat;
                            if ((_e4859 == kCarbon) && (_e4861 == 25u)) {
                                local_136 = 2.2f;
                            } else {
                                local_136 = 0.2f;
                            }
                            let _e4868 = local_136;
                            local_137 = _e4868;
                        }
                        let _e4870 = local_137;
                        coat_env_lod = _e4870;
                        let _e4872 = r_coat;
                        let _e4873 = coat_env_lod;
                        let _e4874 = env(_e4872, _e4873);
                        let _e4875 = frame;
                        let _e4879 = occ_refl;
                        let _e4881 = coat_env_scale;
                        coat_refl = (((_e4874 * _e4875.reflect_tint.xyz) * _e4879) * _e4881);
                        let _e4884 = is_factory_matte;
                        if _e4884 {
                            local_139 = 0.32f;
                        } else {
                            let _e4886 = klass;
                            let _e4888 = submat;
                            if ((_e4886 == kCarbon) && (_e4888 == 25u)) {
                                local_138 = 0.16f;
                            } else {
                                local_138 = 0.065f;
                            }
                            let _e4895 = local_138;
                            local_139 = _e4895;
                        }
                        let _e4897 = local_139;
                        coat_rough = _e4897;
                        let _e4899 = p_fscl;
                        coat_spec_scale = clamp(_e4899, 0f, 1f);
                        let _e4904 = nh_c;
                        let _e4905 = coat_rough;
                        let _e4906 = ggx_d(_e4904, _e4905);
                        let _e4910 = coat_spec_scale;
                        coat_ggx = ((f32(_e4906) * 0.022f) * _e4910);
                        let _e4913 = is_inst;
                        let _e4915 = klass;
                        let _e4918 = frame;
                        if ((!(_e4913) && (_e4915 != kCarbon)) && (_e4918.paint_shader_a.w > 0.001f)) {
                            let _e4924 = nh_c;
                            let _e4925 = frame;
                            let _e4931 = safe_spec_pow(_e4924, clamp(_e4925.paint_shader_d.z, 8f, 256f));
                            let _e4933 = frame;
                            local_140 = ((f32(_e4931) * _e4933.paint_shader_a.w) * 0.35f);
                        } else {
                            local_140 = 0f;
                        }
                        let _e4941 = local_140;
                        xml_spec1_ = _e4941;
                        let _e4943 = direct_col;
                        let _e4944 = coat_ggx;
                        let _e4945 = xml_spec1_;
                        let _e4948 = nl_c;
                        let _e4950 = lit_2;
                        let _e4952 = dyn_spec_coat;
                        let _e4953 = coat_spec_scale;
                        let _e4956 = coat_mask;
                        coat_spec = (((((_e4943 * (_e4944 + _e4945)) * _e4948) * _e4950) + (_e4952 * _e4953)) * _e4956);
                        let _e4960 = F_coat_v;
                        let _e4963 = F_coat_l;
                        base_atten_direct = ((1f - _e4960) * (1f - _e4963));
                        let _e4968 = F_coat_v;
                        base_atten_ibl = (1f - _e4968);
                        let _e4973 = frame;
                        let _e4979 = klass;
                        if ((kDriveMode || (_e4973.drive.w > 0.5f)) && (_e4979 == kPaint)) {
                            {
                                let _e4986 = v_local_pos_1;
                                lower_ao = mix(0.52f, 1f, smoothstep(0.05f, 0.95f, _e4986.y));
                                let _e4993 = ndl;
                                let _e4994 = lit_2;
                                sun_face = mix(0.56f, 0.8f, clamp((_e4993 * _e4994), 0f, 1f));
                                let _e5001 = sun_face;
                                let _e5002 = lower_ao;
                                paint_drive_atten = (_e5001 * _e5002);
                            }
                        }
                        let _e5004 = base;
                        let _e5005 = paint_scale;
                        let _e5007 = paint_drive_atten;
                        let _e5009 = diffuse_light;
                        let _e5011 = base_atten_ibl;
                        basecoat = ((((_e5004 * _e5005) * _e5007) * _e5009) * _e5011);
                        let _e5014 = paint_metallic;
                        if (_e5014 > 0.01f) {
                            {
                                let _e5017 = coat_uses_smooth_normal;
                                if (kMobileFast && !(_e5017)) {
                                    let _e5020 = coat_refl;
                                    let _e5021 = p_cube;
                                    let _e5022 = coat_env_scale;
                                    local_141 = (_e5020 * (_e5021 / max(_e5022, 0.05f)));
                                } else {
                                    let _e5027 = r;
                                    let _e5029 = env(_e5027, 3.4f);
                                    let _e5030 = frame;
                                    let _e5034 = occ_refl;
                                    let _e5036 = p_cube;
                                    local_141 = (((_e5029 * _e5030.reflect_tint.xyz) * _e5034) * _e5036);
                                }
                                let _e5039 = local_141;
                                met_cube = _e5039;
                                let _e5041 = is_inst;
                                if _e5041 {
                                    local_142 = vec4<f32>(3f, 12f, 2f, 4f);
                                } else {
                                    let _e5047 = frame;
                                    local_142 = _e5047.paint_shader_b;
                                }
                                let _e5050 = local_142;
                                ps_b = _e5050;
                                let _e5052 = ps_b;
                                s2_gain = clamp((_e5052.x / 7f), 0.25f, 2.2f);
                                let _e5061 = ps_b;
                                s2_alpha = clamp((sqrt((2f / max((_e5061.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                let _e5075 = nh_3;
                                let _e5076 = s2_alpha;
                                let _e5077 = ggx_d(_e5075, _e5076);
                                let _e5081 = s2_gain;
                                lobe_mid = ((f32(_e5077) * 0.15f) * _e5081);
                                let _e5086 = is_inst;
                                if !((kMobileFast && _e5086)) {
                                    {
                                        let _e5089 = ps_b;
                                        s3_gain = clamp((_e5089.z / 6f), 0.25f, 2.2f);
                                        let _e5098 = ps_b;
                                        s3_alpha = clamp((sqrt((2f / max((_e5098.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                        let _e5112 = nh_3;
                                        let _e5113 = s3_alpha;
                                        let _e5114 = ggx_d(_e5112, _e5113);
                                        let _e5118 = s3_gain;
                                        lobe_broad = ((f32(_e5114) * 0.24f) * _e5118);
                                    }
                                }
                                let _e5120 = base;
                                flake_tint = mix(_e5120, vec3(0.95f), vec3(0.35f));
                                let _e5127 = basecoat;
                                let _e5128 = base;
                                let _e5129 = met_cube;
                                let _e5132 = paint_drive_atten;
                                let _e5135 = paint_metallic;
                                let _e5137 = base_atten_ibl;
                                basecoat = (_e5127 + ((((_e5128 * _e5129) * (0.36f * _e5132)) * _e5135) * _e5137));
                                let _e5140 = basecoat;
                                let _e5141 = base;
                                let _e5142 = direct_col;
                                let _e5144 = lobe_mid;
                                let _e5145 = lobe_broad;
                                let _e5148 = ndl;
                                let _e5150 = lit_2;
                                let _e5152 = paint_metallic;
                                let _e5154 = base_atten_direct;
                                basecoat = (_e5140 + ((((((_e5141 * _e5142) * (_e5144 + _e5145)) * _e5148) * _e5150) * _e5152) * _e5154));
                                let _e5161 = is_inst;
                                let _e5164 = flake_boost;
                                if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5161)) && (_e5164 > 0.01f)) {
                                    {
                                        let _e5168 = v_local_pos_1;
                                        let _e5169 = n_6;
                                        let _e5170 = h_6;
                                        let _e5171 = T_frame;
                                        let _e5172 = B_frame;
                                        let _e5174 = frame;
                                        let _e5177 = eval_multiscale_flake(_e5168, _e5169, _e5170, _e5171, _e5172, 220f, _e5174.phase_b_params.x);
                                        glint = _e5177;
                                        let _e5179 = basecoat;
                                        let _e5180 = flake_tint;
                                        let _e5181 = direct_col;
                                        let _e5183 = glint;
                                        let _e5185 = flake_boost;
                                        let _e5187 = ndl;
                                        let _e5189 = lit_2;
                                        let _e5191 = paint_metallic;
                                        let _e5193 = base_atten_direct;
                                        basecoat = (_e5179 + (((((((_e5180 * _e5181) * _e5183) * _e5185) * _e5187) * _e5189) * _e5191) * _e5193));
                                    }
                                }
                            }
                        }
                        let _e5196 = basecoat;
                        let _e5197 = F_coat_v;
                        let _e5198 = coat_refl;
                        let _e5201 = coat_spec;
                        let _e5203 = emissive;
                        colour_2 = (((_e5196 + (_e5197 * _e5198)) + _e5201) + _e5203);
                    }
                } else {
                    let _e5205 = kAllowOpaqueMats;
                    let _e5206 = kIsInstPass;
                    let _e5210 = klass;
                    let _e5213 = submat;
                    let _e5216 = submat;
                    if (((_e5205 && !((kMobileFast && _e5206))) && (_e5210 == kRim)) && ((_e5213 == 3u) || (_e5216 == 13u))) {
                        {
                            let _e5221 = v_hub_radial_1;
                            let _e5222 = n_6;
                            let _e5223 = v_hub_radial_1;
                            let _e5224 = n_6;
                            rad_v = (_e5221 - (_e5222 * dot(_e5223, _e5224)));
                            let _e5229 = rad_v;
                            rlen = length(_e5229);
                            let _e5232 = rlen;
                            if (_e5232 > 0.0001f) {
                                let _e5235 = rad_v;
                                let _e5236 = rlen;
                                local_143 = (_e5235 / vec3(_e5236));
                            } else {
                                let _e5239 = T_frame;
                                local_143 = _e5239;
                            }
                            let _e5241 = local_143;
                            R_axis = _e5241;
                            let _e5243 = n_6;
                            let _e5244 = R_axis;
                            T_axis = normalize(cross(_e5243, _e5244));
                            let _e5248 = n_6;
                            let _e5249 = h_6;
                            let _e5250 = T_axis;
                            let _e5251 = R_axis;
                            let _e5254 = aniso_ggx_d(_e5248, _e5249, _e5250, _e5251, 0.09f, 0.45f);
                            d_aniso = _e5254;
                            let _e5258 = base;
                            let _e5261 = metal;
                            rotor_f0_ = mix(vec3(0.04f), (_e5258 * 1.15f), vec3(_e5261));
                            let _e5266 = nv;
                            omv_rot = (1f - _e5266);
                            let _e5269 = omv_rot;
                            let _e5270 = omv_rot;
                            omv_rot2_ = (_e5269 * _e5270);
                            let _e5273 = rotor_f0_;
                            let _e5276 = rotor_f0_;
                            let _e5278 = omv_rot2_;
                            let _e5279 = omv_rot2_;
                            let _e5281 = omv_rot;
                            rotor_f = (_e5273 + ((vec3(1f) - _e5276) * ((_e5278 * _e5279) * _e5281)));
                            let _e5286 = direct_col;
                            let _e5287 = rotor_f;
                            let _e5289 = d_aniso;
                            let _e5293 = ndl;
                            let _e5295 = lit_2;
                            let _e5297 = dyn_spec_std;
                            aniso_spec = (((((_e5286 * _e5287) * (_e5289 * 0.18f)) * _e5293) * _e5295) + (_e5297 * 0.45f));
                            let _e5305 = kIsInstPass;
                            if !(_e5305) {
                                {
                                    let _e5309 = flags;
                                    if ((_e5309 & kFlagInstanced) == 0u) {
                                        {
                                            let _e5313 = v_local_pos_1;
                                            disc_r = length(_e5313.yz);
                                            let _e5317 = draw;
                                            let _e5322 = draw;
                                            if ((_e5317.params.w >= 0.08f) && (_e5322.params.w <= 0.3f)) {
                                                let _e5328 = draw;
                                                local_144 = _e5328.params.w;
                                            } else {
                                                local_144 = 0.175f;
                                            }
                                            let _e5333 = local_144;
                                            rotor_r = _e5333;
                                            let _e5335 = rotor_r;
                                            let _e5338 = rotor_r;
                                            let _e5341 = disc_r;
                                            let _e5344 = rotor_r;
                                            let _e5347 = rotor_r;
                                            let _e5350 = disc_r;
                                            pad_ring = (smoothstep((_e5335 * 0.42f), (_e5338 * 0.64f), _e5341) * (1f - smoothstep((_e5344 * 0.94f), (_e5347 * 1.18f), _e5350)));
                                            let _e5355 = submat;
                                            let _e5358 = v_position_1;
                                            is_rear_rotor = ((_e5355 == 13u) || (_e5358.z > 0.15f));
                                            let _e5364 = frame;
                                            let _e5367 = frame;
                                            front_h = max(_e5364.dyn_light_meta.y, _e5367.phase_b_params.y);
                                            let _e5372 = frame;
                                            let _e5377 = frame;
                                            if ((_e5372.dyn_light_meta.y > 0.0001f) || (_e5377.dyn_light_meta.z > 0.0001f)) {
                                                let _e5383 = frame;
                                                local_145 = _e5383.dyn_light_meta.z;
                                            } else {
                                                let _e5386 = frame;
                                                local_145 = (_e5386.phase_b_params.y * 0.4286f);
                                            }
                                            let _e5392 = local_145;
                                            rear_h = _e5392;
                                            let _e5394 = is_rear_rotor;
                                            if _e5394 {
                                                let _e5395 = rear_h;
                                                local_146 = _e5395;
                                            } else {
                                                let _e5396 = front_h;
                                                local_146 = _e5396;
                                            }
                                            let _e5398 = local_146;
                                            rotor_heat = _e5398;
                                            let _e5399 = rotor_heat;
                                            let _e5400 = blackbody_rotor_rgb(_e5399);
                                            let _e5401 = pad_ring;
                                            thermal_glow = (_e5400 * _e5401);
                                        }
                                    }
                                }
                            }
                            let _e5403 = r;
                            let _e5405 = gloss;
                            let _e5409 = env(_e5403, ((1f - _e5405) * 6f));
                            let _e5410 = frame;
                            let _e5414 = occ_refl;
                            reflection = ((_e5409 * _e5410.reflect_tint.xyz) * _e5414);
                            let _e5417 = base;
                            let _e5419 = metal;
                            let _e5422 = diffuse_light;
                            let _e5424 = rotor_f;
                            let _e5425 = reflection;
                            let _e5430 = aniso_spec;
                            let _e5432 = thermal_glow;
                            let _e5434 = emissive;
                            colour_2 = ((((((_e5417 * (1f - _e5419)) * _e5422) + ((_e5424 * _e5425) * 0.85f)) + _e5430) + _e5432) + _e5434);
                        }
                    } else {
                        {
                            let _e5437 = nv;
                            omv_std = (1f - _e5437);
                            let _e5440 = omv_std;
                            let _e5441 = omv_std;
                            omv_std2_ = (_e5440 * _e5441);
                            let _e5444 = reflectivity;
                            let _e5445 = gloss;
                            let _e5446 = reflectivity;
                            let _e5448 = reflectivity;
                            let _e5450 = omv_std2_;
                            let _e5451 = omv_std2_;
                            let _e5453 = omv_std;
                            fresnel = (_e5444 + ((max(_e5445, _e5446) - _e5448) * ((_e5450 * _e5451) * _e5453)));
                            let _e5458 = fresnel;
                            let _e5460 = base;
                            let _e5463 = fresnel;
                            let _e5466 = metal;
                            specular_colour = mix(vec3(_e5458), (_e5460 * mix(0.5f, 1f, _e5463)), vec3(_e5466));
                            let _e5472 = gloss;
                            let _e5473 = gloss;
                            env_gain = mix(0.12f, 1f, (_e5472 * _e5473));
                            let _e5477 = klass;
                            if (_e5477 == kInterior) {
                                {
                                    let _e5479 = submat;
                                    if (_e5479 == 23u) {
                                        local_149 = 0f;
                                    } else {
                                        let _e5483 = submat;
                                        if (_e5483 == 19u) {
                                            local_148 = 0.18f;
                                        } else {
                                            let _e5487 = submat;
                                            if (_e5487 == 5u) {
                                                local_147 = 0.1f;
                                            } else {
                                                local_147 = 0.02f;
                                            }
                                            let _e5493 = local_147;
                                            local_148 = _e5493;
                                        }
                                        let _e5495 = local_148;
                                        local_149 = _e5495;
                                    }
                                    let _e5497 = local_149;
                                    env_gain = _e5497;
                                }
                            } else {
                                let _e5498 = klass;
                                let _e5500 = submat;
                                if ((_e5498 == kChrome) && (_e5500 == 24u)) {
                                    {
                                        env_gain = 0.3f;
                                    }
                                } else {
                                    let _e5505 = is_matte_paint;
                                    let _e5506 = kIsInstPass;
                                    let _e5509 = flags;
                                    if ((_e5505 && !(_e5506)) && ((_e5509 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e5514 = frame;
                                            env_gain = clamp((_e5514.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                        }
                                    }
                                }
                            }
                            let _e5522 = env_gain;
                            if (_e5522 > 0.01f) {
                                let _e5525 = r;
                                let _e5527 = gloss;
                                let _e5531 = env(_e5525, ((1f - _e5527) * 6f));
                                let _e5532 = frame;
                                let _e5536 = occ_refl;
                                let _e5538 = env_gain;
                                local_150 = (((_e5531 * _e5532.reflect_tint.xyz) * _e5536) * _e5538);
                            } else {
                                local_150 = vec3(0f);
                            }
                            let _e5543 = local_150;
                            reflection_1 = _e5543;
                            let _e5547 = gloss;
                            spec_exp = mix(8f, 400f, _e5547);
                            let _e5550 = gloss;
                            spec_gain = _e5550;
                            let _e5552 = klass;
                            if (_e5552 == kInterior) {
                                {
                                    let _e5554 = submat;
                                    if (_e5554 == 23u) {
                                        {
                                            spec_gain = 0f;
                                        }
                                    } else {
                                        let _e5558 = submat;
                                        let _e5561 = submat;
                                        if ((_e5558 == 5u) || (_e5561 == 19u)) {
                                            {
                                                let _e5567 = gloss;
                                                spec_exp = mix(16f, 120f, _e5567);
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
                                let _e5571 = is_matte_paint;
                                let _e5572 = kIsInstPass;
                                let _e5575 = flags;
                                if ((_e5571 && !(_e5572)) && ((_e5575 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e5580 = frame;
                                        spec_exp = clamp(_e5580.paint_shader_b.y, 4f, 64f);
                                        let _e5586 = frame;
                                        spec_gain = clamp((_e5586.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                    }
                                }
                            }
                            let _e5594 = nh_3;
                            let _e5595 = spec_exp;
                            let _e5596 = safe_spec_pow(_e5594, _e5595);
                            spec_pow_v = f32(_e5596);
                            let _e5599 = frame;
                            if (kDriveMode || (_e5599.drive.w > 0.5f)) {
                                let _e5605 = direct_col;
                                let _e5606 = spec_pow_v;
                                let _e5608 = spec_exp;
                                let _e5616 = ndl;
                                let _e5618 = lit_2;
                                let _e5620 = spec_gain;
                                let _e5622 = dyn_spec_std;
                                let _e5623 = klass;
                                if (_e5623 == kInterior) {
                                    let _e5625 = spec_gain;
                                    local_151 = _e5625;
                                } else {
                                    local_151 = 1f;
                                }
                                let _e5628 = local_151;
                                local_152 = ((((((_e5605 * _e5606) * min(((_e5608 + 8f) * 0.04f), 12f)) * _e5616) * _e5618) * _e5620) + (_e5622 * _e5628));
                            } else {
                                let _e5631 = spec_pow_v;
                                let _e5632 = direct_col;
                                let _e5634 = spec_gain;
                                local_152 = ((_e5631 * _e5632) * _e5634);
                            }
                            let _e5637 = local_152;
                            highlight = _e5637;
                            let _e5639 = base;
                            let _e5641 = metal;
                            let _e5644 = diffuse_scale;
                            let _e5646 = diffuse_light;
                            let _e5648 = specular_colour;
                            let _e5649 = reflection_1;
                            let _e5650 = highlight;
                            let _e5654 = emissive;
                            colour_2 = (((((_e5639 * (1f - _e5641)) * _e5644) * _e5646) + (_e5648 * (_e5649 + _e5650))) + _e5654);
                            let _e5656 = kAllowOpaqueMats;
                            let _e5657 = kIsInstPass;
                            let _e5661 = klass;
                            if ((_e5656 && !((kMobileFast && _e5657))) && (_e5661 == kTyre)) {
                                {
                                    let _e5664 = nh_3;
                                    let _e5665 = nh_3;
                                    nh2_ = (_e5664 * _e5665);
                                    let _e5668 = nh2_;
                                    let _e5669 = nh2_;
                                    let _e5671 = nh_3;
                                    let _e5675 = ndl;
                                    let _e5677 = lit_2;
                                    rubber_spec = (((((_e5668 * _e5669) * _e5671) * 0.16f) * _e5675) * _e5677);
                                    let _e5680 = omv_std2_;
                                    let _e5681 = omv_std;
                                    rubber_rim = ((_e5680 * _e5681) * 0.06f);
                                    if kMobileFast {
                                        let _e5686 = diffuse_light;
                                        local_153 = _e5686;
                                    } else {
                                        let _e5687 = n_6;
                                        let _e5689 = env(_e5687, 5f);
                                        local_153 = _e5689;
                                    }
                                    let _e5691 = local_153;
                                    tyre_env = _e5691;
                                    let _e5693 = colour_2;
                                    let _e5694 = direct_col;
                                    let _e5695 = rubber_spec;
                                    let _e5697 = tyre_env;
                                    let _e5698 = rubber_rim;
                                    let _e5700 = occlusion;
                                    colour_2 = (_e5693 + ((_e5694 * _e5695) + ((_e5697 * _e5698) * _e5700)));
                                }
                            }
                        }
                    }
                }
            }
            let _e5704 = frame;
            let _e5712 = flags;
            if ((kDriveMode || (_e5704.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e5712 & kFlagMirror) == 0u))) {
                {
                    let _e5718 = colour_2;
                    let _e5719 = eye_dist;
                    let _e5720 = view;
                    let _e5722 = up_3;
                    let _e5723 = key;
                    let _e5726 = apply_car_haze_dir(_e5718, _e5719, -(_e5720), _e5722, _e5723, 1f, false);
                    colour_2 = _e5726;
                }
            }
            let _e5727 = colour_2;
            let _e5728 = frame;
            colour_2 = (_e5727 * _e5728.options.x);
            let _e5732 = alpha_2;
            out_a = _e5732;
            let _e5737 = kAllowOpaqueMats;
            let _e5739 = klass;
            let _e5742 = flags;
            let _e5749 = flags;
            if (((((kLinearOut && kEnableSsr) && _e5737) && (_e5739 != kGlass)) && ((_e5742 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e5749 & kFlagMirror) == 0u))) {
                {
                    let _e5755 = is_clearcoat;
                    if _e5755 {
                        {
                            let _e5756 = is_factory_matte;
                            if _e5756 {
                                local_154 = 0f;
                            } else {
                                let _e5759 = coat_mask;
                                local_154 = clamp((0.52f * _e5759), 0f, 0.58f);
                            }
                            let _e5765 = local_154;
                            out_a = _e5765;
                        }
                    } else {
                        let _e5766 = klass;
                        let _e5768 = submat;
                        if ((_e5766 == kChrome) && (_e5768 != 24u)) {
                            {
                                out_a = 0.95f;
                            }
                        } else {
                            let _e5773 = klass;
                            let _e5775 = submat;
                            if ((_e5773 == kOpaque) && (_e5775 == 26u)) {
                                {
                                    out_a = 0.7f;
                                }
                            } else {
                                let _e5780 = klass;
                                if (_e5780 == kRim) {
                                    {
                                        let _e5782 = submat;
                                        if (_e5782 == 1u) {
                                            local_156 = 0.85f;
                                        } else {
                                            let _e5786 = submat;
                                            let _e5789 = submat;
                                            if ((_e5786 == 2u) || (_e5789 == 14u)) {
                                                local_155 = 0f;
                                            } else {
                                                local_155 = 0.45f;
                                            }
                                            let _e5796 = local_155;
                                            local_156 = _e5796;
                                        }
                                        let _e5798 = local_156;
                                        out_a = _e5798;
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
            let _e5800 = colour_2;
            let _e5801 = out_rgb(_e5800);
            encoded_rgb = _e5801;
            let _e5803 = post_premul;
            if _e5803 {
                let _e5804 = encoded_rgb;
                let _e5805 = out_a;
                encoded_rgb = (_e5804 * _e5805);
            }
            let _e5807 = encoded_rgb;
            let _e5808 = out_a;
            out_color = vec4<f32>(_e5807.x, _e5807.y, _e5807.z, _e5808);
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
