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
    var local_116: vec3<f32>;
    var local_117: vec3<f32>;
    var local_118: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_119: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_120: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_121: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_122: f32;
    var shadow_scale: f32;
    var fast_car_sh: bool;
    var local_123: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_124: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var skip_inst_glass_lights: bool;
    var local_125: i32;
    var local_126: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_127: f32;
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
    var local_128: i32;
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
    var local_129: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo: f32 = 0.338f;
    var u_hi: f32 = 0.662f;
    var mir_mode: u32;
    var u_loc: f32 = 0.5f;
    var v_loc: f32 = 0.5f;
    var muv_3: vec2<f32>;
    var local_130: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_131: vec2<f32>;
    var local_132: vec2<f32>;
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
    var local_133: f32;
    var f0_ratio: f32;
    var local_134: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_135: f32;
    var local_136: f32;
    var coat_env_scale: f32;
    var local_137: f32;
    var local_138: f32;
    var coat_env_lod: f32;
    var coat_refl: vec3<f32>;
    var local_139: f32;
    var local_140: f32;
    var coat_rough: f32;
    var coat_spec_scale: f32;
    var coat_ggx: f32;
    var local_141: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var local_142: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_143: vec4<f32>;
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
    var local_144: vec3<f32>;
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
    var local_145: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_146: f32;
    var rear_h: f32;
    var local_147: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_148: f32;
    var local_149: f32;
    var local_150: f32;
    var local_151: vec3<f32>;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_152: f32;
    var local_153: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var local_154: vec3<f32>;
    var tyre_env: vec3<f32>;
    var out_a: f32;
    var post_premul: bool = false;
    var local_155: f32;
    var local_156: f32;
    var local_157: f32;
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
            if ((_e225 & kFlagSlot1_) != 0u) {
                let _e231 = v_uv0_1;
                let _e232 = textureSample(slot1_tex, slot1_smp, _e231);
                local_45 = mix(vec3(1f), _e232.xyz, vec3(0.25f));
            } else {
                local_45 = vec3(1f);
            }
            let _e240 = local_45;
            lens_tex = _e240;
            let _e242 = draw_tint;
            let _e246 = draw_tint;
            is_red = ((_e242.x > 0.15f) && (_e246.y < 0.05f));
            let _e252 = draw_tint;
            let _e256 = draw_tint;
            let _e261 = draw_tint;
            is_amber = (((_e252.x > 0.35f) && (_e256.y > 0.1f)) && (_e261.z < 0.05f));
            let _e267 = is_red;
            if _e267 {
                local_47 = vec3<f32>(0.92f, 0.1f, 0.07f);
            } else {
                let _e272 = is_amber;
                if _e272 {
                    local_46 = vec3<f32>(0.95f, 0.54f, 0.09f);
                } else {
                    local_46 = vec3<f32>(0.88f, 0.9f, 0.93f);
                }
                let _e282 = local_46;
                local_47 = _e282;
            }
            let _e284 = local_47;
            trans = _e284;
            let _e286 = trans;
            let _e287 = lens_tex;
            let _e293 = clamp((_e286 * _e287), vec3(0.03f), vec3(1f));
            out_color = vec4<f32>(_e293.x, _e293.y, _e293.z, 1f);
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
            let _e332 = frame;
            stripe_rgb = _e332.stripe.xyz;
            let _e336 = draw;
            submat = u32((max(_e336.params.z, 0f) + 0.5f));
            let _e345 = kIsInstPass;
            let _e346 = kIsPlayerDrive;
            let _e348 = flags;
            if (_e345 || (!(_e346) && ((_e348 & kFlagInstanced) != 0u))) {
                {
                    let _e354 = v_instance_1;
                    let _e356 = global.car_instances[_e354];
                    stripe_rgb = _e356.stripe.xyz;
                    let _e359 = kIsGlassAdd;
                    if !(_e359) {
                        {
                            let _e361 = flags;
                            ch = ((_e361 >> 14u) & 31u);
                            let _e367 = ch;
                            let _e370 = ch;
                            if ((_e367 > 0u) && (_e370 < 30u)) {
                                {
                                    let _e374 = ch;
                                    let _e375 = v_instance_1;
                                    let _e379 = global.car_instances[_e375].lamp_rgb[_e374];
                                    lrgb = _e379.xyz;
                                    let _e382 = lrgb;
                                    let _e384 = lrgb;
                                    let _e386 = lrgb;
                                    if (max(_e382.x, max(_e384.y, _e386.z)) > 0.0001f) {
                                        {
                                            let _e392 = draw_tint;
                                            let _e394 = lrgb;
                                            draw_tint.x = _e394.x;
                                            draw_tint.y = _e394.y;
                                            draw_tint.z = _e394.z;
                                            let _e401 = flags;
                                            flags = (_e401 | kFlagLampEmissive);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e403 = kIsGlassAdd;
            let _e404 = flags;
            if (_e403 || ((_e404 & kFlagNoSlot0_) != 0u)) {
                local_48 = vec4<f32>(1f, 1f, 1f, 0f);
            } else {
                let _e414 = v_uv0_1;
                let _e415 = textureSample(slot0_tex, slot0_smp, _e414);
                local_48 = _e415;
            }
            let _e417 = local_48;
            t0_ = _e417;
            let _e422 = submat;
            if (_e422 == 25u) {
                local_49 = 1f;
            } else {
                local_49 = 1.5f;
            }
            let _e428 = local_49;
            cf_scale = _e428;
            let _e430 = flags;
            if ((_e430 & kFlagNormalUv1_) != 0u) {
                let _e434 = v_uv1_1;
                local_50 = _e434;
            } else {
                let _e435 = v_uv0_1;
                local_50 = _e435;
            }
            let _e437 = local_50;
            let _e438 = cf_scale;
            cf_uv_tex = (_e437 * _e438);
            let _e441 = kIsGlassAdd;
            let _e443 = flags;
            if (!(_e441) && ((_e443 & kFlagSlot1_) != 0u)) {
                {
                    let _e448 = kAllowOpaqueMats;
                    let _e449 = klass;
                    if (_e448 && (_e449 == kCarbon)) {
                        let _e452 = cf_uv_tex;
                        local_51 = _e452;
                    } else {
                        let _e453 = v_uv0_1;
                        local_51 = _e453;
                    }
                    let _e455 = local_51;
                    uv1_s = _e455;
                    let _e457 = uv1_s;
                    let _e458 = textureSample(slot1_tex, slot1_smp, _e457);
                    t1_ = _e458;
                }
            }
            let _e459 = frame;
            let _e462 = v_position_1;
            to_eye_car = (_e459.eye.xyz - _e462);
            let _e465 = to_eye_car;
            eye_dist = length(_e465);
            let _e468 = to_eye_car;
            let _e469 = eye_dist;
            view = vec3<f32>((_e468 / vec3(max(_e469, 0.0001f))));
            let _e476 = v_normal_1;
            let _e481 = safe_unit(_e476, vec3<f32>(0f, 1f, 0f));
            n_geom = _e481;
            let _e483 = n_geom;
            let _e484 = view;
            if (dot(_e483, _e484) < 0f) {
                local_52 = -1f;
            } else {
                local_52 = 1f;
            }
            let _e492 = local_52;
            flip_n = _e492;
            let _e494 = n_geom;
            let _e495 = flip_n;
            n_smooth = (_e494 * _e495);
            let _e498 = n_smooth;
            n_6 = _e498;
            let _e510 = flags;
            let _e514 = kIsInstPass;
            need_tb_nm = (((_e510 & kFlagNormalMap) != 0u) && !((kMobileFast && _e514)));
            let _e519 = kAllowOpaqueMats;
            let _e520 = kIsInstPass;
            let _e524 = need_tb_nm;
            let _e525 = klass;
            let _e529 = kIsInstPass;
            let _e531 = flags;
            let _e539 = klass;
            let _e542 = klass;
            let _e544 = submat;
            let _e547 = submat;
            if ((_e519 && !((kMobileFast && _e520))) && (((_e524 || ((_e525 == kPaint) && ((!(kMobileFast) && kEnableCarDetail) || (!(_e529) && ((_e531 & kFlagCarbonTex) != 0u))))) || (_e539 == kCarbon)) || ((_e542 == kRim) && ((_e544 == 3u) || (_e547 == 13u))))) {
                {
                    let _e554 = n_6;
                    if (abs(_e554.y) < 0.95f) {
                        local_53 = vec3<f32>(0f, 1f, 0f);
                    } else {
                        local_53 = vec3<f32>(1f, 0f, 0f);
                    }
                    let _e568 = local_53;
                    up_ref = _e568;
                    let _e570 = up_ref;
                    let _e571 = n_6;
                    let _e577 = safe_unit(cross(_e570, _e571), vec3<f32>(1f, 0f, 0f));
                    T_fb = _e577;
                    let _e579 = n_6;
                    let _e580 = T_fb;
                    B_fb = cross(_e579, _e580);
                    let _e583 = v_tangent_1;
                    let _e584 = v_tangent_1;
                    let _e588 = v_bitangent_1;
                    let _e589 = v_bitangent_1;
                    if ((dot(_e583, _e584) > 0.0001f) && (dot(_e588, _e589) > 0.0001f)) {
                        {
                            let _e594 = v_tangent_1;
                            let _e595 = n_6;
                            let _e596 = v_tangent_1;
                            let _e597 = n_6;
                            let _e601 = T_fb;
                            let _e602 = safe_unit((_e594 - (_e595 * dot(_e596, _e597))), _e601);
                            T_frame = _e602;
                            let _e603 = v_bitangent_1;
                            let _e604 = n_6;
                            let _e605 = v_bitangent_1;
                            let _e606 = n_6;
                            let _e610 = B_fb;
                            let _e611 = safe_unit((_e603 - (_e604 * dot(_e605, _e606))), _e610);
                            B_frame = _e611;
                        }
                    } else {
                        {
                            let _e612 = T_fb;
                            T_frame = _e612;
                            let _e613 = B_fb;
                            B_frame = _e613;
                        }
                    }
                }
            }
            let _e614 = kAllowOpaqueMats;
            let _e617 = need_tb_nm;
            if ((_e614 && !(kEnvProbe)) && _e617) {
                {
                    let _e619 = klass;
                    if (_e619 == kCarbon) {
                        let _e621 = cf_uv_tex;
                        local_55 = _e621;
                    } else {
                        let _e622 = flags;
                        if ((_e622 & kFlagNormalUv1_) != 0u) {
                            let _e626 = v_uv1_1;
                            local_54 = _e626;
                        } else {
                            let _e627 = v_uv0_1;
                            local_54 = _e627;
                        }
                        let _e629 = local_54;
                        local_55 = _e629;
                    }
                    let _e631 = local_55;
                    nm_uv = _e631;
                    let _e633 = nm_uv;
                    let _e634 = textureSample(normal_map_tex, normal_map_smp, _e633);
                    nm_xy = ((_e634.xy * 2f) - vec2(1f));
                    let _e642 = klass;
                    if (_e642 == kInterior) {
                        local_57 = 0.5f;
                    } else {
                        let _e645 = klass;
                        if (_e645 == kTyre) {
                            local_56 = 1.15f;
                        } else {
                            local_56 = 1f;
                        }
                        let _e650 = local_56;
                        local_57 = _e650;
                    }
                    let _e652 = local_57;
                    nm_strength = _e652;
                    let _e654 = nm_xy;
                    let _e655 = nm_strength;
                    nm_xy = (_e654 * _e655);
                    let _e658 = nm_xy;
                    let _e659 = nm_xy;
                    nz = sqrt(max((1f - dot(_e658, _e659)), 0.04f));
                    let _e666 = T_frame;
                    let _e667 = nm_xy;
                    let _e670 = B_frame;
                    let _e671 = nm_xy;
                    let _e675 = n_6;
                    let _e676 = nz;
                    n_6 = normalize((((_e666 * _e667.x) + (_e670 * _e671.y)) + (_e675 * _e676)));
                }
            }
            let _e680 = view;
            let _e682 = n_6;
            r = reflect(-(_e680), _e682);
            let _e685 = n_6;
            let _e686 = view;
            nv = clamp(dot(_e685, _e686), 0f, 1f);
            let _e692 = flags;
            if ((_e692 & kFlagFlat) != 0u) {
                let _e696 = draw_tint;
                local_58 = _e696.xyz;
            } else {
                let _e698 = t0_;
                local_58 = _e698.xyz;
            }
            let _e701 = local_58;
            base = _e701;
            let _e736 = kAllowOpaqueMats;
            let _e737 = flags;
            if (_e736 && ((_e737 & kFlagGrille) != 0u)) {
                {
                    let _e742 = t1_;
                    base = _e742.xyz;
                }
            }
            let _e744 = kAllowOpaqueMats;
            let _e745 = klass;
            if (_e744 && (_e745 == kPaint)) {
                {
                    let _e748 = draw_tint;
                    paint_col = _e748.xyz;
                    let _e751 = kIsInstPass;
                    let _e752 = flags;
                    is_inst_paint = (_e751 || ((_e752 & kFlagInstanced) != 0u));
                    let _e758 = is_inst_paint;
                    let _e760 = v_instance_1;
                    let _e764 = global.car_instances[_e760].lamp_rgb[0];
                    if (_e758 && (_e764.w > 0.5f)) {
                        {
                            let _e770 = v_instance_1;
                            let _e774 = global.car_instances[_e770].lamp_rgb[0];
                            paint_col = _e774.xyz;
                        }
                    }
                    let _e776 = is_inst_paint;
                    if _e776 {
                        let _e777 = v_instance_1;
                        let _e779 = global.car_instances[_e777];
                        local_59 = _e779.stripe.w;
                    } else {
                        local_59 = 0f;
                    }
                    let _e784 = local_59;
                    inst_fin_enc = _e784;
                    let _e786 = kIsInstPass;
                    let _e788 = flags;
                    let _e793 = frame;
                    let _e801 = submat;
                    let _e805 = submat;
                    let _e809 = submat;
                    let _e814 = frame.region_finish[(_e809 - 1u)];
                    use_reg = ((((!(_e786) && (((_e788 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e793.drive.w < 0.5f)))) && (_e801 >= 1u)) && (_e805 <= 3u)) && (_e814.w > 0.5f));
                    let _e820 = use_reg;
                    if _e820 {
                        let _e821 = submat;
                        let _e826 = frame.region_finish[(_e821 - 1u)];
                        local_60 = _e826;
                    } else {
                        let _e827 = frame;
                        local_60 = _e827.paint_finish;
                    }
                    let _e830 = local_60;
                    reg_fin = _e830;
                    let _e832 = use_reg;
                    if _e832 {
                        let _e833 = submat;
                        let _e838 = frame.region_two_tone[(_e833 - 1u)];
                        local_61 = _e838;
                    } else {
                        let _e839 = frame;
                        local_61 = _e839.paint_two_tone;
                    }
                    let _e842 = local_61;
                    reg_tt = _e842;
                    let _e844 = kIsInstPass;
                    if _e844 {
                        let _e845 = inst_fin_enc;
                        if (_e845 > 0.5f) {
                            let _e848 = inst_fin_enc;
                            local_64 = (i32((_e848 + 0.5f)) - 1i);
                        } else {
                            let _e854 = draw;
                            if (_e854.params.w > 0.5f) {
                                let _e859 = draw;
                                local_63 = (i32((_e859.params.w + 0.5f)) - 1i);
                            } else {
                                let _e867 = flags;
                                if ((_e867 & kFlagMetallic) != 0u) {
                                    local_62 = 1i;
                                } else {
                                    local_62 = 0i;
                                }
                                let _e874 = local_62;
                                local_63 = _e874;
                            }
                            let _e876 = local_63;
                            local_64 = _e876;
                        }
                        let _e878 = local_64;
                        local_70 = _e878;
                    } else {
                        let _e879 = use_reg;
                        if _e879 {
                            let _e880 = reg_fin;
                            local_69 = i32((_e880.x + 0.5f));
                        } else {
                            let _e885 = draw;
                            if (_e885.params.w > 0.5f) {
                                let _e890 = draw;
                                local_68 = (i32((_e890.params.w + 0.5f)) - 1i);
                            } else {
                                let _e898 = flags;
                                let _e903 = frame;
                                if (((_e898 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e903.drive.w < 0.5f))) {
                                    let _e910 = frame;
                                    local_67 = i32((_e910.paint_finish.x + 0.5f));
                                } else {
                                    let _e916 = inst_fin_enc;
                                    if (_e916 > 0.5f) {
                                        let _e919 = inst_fin_enc;
                                        local_66 = (i32((_e919 + 0.5f)) - 1i);
                                    } else {
                                        let _e925 = flags;
                                        if ((_e925 & kFlagMetallic) != 0u) {
                                            local_65 = 1i;
                                        } else {
                                            local_65 = 0i;
                                        }
                                        let _e932 = local_65;
                                        local_66 = _e932;
                                    }
                                    let _e934 = local_66;
                                    local_67 = _e934;
                                }
                                let _e936 = local_67;
                                local_68 = _e936;
                            }
                            let _e938 = local_68;
                            local_69 = _e938;
                        }
                        let _e940 = local_69;
                        local_70 = _e940;
                    }
                    let _e942 = local_70;
                    finish = _e942;
                    let _e944 = draw_tint;
                    xml_paint_scale = clamp(_e944.w, 0.15f, 1.85f);
                    let _e950 = finish;
                    if (_e950 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e959 = finish;
                        if (_e959 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e963 = is_inst_paint;
                                let _e965 = use_reg;
                                use_matte_ubo = (!(_e963) && !(_e965));
                                let _e969 = use_matte_ubo;
                                if _e969 {
                                    let _e970 = frame;
                                    local_71 = clamp(_e970.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_71 = 1.32f;
                                }
                                let _e978 = local_71;
                                m_fidx = _e978;
                                let _e980 = use_matte_ubo;
                                if _e980 {
                                    let _e981 = frame;
                                    local_72 = clamp(_e981.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_72 = 0.3f;
                                }
                                let _e989 = local_72;
                                m_fscl = _e989;
                                let _e991 = use_matte_ubo;
                                if _e991 {
                                    let _e992 = frame;
                                    local_73 = clamp(_e992.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_73 = 0.25f;
                                }
                                let _e1000 = local_73;
                                m_cube = _e1000;
                                let _e1002 = m_fidx;
                                let _e1005 = m_fidx;
                                m_f0_ = ((_e1002 - 1f) / (_e1005 + 1f));
                                let _e1010 = use_matte_ubo;
                                if _e1010 {
                                    let _e1011 = frame;
                                    local_74 = clamp(_e1011.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_74 = 12f;
                                }
                                let _e1019 = local_74;
                                m_p2_ = _e1019;
                                metal = 0.04f;
                                let _e1023 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e1023) * 0.032f)), 0.14f, 0.42f);
                                let _e1031 = m_f0_;
                                let _e1032 = m_f0_;
                                let _e1034 = m_fscl;
                                let _e1038 = m_cube;
                                reflectivity = clamp(((((_e1031 * _e1032) * max(_e1034, 0.18f)) * max(_e1038, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1047 = kIsInstPass;
                            let _e1049 = finish;
                            if (!(_e1047) && (_e1049 == 3i)) {
                                {
                                    let _e1054 = nv;
                                    let _e1055 = nv;
                                    sin2_t = (max((1f - (_e1054 * _e1055)), 0f) / 2.4025f);
                                    let _e1066 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1066), 0f));
                                    let _e1072 = reg_fin;
                                    tt_scale = max(_e1072.y, 0.15f);
                                    let _e1077 = reg_fin;
                                    tt_bias = _e1077.z;
                                    let _e1080 = reg_tt;
                                    tt_pow = max(_e1080.w, 1f);
                                    let _e1086 = cos_t;
                                    let _e1088 = tt_pow;
                                    let _e1096 = tt_scale;
                                    let _e1101 = tt_bias;
                                    fres = clamp(((pow((1f - _e1086), clamp((_e1088 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1096 * 2.2f))) + _e1101), 0f, 1f);
                                    let _e1107 = paint_col;
                                    let _e1108 = reg_tt;
                                    let _e1110 = fres;
                                    paint_col = mix(_e1107, _e1108.xyz, vec3(_e1110));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1119 = finish;
                                if (_e1119 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1125 = kIsInstPass;
                                    let _e1127 = finish;
                                    if (!(_e1125) && (_e1127 == 5i)) {
                                        {
                                            let _e1131 = n_6;
                                            an_c = abs(_e1131);
                                            let _e1134 = an_c;
                                            let _e1136 = an_c;
                                            let _e1139 = an_c;
                                            let _e1141 = an_c;
                                            if ((_e1134.y >= _e1136.x) && (_e1139.y >= _e1141.z)) {
                                                let _e1145 = v_local_pos_1;
                                                local_76 = _e1145.xz;
                                            } else {
                                                let _e1147 = an_c;
                                                let _e1149 = an_c;
                                                if (_e1147.x >= _e1149.z) {
                                                    let _e1152 = v_local_pos_1;
                                                    local_75 = _e1152.zy;
                                                } else {
                                                    let _e1154 = v_local_pos_1;
                                                    local_75 = _e1154.xy;
                                                }
                                                let _e1157 = local_75;
                                                local_76 = _e1157;
                                            }
                                            let _e1159 = local_76;
                                            cuv = _e1159;
                                            let _e1161 = flags;
                                            if ((_e1161 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1165 = cuv;
                                                    cf_uv = (_e1165 * 12f);
                                                    let _e1169 = cf_uv;
                                                    let _e1170 = textureSample(slot1_tex, slot1_smp, _e1169);
                                                    cf_tex = _e1170;
                                                    let _e1172 = cf_uv;
                                                    let _e1173 = textureSample(normal_map_tex, normal_map_smp, _e1172);
                                                    cf_nm = (((_e1173.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1184 = cf_nm;
                                                    let _e1185 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1184, _e1185)), 0.04f));
                                                    let _e1192 = T_frame;
                                                    let _e1193 = cf_nm;
                                                    let _e1196 = B_frame;
                                                    let _e1197 = cf_nm;
                                                    let _e1201 = n_6;
                                                    let _e1202 = cf_nz;
                                                    n_6 = normalize((((_e1192 * _e1193.x) + (_e1196 * _e1197.y)) + (_e1201 * _e1202)));
                                                    let _e1206 = view;
                                                    let _e1208 = n_6;
                                                    r = reflect(-(_e1206), _e1208);
                                                    let _e1210 = n_6;
                                                    let _e1211 = view;
                                                    nv = clamp(dot(_e1210, _e1211), 0f, 1f);
                                                    let _e1216 = paint_col;
                                                    let _e1219 = paint_col;
                                                    let _e1222 = cf_tex;
                                                    paint_col = mix((_e1216 * 0.22f), (_e1219 * 0.62f), vec3(_e1222.w));
                                                }
                                            } else {
                                                {
                                                    let _e1226 = v_local_pos_1;
                                                    let _e1230 = v_local_pos_1;
                                                    wuv = ((_e1226.xz * 55f) + (_e1230.yy * 55f));
                                                    let _e1236 = wuv;
                                                    let _e1239 = wuv;
                                                    weave = (sin(_e1236.x) * cos(_e1239.y));
                                                    let _e1244 = paint_col;
                                                    let _e1247 = paint_col;
                                                    let _e1252 = weave;
                                                    paint_col = mix((_e1244 * 0.22f), (_e1247 * 0.52f), vec3((0.5f + (0.5f * _e1252))));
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
                                        let _e1263 = kAllowFullSpecial;
                                        let _e1264 = finish;
                                        if (_e1263 && (_e1264 == 6i)) {
                                            {
                                                let _e1268 = v_local_pos_1;
                                                let _e1272 = v_local_pos_1;
                                                let _e1276 = fbm((_e1272.xz * 6f));
                                                ring = sin((((_e1268.z * 16f) + (_e1276 * 4f)) * 3.14159f));
                                                let _e1284 = paint_col;
                                                let _e1287 = paint_col;
                                                let _e1292 = ring;
                                                paint_col = mix((_e1284 * 0.45f), (_e1287 * 1.05f), vec3((0.5f + (0.5f * _e1292))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1302 = kAllowFullSpecial;
                                            let _e1303 = finish;
                                            if (_e1302 && (_e1303 == 7i)) {
                                                {
                                                    let _e1307 = v_local_pos_1;
                                                    let _e1311 = v_local_pos_1;
                                                    let _e1317 = fbm(((_e1307.xz * 3.2f) + vec2((_e1311.y * 2.4f))));
                                                    c1_ = _e1317;
                                                    let _e1319 = v_local_pos_1;
                                                    let _e1323 = v_local_pos_1;
                                                    let _e1332 = fbm((((_e1319.xz * 5.8f) - vec2((_e1323.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1332;
                                                    let _e1334 = paint_col;
                                                    dark_c = (_e1334 * 0.3f);
                                                    let _e1338 = paint_col;
                                                    let _e1339 = reg_tt;
                                                    mid_c = mix(_e1338, _e1339.xyz, vec3(0.6f));
                                                    let _e1345 = c1_;
                                                    if (_e1345 < 0.42f) {
                                                        let _e1348 = dark_c;
                                                        local_78 = _e1348;
                                                    } else {
                                                        let _e1349 = c2_;
                                                        if (_e1349 > 0.56f) {
                                                            let _e1352 = mid_c;
                                                            local_77 = _e1352;
                                                        } else {
                                                            let _e1353 = paint_col;
                                                            local_77 = _e1353;
                                                        }
                                                        let _e1355 = local_77;
                                                        local_78 = _e1355;
                                                    }
                                                    let _e1357 = local_78;
                                                    paint_col = _e1357;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1364 = flags;
                                                    if ((_e1364 & kFlagMetallic) != 0u) {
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
                    let _e1371 = use_reg;
                    let _e1373 = finish;
                    let _e1376 = finish;
                    let _e1380 = finish;
                    if (!(_e1371) && (((_e1373 == 0i) || (_e1376 == 1i)) || (_e1380 == 2i))) {
                        {
                            let _e1385 = kIsInstPass;
                            let _e1387 = flags;
                            if (!(_e1385) && ((_e1387 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1392 = frame;
                                    m_scale = _e1392.paint_shader_d.y;
                                    let _e1396 = m_scale;
                                    if (_e1396 > 0.001f) {
                                        {
                                            let _e1399 = frame;
                                            m_pow = clamp(_e1399.paint_shader_c.w, 0.25f, 16f);
                                            let _e1406 = frame;
                                            m_bias = _e1406.paint_shader_d.x;
                                            let _e1411 = nv;
                                            let _e1413 = m_pow;
                                            let _e1415 = m_scale;
                                            let _e1417 = m_bias;
                                            m_t = clamp(((pow((1f - _e1411), _e1413) * _e1415) + _e1417), 0f, 1f);
                                            let _e1423 = paint_col;
                                            let _e1424 = frame;
                                            let _e1427 = m_t;
                                            let _e1429 = t0_;
                                            paint_col = mix(_e1423, _e1424.paint_shader_c.xyz, vec3((_e1427 * (1f - _e1429.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1435 = finish;
                                if (_e1435 == 1i) {
                                    {
                                        let _e1438 = paint_col;
                                        inst_flop = (_e1438 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1446 = nv;
                                        m_t_1 = clamp((pow((1f - _e1446), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1456 = paint_col;
                                        let _e1457 = inst_flop;
                                        let _e1458 = m_t_1;
                                        let _e1460 = t0_;
                                        paint_col = mix(_e1456, _e1457, vec3((_e1458 * (1f - _e1460.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1466 = flags;
                    if ((_e1466 & kFlagStripe) != 0u) {
                        let _e1470 = t0_;
                        let _e1472 = stripe_rgb;
                        local_79 = (_e1470.xyz * _e1472);
                    } else {
                        let _e1474 = t0_;
                        local_79 = _e1474.xyz;
                    }
                    let _e1477 = local_79;
                    texel = _e1477;
                    let _e1479 = paint_col;
                    let _e1480 = texel;
                    let _e1481 = t0_;
                    base = mix(_e1479, _e1480, vec3(_e1481.w));
                    let _e1485 = use_reg;
                    let _e1487 = draw;
                    let _e1493 = finish;
                    let _e1496 = finish;
                    let _e1500 = finish;
                    let _e1505 = xml_paint_scale;
                    if (((!(_e1485) && (_e1487.params.w <= 0.5f)) && (((_e1493 == 0i) || (_e1496 == 1i)) || (_e1500 == 2i))) && (abs((_e1505 - 1f)) > 0.01f)) {
                        {
                            let _e1512 = xml_paint_scale;
                            paint_scale = _e1512;
                        }
                    }
                    let _e1513 = paint_metallic;
                    let _e1515 = t0_;
                    paint_metallic = (_e1513 * (1f - _e1515.w));
                    let _e1519 = paint_scale;
                    let _e1521 = t0_;
                    paint_scale = mix(_e1519, 1f, _e1521.w);
                    let _e1524 = flags;
                    if ((_e1524 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1528 = t0_;
                            base = _e1528.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1532 = kIsInstPass;
                    if !(_e1532) {
                        {
                            let _e1534 = flags;
                            let _e1538 = frame;
                            if (((_e1534 & kFlagLivery) != 0u) && (_e1538.options.z > 1.5f)) {
                                {
                                    let _e1544 = v_uv0_1;
                                    let _e1545 = textureSample(livery_tex, livery_smp, _e1544);
                                    liv = _e1545;
                                    let _e1547 = liv;
                                    let _e1550 = t0_;
                                    mask_a = (_e1547.w * (1f - _e1550.w));
                                    let _e1555 = base;
                                    let _e1556 = liv;
                                    let _e1558 = mask_a;
                                    base = mix(_e1555, _e1556.xyz, vec3(_e1558));
                                    let _e1561 = paint_metallic;
                                    let _e1563 = mask_a;
                                    paint_metallic = (_e1561 * (1f - (_e1563 * 0.85f)));
                                    let _e1568 = paint_scale;
                                    let _e1570 = mask_a;
                                    paint_scale = mix(_e1568, 1f, _e1570);
                                    let _e1572 = metal;
                                    let _e1574 = mask_a;
                                    metal = mix(_e1572, 0.04f, (_e1574 * 0.85f));
                                    let _e1578 = gloss;
                                    let _e1580 = mask_a;
                                    gloss = mix(_e1578, 0.9f, (_e1580 * 0.75f));
                                }
                            } else {
                                let _e1584 = flags;
                                let _e1588 = frame;
                                if (((_e1584 & kFlagLivery) != 0u) && (_e1588.options.z > 0.5f)) {
                                    {
                                        let _e1594 = base;
                                        let _e1600 = v_uv0_1;
                                        let _e1601 = textureSample(livery_tex, livery_smp, _e1600);
                                        let _e1605 = t0_;
                                        base = mix(_e1594, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1601.x) * (1f - _e1605.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1611 = kAllowOpaqueMats;
                let _e1612 = klass;
                if (_e1611 && (_e1612 == kCaliper)) {
                    {
                        let _e1615 = draw_tint;
                        let _e1617 = t0_;
                        let _e1619 = t0_;
                        base = mix(_e1615.xyz, _e1617.xyz, vec3(_e1619.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1624 = kAllowOpaqueMats;
                    let _e1625 = klass;
                    if (_e1624 && (_e1625 == kLamp)) {
                        {
                            let _e1628 = flags;
                            if ((_e1628 & kFlagSlot1_) != 0u) {
                                let _e1632 = t1_;
                                local_80 = _e1632.xyz;
                            } else {
                                let _e1634 = t0_;
                                local_80 = _e1634.xyz;
                            }
                            let _e1637 = local_80;
                            base = _e1637;
                            reflectivity = 0.3f;
                            gloss = 0.85f;
                            metal = 0.5f;
                            let _e1643 = kIsInstPass;
                            let _e1645 = flags;
                            if (!(_e1643) && ((_e1645 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1650 = v_local_pos_1;
                                    is_front = (_e1650.z < 0f);
                                    let _e1655 = v_local_pos_1;
                                    is_left = (_e1655.x < 0f);
                                    let _e1660 = is_front;
                                    if _e1660 {
                                        let _e1661 = is_left;
                                        if _e1661 {
                                            let _e1662 = frame;
                                            local_81 = _e1662.damage_corners.x;
                                        } else {
                                            let _e1665 = frame;
                                            local_81 = _e1665.damage_corners.y;
                                        }
                                        let _e1669 = local_81;
                                        local_83 = _e1669;
                                    } else {
                                        let _e1670 = is_left;
                                        if _e1670 {
                                            let _e1671 = frame;
                                            local_82 = _e1671.damage_corners.z;
                                        } else {
                                            let _e1674 = frame;
                                            local_82 = _e1674.damage_corners.w;
                                        }
                                        let _e1678 = local_82;
                                        local_83 = _e1678;
                                    }
                                    let _e1680 = local_83;
                                    corner_dmg = _e1680;
                                    let _e1682 = corner_dmg;
                                    let _e1685 = frame;
                                    if ((_e1682 <= 0.001f) && (_e1685.damage_dirt.w > 0.01f)) {
                                        {
                                            let _e1693 = v_local_pos_1;
                                            let _e1697 = frame;
                                            lf = (smoothstep(0.55f, 1.75f, -(_e1693.z)) * _e1697.damage_zones.x);
                                            let _e1704 = v_local_pos_1;
                                            let _e1707 = frame;
                                            lr = (smoothstep(0.55f, 1.75f, _e1704.z) * _e1707.damage_zones.y);
                                            let _e1714 = v_local_pos_1;
                                            let _e1718 = frame;
                                            ll = (smoothstep(0.35f, 0.88f, -(_e1714.x)) * _e1718.damage_zones.z);
                                            let _e1725 = v_local_pos_1;
                                            let _e1728 = frame;
                                            lri = (smoothstep(0.35f, 0.88f, _e1725.x) * _e1728.damage_zones.w);
                                            let _e1733 = lf;
                                            let _e1734 = lr;
                                            let _e1738 = ll;
                                            let _e1739 = lri;
                                            let _e1747 = frame;
                                            corner_dmg = (clamp(((max(_e1733, _e1734) * 0.72f) + (max(_e1738, _e1739) * 0.35f)), 0f, 1f) * _e1747.damage_dirt.w);
                                        }
                                    }
                                    let _e1751 = corner_dmg;
                                    if (_e1751 >= 0.45f) {
                                        {
                                            let _e1756 = corner_dmg;
                                            shatter = smoothstep(0.45f, 0.78f, _e1756);
                                            lamp_alive = 0f;
                                            let _e1760 = base;
                                            let _e1763 = shatter;
                                            base = (_e1760 * mix(0.55f, 0.25f, _e1763));
                                            let _e1766 = gloss;
                                            let _e1769 = shatter;
                                            gloss = (_e1766 * mix(0.45f, 0.18f, _e1769));
                                        }
                                    } else {
                                        let _e1772 = corner_dmg;
                                        if (_e1772 > 0.22f) {
                                            {
                                                let _e1779 = corner_dmg;
                                                lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e1779));
                                            }
                                        }
                                    }
                                }
                            }
                            let _e1782 = flags;
                            if ((_e1782 & kFlagLampEmissive) != 0u) {
                                {
                                    let _e1786 = base;
                                    let _e1788 = base;
                                    let _e1790 = base;
                                    peak = max(_e1786.x, max(_e1788.y, _e1790.z));
                                    let _e1799 = peak;
                                    lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e1799));
                                    let _e1805 = nv;
                                    ang = (0.65f + (0.35f * pow(_e1805, 0.85f)));
                                    let _e1811 = draw_tint;
                                    let _e1813 = lens_detail;
                                    let _e1815 = ang;
                                    if kLinearOut {
                                        local_84 = 1.85f;
                                    } else {
                                        local_84 = 0.95f;
                                    }
                                    let _e1820 = local_84;
                                    let _e1822 = lamp_alive;
                                    emissive = ((((_e1811.xyz * _e1813) * _e1815) * _e1820) * _e1822);
                                }
                            }
                        }
                    } else {
                        let _e1824 = kAllowOpaqueMats;
                        let _e1825 = klass;
                        let _e1827 = kAllowFullSpecial;
                        let _e1828 = klass;
                        if (_e1824 && ((_e1825 == kInterior) || (_e1827 && (_e1828 == kGauge)))) {
                            {
                                let _e1833 = flags;
                                if ((_e1833 & kFlagSlot1_) != 0u) {
                                    let _e1837 = t1_;
                                    local_85 = _e1837.xyz;
                                } else {
                                    let _e1839 = t0_;
                                    local_85 = _e1839.xyz;
                                }
                                let _e1842 = local_85;
                                base = _e1842;
                                let _e1843 = frame;
                                head_amt = clamp(_e1843.cockpit_mfd_ext.w, 0f, 1f);
                                let _e1850 = frame;
                                gauge_scale = clamp((_e1850.paint_shader_d.w / 3f), 0f, 3f);
                                let _e1861 = frame;
                                let _e1864 = frame;
                                gauge_night_atten = mix(1f, 0.12f, clamp(max(_e1861.sky_color.w, _e1864.ground_color.w), 0f, 1f));
                                let _e1873 = kAllowFullSpecial;
                                let _e1874 = submat;
                                if (_e1873 && (_e1874 == 15u)) {
                                    {
                                        let _e1882 = base;
                                        base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e1882, vec3(0.25f));
                                        let _e1886 = flags;
                                        if ((_e1886 & kFlagLampEmissive) != 0u) {
                                            let _e1890 = draw_tint;
                                            let _e1892 = draw_tint;
                                            let _e1894 = draw_tint;
                                            local_86 = (max(_e1890.x, max(_e1892.y, _e1894.z)) * 0.35f);
                                        } else {
                                            let _e1900 = head_amt;
                                            let _e1901 = gauge_scale;
                                            local_86 = (_e1900 * _e1901);
                                        }
                                        let _e1904 = local_86;
                                        needle_emit = _e1904;
                                        let _e1910 = needle_emit;
                                        if kLinearOut {
                                            local_87 = 0.85f;
                                        } else {
                                            local_87 = 0.65f;
                                        }
                                        let _e1915 = local_87;
                                        let _e1917 = gauge_night_atten;
                                        emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e1910) * _e1915) * _e1917);
                                        gloss = 0.35f;
                                    }
                                } else {
                                    let _e1920 = kAllowFullSpecial;
                                    let _e1921 = submat;
                                    if (_e1920 && (_e1921 == 16u)) {
                                        {
                                            let _e1925 = draw;
                                            let _e1930 = draw;
                                            if ((_e1925.uv1_.y > 0.01f) && (_e1930.uv1_.w > 0.01f)) {
                                                let _e1936 = v_local_pos_1;
                                                let _e1938 = draw;
                                                let _e1942 = draw;
                                                local_88 = clamp(((_e1936.xy - _e1938.uv1_.xz) * _e1942.uv1_.yw), vec2(0f), vec2(1f));
                                            } else {
                                                let _e1951 = v_uv0_1;
                                                local_88 = clamp(_e1951, vec2(0f), vec2(1f));
                                            }
                                            let _e1958 = local_88;
                                            muv_2 = _e1958;
                                            let _e1960 = muv_2;
                                            let _e1961 = eval_cockpit_mfd(_e1960);
                                            mfd_lit = _e1961;
                                            let _e1967 = mfd_lit;
                                            base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e1967 * 0.15f));
                                            if kLinearOut {
                                                local_89 = 0.72f;
                                            } else {
                                                local_89 = 0.65f;
                                            }
                                            let _e1974 = local_89;
                                            let _e1975 = gauge_night_atten;
                                            mfd_gain = (_e1974 * _e1975);
                                            let _e1978 = mfd_lit;
                                            let _e1979 = mfd_gain;
                                            emissive = (_e1978 * _e1979);
                                            gloss = 0.88f;
                                            reflectivity = 0.06f;
                                        }
                                    } else {
                                        let _e1983 = kAllowFullSpecial;
                                        let _e1984 = submat;
                                        if (_e1983 && (_e1984 == 17u)) {
                                            {
                                                let _e1988 = flags;
                                                if ((_e1988 & kFlagNoSlot0_) == 0u) {
                                                    let _e1992 = t0_;
                                                    local_90 = (_e1992.xyz * 0.35f);
                                                } else {
                                                    local_90 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                }
                                                let _e2001 = local_90;
                                                dial_bg = _e2001;
                                                let _e2003 = flags;
                                                if ((_e2003 & kFlagSlot1_) != 0u) {
                                                    let _e2007 = t1_;
                                                    local_91 = _e2007.xyz;
                                                } else {
                                                    local_91 = vec3(0f);
                                                }
                                                let _e2012 = local_91;
                                                mark = _e2012;
                                                let _e2014 = dial_bg;
                                                let _e2015 = mark;
                                                base = max(_e2014, (_e2015 * 0.58f));
                                                let _e2019 = flags;
                                                if ((_e2019 & kFlagLampEmissive) != 0u) {
                                                    let _e2023 = draw_tint;
                                                    let _e2025 = draw_tint;
                                                    let _e2027 = draw_tint;
                                                    local_92 = (max(_e2023.x, max(_e2025.y, _e2027.z)) * 0.38f);
                                                } else {
                                                    let _e2033 = head_amt;
                                                    let _e2034 = gauge_scale;
                                                    local_92 = (_e2033 * _e2034);
                                                }
                                                let _e2037 = local_92;
                                                dial_emit = _e2037;
                                                let _e2039 = mark;
                                                let _e2040 = dial_emit;
                                                if kLinearOut {
                                                    local_93 = 1.15f;
                                                } else {
                                                    local_93 = 0.9f;
                                                }
                                                let _e2045 = local_93;
                                                let _e2047 = gauge_night_atten;
                                                emissive = (((_e2039 * _e2040) * _e2045) * _e2047);
                                                gloss = 0.32f;
                                            }
                                        } else {
                                            let _e2050 = kAllowFullSpecial;
                                            let _e2052 = klass;
                                            if (!(_e2050) || (_e2052 == kInterior)) {
                                                {
                                                    let _e2055 = flags;
                                                    if ((_e2055 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2059 = t1_;
                                                            let _e2061 = draw_tint;
                                                            base = (_e2059.xyz * _e2061.xyz);
                                                        }
                                                    } else {
                                                        {
                                                            let _e2064 = submat;
                                                            if (_e2064 == 5u) {
                                                                local_94 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                            } else {
                                                                local_94 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                            }
                                                            let _e2076 = local_94;
                                                            fallback_col = _e2076;
                                                            let _e2078 = fallback_col;
                                                            let _e2079 = draw_tint;
                                                            base = (_e2078 * _e2079.xyz);
                                                        }
                                                    }
                                                    let _e2082 = submat;
                                                    if (_e2082 == 5u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.4f;
                                                            reflectivity = 0.08f;
                                                        }
                                                    } else {
                                                        let _e2088 = submat;
                                                        if (_e2088 == 19u) {
                                                            {
                                                                gloss = 0.62f;
                                                                reflectivity = 0.05f;
                                                            }
                                                        } else {
                                                            let _e2093 = submat;
                                                            if (_e2093 == 23u) {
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
                                                    let _e2100 = flags;
                                                    if ((_e2100 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2106 = t1_;
                                                            surround_a = smoothstep(0.15f, 0.55f, _e2106.w);
                                                            let _e2112 = t1_;
                                                            let _e2114 = t1_;
                                                            let _e2122 = t1_;
                                                            let _e2128 = t1_;
                                                            mint_excess = ((smoothstep(0.04f, 0.16f, (_e2112.y - (_e2114.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2122.y)) * smoothstep(0.08f, 0.22f, _e2128.z));
                                                            let _e2133 = surround_a;
                                                            let _e2135 = mint_excess;
                                                            keep_dial = (_e2133 * (1f - (_e2135 * 0.94f)));
                                                            let _e2145 = base;
                                                            let _e2146 = keep_dial;
                                                            base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2145, vec3(_e2146));
                                                            let _e2149 = flags;
                                                            if ((_e2149 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2153 = base;
                                                                    let _e2154 = draw_tint;
                                                                    let _e2157 = keep_dial;
                                                                    let _e2159 = gauge_night_atten;
                                                                    emissive = (((_e2153 * _e2154.xyz) * _e2157) * _e2159);
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        let _e2161 = flags;
                                                        if ((_e2161 & kFlagLampEmissive) != 0u) {
                                                            {
                                                                let _e2165 = base;
                                                                let _e2166 = draw_tint;
                                                                let _e2169 = gauge_night_atten;
                                                                emissive = ((_e2165 * _e2166.xyz) * _e2169);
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
                            let _e2172 = kAllowOpaqueMats;
                            let _e2173 = klass;
                            if (_e2172 && (_e2173 == kTyre)) {
                                {
                                    let _e2176 = flags;
                                    if ((_e2176 & kFlagSlot1_) != 0u) {
                                        let _e2180 = t1_;
                                        local_95 = _e2180.xyz;
                                    } else {
                                        local_95 = vec3(0.035f);
                                    }
                                    let _e2185 = local_95;
                                    base = _e2185;
                                    let _e2188 = kIsInstPass;
                                    let _e2190 = flags;
                                    if (!(_e2188) && ((_e2190 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e2195 = frame;
                                            tyre_dirt_amt = _e2195.damage_dirt.y;
                                        }
                                    } else {
                                        let _e2198 = kIsInstPass;
                                        let _e2199 = flags;
                                        if (_e2198 || ((_e2199 & kFlagInstanced) != 0u)) {
                                            {
                                                let _e2204 = v_instance_1;
                                                let _e2206 = global.car_instances[_e2204];
                                                td_bits = u32(round(max(_e2206.pad.w, 0f)));
                                                let _e2214 = td_bits;
                                                tyre_dirt_amt = (f32(((_e2214 >> 8u) & 255u)) * 0.003921569f);
                                            }
                                        }
                                    }
                                    let _e2224 = tyre_dirt_amt;
                                    if (_e2224 > 0.01f) {
                                        {
                                            let _e2227 = kIsPlayerDrive;
                                            let _e2228 = kIsInstPass;
                                            if (_e2227 || _e2228) {
                                                let _e2232 = v_local_pos_1;
                                                let _e2236 = v_local_pos_1;
                                                let _e2243 = v_local_pos_1;
                                                local_96 = (0.5f + ((0.5f * sin(((_e2232.y * 34f) + (_e2236.z * 29f)))) * cos((_e2243.x * 23f))));
                                            } else {
                                                let _e2250 = v_local_pos_1;
                                                let _e2254 = v_local_pos_1;
                                                let _e2258 = v_local_pos_1;
                                                let _e2265 = fbm(((_e2250.yz * 18f) + vec2<f32>((_e2254.x * 14f), (-(_e2258.x) * 11f))));
                                                local_96 = _e2265;
                                            }
                                            let _e2267 = local_96;
                                            mud_n = _e2267;
                                            let _e2269 = tyre_dirt_amt;
                                            let _e2272 = mud_n;
                                            mud = clamp((_e2269 * (0.55f + (0.65f * _e2272))), 0f, 0.88f);
                                            let _e2280 = base;
                                            let _e2285 = mud;
                                            base = mix(_e2280, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2285));
                                        }
                                    }
                                    reflectivity = 0.035f;
                                    gloss = 0.18f;
                                }
                            } else {
                                let _e2290 = kAllowOpaqueMats;
                                let _e2291 = kIsGlassBlend;
                                let _e2293 = klass;
                                if ((_e2290 || _e2291) && (_e2293 == kRim)) {
                                    {
                                        let _e2296 = submat;
                                        if (_e2296 == 1u) {
                                            local_101 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                        } else {
                                            let _e2303 = submat;
                                            if (_e2303 == 2u) {
                                                local_100 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                            } else {
                                                let _e2310 = submat;
                                                let _e2313 = submat;
                                                if ((_e2310 == 3u) || (_e2313 == 13u)) {
                                                    local_99 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                } else {
                                                    let _e2321 = submat;
                                                    if (_e2321 == 14u) {
                                                        local_98 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                    } else {
                                                        let _e2328 = submat;
                                                        if (_e2328 == 4u) {
                                                            local_97 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                        } else {
                                                            local_97 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                        }
                                                        let _e2340 = local_97;
                                                        local_98 = _e2340;
                                                    }
                                                    let _e2342 = local_98;
                                                    local_99 = _e2342;
                                                }
                                                let _e2344 = local_99;
                                                local_100 = _e2344;
                                            }
                                            let _e2346 = local_100;
                                            local_101 = _e2346;
                                        }
                                        let _e2348 = local_101;
                                        rim_default = _e2348;
                                        let _e2350 = kIsInstPass;
                                        let _e2352 = frame;
                                        let _e2358 = flags;
                                        if ((!(_e2350) && (_e2352.rim_shader.w > 0.5f)) && ((_e2358 & kFlagInstanced) == 0u)) {
                                            let _e2363 = frame;
                                            local_102 = _e2363.rim_tint_dirt.xyz;
                                        } else {
                                            local_102 = vec3(1f);
                                        }
                                        let _e2369 = local_102;
                                        rim_xml_tint = _e2369;
                                        let _e2371 = submat;
                                        let _e2374 = submat;
                                        let _e2378 = submat;
                                        let _e2382 = submat;
                                        is_brake_or_hub = ((((_e2371 == 3u) || (_e2374 == 4u)) || (_e2378 == 13u)) || (_e2382 == 14u));
                                        let _e2387 = is_brake_or_hub;
                                        let _e2389 = submat;
                                        let _e2393 = flags;
                                        is_rim_painted = ((!(_e2387) && (_e2389 != 2u)) && ((_e2393 & kFlagRimPaint) != 0u));
                                        let _e2399 = is_rim_painted;
                                        if _e2399 {
                                            let _e2400 = draw_tint;
                                            let _e2402 = rim_xml_tint;
                                            local_103 = (_e2400.xyz * _e2402);
                                        } else {
                                            let _e2404 = rim_default;
                                            local_103 = _e2404;
                                        }
                                        let _e2406 = local_103;
                                        rim_paint = _e2406;
                                        let _e2408 = draw;
                                        wblur = clamp(_e2408.params.w, 0f, 1f);
                                        let _e2415 = kAllowOpaqueMats;
                                        let _e2416 = kIsGlassBlend;
                                        if (_e2415 || _e2416) {
                                            {
                                                let _e2418 = flags;
                                                if ((_e2418 & kFlagNoSlot0_) == 0u) {
                                                    {
                                                        let _e2422 = is_brake_or_hub;
                                                        if _e2422 {
                                                            {
                                                                let _e2423 = rim_default;
                                                                let _e2424 = t0_;
                                                                let _e2426 = t0_;
                                                                base = mix(_e2423, _e2424.xyz, vec3(_e2426.w));
                                                            }
                                                        } else {
                                                            let _e2430 = is_rim_painted;
                                                            if _e2430 {
                                                                {
                                                                    let _e2431 = t0_;
                                                                    luma_ao = clamp(((dot(_e2431.xyz, vec3<f32>(0.2126f, 0.7152f, 0.0722f)) * 1.45f) + 0.12f), 0.2f, 1.15f);
                                                                    let _e2446 = rim_paint;
                                                                    let _e2447 = luma_ao;
                                                                    let _e2449 = t0_;
                                                                    let _e2451 = t0_;
                                                                    base = mix((_e2446 * _e2447), _e2449.xyz, vec3(_e2451.w));
                                                                }
                                                            } else {
                                                                {
                                                                    let _e2455 = t0_;
                                                                    let _e2457 = rim_xml_tint;
                                                                    base = (_e2455.xyz * _e2457);
                                                                }
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    {
                                                        let _e2459 = rim_paint;
                                                        base = _e2459;
                                                    }
                                                }
                                                let _e2460 = kIsGlassBlend;
                                                let _e2461 = flags;
                                                let _e2466 = wblur;
                                                if ((_e2460 && ((_e2461 & kFlagHasBlurMesh) != 0u)) && (_e2466 > 0.35f)) {
                                                    {
                                                        let _e2473 = wblur;
                                                        alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2473)), 0f, 1f);
                                                        is_fading_spoke = true;
                                                    }
                                                }
                                                let _e2480 = kAllowOpaqueMats;
                                                let _e2483 = kIsInstPass;
                                                let _e2486 = flags;
                                                let _e2491 = wblur;
                                                let _e2495 = flags;
                                                if (((((_e2480 && !(kMobileFast)) && !(_e2483)) && ((_e2486 & kFlagHasBlurMesh) == 0u)) && (_e2491 > 0.01f)) && ((_e2495 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e2500 = v_uv0_1;
                                                        duv_1 = (_e2500 - vec2(0.5f));
                                                        let _e2505 = base;
                                                        acc = _e2505;
                                                        let _e2507 = wblur;
                                                        span = (_e2507 * 0.52f);
                                                        loop {
                                                            let _e2514 = k_1;
                                                            if !((_e2514 <= 3i)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e2521 = k_1;
                                                                if (_e2521 == 0i) {
                                                                    continue;
                                                                }
                                                                let _e2524 = k_1;
                                                                let _e2526 = span;
                                                                a_3 = (f32(_e2524) * (_e2526 / 3f));
                                                                let _e2531 = a_3;
                                                                ca = cos(_e2531);
                                                                let _e2534 = a_3;
                                                                sa = sin(_e2534);
                                                                let _e2539 = ca;
                                                                let _e2540 = duv_1;
                                                                let _e2543 = sa;
                                                                let _e2544 = duv_1;
                                                                let _e2548 = sa;
                                                                let _e2549 = duv_1;
                                                                let _e2552 = ca;
                                                                let _e2553 = duv_1;
                                                                ruv = (vec2(0.5f) + vec2<f32>(((_e2539 * _e2540.x) - (_e2543 * _e2544.y)), ((_e2548 * _e2549.x) + (_e2552 * _e2553.y))));
                                                                let _e2560 = ruv;
                                                                let _e2561 = textureSample(slot0_tex, slot0_smp, _e2560);
                                                                s0_1 = _e2561;
                                                                let _e2563 = is_brake_or_hub;
                                                                if _e2563 {
                                                                    {
                                                                        let _e2564 = acc;
                                                                        let _e2565 = rim_default;
                                                                        let _e2566 = s0_1;
                                                                        let _e2568 = s0_1;
                                                                        acc = (_e2564 + mix(_e2565, _e2566.xyz, vec3(_e2568.w)));
                                                                    }
                                                                } else {
                                                                    let _e2573 = is_rim_painted;
                                                                    if _e2573 {
                                                                        {
                                                                            let _e2574 = s0_1;
                                                                            sluma = clamp(((dot(_e2574.xyz, vec3<f32>(0.2126f, 0.7152f, 0.0722f)) * 1.45f) + 0.12f), 0.2f, 1.15f);
                                                                            let _e2589 = acc;
                                                                            let _e2590 = rim_paint;
                                                                            let _e2591 = sluma;
                                                                            let _e2593 = s0_1;
                                                                            let _e2595 = s0_1;
                                                                            acc = (_e2589 + mix((_e2590 * _e2591), _e2593.xyz, vec3(_e2595.w)));
                                                                        }
                                                                    } else {
                                                                        {
                                                                            let _e2600 = acc;
                                                                            let _e2601 = s0_1;
                                                                            let _e2603 = rim_xml_tint;
                                                                            acc = (_e2600 + (_e2601.xyz * _e2603));
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                            continuing {
                                                                let _e2518 = k_1;
                                                                k_1 = (_e2518 + 1i);
                                                            }
                                                        }
                                                        let _e2606 = base;
                                                        let _e2607 = acc;
                                                        let _e2611 = wblur;
                                                        base = mix(_e2606, (_e2607 / vec3(7f)), vec3((_e2611 * 0.92f)));
                                                        let _e2616 = base;
                                                        let _e2617 = base;
                                                        let _e2626 = wblur;
                                                        base = mix(_e2616, (vec3(dot(_e2617, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2626 * 0.22f)));
                                                    }
                                                }
                                            }
                                        }
                                        let _e2631 = submat;
                                        if (_e2631 == 1u) {
                                            {
                                                metal = 0.94f;
                                                gloss = 0.96f;
                                                reflectivity = 0.72f;
                                            }
                                        } else {
                                            let _e2637 = submat;
                                            if (_e2637 == 2u) {
                                                {
                                                    metal = 0.2f;
                                                    gloss = 0.28f;
                                                    reflectivity = 0.04f;
                                                }
                                            } else {
                                                let _e2643 = submat;
                                                let _e2646 = submat;
                                                if ((_e2643 == 3u) || (_e2646 == 13u)) {
                                                    {
                                                        metal = 0.65f;
                                                        gloss = 0.52f;
                                                        reflectivity = 0.24f;
                                                    }
                                                } else {
                                                    let _e2653 = submat;
                                                    if (_e2653 == 14u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.24f;
                                                            reflectivity = 0.06f;
                                                        }
                                                    } else {
                                                        let _e2659 = submat;
                                                        if (_e2659 == 4u) {
                                                            {
                                                                metal = 0.72f;
                                                                gloss = 0.7f;
                                                                reflectivity = 0.35f;
                                                            }
                                                        } else {
                                                            {
                                                                let _e2667 = wblur;
                                                                gloss = mix(0.8f, 0.9f, _e2667);
                                                                metal = 0.66f;
                                                                let _e2670 = kIsInstPass;
                                                                let _e2672 = frame;
                                                                let _e2678 = flags;
                                                                if ((!(_e2670) && (_e2672.rim_shader.w > 0.5f)) && ((_e2678 & kFlagInstanced) == 0u)) {
                                                                    let _e2684 = frame;
                                                                    let _e2688 = frame;
                                                                    local_104 = clamp(((0.42f * _e2684.rim_shader.y) * _e2688.rim_shader.z), 0.08f, 0.9f);
                                                                } else {
                                                                    local_104 = 0.42f;
                                                                }
                                                                let _e2697 = local_104;
                                                                reflectivity = _e2697;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e2698 = kAllowOpaqueMats;
                                    let _e2699 = kIsGlassBlend;
                                    let _e2701 = klass;
                                    if ((_e2698 || _e2699) && (_e2701 == kChrome)) {
                                        {
                                            let _e2704 = draw;
                                            wblur_1 = clamp(_e2704.params.w, 0f, 1f);
                                            let _e2711 = kAllowOpaqueMats;
                                            let _e2712 = kIsGlassBlend;
                                            if (_e2711 || _e2712) {
                                                {
                                                    let _e2714 = kIsGlassBlend;
                                                    let _e2715 = flags;
                                                    let _e2720 = wblur_1;
                                                    if ((_e2714 && ((_e2715 & kFlagHasBlurMesh) != 0u)) && (_e2720 > 0.35f)) {
                                                        {
                                                            let _e2727 = wblur_1;
                                                            alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2727)), 0f, 1f);
                                                            is_fading_spoke = true;
                                                        }
                                                    }
                                                    let _e2734 = kAllowOpaqueMats;
                                                    let _e2737 = kIsInstPass;
                                                    let _e2740 = flags;
                                                    let _e2745 = wblur_1;
                                                    let _e2749 = flags;
                                                    if (((((_e2734 && !(kMobileFast)) && !(_e2737)) && ((_e2740 & kFlagHasBlurMesh) == 0u)) && (_e2745 > 0.01f)) && ((_e2749 & kFlagNoSlot0_) == 0u)) {
                                                        {
                                                            let _e2754 = v_uv0_1;
                                                            duv_2 = (_e2754 - vec2(0.5f));
                                                            let _e2759 = t0_;
                                                            acc_1 = _e2759.xyz;
                                                            let _e2762 = wblur_1;
                                                            span_1 = (_e2762 * 0.52f);
                                                            loop {
                                                                let _e2769 = k_2;
                                                                if !((_e2769 <= 3i)) {
                                                                    break;
                                                                }
                                                                {
                                                                    let _e2776 = k_2;
                                                                    if (_e2776 == 0i) {
                                                                        continue;
                                                                    }
                                                                    let _e2779 = k_2;
                                                                    let _e2781 = span_1;
                                                                    a_4 = (f32(_e2779) * (_e2781 / 3f));
                                                                    let _e2786 = a_4;
                                                                    ca_1 = cos(_e2786);
                                                                    let _e2789 = a_4;
                                                                    sa_1 = sin(_e2789);
                                                                    let _e2794 = ca_1;
                                                                    let _e2795 = duv_2;
                                                                    let _e2798 = sa_1;
                                                                    let _e2799 = duv_2;
                                                                    let _e2803 = sa_1;
                                                                    let _e2804 = duv_2;
                                                                    let _e2807 = ca_1;
                                                                    let _e2808 = duv_2;
                                                                    ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2794 * _e2795.x) - (_e2798 * _e2799.y)), ((_e2803 * _e2804.x) + (_e2807 * _e2808.y))));
                                                                    let _e2815 = acc_1;
                                                                    let _e2816 = ruv_1;
                                                                    let _e2817 = textureSample(slot0_tex, slot0_smp, _e2816);
                                                                    acc_1 = (_e2815 + _e2817.xyz);
                                                                }
                                                                continuing {
                                                                    let _e2773 = k_2;
                                                                    k_2 = (_e2773 + 1i);
                                                                }
                                                            }
                                                            let _e2820 = base;
                                                            let _e2821 = acc_1;
                                                            let _e2825 = wblur_1;
                                                            base = mix(_e2820, (_e2821 / vec3(7f)), vec3((_e2825 * 0.88f)));
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2830 = submat;
                                            if (_e2830 == 24u) {
                                                {
                                                    let _e2833 = flags;
                                                    if ((_e2833 & kFlagSlot1_) != 0u) {
                                                        let _e2837 = t1_;
                                                        local_105 = (_e2837.xyz * 0.55f);
                                                    } else {
                                                        local_105 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                    }
                                                    let _e2846 = local_105;
                                                    base = _e2846;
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
                                        let _e2853 = kAllowOpaqueMats;
                                        let _e2854 = klass;
                                        if (_e2853 && (_e2854 == kWorld)) {
                                            {
                                                let _e2857 = draw_tint;
                                                base = _e2857.xyz;
                                                reflectivity = 0.02f;
                                                gloss = 0.05f;
                                            }
                                        } else {
                                            let _e2861 = kAllowOpaqueMats;
                                            let _e2862 = klass;
                                            if (_e2861 && (_e2862 == kCarbon)) {
                                                {
                                                    let _e2865 = flags;
                                                    if ((_e2865 & kFlagSlot1_) != 0u) {
                                                        let _e2869 = t1_;
                                                        local_106 = _e2869.w;
                                                    } else {
                                                        local_106 = 0.5f;
                                                    }
                                                    let _e2873 = local_106;
                                                    cf_weave = _e2873;
                                                    let _e2879 = cf_weave;
                                                    base = mix(vec3(0.015f), vec3(0.055f), vec3(_e2879));
                                                    is_clearcoat = true;
                                                    coat_uses_smooth_normal = true;
                                                    let _e2884 = submat;
                                                    if (_e2884 == 25u) {
                                                        local_107 = 0.05f;
                                                    } else {
                                                        local_107 = 0.12f;
                                                    }
                                                    let _e2890 = local_107;
                                                    paint_metallic = _e2890;
                                                    paint_scale = 1f;
                                                    let _e2892 = submat;
                                                    if (_e2892 == 25u) {
                                                        local_108 = 0.03f;
                                                    } else {
                                                        local_108 = 0.06f;
                                                    }
                                                    let _e2898 = local_108;
                                                    reflectivity = _e2898;
                                                    let _e2899 = submat;
                                                    if (_e2899 == 25u) {
                                                        local_109 = 0.65f;
                                                    } else {
                                                        local_109 = 0.9f;
                                                    }
                                                    let _e2905 = local_109;
                                                    gloss = _e2905;
                                                }
                                            } else {
                                                let _e2906 = kAllowOpaqueMats;
                                                let _e2907 = klass;
                                                if (_e2906 && (_e2907 == kOpaque)) {
                                                    {
                                                        let _e2910 = flags;
                                                        if ((_e2910 & kFlagGrille) != 0u) {
                                                            {
                                                                gloss = 0.25f;
                                                                reflectivity = 0.04f;
                                                            }
                                                        } else {
                                                            let _e2916 = flags;
                                                            if ((_e2916 & kFlagFlat) != 0u) {
                                                                {
                                                                    gloss = 0.15f;
                                                                    reflectivity = 0.03f;
                                                                }
                                                            } else {
                                                                let _e2922 = submat;
                                                                if (_e2922 == 26u) {
                                                                    {
                                                                        let _e2925 = flags;
                                                                        if ((_e2925 & kFlagNoSlot0_) == 0u) {
                                                                            let _e2929 = t0_;
                                                                            local_110 = _e2929.xyz;
                                                                        } else {
                                                                            local_110 = vec3(0.75f);
                                                                        }
                                                                        let _e2934 = local_110;
                                                                        base = _e2934;
                                                                        metal = 0.82f;
                                                                        gloss = 0.9f;
                                                                        reflectivity = 0.65f;
                                                                        diffuse_scale = 0.3f;
                                                                    }
                                                                } else {
                                                                    let _e2939 = submat;
                                                                    if (_e2939 == 27u) {
                                                                        {
                                                                            let _e2942 = flags;
                                                                            if ((_e2942 & kFlagNoSlot0_) == 0u) {
                                                                                let _e2946 = t0_;
                                                                                local_111 = _e2946.xyz;
                                                                            } else {
                                                                                local_111 = vec3(0.4f);
                                                                            }
                                                                            let _e2951 = local_111;
                                                                            base = (_e2951 * 0.3f);
                                                                            metal = 0.45f;
                                                                            gloss = 0.5f;
                                                                            reflectivity = 0.12f;
                                                                        }
                                                                    } else {
                                                                        let _e2957 = submat;
                                                                        if (_e2957 == 28u) {
                                                                            {
                                                                                let _e2960 = flags;
                                                                                if ((_e2960 & kFlagNoSlot0_) != 0u) {
                                                                                    base = vec3<f32>(0.045f, 0.047f, 0.05f);
                                                                                }
                                                                                gloss = 0.18f;
                                                                                reflectivity = 0.03f;
                                                                            }
                                                                        } else {
                                                                            let _e2970 = submat;
                                                                            if (_e2970 == 29u) {
                                                                                {
                                                                                    let _e2973 = flags;
                                                                                    if ((_e2973 & kFlagNoSlot0_) == 0u) {
                                                                                        let _e2979 = t0_;
                                                                                        local_112 = mix(vec3(0.45f), clamp(_e2979.xyz, vec3(0f), vec3(1f)), vec3(0.55f));
                                                                                    } else {
                                                                                        local_112 = vec3(1f);
                                                                                    }
                                                                                    let _e2992 = local_112;
                                                                                    ao_r = _e2992;
                                                                                    let _e2998 = ao_r;
                                                                                    base = (vec3<f32>(0.55f, 0.02f, 0.02f) * _e2998);
                                                                                    gloss = 0.62f;
                                                                                    reflectivity = 0.045f;
                                                                                }
                                                                            } else {
                                                                                let _e3002 = submat;
                                                                                if (_e3002 == 18u) {
                                                                                    {
                                                                                        let _e3005 = flags;
                                                                                        if ((_e3005 & kFlagNoSlot0_) == 0u) {
                                                                                            let _e3011 = t0_;
                                                                                            local_113 = mix(vec3(0.35f), clamp(_e3011.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                                        } else {
                                                                                            local_113 = vec3(1f);
                                                                                        }
                                                                                        let _e3024 = local_113;
                                                                                        ao = _e3024;
                                                                                        let _e3026 = flags;
                                                                                        if ((_e3026 & kFlagSlot1_) != 0u) {
                                                                                            let _e3034 = t1_;
                                                                                            local_114 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3034.xyz * 0.35f), vec3(0.7f));
                                                                                        } else {
                                                                                            local_114 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                                        }
                                                                                        let _e3046 = local_114;
                                                                                        uc = _e3046;
                                                                                        let _e3048 = uc;
                                                                                        let _e3049 = ao;
                                                                                        base = (_e3048 * _e3049);
                                                                                        gloss = 0.1f;
                                                                                        reflectivity = 0.02f;
                                                                                    }
                                                                                } else {
                                                                                    let _e3053 = flags;
                                                                                    if ((_e3053 & kFlagNoSlot0_) != 0u) {
                                                                                        {
                                                                                            base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                            gloss = 0.15f;
                                                                                            reflectivity = 0.025f;
                                                                                        }
                                                                                    } else {
                                                                                        let _e3063 = t0_;
                                                                                        let _e3067 = n_geom;
                                                                                        if ((_e3063.w < 0.1f) && (_e3067.y < -0.45f)) {
                                                                                            {
                                                                                                let _e3079 = t0_;
                                                                                                base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3079.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e3092 = kAllowOpaqueMats;
            let _e3095 = kIsInstPass;
            let _e3099 = klass;
            let _e3101 = klass;
            let _e3104 = klass;
            let _e3107 = klass;
            let _e3110 = klass;
            let _e3112 = flags;
            if (((_e3092 && !(kCarClean)) && !((kMobileFast && _e3095))) && (((((_e3099 == kPaint) || (_e3101 == kOpaque)) || (_e3104 == kCarbon)) || (_e3107 == kRim)) || ((_e3110 == kLamp) && ((_e3112 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3119 = kIsInstPass;
                    let _e3120 = flags;
                    inst_dd = (_e3119 || ((_e3120 & kFlagInstanced) != 0u));
                    let _e3126 = frame;
                    dmg_zones_v = _e3126.damage_zones;
                    let _e3129 = frame;
                    dmg_scratch_v = _e3129.damage_dirt.w;
                    let _e3133 = frame;
                    body_dirt_v = _e3133.damage_dirt.x;
                    let _e3137 = inst_dd;
                    if _e3137 {
                        {
                            let _e3138 = v_instance_1;
                            let _e3140 = global.car_instances[_e3138];
                            zbits = u32(round(max(_e3140.pad.y, 0f)));
                            let _e3148 = zbits;
                            let _e3152 = zbits;
                            let _e3158 = zbits;
                            let _e3164 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e3148 & 63u)), f32(((_e3152 >> 6u) & 63u)), f32(((_e3158 >> 12u) & 63u)), f32(((_e3164 >> 18u) & 63u))) * 0.015873017f);
                            let _e3175 = v_instance_1;
                            let _e3177 = global.car_instances[_e3175];
                            dmg_scratch_v = clamp(_e3177.pad.z, 0f, 1f);
                            let _e3183 = v_instance_1;
                            let _e3185 = global.car_instances[_e3183];
                            dbits = u32(round(max(_e3185.pad.w, 0f)));
                            let _e3193 = dbits;
                            body_dirt_v = (f32((_e3193 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3203 = v_local_pos_1;
                    let _e3207 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3203.z)) * _e3207.x);
                    let _e3213 = v_local_pos_1;
                    let _e3216 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3213.z) * _e3216.y);
                    let _e3222 = v_local_pos_1;
                    let _e3226 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3222.x)) * _e3226.z);
                    let _e3232 = v_local_pos_1;
                    let _e3235 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3232.x) * _e3235.w);
                    let _e3239 = z_front;
                    let _e3240 = z_rear;
                    let _e3242 = x_left;
                    let _e3243 = x_right;
                    local_dmg = clamp(max(max(_e3239, _e3240), max(_e3242, _e3243)), 0f, 1f);
                    let _e3250 = local_dmg;
                    let _e3253 = dmg_scratch_v;
                    if ((_e3250 > 0.02f) && (_e3253 > 0.01f)) {
                        {
                            let _e3257 = local_dmg;
                            let _e3258 = dmg_scratch_v;
                            dmg_amt = clamp((_e3257 * _e3258), 0f, 1f);
                            let _e3264 = kIsPlayerDrive;
                            let _e3266 = inst_dd;
                            if ((kMobileFast || _e3264) || _e3266) {
                                local_115 = 0.55f;
                            } else {
                                let _e3271 = v_local_pos_1;
                                let _e3275 = v_local_pos_1;
                                let _e3280 = v_local_pos_1;
                                let _e3285 = fbm(vec2<f32>(((_e3271.z * 7.5f) + (_e3275.x * 3f)), (_e3280.y * 22f)));
                                local_115 = smoothstep(0.48f, 0.84f, _e3285);
                            }
                            let _e3288 = local_115;
                            streak = _e3288;
                            let _e3297 = flags;
                            if ((_e3297 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3301 = v_uv0_1;
                                    let _e3302 = textureSample(damage_map_tex, damage_map_smp, _e3301);
                                    dm = _e3302;
                                    let _e3304 = dm;
                                    let _e3306 = t0_;
                                    alpha_delta = clamp((_e3304.w - _e3306.w), 0f, 1f);
                                    let _e3315 = dm;
                                    let _e3317 = t0_;
                                    let _e3323 = t0_;
                                    let _e3325 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3315.xyz - _e3317.xyz))) * step(0.95f, min(_e3323.w, _e3325.w)));
                                    let _e3331 = alpha_delta;
                                    let _e3332 = opaque_delta;
                                    tex_dmg = max(_e3331, _e3332);
                                    let _e3335 = tex_dmg;
                                    let _e3338 = dmg_amt;
                                    let _e3343 = dmg_amt;
                                    scratch_mask = clamp(((_e3335 * smoothstep(0.02f, 0.55f, _e3338)) * (0.45f + (0.55f * _e3343))), 0f, 0.92f);
                                    let _e3350 = dm;
                                    dm_safe = min(_e3350.xyz, vec3(0.36f));
                                    let _e3366 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3366)));
                                    let _e3371 = dm_safe;
                                    let _e3372 = bare_metal;
                                    let _e3375 = tex_dmg;
                                    dmg_col = mix(_e3371, _e3372, vec3((smoothstep(0.5f, 0.9f, _e3375) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3381 = v_uv0_1;
                                    let _e3384 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3381 * 4f));
                                    dp_4 = _e3384.xyz;
                                    let _e3387 = streak;
                                    let _e3388 = dmg_amt;
                                    scratch_mask = clamp(((_e3387 * _e3388) * 0.65f), 0f, 0.65f);
                                    let _e3399 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3399, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3406 = base;
                            let _e3407 = dmg_col;
                            let _e3408 = scratch_mask;
                            base = mix(_e3406, _e3407, vec3(_e3408));
                            let _e3411 = gloss;
                            let _e3413 = scratch_mask;
                            gloss = mix(_e3411, 0.14f, (_e3413 * 0.85f));
                            let _e3417 = metal;
                            let _e3421 = scratch_mask;
                            metal = mix(_e3417, 0.45f, smoothstep(0.5f, 0.88f, _e3421));
                            let _e3424 = coat_mask;
                            let _e3426 = scratch_mask;
                            coat_mask = (_e3424 * (1f - (_e3426 * 0.92f)));
                        }
                    }
                    let _e3431 = body_dirt_v;
                    if (_e3431 > 0.01f) {
                        {
                            let _e3437 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3437.y));
                            let _e3442 = v_local_pos_1;
                            let _e3446 = v_local_pos_1;
                            let _e3450 = v_local_pos_1;
                            dirt_uv = ((_e3442.xz * 0.75f) + vec2<f32>((_e3446.y * 0.9f), (_e3450.y * 0.6f)));
                            let _e3457 = dirt_uv;
                            let _e3460 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3457 * 2.5f));
                            dpat = _e3460;
                            let _e3462 = inst_dd;
                            let _e3464 = frame;
                            has_car_dirt = (!(_e3462) && ((u32((max(_e3464.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3482 = has_car_dirt;
                            let _e3483 = flags;
                            let _e3488 = klass;
                            let _e3491 = klass;
                            if (((_e3482 && ((_e3483 & kFlagNoSlot0_) == 0u)) && (_e3488 != kRim)) && (_e3491 != kCarbon)) {
                                {
                                    let _e3494 = v_uv0_1;
                                    let _e3495 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3494);
                                    dmsk = _e3495;
                                    let _e3497 = dmsk;
                                    let _e3499 = dmsk;
                                    let _e3501 = dmsk;
                                    m_1 = clamp(max(_e3497.x, max(_e3499.y, _e3501.w)), 0.05f, 1f);
                                    let _e3508 = body_dirt_v;
                                    let _e3511 = low_mask;
                                    let _e3514 = m_1;
                                    dirt = clamp(((_e3508 * mix(0.45f, 1.05f, _e3511)) * _e3514), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3519 = dirt_uv;
                                    let _e3522 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3519 * 1.2f));
                                    dmsk_1 = _e3522;
                                    let _e3524 = dmsk_1;
                                    let _e3526 = dmsk_1;
                                    m_1 = clamp(max(_e3524.x, _e3526.w), 0.15f, 1f);
                                    let _e3532 = body_dirt_v;
                                    let _e3533 = low_mask;
                                    let _e3539 = m_1;
                                    dirt = clamp(((_e3532 * ((_e3533 * 0.85f) + 0.2f)) * _e3539), 0f, 0.88f);
                                }
                            }
                            let _e3548 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3548.xyz * 0.45f), vec3(0.65f));
                            let _e3556 = base;
                            let _e3557 = mud_col;
                            let _e3558 = dirt;
                            base = mix(_e3556, _e3557, vec3(_e3558));
                            let _e3561 = gloss;
                            let _e3563 = dirt;
                            gloss = mix(_e3561, 0.08f, (_e3563 * 0.92f));
                            let _e3567 = metal;
                            let _e3569 = dirt;
                            metal = mix(_e3567, 0f, (_e3569 * 0.95f));
                            let _e3573 = coat_mask;
                            let _e3575 = dirt;
                            coat_mask = (_e3573 * (1f - (_e3575 * 0.95f)));
                        }
                    }
                }
            }
            let _e3582 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3582);
            let _e3585 = klass;
            let _e3587 = klass;
            let _e3590 = klass;
            let _e3592 = submat;
            if (((_e3585 == kInterior) || (_e3587 == kGauge)) || ((_e3590 == kChrome) && (_e3592 == 24u))) {
                let _e3597 = occlusion;
                occlusion = (_e3597 * 0.72f);
            }
            let _e3600 = frame;
            let _e3607 = safe_unit(_e3600.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e3607;
            let _e3609 = view;
            let _e3610 = key;
            let _e3611 = safe_half_vec(_e3609, _e3610);
            h_6 = _e3611;
            let _e3613 = n_6;
            let _e3614 = h_6;
            nh_3 = clamp(dot(_e3613, _e3614), 0f, 1f);
            let _e3620 = n_6;
            let _e3621 = key;
            ndl = clamp(dot(_e3620, _e3621), 0f, 1f);
            let _e3641 = occlusion;
            occ_refl = _e3641;
            let _e3648 = frame;
            if (kDriveMode || (_e3648.drive.w > 0.5f)) {
                {
                    let _e3654 = frame;
                    let _e3657 = frame;
                    if (dot(_e3654.drive.xyz, _e3657.drive.xyz) > 0.000001f) {
                        let _e3663 = frame;
                        local_116 = normalize(_e3663.drive.xyz);
                    } else {
                        local_116 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e3672 = local_116;
                    up_3 = _e3672;
                    let _e3673 = frame;
                    if (_e3673.car_sun_color.w >= 0f) {
                        let _e3678 = frame;
                        local_118 = _e3678.car_sun_color.xyz;
                    } else {
                        let _e3681 = frame;
                        if (_e3681.sun_color.w >= 0f) {
                            let _e3686 = frame;
                            local_117 = (_e3686.sun_color.xyz * 0.48f);
                        } else {
                            local_117 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3702 = local_117;
                        local_118 = _e3702;
                    }
                    let _e3704 = local_118;
                    sun_col_1 = _e3704;
                    let _e3706 = frame;
                    if (_e3706.sun_color.w >= 0f) {
                        let _e3711 = frame;
                        local_119 = _e3711.car_light_top.xyz;
                    } else {
                        local_119 = kSkyColour;
                    }
                    let _e3715 = local_119;
                    sky_col = _e3715;
                    let _e3717 = frame;
                    if (_e3717.sun_color.w >= 0f) {
                        let _e3722 = frame;
                        local_120 = _e3722.car_light_bot.xyz;
                    } else {
                        local_120 = kGroundColour;
                    }
                    let _e3726 = local_120;
                    gnd_col_1 = _e3726;
                    let _e3728 = gnd_col_1;
                    if (dot(_e3728, vec3(1f)) < 0.02f) {
                        {
                            let _e3734 = frame;
                            if (_e3734.sun_color.w >= 0f) {
                                let _e3739 = frame;
                                local_121 = _e3739.ground_color.xyz;
                            } else {
                                local_121 = kGroundColour;
                            }
                            let _e3743 = local_121;
                            world_gnd = _e3743;
                            let _e3745 = world_gnd;
                            let _e3748 = sky_col;
                            gnd_col_1 = max((_e3745 * 0.45f), (_e3748 * 0.16f));
                        }
                    }
                    let _e3752 = frame;
                    if (_e3752.sun_color.w >= 0f) {
                        let _e3757 = frame;
                        local_122 = clamp(_e3757.sun_color.w, 0f, 1f);
                    } else {
                        let _e3763 = frame;
                        local_122 = clamp(_e3763.shadow.z, 0f, 1f);
                    }
                    let _e3770 = local_122;
                    shadow_scale = _e3770;
                    let _e3772 = kIsInstPass;
                    let _e3773 = kIsGlassBlend;
                    let _e3775 = flags;
                    fast_car_sh = (_e3772 || ((kMobileFast && _e3773) && ((_e3775 & kFlagInstanced) != 0u)));
                    let _e3782 = shadow_scale;
                    let _e3785 = ndl;
                    if ((_e3782 > 0.001f) && (_e3785 > 0f)) {
                        let _e3789 = v_position_1;
                        let _e3790 = n_geom;
                        let _e3791 = fast_car_sh;
                        let _e3792 = drive_shadow(_e3789, _e3790, _e3791);
                        local_123 = _e3792;
                    } else {
                        local_123 = 1f;
                    }
                    let _e3795 = local_123;
                    raw_lit = _e3795;
                    let _e3799 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3799);
                    let _e3804 = raw_lit;
                    let _e3805 = term_w;
                    let _e3807 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3804, _e3805), _e3807);
                    let _e3809 = frame;
                    if (_e3809.sun_color.w >= 0f) {
                        let _e3814 = frame;
                        local_124 = max(_e3814.car_light_top.w, 0.01f);
                    } else {
                        local_124 = 1f;
                    }
                    let _e3821 = local_124;
                    ibl_amb = _e3821;
                    let _e3824 = lit_2;
                    let _e3826 = shadow_scale;
                    let _e3828 = shadow_ambient_tint(((1f - _e3824) * _e3826));
                    sh_amb_tint = _e3828;
                    let _e3830 = sun_col_1;
                    let _e3831 = ndl;
                    let _e3833 = lit_2;
                    let _e3837 = occlusion;
                    let _e3840 = gnd_col_1;
                    let _e3841 = sky_col;
                    let _e3844 = n_6;
                    let _e3845 = up_3;
                    let _e3851 = ibl_amb;
                    let _e3853 = occlusion;
                    let _e3855 = sh_amb_tint;
                    diffuse_light = ((((_e3830 * _e3831) * _e3833) * mix(0.6f, 1f, _e3837)) + (((mix(_e3840, _e3841, vec3((0.5f + (0.5f * dot(_e3844, _e3845))))) * _e3851) * _e3853) * _e3855));
                    let _e3858 = kIsGlassBlend;
                    let _e3860 = flags;
                    skip_inst_glass_lights = ((kMobileFast && _e3858) && ((_e3860 & kFlagInstanced) != 0u));
                    if kMobileFast {
                        let _e3866 = kIsInstPass;
                        if _e3866 {
                            local_125 = 2i;
                        } else {
                            local_125 = 4i;
                        }
                        let _e3870 = local_125;
                        local_126 = _e3870;
                    } else {
                        local_126 = 24i;
                    }
                    let _e3873 = local_126;
                    hl_cap = _e3873;
                    let _e3875 = headlights;
                    let _e3881 = hl_cap;
                    hl_count = min(i32((_e3875.count_night.x + 0.5f)), _e3881);
                    let _e3884 = headlights;
                    hl_night = _e3884.count_night.y;
                    let _e3889 = skip_inst_glass_lights;
                    let _e3892 = hl_count;
                    let _e3896 = hl_night;
                    if kMobileFast {
                        local_127 = 0.02f;
                    } else {
                        local_127 = 0.004f;
                    }
                    let _e3900 = local_127;
                    let _e3904 = kIsInstPass;
                    let _e3907 = eye_dist;
                    if ((((!(kCarDayOnly) && !(_e3889)) && (_e3892 > 0i)) && (_e3896 > _e3900)) && ((!(kMobileFast) || !(_e3904)) || (_e3907 < 36f))) {
                        {
                            loop {
                                let _e3917 = i_3;
                                let _e3918 = hl_count;
                                if !((_e3917 < _e3918)) {
                                    break;
                                }
                                {
                                    let _e3924 = i_3;
                                    let _e3927 = headlights.beams[_e3924];
                                    origin = _e3927.origin_range.xyz;
                                    let _e3931 = i_3;
                                    let _e3934 = headlights.beams[_e3931];
                                    range = _e3934.origin_range.w;
                                    let _e3938 = v_position_1;
                                    let _e3939 = origin;
                                    to_p = (_e3938 - _e3939);
                                    let _e3942 = to_p;
                                    let _e3943 = to_p;
                                    d2_1 = dot(_e3942, _e3943);
                                    let _e3946 = d2_1;
                                    let _e3947 = range;
                                    let _e3948 = range;
                                    let _e3951 = d2_1;
                                    if ((_e3946 >= (_e3947 * _e3948)) || (_e3951 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3955 = i_3;
                                    let _e3958 = headlights.beams[_e3955];
                                    bdir = _e3958.dir_power.xyz;
                                    let _e3962 = to_p;
                                    let _e3963 = bdir;
                                    if (dot(_e3962, _e3963) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3967 = i_3;
                                    let _e3970 = headlights.beams[_e3967];
                                    let _e3972 = v_position_1;
                                    c_10 = (_e3970.proj * vec4<f32>(_e3972.x, _e3972.y, _e3972.z, 1f));
                                    let _e3980 = c_10;
                                    if (_e3980.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3984 = c_10;
                                    let _e3986 = c_10;
                                    buv = (((_e3984.xy / vec2(_e3986.w)) * 0.5f) + vec2(0.5f));
                                    let _e3996 = buv;
                                    let _e4000 = buv;
                                    let _e4005 = buv;
                                    let _e4010 = buv;
                                    if ((((_e3996.x <= 0f) || (_e4000.x >= 1f)) || (_e4005.y <= 0f)) || (_e4010.y >= 1f)) {
                                        continue;
                                    }
                                    let _e4015 = buv;
                                    let _e4016 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4015);
                                    ck = _e4016;
                                    let _e4018 = ck;
                                    let _e4020 = ck;
                                    let _e4023 = ck;
                                    let _e4026 = ck;
                                    pattern = (max(max(_e4018.x, _e4020.y), _e4023.z) * max(_e4026.w, 0.25f));
                                    let _e4032 = d2_1;
                                    dist = sqrt(_e4032);
                                    let _e4036 = dist;
                                    let _e4037 = range;
                                    att = pow(clamp(f32((1f - (_e4036 / _e4037))), 0f, 1f), 1.45f);
                                    let _e4049 = buv;
                                    let _e4056 = buv;
                                    let _e4064 = buv;
                                    let _e4072 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4049.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4056.x)))) * smoothstep(0f, 0.08f, f32(_e4064.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4072.y))));
                                    let _e4079 = n_6;
                                    let _e4080 = to_p;
                                    let _e4082 = dist;
                                    facing = max(dot(_e4079, vec3<f32>((-(_e4080) / vec3(_e4082)))), 0f);
                                    let _e4090 = hl_sum;
                                    let _e4091 = i_3;
                                    let _e4094 = headlights.beams[_e4091];
                                    let _e4097 = pattern;
                                    let _e4099 = att;
                                    let _e4101 = edge_1;
                                    let _e4103 = facing;
                                    let _e4105 = i_3;
                                    let _e4108 = headlights.beams[_e4105];
                                    hl_sum = (_e4090 + (((((_e4094.color.xyz * _e4097) * _e4099) * _e4101) * _e4103) * _e4108.dir_power.w));
                                }
                                continuing {
                                    let _e3921 = i_3;
                                    i_3 = (_e3921 + 1i);
                                }
                            }
                            let _e4113 = diffuse_light;
                            let _e4114 = hl_sum;
                            let _e4115 = hl_night;
                            diffuse_light = (_e4113 + ((_e4114 * _e4115) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_128 = 2i;
                    } else {
                        local_128 = 6i;
                    }
                    let _e4123 = local_128;
                    dyn_cap = _e4123;
                    let _e4125 = frame;
                    let _e4132 = dyn_cap;
                    dyn_count = clamp(i32((_e4125.dyn_light_meta.x + 0.5f)), 0i, _e4132);
                    let _e4136 = skip_inst_glass_lights;
                    let _e4139 = dyn_count;
                    if ((!(kCarDayOnly) && !(_e4136)) && (_e4139 > 0i)) {
                        {
                            let _e4148 = gloss;
                            std_pow = mix(12f, 220f, _e4148);
                            loop {
                                let _e4153 = i_4;
                                let _e4154 = dyn_count;
                                if !((_e4153 < _e4154)) {
                                    break;
                                }
                                {
                                    let _e4160 = i_4;
                                    let _e4163 = frame.dyn_light_pos[_e4160];
                                    lpos = _e4163.xyz;
                                    let _e4166 = i_4;
                                    let _e4169 = frame.dyn_light_pos[_e4166];
                                    radius_1 = max(_e4169.w, 0.5f);
                                    let _e4174 = lpos;
                                    let _e4175 = v_position_1;
                                    to_l = (_e4174 - _e4175);
                                    let _e4178 = to_l;
                                    let _e4179 = to_l;
                                    d2_2 = dot(_e4178, _e4179);
                                    let _e4182 = radius_1;
                                    let _e4183 = radius_1;
                                    r2_ = (_e4182 * _e4183);
                                    let _e4186 = d2_2;
                                    let _e4187 = r2_;
                                    let _e4189 = d2_2;
                                    if ((_e4186 >= _e4187) || (_e4189 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4193 = d2_2;
                                    dist_1 = sqrt(_e4193);
                                    let _e4196 = to_l;
                                    let _e4197 = dist_1;
                                    L = vec3<f32>((_e4196 / vec3(_e4197)));
                                    let _e4202 = n_6;
                                    let _e4203 = L;
                                    ndl_l = max(dot(_e4202, _e4203), 0f);
                                    let _e4208 = ndl_l;
                                    if (_e4208 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4211 = d2_2;
                                    let _e4212 = r2_;
                                    ratio = f32((_e4211 / _e4212));
                                    let _e4217 = ratio;
                                    let _e4218 = ratio;
                                    win = clamp((1f - (_e4217 * _e4218)), 0f, 1f);
                                    let _e4225 = win;
                                    let _e4226 = win;
                                    let _e4230 = d2_2;
                                    att_1 = ((_e4225 * _e4226) / f32((1f + (0.28f * _e4230))));
                                    let _e4236 = i_4;
                                    let _e4239 = frame.dyn_light_col[_e4236];
                                    let _e4241 = att_1;
                                    lcol = (_e4239.xyz * _e4241);
                                    let _e4244 = i_4;
                                    let _e4247 = frame.dyn_light_col[_e4244];
                                    spec_s = max(_e4247.w, 0f);
                                    let _e4252 = dyn_diff;
                                    let _e4253 = lcol;
                                    let _e4254 = ndl_l;
                                    dyn_diff = (_e4252 + (_e4253 * _e4254));
                                    if !(kMobileFast) {
                                        {
                                            let _e4258 = L;
                                            let _e4259 = view;
                                            let _e4260 = safe_half_vec(_e4258, _e4259);
                                            H_l = _e4260;
                                            let _e4262 = n_6;
                                            let _e4263 = H_l;
                                            nh_l = clamp(dot(_e4262, _e4263), 0f, 1f);
                                            let _e4269 = dyn_spec_coat;
                                            let _e4270 = lcol;
                                            let _e4271 = nh_l;
                                            let _e4273 = ggx_d(_e4271, 0.09f);
                                            let _e4277 = ndl_l;
                                            let _e4279 = spec_s;
                                            dyn_spec_coat = (_e4269 + (((_e4270 * (_e4273 * 0.045f)) * _e4277) * _e4279));
                                            let _e4282 = dyn_spec_std;
                                            let _e4283 = lcol;
                                            let _e4284 = nh_l;
                                            let _e4285 = std_pow;
                                            let _e4286 = safe_spec_pow(_e4284, _e4285);
                                            let _e4289 = std_pow;
                                            let _e4295 = ndl_l;
                                            let _e4297 = gloss;
                                            let _e4299 = spec_s;
                                            dyn_spec_std = (_e4282 + (((((_e4283 * f32(_e4286)) * ((_e4289 + 8f) * 0.035f)) * _e4295) * _e4297) * _e4299));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4157 = i_4;
                                    i_4 = (_e4157 + 1i);
                                }
                            }
                            let _e4302 = diffuse_light;
                            let _e4303 = dyn_diff;
                            diffuse_light = (_e4302 + _e4303);
                        }
                    }
                    let _e4305 = sun_col_1;
                    direct_col = _e4305;
                    let _e4306 = klass;
                    let _e4308 = submat;
                    if ((_e4306 == kChrome) && (_e4308 != 24u)) {
                        local_129 = 0.5f;
                    } else {
                        local_129 = 0.3f;
                    }
                    let _e4315 = local_129;
                    damp = _e4315;
                    let _e4317 = occlusion;
                    let _e4318 = damp;
                    let _e4320 = lit_2;
                    occ_refl = (_e4317 * mix(_e4318, 1f, _e4320));
                }
            } else {
                {
                    let _e4323 = frame;
                    fill = normalize(_e4323.fill_light.xyz);
                    let _e4328 = n_6;
                    let _e4330 = env(_e4328, 6f);
                    let _e4331 = frame;
                    let _e4335 = occlusion;
                    let _e4337 = frame;
                    let _e4340 = ndl;
                    let _e4344 = occlusion;
                    let _e4347 = frame;
                    let _e4350 = n_6;
                    let _e4351 = fill;
                    let _e4356 = occlusion;
                    let _e4359 = frame;
                    diffuse_light = (((_e4330 * _e4331.tint_light.xyz) * _e4335) + ((((_e4337.key_light.w * _e4340) * mix(0.5f, 1f, _e4344)) + ((_e4347.fill_light.w * max(dot(_e4350, _e4351), 0f)) * _e4356)) * _e4359.tint_light.xyz));
                    let _e4364 = frame;
                    let _e4367 = frame;
                    direct_col = (_e4364.key_light.w * _e4367.tint_light.xyz);
                }
            }
            let _e4374 = flags;
            if ((kCarPassMode == 0i) && ((_e4374 & kFlagMirror) != 0u)) {
                {
                    let _e4379 = frame;
                    let _e4384 = draw;
                    let _e4390 = draw;
                    if (((_e4379.shadow_far_bias.w > 0.5f) && (_e4384.uv1_.y > 0f)) && (_e4390.uv1_.w > 0f)) {
                        {
                            let _e4400 = submat;
                            if (_e4400 == 10u) {
                                {
                                    u_lo = 0.004f;
                                    u_hi = 0.329f;
                                }
                            } else {
                                let _e4405 = submat;
                                if (_e4405 == 12u) {
                                    {
                                        u_lo = 0.671f;
                                        u_hi = 0.996f;
                                    }
                                }
                            }
                            let _e4410 = draw;
                            mir_mode = u32((max(_e4410.params.w, 0f) + 0.5f));
                            let _e4423 = mir_mode;
                            if ((_e4423 & 1u) != 0u) {
                                {
                                    let _e4428 = v_uv0_1;
                                    let _e4430 = draw;
                                    let _e4434 = draw;
                                    u_loc = clamp(((_e4428.x - _e4430.uv1_.x) * _e4434.uv1_.y), 0f, 1f);
                                    let _e4441 = mir_mode;
                                    if ((_e4441 & 2u) != 0u) {
                                        let _e4447 = u_loc;
                                        u_loc = (1f - _e4447);
                                    }
                                    let _e4449 = v_uv0_1;
                                    let _e4451 = draw;
                                    let _e4455 = draw;
                                    v_loc = clamp(((_e4449.y - _e4451.uv1_.z) * _e4455.uv1_.w), 0f, 1f);
                                    let _e4462 = mir_mode;
                                    if ((_e4462 & 4u) != 0u) {
                                        let _e4468 = v_loc;
                                        v_loc = (1f - _e4468);
                                    }
                                }
                            } else {
                                {
                                    let _e4470 = v_position_1;
                                    let _e4472 = draw;
                                    let _e4476 = draw;
                                    u_loc = clamp(((_e4470.x - _e4472.uv1_.x) * _e4476.uv1_.y), 0f, 1f);
                                    let _e4484 = v_position_1;
                                    let _e4486 = draw;
                                    let _e4490 = draw;
                                    v_loc = clamp((1f - ((_e4484.y - _e4486.uv1_.z) * _e4490.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4498 = u_lo;
                            let _e4499 = u_hi;
                            let _e4501 = u_loc;
                            let _e4504 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4498, _e4499, (1f - _e4501)), clamp(_e4504, 0.01f, 0.99f));
                            let _e4510 = muv_3;
                            let _e4511 = textureSample(mirror_map_tex, mirror_map_smp, _e4510);
                            colour_2 = (_e4511.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4515 = r;
                            let _e4517 = env(_e4515, 0.25f);
                            colour_2 = (_e4517 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4521 = kAllowOpaqueMats;
                let _e4522 = is_clearcoat;
                if (_e4521 && _e4522) {
                    {
                        let _e4524 = coat_uses_smooth_normal;
                        if _e4524 {
                            let _e4525 = n_smooth;
                            local_130 = _e4525;
                        } else {
                            let _e4526 = n_6;
                            local_130 = _e4526;
                        }
                        let _e4528 = local_130;
                        n_coat = _e4528;
                        let _e4532 = kIsInstPass;
                        let _e4535 = coat_uses_smooth_normal;
                        let _e4538 = frame;
                        let _e4544 = eye_dist;
                        let _e4548 = coat_mask;
                        if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e4532)) && !(_e4535)) && (_e4538.phase_b_params.x > 0.5f)) && (_e4544 < 4f)) && (_e4548 > 0.05f)) {
                            {
                                let _e4555 = eye_dist;
                                let _e4558 = coat_mask;
                                peel_fade = ((1f - smoothstep(1.8f, 4f, _e4555)) * _e4558);
                                let _e4561 = n_6;
                                an_p = abs(_e4561);
                                let _e4564 = an_p;
                                let _e4566 = an_p;
                                let _e4569 = an_p;
                                let _e4571 = an_p;
                                if ((_e4564.y >= _e4566.x) && (_e4569.y >= _e4571.z)) {
                                    let _e4575 = v_local_pos_1;
                                    local_132 = _e4575.xz;
                                } else {
                                    let _e4577 = an_p;
                                    let _e4579 = an_p;
                                    if (_e4577.x >= _e4579.z) {
                                        let _e4582 = v_local_pos_1;
                                        local_131 = _e4582.zy;
                                    } else {
                                        let _e4584 = v_local_pos_1;
                                        local_131 = _e4584.xy;
                                    }
                                    let _e4587 = local_131;
                                    local_132 = _e4587;
                                }
                                let _e4589 = local_132;
                                puv = _e4589;
                                let _e4591 = puv;
                                gp_1 = (_e4591 * 115f);
                                let _e4595 = gp_1;
                                let _e4596 = vnoise(_e4595);
                                p0_ = _e4596;
                                let _e4598 = gp_1;
                                let _e4603 = vnoise((_e4598 + vec2<f32>(0.35f, 0f)));
                                let _e4604 = p0_;
                                let _e4606 = gp_1;
                                let _e4611 = vnoise((_e4606 + vec2<f32>(0f, 0.35f)));
                                let _e4612 = p0_;
                                g_peel = vec2<f32>((_e4603 - _e4604), (_e4611 - _e4612));
                                let _e4616 = n_6;
                                let _e4617 = T_frame;
                                let _e4618 = g_peel;
                                let _e4621 = B_frame;
                                let _e4622 = g_peel;
                                let _e4627 = peel_fade;
                                n_coat = normalize((_e4616 + (((_e4617 * _e4618.x) + (_e4621 * _e4622.y)) * (0.045f * _e4627))));
                            }
                        }
                        let _e4632 = view;
                        let _e4634 = n_coat;
                        r_coat = reflect(-(_e4632), _e4634);
                        let _e4637 = n_coat;
                        let _e4638 = view;
                        nv_c = clamp(dot(_e4637, _e4638), 0f, 1f);
                        let _e4644 = n_coat;
                        let _e4645 = key;
                        nl_c = clamp(dot(_e4644, _e4645), 0f, 1f);
                        let _e4651 = n_coat;
                        let _e4652 = h_6;
                        nh_c = clamp(dot(_e4651, _e4652), 0f, 1f);
                        let _e4658 = kIsInstPass;
                        let _e4659 = flags;
                        is_inst = (_e4658 || ((_e4659 & kFlagInstanced) != 0u));
                        let _e4671 = klass;
                        if (_e4671 == kCarbon) {
                            {
                                p_fidx = 1.95f;
                                let _e4674 = submat;
                                if (_e4674 == 25u) {
                                    local_133 = 0.25f;
                                } else {
                                    local_133 = 0.85f;
                                }
                                let _e4680 = local_133;
                                p_fscl = _e4680;
                                p_cube = 1f;
                            }
                        } else {
                            let _e4682 = is_inst;
                            if !(_e4682) {
                                {
                                    let _e4684 = frame;
                                    p_fidx = clamp(_e4684.paint_shader_a.x, 1f, 5f);
                                    let _e4690 = frame;
                                    p_fscl = clamp(_e4690.paint_shader_a.y, 0f, 1.5f);
                                    let _e4696 = frame;
                                    p_cube = clamp(_e4696.paint_shader_a.z, 0f, 2f);
                                }
                            }
                        }
                        let _e4702 = klass;
                        let _e4704 = p_fidx;
                        let _e4707 = p_fscl;
                        is_factory_matte = ((_e4702 != kCarbon) && ((_e4704 <= 1.25f) && (_e4707 <= 0.3f)));
                        let _e4712 = p_fidx;
                        let _e4715 = p_fidx;
                        f0_ratio = ((_e4712 - 1f) / (_e4715 + 1f));
                        let _e4720 = f0_ratio;
                        let _e4721 = f0_ratio;
                        let _e4723 = is_factory_matte;
                        if _e4723 {
                            local_134 = 0.004f;
                        } else {
                            local_134 = 0.02f;
                        }
                        let _e4727 = local_134;
                        F0_coat = clamp((_e4720 * _e4721), _e4727, 0.35f);
                        let _e4732 = nv_c;
                        omv_c = (1f - _e4732);
                        let _e4735 = omv_c;
                        let _e4736 = omv_c;
                        omv_c2_ = (_e4735 * _e4736);
                        let _e4740 = nl_c;
                        oml_c = (1f - _e4740);
                        let _e4743 = oml_c;
                        let _e4744 = oml_c;
                        oml_c2_ = (_e4743 * _e4744);
                        let _e4747 = F0_coat;
                        let _e4749 = F0_coat;
                        let _e4751 = p_fscl;
                        let _e4753 = omv_c2_;
                        let _e4754 = omv_c2_;
                        let _e4756 = omv_c;
                        let _e4760 = F0_coat;
                        let _e4763 = coat_mask;
                        F_coat_v = (clamp((_e4747 + (((1f - _e4749) * _e4751) * ((_e4753 * _e4754) * _e4756))), _e4760, 0.9f) * _e4763);
                        let _e4766 = F0_coat;
                        let _e4768 = F0_coat;
                        let _e4770 = p_fscl;
                        let _e4772 = oml_c2_;
                        let _e4773 = oml_c2_;
                        let _e4775 = oml_c;
                        let _e4779 = F0_coat;
                        let _e4782 = coat_mask;
                        F_coat_l = (clamp((_e4766 + (((1f - _e4768) * _e4770) * ((_e4772 * _e4773) * _e4775))), _e4779, 0.9f) * _e4782);
                        let _e4785 = frame;
                        if (kDriveMode || (_e4785.drive.w > 0.5f)) {
                            local_135 = 0.58f;
                        } else {
                            local_135 = 0.72f;
                        }
                        let _e4794 = local_135;
                        let _e4795 = is_factory_matte;
                        if _e4795 {
                            let _e4798 = p_fscl;
                            local_136 = mix(0.18f, 0.65f, clamp((_e4798 / 0.3f), 0f, 1f));
                        } else {
                            local_136 = 1f;
                        }
                        let _e4807 = local_136;
                        coat_env_scale = (_e4794 * _e4807);
                        let _e4810 = is_factory_matte;
                        if _e4810 {
                            local_138 = 3.8f;
                        } else {
                            let _e4812 = klass;
                            let _e4814 = submat;
                            if ((_e4812 == kCarbon) && (_e4814 == 25u)) {
                                local_137 = 2.2f;
                            } else {
                                local_137 = 0.65f;
                            }
                            let _e4821 = local_137;
                            local_138 = _e4821;
                        }
                        let _e4823 = local_138;
                        coat_env_lod = _e4823;
                        let _e4825 = r_coat;
                        let _e4826 = coat_env_lod;
                        let _e4827 = env(_e4825, _e4826);
                        let _e4828 = frame;
                        let _e4832 = occ_refl;
                        let _e4834 = coat_env_scale;
                        coat_refl = (((_e4827 * _e4828.reflect_tint.xyz) * _e4832) * _e4834);
                        let _e4837 = is_factory_matte;
                        if _e4837 {
                            local_140 = 0.32f;
                        } else {
                            let _e4839 = klass;
                            let _e4841 = submat;
                            if ((_e4839 == kCarbon) && (_e4841 == 25u)) {
                                local_139 = 0.16f;
                            } else {
                                local_139 = 0.065f;
                            }
                            let _e4848 = local_139;
                            local_140 = _e4848;
                        }
                        let _e4850 = local_140;
                        coat_rough = _e4850;
                        let _e4852 = p_fscl;
                        coat_spec_scale = clamp(_e4852, 0f, 1f);
                        let _e4857 = nh_c;
                        let _e4858 = coat_rough;
                        let _e4859 = ggx_d(_e4857, _e4858);
                        let _e4863 = coat_spec_scale;
                        coat_ggx = ((f32(_e4859) * 0.022f) * _e4863);
                        let _e4866 = is_inst;
                        let _e4868 = klass;
                        let _e4871 = frame;
                        if ((!(_e4866) && (_e4868 != kCarbon)) && (_e4871.paint_shader_a.w > 0.001f)) {
                            let _e4877 = nh_c;
                            let _e4878 = frame;
                            let _e4884 = safe_spec_pow(_e4877, clamp(_e4878.paint_shader_d.z, 8f, 256f));
                            let _e4886 = frame;
                            local_141 = ((f32(_e4884) * _e4886.paint_shader_a.w) * 0.35f);
                        } else {
                            local_141 = 0f;
                        }
                        let _e4894 = local_141;
                        xml_spec1_ = _e4894;
                        let _e4896 = direct_col;
                        let _e4897 = coat_ggx;
                        let _e4898 = xml_spec1_;
                        let _e4901 = nl_c;
                        let _e4903 = lit_2;
                        let _e4905 = dyn_spec_coat;
                        let _e4906 = coat_spec_scale;
                        let _e4909 = coat_mask;
                        coat_spec = (((((_e4896 * (_e4897 + _e4898)) * _e4901) * _e4903) + (_e4905 * _e4906)) * _e4909);
                        let _e4913 = F_coat_v;
                        let _e4916 = F_coat_l;
                        base_atten_direct = ((1f - _e4913) * (1f - _e4916));
                        let _e4921 = F_coat_v;
                        base_atten_ibl = (1f - _e4921);
                        let _e4924 = base;
                        let _e4925 = paint_scale;
                        let _e4927 = diffuse_light;
                        let _e4929 = base_atten_ibl;
                        basecoat = (((_e4924 * _e4925) * _e4927) * _e4929);
                        let _e4932 = paint_metallic;
                        if (_e4932 > 0.01f) {
                            {
                                let _e4935 = coat_uses_smooth_normal;
                                if (kMobileFast && !(_e4935)) {
                                    let _e4938 = coat_refl;
                                    let _e4939 = p_cube;
                                    let _e4940 = coat_env_scale;
                                    local_142 = (_e4938 * (_e4939 / max(_e4940, 0.05f)));
                                } else {
                                    let _e4945 = r;
                                    let _e4947 = env(_e4945, 3.4f);
                                    let _e4948 = frame;
                                    let _e4952 = occ_refl;
                                    let _e4954 = p_cube;
                                    local_142 = (((_e4947 * _e4948.reflect_tint.xyz) * _e4952) * _e4954);
                                }
                                let _e4957 = local_142;
                                met_cube = _e4957;
                                let _e4959 = is_inst;
                                if _e4959 {
                                    local_143 = vec4<f32>(3f, 12f, 2f, 4f);
                                } else {
                                    let _e4965 = frame;
                                    local_143 = _e4965.paint_shader_b;
                                }
                                let _e4968 = local_143;
                                ps_b = _e4968;
                                let _e4970 = ps_b;
                                s2_gain = clamp((_e4970.x / 7f), 0.25f, 2.2f);
                                let _e4979 = ps_b;
                                s2_alpha = clamp((sqrt((2f / max((_e4979.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                let _e4993 = nh_3;
                                let _e4994 = s2_alpha;
                                let _e4995 = ggx_d(_e4993, _e4994);
                                let _e4999 = s2_gain;
                                lobe_mid = ((f32(_e4995) * 0.15f) * _e4999);
                                let _e5004 = is_inst;
                                if !((kMobileFast && _e5004)) {
                                    {
                                        let _e5007 = ps_b;
                                        s3_gain = clamp((_e5007.z / 6f), 0.25f, 2.2f);
                                        let _e5016 = ps_b;
                                        s3_alpha = clamp((sqrt((2f / max((_e5016.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                        let _e5030 = nh_3;
                                        let _e5031 = s3_alpha;
                                        let _e5032 = ggx_d(_e5030, _e5031);
                                        let _e5036 = s3_gain;
                                        lobe_broad = ((f32(_e5032) * 0.24f) * _e5036);
                                    }
                                }
                                let _e5038 = base;
                                flake_tint = mix(_e5038, vec3(0.95f), vec3(0.35f));
                                let _e5045 = basecoat;
                                let _e5046 = base;
                                let _e5047 = met_cube;
                                let _e5051 = paint_metallic;
                                let _e5053 = base_atten_ibl;
                                basecoat = (_e5045 + ((((_e5046 * _e5047) * 0.36f) * _e5051) * _e5053));
                                let _e5056 = basecoat;
                                let _e5057 = base;
                                let _e5058 = direct_col;
                                let _e5060 = lobe_mid;
                                let _e5061 = lobe_broad;
                                let _e5064 = ndl;
                                let _e5066 = lit_2;
                                let _e5068 = paint_metallic;
                                let _e5070 = base_atten_direct;
                                basecoat = (_e5056 + ((((((_e5057 * _e5058) * (_e5060 + _e5061)) * _e5064) * _e5066) * _e5068) * _e5070));
                                let _e5077 = is_inst;
                                let _e5080 = flake_boost;
                                if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5077)) && (_e5080 > 0.01f)) {
                                    {
                                        let _e5084 = v_local_pos_1;
                                        let _e5085 = n_6;
                                        let _e5086 = h_6;
                                        let _e5087 = T_frame;
                                        let _e5088 = B_frame;
                                        let _e5090 = frame;
                                        let _e5093 = eval_multiscale_flake(_e5084, _e5085, _e5086, _e5087, _e5088, 220f, _e5090.phase_b_params.x);
                                        glint = _e5093;
                                        let _e5095 = basecoat;
                                        let _e5096 = flake_tint;
                                        let _e5097 = direct_col;
                                        let _e5099 = glint;
                                        let _e5101 = flake_boost;
                                        let _e5103 = ndl;
                                        let _e5105 = lit_2;
                                        let _e5107 = paint_metallic;
                                        let _e5109 = base_atten_direct;
                                        basecoat = (_e5095 + (((((((_e5096 * _e5097) * _e5099) * _e5101) * _e5103) * _e5105) * _e5107) * _e5109));
                                    }
                                }
                            }
                        }
                        let _e5112 = basecoat;
                        let _e5113 = F_coat_v;
                        let _e5114 = coat_refl;
                        let _e5117 = coat_spec;
                        let _e5119 = emissive;
                        colour_2 = (((_e5112 + (_e5113 * _e5114)) + _e5117) + _e5119);
                    }
                } else {
                    let _e5121 = kAllowOpaqueMats;
                    let _e5122 = kIsInstPass;
                    let _e5126 = klass;
                    let _e5129 = submat;
                    let _e5132 = submat;
                    if (((_e5121 && !((kMobileFast && _e5122))) && (_e5126 == kRim)) && ((_e5129 == 3u) || (_e5132 == 13u))) {
                        {
                            let _e5137 = v_hub_radial_1;
                            let _e5138 = n_6;
                            let _e5139 = v_hub_radial_1;
                            let _e5140 = n_6;
                            rad_v = (_e5137 - (_e5138 * dot(_e5139, _e5140)));
                            let _e5145 = rad_v;
                            rlen = length(_e5145);
                            let _e5148 = rlen;
                            if (_e5148 > 0.0001f) {
                                let _e5151 = rad_v;
                                let _e5152 = rlen;
                                local_144 = (_e5151 / vec3(_e5152));
                            } else {
                                let _e5155 = T_frame;
                                local_144 = _e5155;
                            }
                            let _e5157 = local_144;
                            R_axis = _e5157;
                            let _e5159 = n_6;
                            let _e5160 = R_axis;
                            T_axis = normalize(cross(_e5159, _e5160));
                            let _e5164 = n_6;
                            let _e5165 = h_6;
                            let _e5166 = T_axis;
                            let _e5167 = R_axis;
                            let _e5170 = aniso_ggx_d(_e5164, _e5165, _e5166, _e5167, 0.09f, 0.45f);
                            d_aniso = _e5170;
                            let _e5174 = base;
                            let _e5177 = metal;
                            rotor_f0_ = mix(vec3(0.04f), (_e5174 * 1.15f), vec3(_e5177));
                            let _e5182 = nv;
                            omv_rot = (1f - _e5182);
                            let _e5185 = omv_rot;
                            let _e5186 = omv_rot;
                            omv_rot2_ = (_e5185 * _e5186);
                            let _e5189 = rotor_f0_;
                            let _e5192 = rotor_f0_;
                            let _e5194 = omv_rot2_;
                            let _e5195 = omv_rot2_;
                            let _e5197 = omv_rot;
                            rotor_f = (_e5189 + ((vec3(1f) - _e5192) * ((_e5194 * _e5195) * _e5197)));
                            let _e5202 = direct_col;
                            let _e5203 = rotor_f;
                            let _e5205 = d_aniso;
                            let _e5209 = ndl;
                            let _e5211 = lit_2;
                            let _e5213 = dyn_spec_std;
                            aniso_spec = (((((_e5202 * _e5203) * (_e5205 * 0.18f)) * _e5209) * _e5211) + (_e5213 * 0.45f));
                            let _e5221 = kIsInstPass;
                            if !(_e5221) {
                                {
                                    let _e5225 = flags;
                                    if ((_e5225 & kFlagInstanced) == 0u) {
                                        {
                                            let _e5229 = v_local_pos_1;
                                            disc_r = length(_e5229.yz);
                                            let _e5233 = draw;
                                            let _e5238 = draw;
                                            if ((_e5233.params.w >= 0.08f) && (_e5238.params.w <= 0.3f)) {
                                                let _e5244 = draw;
                                                local_145 = _e5244.params.w;
                                            } else {
                                                local_145 = 0.175f;
                                            }
                                            let _e5249 = local_145;
                                            rotor_r = _e5249;
                                            let _e5251 = rotor_r;
                                            let _e5254 = rotor_r;
                                            let _e5257 = disc_r;
                                            let _e5260 = rotor_r;
                                            let _e5263 = rotor_r;
                                            let _e5266 = disc_r;
                                            pad_ring = (smoothstep((_e5251 * 0.42f), (_e5254 * 0.64f), _e5257) * (1f - smoothstep((_e5260 * 0.94f), (_e5263 * 1.18f), _e5266)));
                                            let _e5271 = submat;
                                            let _e5274 = v_position_1;
                                            is_rear_rotor = ((_e5271 == 13u) || (_e5274.z > 0.15f));
                                            let _e5280 = frame;
                                            let _e5283 = frame;
                                            front_h = max(_e5280.dyn_light_meta.y, _e5283.phase_b_params.y);
                                            let _e5288 = frame;
                                            let _e5293 = frame;
                                            if ((_e5288.dyn_light_meta.y > 0.0001f) || (_e5293.dyn_light_meta.z > 0.0001f)) {
                                                let _e5299 = frame;
                                                local_146 = _e5299.dyn_light_meta.z;
                                            } else {
                                                let _e5302 = frame;
                                                local_146 = (_e5302.phase_b_params.y * 0.4286f);
                                            }
                                            let _e5308 = local_146;
                                            rear_h = _e5308;
                                            let _e5310 = is_rear_rotor;
                                            if _e5310 {
                                                let _e5311 = rear_h;
                                                local_147 = _e5311;
                                            } else {
                                                let _e5312 = front_h;
                                                local_147 = _e5312;
                                            }
                                            let _e5314 = local_147;
                                            rotor_heat = _e5314;
                                            let _e5315 = rotor_heat;
                                            let _e5316 = blackbody_rotor_rgb(_e5315);
                                            let _e5317 = pad_ring;
                                            thermal_glow = (_e5316 * _e5317);
                                        }
                                    }
                                }
                            }
                            let _e5319 = r;
                            let _e5321 = gloss;
                            let _e5325 = env(_e5319, ((1f - _e5321) * 6f));
                            let _e5326 = frame;
                            let _e5330 = occ_refl;
                            reflection = ((_e5325 * _e5326.reflect_tint.xyz) * _e5330);
                            let _e5333 = base;
                            let _e5335 = metal;
                            let _e5338 = diffuse_light;
                            let _e5340 = rotor_f;
                            let _e5341 = reflection;
                            let _e5346 = aniso_spec;
                            let _e5348 = thermal_glow;
                            let _e5350 = emissive;
                            colour_2 = ((((((_e5333 * (1f - _e5335)) * _e5338) + ((_e5340 * _e5341) * 0.85f)) + _e5346) + _e5348) + _e5350);
                        }
                    } else {
                        {
                            let _e5353 = nv;
                            omv_std = (1f - _e5353);
                            let _e5356 = omv_std;
                            let _e5357 = omv_std;
                            omv_std2_ = (_e5356 * _e5357);
                            let _e5360 = reflectivity;
                            let _e5361 = gloss;
                            let _e5362 = reflectivity;
                            let _e5364 = reflectivity;
                            let _e5366 = omv_std2_;
                            let _e5367 = omv_std2_;
                            let _e5369 = omv_std;
                            fresnel = (_e5360 + ((max(_e5361, _e5362) - _e5364) * ((_e5366 * _e5367) * _e5369)));
                            let _e5374 = fresnel;
                            let _e5376 = base;
                            let _e5379 = fresnel;
                            let _e5382 = metal;
                            specular_colour = mix(vec3(_e5374), (_e5376 * mix(0.5f, 1f, _e5379)), vec3(_e5382));
                            let _e5388 = gloss;
                            let _e5389 = gloss;
                            env_gain = mix(0.12f, 1f, (_e5388 * _e5389));
                            let _e5393 = klass;
                            if (_e5393 == kInterior) {
                                {
                                    let _e5395 = submat;
                                    if (_e5395 == 23u) {
                                        local_150 = 0f;
                                    } else {
                                        let _e5399 = submat;
                                        if (_e5399 == 19u) {
                                            local_149 = 0.18f;
                                        } else {
                                            let _e5403 = submat;
                                            if (_e5403 == 5u) {
                                                local_148 = 0.1f;
                                            } else {
                                                local_148 = 0.02f;
                                            }
                                            let _e5409 = local_148;
                                            local_149 = _e5409;
                                        }
                                        let _e5411 = local_149;
                                        local_150 = _e5411;
                                    }
                                    let _e5413 = local_150;
                                    env_gain = _e5413;
                                }
                            } else {
                                let _e5414 = klass;
                                let _e5416 = submat;
                                if ((_e5414 == kChrome) && (_e5416 == 24u)) {
                                    {
                                        env_gain = 0.3f;
                                    }
                                } else {
                                    let _e5421 = is_matte_paint;
                                    let _e5422 = kIsInstPass;
                                    let _e5425 = flags;
                                    if ((_e5421 && !(_e5422)) && ((_e5425 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e5430 = frame;
                                            env_gain = clamp((_e5430.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                        }
                                    }
                                }
                            }
                            let _e5438 = env_gain;
                            if (_e5438 > 0.01f) {
                                let _e5441 = r;
                                let _e5443 = gloss;
                                let _e5447 = env(_e5441, ((1f - _e5443) * 6f));
                                let _e5448 = frame;
                                let _e5452 = occ_refl;
                                let _e5454 = env_gain;
                                local_151 = (((_e5447 * _e5448.reflect_tint.xyz) * _e5452) * _e5454);
                            } else {
                                local_151 = vec3(0f);
                            }
                            let _e5459 = local_151;
                            reflection_1 = _e5459;
                            let _e5463 = gloss;
                            spec_exp = mix(8f, 400f, _e5463);
                            let _e5466 = gloss;
                            spec_gain = _e5466;
                            let _e5468 = klass;
                            if (_e5468 == kInterior) {
                                {
                                    let _e5470 = submat;
                                    if (_e5470 == 23u) {
                                        {
                                            spec_gain = 0f;
                                        }
                                    } else {
                                        let _e5474 = submat;
                                        let _e5477 = submat;
                                        if ((_e5474 == 5u) || (_e5477 == 19u)) {
                                            {
                                                let _e5483 = gloss;
                                                spec_exp = mix(16f, 120f, _e5483);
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
                                let _e5487 = is_matte_paint;
                                let _e5488 = kIsInstPass;
                                let _e5491 = flags;
                                if ((_e5487 && !(_e5488)) && ((_e5491 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e5496 = frame;
                                        spec_exp = clamp(_e5496.paint_shader_b.y, 4f, 64f);
                                        let _e5502 = frame;
                                        spec_gain = clamp((_e5502.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                    }
                                }
                            }
                            let _e5510 = nh_3;
                            let _e5511 = spec_exp;
                            let _e5512 = safe_spec_pow(_e5510, _e5511);
                            spec_pow_v = f32(_e5512);
                            let _e5515 = frame;
                            if (kDriveMode || (_e5515.drive.w > 0.5f)) {
                                let _e5521 = direct_col;
                                let _e5522 = spec_pow_v;
                                let _e5524 = spec_exp;
                                let _e5532 = ndl;
                                let _e5534 = lit_2;
                                let _e5536 = spec_gain;
                                let _e5538 = dyn_spec_std;
                                let _e5539 = klass;
                                if (_e5539 == kInterior) {
                                    let _e5541 = spec_gain;
                                    local_152 = _e5541;
                                } else {
                                    local_152 = 1f;
                                }
                                let _e5544 = local_152;
                                local_153 = ((((((_e5521 * _e5522) * min(((_e5524 + 8f) * 0.04f), 12f)) * _e5532) * _e5534) * _e5536) + (_e5538 * _e5544));
                            } else {
                                let _e5547 = spec_pow_v;
                                let _e5548 = direct_col;
                                let _e5550 = spec_gain;
                                local_153 = ((_e5547 * _e5548) * _e5550);
                            }
                            let _e5553 = local_153;
                            highlight = _e5553;
                            let _e5555 = base;
                            let _e5557 = metal;
                            let _e5560 = diffuse_scale;
                            let _e5562 = diffuse_light;
                            let _e5564 = specular_colour;
                            let _e5565 = reflection_1;
                            let _e5566 = highlight;
                            let _e5570 = emissive;
                            colour_2 = (((((_e5555 * (1f - _e5557)) * _e5560) * _e5562) + (_e5564 * (_e5565 + _e5566))) + _e5570);
                            let _e5572 = kAllowOpaqueMats;
                            let _e5573 = kIsInstPass;
                            let _e5577 = klass;
                            if ((_e5572 && !((kMobileFast && _e5573))) && (_e5577 == kTyre)) {
                                {
                                    let _e5580 = nh_3;
                                    let _e5581 = nh_3;
                                    nh2_ = (_e5580 * _e5581);
                                    let _e5584 = nh2_;
                                    let _e5585 = nh2_;
                                    let _e5587 = nh_3;
                                    let _e5591 = ndl;
                                    let _e5593 = lit_2;
                                    rubber_spec = (((((_e5584 * _e5585) * _e5587) * 0.16f) * _e5591) * _e5593);
                                    let _e5596 = omv_std2_;
                                    let _e5597 = omv_std;
                                    rubber_rim = ((_e5596 * _e5597) * 0.06f);
                                    if kMobileFast {
                                        let _e5602 = diffuse_light;
                                        local_154 = _e5602;
                                    } else {
                                        let _e5603 = n_6;
                                        let _e5605 = env(_e5603, 5f);
                                        local_154 = _e5605;
                                    }
                                    let _e5607 = local_154;
                                    tyre_env = _e5607;
                                    let _e5609 = colour_2;
                                    let _e5610 = direct_col;
                                    let _e5611 = rubber_spec;
                                    let _e5613 = tyre_env;
                                    let _e5614 = rubber_rim;
                                    let _e5616 = occlusion;
                                    colour_2 = (_e5609 + ((_e5610 * _e5611) + ((_e5613 * _e5614) * _e5616)));
                                }
                            }
                        }
                    }
                }
            }
            let _e5620 = frame;
            let _e5628 = flags;
            if ((kDriveMode || (_e5620.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e5628 & kFlagMirror) == 0u))) {
                {
                    let _e5634 = colour_2;
                    let _e5635 = eye_dist;
                    let _e5636 = view;
                    let _e5638 = up_3;
                    let _e5639 = key;
                    let _e5642 = apply_car_haze_dir(_e5634, _e5635, -(_e5636), _e5638, _e5639, 1f, false);
                    colour_2 = _e5642;
                }
            }
            let _e5643 = colour_2;
            let _e5644 = frame;
            colour_2 = (_e5643 * _e5644.options.x);
            let _e5648 = alpha_2;
            out_a = _e5648;
            let _e5653 = kAllowOpaqueMats;
            let _e5655 = klass;
            let _e5658 = flags;
            let _e5665 = flags;
            if (((((kLinearOut && kEnableSsr) && _e5653) && (_e5655 != kGlass)) && ((_e5658 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e5665 & kFlagMirror) == 0u))) {
                {
                    let _e5671 = is_clearcoat;
                    if _e5671 {
                        {
                            let _e5672 = is_factory_matte;
                            if _e5672 {
                                local_155 = 0f;
                            } else {
                                let _e5675 = coat_mask;
                                local_155 = clamp((0.52f * _e5675), 0f, 0.58f);
                            }
                            let _e5681 = local_155;
                            out_a = _e5681;
                        }
                    } else {
                        let _e5682 = klass;
                        let _e5684 = submat;
                        if ((_e5682 == kChrome) && (_e5684 != 24u)) {
                            {
                                out_a = 0.95f;
                            }
                        } else {
                            let _e5689 = klass;
                            let _e5691 = submat;
                            if ((_e5689 == kOpaque) && (_e5691 == 26u)) {
                                {
                                    out_a = 0.7f;
                                }
                            } else {
                                let _e5696 = klass;
                                if (_e5696 == kRim) {
                                    {
                                        let _e5698 = submat;
                                        if (_e5698 == 1u) {
                                            local_157 = 0.85f;
                                        } else {
                                            let _e5702 = submat;
                                            let _e5705 = submat;
                                            if ((_e5702 == 2u) || (_e5705 == 14u)) {
                                                local_156 = 0f;
                                            } else {
                                                local_156 = 0.45f;
                                            }
                                            let _e5712 = local_156;
                                            local_157 = _e5712;
                                        }
                                        let _e5714 = local_157;
                                        out_a = _e5714;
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
            let _e5716 = colour_2;
            let _e5717 = out_rgb(_e5716);
            encoded_rgb = _e5717;
            let _e5719 = post_premul;
            if _e5719 {
                let _e5720 = encoded_rgb;
                let _e5721 = out_a;
                encoded_rgb = (_e5720 * _e5721);
            }
            let _e5723 = encoded_rgb;
            let _e5724 = out_a;
            out_color = vec4<f32>(_e5723.x, _e5723.y, _e5723.z, _e5724);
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
