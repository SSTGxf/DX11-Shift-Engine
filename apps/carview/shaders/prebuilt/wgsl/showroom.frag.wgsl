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
@id(5) override kEnableCarDetail: bool = true;
@id(6) override kEnvProbe: bool = false;
@id(8) override kThreeCascades: bool = true;
@id(9) override kEnableSsr: bool = true;
@id(10) override kCarPassMode: i32 = 0i;
@id(11) override kDriveMode: bool = false;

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
    let _e211 = x_1;
    let _e212 = A;
    let _e213 = x_1;
    let _e215 = C;
    let _e216 = B;
    let _e221 = D;
    let _e222 = E;
    let _e226 = x_1;
    let _e227 = A;
    let _e228 = x_1;
    let _e230 = B;
    let _e234 = D;
    let _e235 = F;
    let _e240 = E;
    let _e241 = F;
    num = ((((_e211 * ((_e212 * _e213) + vec3((_e215 * _e216)))) + vec3((_e221 * _e222))) / ((_e226 * ((_e227 * _e228) + vec3(_e230))) + vec3((_e234 * _e235)))) - vec3((_e240 / _e241)));
    let _e248 = w;
    let _e249 = A;
    let _e250 = w;
    let _e252 = C;
    let _e253 = B;
    let _e257 = D;
    let _e258 = E;
    let _e261 = w;
    let _e262 = A;
    let _e263 = w;
    let _e265 = B;
    let _e268 = D;
    let _e269 = F;
    let _e273 = E;
    let _e274 = F;
    den = ((((_e248 * ((_e249 * _e250) + (_e252 * _e253))) + (_e257 * _e258)) / ((_e261 * ((_e262 * _e263) + _e265)) + (_e268 * _e269))) - (_e273 / _e274));
    let _e278 = num;
    let _e279 = den;
    return clamp((_e278 / vec3(_e279)), vec3(0f), vec3(1f));
}

fn sanitize_hdr(c_2: vec3<f32>, hi: f32) -> vec3<f32> {
    var c_3: vec3<f32>;
    var hi_1: f32;

    c_3 = c_2;
    hi_1 = hi;
    let _e203 = c_3;
    let _e204 = c_3;
    c_3 = select(vec3(0f), _e203, (_e204 >= vec3(0f)));
    let _e211 = c_3;
    let _e212 = hi_1;
    let _e215 = c_3;
    return select(vec3(0f), min(_e211, vec3(_e212)), (_e215 < vec3(32768f)));
}

fn safe_unit(v: vec3<f32>, fallback: vec3<f32>) -> vec3<f32> {
    var v_1: vec3<f32>;
    var fallback_1: vec3<f32>;
    var l2_: f32;
    var local: vec3<f32>;

    v_1 = v;
    fallback_1 = fallback;
    let _e201 = v_1;
    let _e202 = v_1;
    l2_ = dot(_e201, _e202);
    let _e205 = l2_;
    if (_e205 > 0.00000001f) {
        let _e208 = v_1;
        let _e209 = l2_;
        local = vec3<f32>((_e208 * inverseSqrt(_e209)));
    } else {
        let _e213 = fallback_1;
        local = _e213;
    }
    let _e215 = local;
    return _e215;
}

fn safe_half_vec(a: vec3<f32>, b: vec3<f32>) -> vec3<f32> {
    var a_1: vec3<f32>;
    var b_1: vec3<f32>;
    var s: vec3<f32>;
    var l2_1: f32;
    var local_1: vec3<f32>;

    a_1 = a;
    b_1 = b;
    let _e201 = a_1;
    let _e202 = b_1;
    s = (_e201 + _e202);
    let _e205 = s;
    let _e206 = s;
    l2_1 = dot(_e205, _e206);
    let _e209 = l2_1;
    if (_e209 > 0.000001f) {
        let _e212 = s;
        let _e213 = l2_1;
        local_1 = vec3<f32>((_e212 * inverseSqrt(_e213)));
    } else {
        local_1 = vec3(0f);
    }
    let _e220 = local_1;
    return _e220;
}

fn safe_spec_pow(x_2: f32, e: f32) -> f32 {
    var x_3: f32;
    var e_1: f32;
    var xc: f32;
    var local_2: f32;

    x_3 = x_2;
    e_1 = e;
    let _e201 = x_3;
    xc = clamp(_e201, 0f, 1f);
    let _e206 = xc;
    if (_e206 > 0.0001f) {
        let _e209 = xc;
        let _e210 = e_1;
        local_2 = pow(_e209, _e210);
    } else {
        local_2 = 0f;
    }
    let _e214 = local_2;
    return _e214;
}

fn out_rgb(c_4: vec3<f32>) -> vec3<f32> {
    var c_5: vec3<f32>;

    c_5 = c_4;
    if kLinearOut {
        let _e199 = c_5;
        let _e201 = sanitize_hdr(_e199, 64f);
        return _e201;
    }
    let _e202 = c_5;
    let _e204 = sanitize_hdr(_e202, 64f);
    c_5 = _e204;
    let _e206 = frame;
    if (!(kDriveMode) && (_e206.drive.w < 0.5f)) {
        let _e212 = c_5;
        let _e215 = filmic_showroom((_e212 * 1.65f));
        let _e216 = encode_srgb(_e215);
        return _e216;
    }
    let _e217 = c_5;
    let _e218 = encode_srgb(_e217);
    return _e218;
}

fn hash21_(p: vec2<f32>) -> f32 {
    var p_1: vec2<f32>;

    p_1 = p;
    let _e205 = p_1;
    p_1 = fract((_e205 * vec2<f32>(123.34f, 456.21f)));
    let _e211 = p_1;
    let _e212 = p_1;
    let _e213 = p_1;
    p_1 = (_e211 + vec2(dot(_e212, (_e213 + vec2(45.32f)))));
    let _e220 = p_1;
    let _e222 = p_1;
    return fract((_e220.x * _e222.y));
}

fn vnoise(p_2: vec2<f32>) -> f32 {
    var p_3: vec2<f32>;
    var i: vec2<f32>;
    var f: vec2<f32>;
    var u: vec2<f32>;

    p_3 = p_2;
    let _e205 = p_3;
    i = floor(_e205);
    let _e208 = p_3;
    f = fract(_e208);
    let _e211 = f;
    let _e212 = f;
    let _e216 = f;
    u = ((_e211 * _e212) * (vec2(3f) - (2f * _e216)));
    let _e222 = i;
    let _e223 = hash21_(_e222);
    let _e224 = i;
    let _e229 = hash21_((_e224 + vec2<f32>(1f, 0f)));
    let _e230 = u;
    let _e233 = i;
    let _e238 = hash21_((_e233 + vec2<f32>(0f, 1f)));
    let _e239 = i;
    let _e244 = hash21_((_e239 + vec2<f32>(1f, 1f)));
    let _e245 = u;
    let _e248 = u;
    return mix(mix(_e223, _e229, _e230.x), mix(_e238, _e244, _e245.x), _e248.y);
}

fn fbm(p_4: vec2<f32>) -> f32 {
    var p_5: vec2<f32>;
    var v_2: f32 = 0f;
    var a_2: f32 = 0.5f;
    var i_1: i32 = 0i;

    p_5 = p_4;
    loop {
        let _e211 = i_1;
        if !((_e211 < 4i)) {
            break;
        }
        {
            let _e218 = v_2;
            let _e219 = a_2;
            let _e220 = p_5;
            let _e221 = vnoise(_e220);
            v_2 = (_e218 + (_e219 * _e221));
            let _e224 = p_5;
            p_5 = (_e224 * 2.07f);
            let _e227 = a_2;
            a_2 = (_e227 * 0.5f);
        }
        continuing {
            let _e215 = i_1;
            i_1 = (_e215 + 1i);
        }
    }
    let _e230 = v_2;
    return _e230;
}

fn hash22_(p_6: vec2<f32>) -> vec2<f32> {
    var p_7: vec2<f32>;
    var p3_: vec3<f32>;

    p_7 = p_6;
    let _e205 = p_7;
    p3_ = fract((vec3<f32>(_e205.xyx) * vec3<f32>(0.1031f, 0.103f, 0.0973f)));
    let _e215 = p3_;
    let _e216 = p3_;
    let _e217 = p3_;
    p3_ = (_e215 + vec3(dot(_e216, (_e217.yzx + vec3(33.33f)))));
    let _e225 = p3_;
    let _e227 = p3_;
    let _e230 = p3_;
    return fract(((_e225.xx + _e227.yz) * _e230.zy));
}

fn ggx_d(nh: f32, alpha: f32) -> f32 {
    var nh_1: f32;
    var alpha_1: f32;
    var nhc: f32;
    var a2_: f32;
    var denom: f32;

    nh_1 = nh;
    alpha_1 = alpha;
    let _e207 = nh_1;
    nhc = clamp(_e207, 0f, 1f);
    let _e212 = alpha_1;
    let _e213 = alpha_1;
    a2_ = (_e212 * _e213);
    let _e216 = nhc;
    let _e217 = nhc;
    let _e219 = a2_;
    denom = (((_e216 * _e217) * (_e219 - 1f)) + 1f);
    let _e226 = a2_;
    let _e228 = denom;
    let _e230 = denom;
    return min((_e226 / max(((3.1415927f * _e228) * _e230), 0.00001f)), 120f);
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
    let _e215 = t_1;
    let _e216 = h_1;
    th = dot(_e215, _e216);
    let _e219 = b_3;
    let _e220 = h_1;
    bh = dot(_e219, _e220);
    let _e223 = n_1;
    let _e224 = h_1;
    nh_2 = clamp(dot(_e223, _e224), 0f, 1f);
    let _e230 = at_1;
    let _e231 = ab_1;
    a2_1 = (_e230 * _e231);
    let _e234 = ab_1;
    let _e235 = th;
    let _e237 = at_1;
    let _e238 = bh;
    let _e240 = a2_1;
    let _e241 = nh_2;
    d = vec3<f32>((_e234 * _e235), (_e237 * _e238), (_e240 * _e241));
    let _e245 = d;
    let _e246 = d;
    d2_ = dot(_e245, _e246);
    let _e249 = a2_1;
    let _e250 = d2_;
    s_1 = (_e249 / max(_e250, 0.000001f));
    let _e255 = a2_1;
    let _e256 = s_1;
    let _e258 = s_1;
    return min((((_e255 * _e256) * _e258) / 3.1415927f), 120f);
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
    let _e217 = n_3;
    an = abs(_e217);
    let _e220 = an;
    let _e222 = an;
    let _e225 = an;
    let _e227 = an;
    if ((_e220.y >= _e222.x) && (_e225.y >= _e227.z)) {
        let _e231 = local_pos_1;
        local_4 = _e231.xz;
    } else {
        let _e233 = an;
        let _e235 = an;
        if (_e233.x >= _e235.z) {
            let _e238 = local_pos_1;
            local_3 = _e238.zy;
        } else {
            let _e240 = local_pos_1;
            local_3 = _e240.xy;
        }
        let _e243 = local_3;
        local_4 = _e243;
    }
    let _e245 = local_4;
    fuv = _e245;
    let _e247 = fuv;
    let _e248 = dpdx(_e247);
    let _e250 = fuv;
    let _e251 = dpdy(_e250);
    duv = max(abs(_e248), abs(_e251));
    let _e255 = duv;
    let _e257 = duv;
    fp = max(_e255.x, _e257.y);
    let _e261 = fp;
    let _e262 = freq_1;
    lod = log2(max((_e261 * _e262), 1f));
    let _e271 = lod;
    vis = (1f - smoothstep(0.25f, 3.2f, _e271));
    let _e275 = vis;
    if (_e275 <= 0.002f) {
        return 0f;
    }
    let _e279 = lod;
    l0_ = floor(clamp(_e279, 0f, 3f));
    let _e285 = l0_;
    l1_ = min((_e285 + 1f), 3f);
    let _e291 = lod;
    let _e292 = l0_;
    frac_l = clamp((_e291 - _e292), 0f, 1f);
    let _e298 = freq_1;
    let _e299 = l0_;
    s0_ = (_e298 / exp2(_e299));
    let _e303 = freq_1;
    let _e304 = l1_;
    s1_ = (_e303 / exp2(_e304));
    let _e308 = fuv;
    let _e309 = s0_;
    let _e312 = hash22_(floor((_e308 * _e309)));
    h0_ = ((_e312 * 2f) - vec2(1f));
    let _e319 = n_3;
    let _e320 = T_1;
    let _e321 = h0_;
    let _e324 = B_2;
    let _e325 = h0_;
    nf0_ = normalize((_e319 + (((_e320 * _e321.x) + (_e324 * _e325.y)) * 0.22f)));
    let _e334 = nf0_;
    let _e335 = h_3;
    let _e340 = ggx_d(max(dot(_e334, _e335), 0f), 0.24f);
    g0_ = min((_e340 * 0.016f), 1.25f);
    let _e346 = detail_on_1;
    if (_e346 < 0.5f) {
        let _e349 = g0_;
        let _e350 = vis;
        return (_e349 * _e350);
    }
    let _e352 = fuv;
    let _e353 = s1_;
    let _e360 = hash22_((floor((_e352 * _e353)) + vec2<f32>(37.1f, 91.7f)));
    h1_ = ((_e360 * 2f) - vec2(1f));
    let _e367 = n_3;
    let _e368 = T_1;
    let _e369 = h1_;
    let _e372 = B_2;
    let _e373 = h1_;
    nf1_ = normalize((_e367 + (((_e368 * _e369.x) + (_e372 * _e373.y)) * 0.18f)));
    let _e382 = nf1_;
    let _e383 = h_3;
    let _e388 = ggx_d(max(dot(_e382, _e383), 0f), 0.28f);
    g1_ = min((_e388 * 0.016f), 1.15f);
    let _e394 = g0_;
    let _e395 = g1_;
    let _e396 = frac_l;
    let _e398 = vis;
    return (mix(_e394, _e395, _e396) * _e398);
}

fn blackbody_rotor_rgb(heat: f32) -> vec3<f32> {
    var heat_1: f32;
    var h_4: f32;
    var t_2: f32;
    var local_5: f32;
    var radiance: f32;
    var tint: vec3<f32>;

    heat_1 = heat;
    let _e205 = heat_1;
    h_4 = clamp(_e205, 0f, 1f);
    let _e210 = h_4;
    if (_e210 <= 0.02f) {
        return vec3(0f);
    }
    let _e215 = h_4;
    t_2 = ((_e215 - 0.02f) / 0.98f);
    let _e221 = t_2;
    let _e222 = t_2;
    if kLinearOut {
        local_5 = 11.5f;
    } else {
        local_5 = 3.2f;
    }
    let _e227 = local_5;
    radiance = ((_e221 * _e222) * _e227);
    let _e232 = t_2;
    let _e240 = t_2;
    let _e242 = t_2;
    let _e250 = t_2;
    let _e252 = t_2;
    let _e254 = t_2;
    tint = vec3<f32>(clamp((0.85f + (0.15f * _e232)), 0f, 1f), clamp((0.06f + ((0.54f * _e240) * _e242)), 0f, 1f), clamp((0.01f + (((0.22f * _e250) * _e252) * _e254)), 0f, 1f));
    let _e262 = tint;
    let _e263 = radiance;
    return (_e262 * _e263);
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
    let _e207 = frame;
    let _e210 = frame;
    if (dot(_e207.drive.xyz, _e210.drive.xyz) > 0.000001f) {
        let _e216 = frame;
        local_6 = normalize(_e216.drive.xyz);
    } else {
        local_6 = vec3<f32>(0f, 1f, 0f);
    }
    let _e225 = local_6;
    up = _e225;
    let _e227 = frame;
    let _e230 = frame;
    if (dot(_e227.key_light.xyz, _e230.key_light.xyz) > 0.000001f) {
        let _e236 = frame;
        local_7 = normalize(_e236.key_light.xyz);
    } else {
        local_7 = vec3<f32>(0f, 1f, 0f);
    }
    let _e245 = local_7;
    sun = _e245;
    let _e247 = lod_2;
    rough = (_e247 / 7f);
    let _e251 = dir_1;
    let _e252 = up;
    h_5 = dot(_e251, _e252);
    let _e255 = frame;
    if (_e255.sun_color.w >= 0f) {
        let _e263 = sun;
        let _e264 = up;
        local_8 = smoothstep(-0.08f, 0.14f, dot(_e263, _e264));
    } else {
        local_8 = 1f;
    }
    let _e269 = local_8;
    sun_vis = _e269;
    let _e271 = frame;
    if (_e271.sun_color.w >= 0f) {
        let _e276 = frame;
        local_9 = _e276.sun_color.xyz;
    } else {
        local_9 = kSunColour;
    }
    let _e280 = local_9;
    sun_col = _e280;
    let _e282 = frame;
    if (_e282.sun_color.w >= 0f) {
        let _e287 = frame;
        let _e292 = frame;
        local_10 = max((_e287.fog_color.xyz * 2f), (_e292.sky_color.xyz * 1.2f));
    } else {
        local_10 = kSkyHorizon;
    }
    let _e299 = local_10;
    hor_col = _e299;
    let _e301 = frame;
    if (_e301.sun_color.w >= 0f) {
        let _e306 = frame;
        local_11 = (_e306.sky_color.xyz * 0.75f);
    } else {
        local_11 = kSkyZenith;
    }
    let _e312 = local_11;
    zen_col = _e312;
    let _e314 = frame;
    if (_e314.sun_color.w >= 0f) {
        let _e319 = frame;
        local_12 = (_e319.ground_color.xyz * 1.6f);
    } else {
        local_12 = kDirtReflect;
    }
    let _e325 = local_12;
    gnd_col = _e325;
    let _e327 = hor_col;
    let _e328 = zen_col;
    let _e329 = h_5;
    sky = mix(_e327, _e328, vec3(pow(clamp(_e329, 0f, 1f), 0.55f)));
    let _e338 = dir_1;
    let _e339 = sun;
    toward = max(dot(_e338, _e339), 0f);
    let _e344 = frame;
    if (_e344.sun_color.w >= 0f) {
        let _e349 = frame;
        local_13 = _e349.fog_scatter.xyz;
    } else {
        local_13 = vec3<f32>(0.8f, 0.7f, 0.55f);
    }
    let _e357 = local_13;
    haze_c = _e357;
    let _e359 = sky;
    let _e360 = haze_c;
    let _e361 = toward;
    let _e365 = h_5;
    let _e373 = sun_vis;
    sky = mix(_e359, _e360, vec3((((pow(_e361, 6f) * (1f - clamp(_e365, 0f, 1f))) * 0.55f) * _e373)));
    let _e377 = sky;
    let _e378 = sun_col;
    let _e379 = toward;
    let _e382 = rough;
    let _e388 = rough;
    let _e391 = sun_vis;
    sky = (_e377 + (((_e378 * pow(_e379, mix(48f, 6f, _e382))) * mix(0.9f, 0.25f, _e388)) * _e391));
    let _e396 = rough;
    edge = mix(0.02f, 0.5f, _e396);
    let _e399 = gnd_col;
    let _e402 = h_5;
    let _e412 = sky;
    let _e413 = edge;
    let _e415 = edge;
    let _e416 = h_5;
    return mix((_e399 * (0.85f + (0.15f * clamp((-(_e402) * 3f), 0f, 1f)))), _e412, vec3(smoothstep(-(_e413), _e415, _e416)));
}

fn ign_shadow() -> f32 {
    var k: vec2<f32> = vec2<f32>(0.06711056f, 0.00583715f);

    let _e210 = gl_FragCoord_1;
    let _e212 = k;
    return fract((52.982918f * fract(dot(_e210.xy, _e212))));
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
    let _e209 = s_3;
    uv = ((_e209.xy * 0.5f) + vec2(0.5f));
    let _e217 = frame;
    if (_e217.shadow.w > 1.5f) {
        {
            let _e222 = frame;
            t_3 = (_e222.shadow.y * 0.75f);
            let _e228 = uv;
            let _e229 = t_3;
            let _e231 = t_3;
            uv0_ = clamp((_e228 + vec2<f32>(-(_e229), -(_e231))), vec2(0.0005f), vec2(0.9995f));
            let _e241 = uv;
            let _e242 = t_3;
            let _e243 = t_3;
            uv1_ = clamp((_e241 + vec2<f32>(_e242, -(_e243))), vec2(0.0005f), vec2(0.9995f));
            let _e253 = uv;
            let _e254 = t_3;
            let _e256 = t_3;
            uv2_ = clamp((_e253 + vec2<f32>(-(_e254), _e256)), vec2(0.0005f), vec2(0.9995f));
            let _e265 = uv;
            let _e266 = t_3;
            let _e267 = t_3;
            uv3_ = clamp((_e265 + vec2<f32>(_e266, _e267)), vec2(0.0005f), vec2(0.9995f));
            let _e277 = uv0_;
            let _e278 = layer_1;
            let _e279 = s_3;
            let _e283 = vec4<f32>(_e277.x, _e277.y, _e278, _e279.z);
            let _e288 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e283.xy, i32(_e283.z), _e283.w);
            let _e289 = uv1_;
            let _e290 = layer_1;
            let _e291 = s_3;
            let _e295 = vec4<f32>(_e289.x, _e289.y, _e290, _e291.z);
            let _e300 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e295.xy, i32(_e295.z), _e295.w);
            let _e302 = uv2_;
            let _e303 = layer_1;
            let _e304 = s_3;
            let _e308 = vec4<f32>(_e302.x, _e302.y, _e303, _e304.z);
            let _e313 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e308.xy, i32(_e308.z), _e308.w);
            let _e315 = uv3_;
            let _e316 = layer_1;
            let _e317 = s_3;
            let _e321 = vec4<f32>(_e315.x, _e315.y, _e316, _e317.z);
            let _e326 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e321.xy, i32(_e321.z), _e321.w);
            return (0.25f * (((_e288 + _e300) + _e313) + _e326));
        }
    }
    let _e329 = uv;
    uvc = clamp(_e329, vec2(0.0005f), vec2(0.9995f));
    let _e336 = uvc;
    let _e337 = layer_1;
    let _e338 = s_3;
    let _e342 = vec4<f32>(_e336.x, _e336.y, _e337, _e338.z);
    let _e347 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e342.xy, i32(_e342.z), _e342.w);
    return _e347;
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
    let _e213 = pcss_mode_1;
    if (kMobileFast || (_e213 < 0.5f)) {
        let _e217 = s_5;
        let _e218 = layer_3;
        let _e219 = sample_cascade_pcf(_e217, _e218);
        return _e219;
    }
    let _e220 = s_5;
    uv_1 = ((_e220.xy * 0.5f) + vec2(0.5f));
    let _e228 = pcss_mode_1;
    if (_e228 > 1.5f) {
        local_14 = 1.85f;
    } else {
        local_14 = 1.5f;
    }
    let _e234 = local_14;
    let _e235 = cascade_scale_1;
    radius = (_e234 * _e235);
    let _e238 = frame;
    let _e241 = radius;
    filter_uv = (_e238.shadow.y * _e241);
    let _e244 = pcss_mode_1;
    if (_e244 > 1.5f) {
        local_15 = 16i;
    } else {
        local_15 = 12i;
    }
    let _e250 = local_15;
    taps = _e250;
    loop {
        let _e258 = i_2;
        let _e259 = taps;
        if !((_e258 < _e259)) {
            break;
        }
        {
            let _e265 = i_2;
            if (_e265 < 4i) {
                local_17 = 1.35f;
            } else {
                let _e269 = i_2;
                if (_e269 < 12i) {
                    local_16 = 0.85f;
                } else {
                    local_16 = 1.05f;
                }
                let _e275 = local_16;
                local_17 = _e275;
            }
            let _e277 = local_17;
            w_1 = _e277;
            let _e279 = i_2;
            let _e283 = local_18[_e279];
            let _e285 = filter_uv;
            o = (vec2<f32>(_e283) * _e285);
            let _e288 = uv_1;
            let _e289 = o;
            suv = clamp((_e288 + _e289), vec2(0.0005f), vec2(0.9995f));
            let _e297 = lit;
            let _e298 = suv;
            let _e299 = layer_3;
            let _e300 = s_5;
            let _e304 = vec4<f32>(_e298.x, _e298.y, _e299, _e300.z);
            let _e309 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e304.xy, i32(_e304.z), _e304.w);
            let _e310 = w_1;
            lit = (_e297 + (_e309 * _e310));
            let _e313 = wsum;
            let _e314 = w_1;
            wsum = (_e313 + _e314);
        }
        continuing {
            let _e262 = i_2;
            i_2 = (_e262 + 1i);
        }
    }
    let _e316 = lit;
    let _e317 = wsum;
    return (_e316 / _e317);
}

fn decode_shadow_color() -> vec3<f32> {
    var bits: u32;

    let _e205 = frame;
    bits = bitcast<u32>(_e205.shadow_bias.w);
    let _e210 = bits;
    if ((_e210 >> 24u) != 63u) {
        return vec3(1f);
    }
    let _e217 = bits;
    let _e221 = bits;
    let _e227 = bits;
    return (vec3<f32>(f32((_e217 & 255u)), f32(((_e221 >> 8u) & 255u)), f32(((_e227 >> 16u) & 255u))) * 0.003921569f);
}

fn shadow_ambient_tint(occluded: f32) -> vec3<f32> {
    var occluded_1: f32;
    var sc: vec3<f32>;
    var luma: f32;
    var local_19: vec3<f32>;
    var chroma: vec3<f32>;
    var depth: f32;

    occluded_1 = occluded;
    let _e207 = occluded_1;
    if (_e207 <= 0.001f) {
        return vec3(1f);
    }
    let _e212 = decode_shadow_color();
    sc = _e212;
    let _e214 = sc;
    luma = dot(_e214, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e221 = luma;
    if (_e221 > 0.01f) {
        let _e224 = sc;
        let _e225 = luma;
        local_19 = clamp((_e224 / vec3(_e225)), vec3(0.65f), vec3(1.35f));
    } else {
        local_19 = vec3(1f);
    }
    let _e236 = local_19;
    chroma = _e236;
    let _e240 = luma;
    depth = mix(0.76f, 1f, clamp(_e240, 0f, 1f));
    let _e248 = chroma;
    let _e249 = depth;
    let _e251 = occluded_1;
    return mix(vec3(1f), (_e248 * _e249), vec3(clamp(_e251, 0f, 1f)));
}

fn sample_cascade_pcf_fast(s_6: vec4<f32>, layer_4: f32) -> f32 {
    var s_7: vec4<f32>;
    var layer_5: f32;
    var uvc_1: vec2<f32>;

    s_7 = s_6;
    layer_5 = layer_4;
    let _e209 = s_7;
    uvc_1 = clamp(((_e209.xy * 0.5f) + vec2(0.5f)), vec2(0.0005f), vec2(0.9995f));
    let _e222 = uvc_1;
    let _e223 = layer_5;
    let _e224 = s_7;
    let _e228 = vec4<f32>(_e222.x, _e222.y, _e223, _e224.z);
    let _e233 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e228.xy, i32(_e228.z), _e228.w);
    return _e233;
}

fn drive_shadow(p_8: vec3<f32>, n_4: vec3<f32>, fast_1tap: bool) -> f32 {
    var p_9: vec3<f32>;
    var n_5: vec3<f32>;
    var fast_1tap_1: bool;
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
    let _e211 = frame;
    if (_e211.shadow.x < 0.5f) {
        return 1f;
    }
    let _e217 = frame;
    three_c = (kThreeCascades && (_e217.shadow_mid_bias.y > 0.5f));
    if kMobileFast {
        local_20 = 0f;
    } else {
        let _e225 = frame;
        local_20 = _e225.shadow_mid_bias.z;
    }
    let _e229 = local_20;
    pcss_mode_2 = _e229;
    let _e231 = frame;
    sun_dir = normalize(_e231.key_light.xyz);
    let _e236 = n_5;
    let _e237 = sun_dir;
    ndl_s = clamp(dot(_e236, _e237), 0f, 1f);
    let _e244 = ndl_s;
    let _e245 = ndl_s;
    sin_t = sqrt(max((1f - (_e244 * _e245)), 0f));
    let _e252 = n_5;
    let _e255 = sin_t;
    let _e259 = sun_dir;
    let _e263 = ndl_s;
    bias_dir = vec3<f32>(((_e252 * (0.95f + (1.35f * _e255))) + (_e259 * (0.85f + (1.25f * (1f - _e263))))));
    let _e271 = bias_dir;
    bias_len = max(length(_e271), 0.0001f);
    let _e276 = bias_dir;
    let _e277 = bias_len;
    bias_unit = (_e276 / vec3(_e277));
    let _e281 = bias_len;
    let _e282 = frame;
    off_n = min((_e281 * _e282.shadow_bias.x), 0.045f);
    let _e289 = bias_len;
    let _e290 = frame;
    off_m = min((_e289 * _e290.shadow_mid_bias.x), 0.1f);
    let _e297 = bias_len;
    let _e298 = frame;
    off_f = min((_e297 * _e298.shadow_far_bias.x), 0.24f);
    let _e305 = frame;
    let _e307 = p_9;
    let _e308 = bias_unit;
    let _e309 = off_n;
    let _e311 = (_e307 + (_e308 * _e309));
    sn = (_e305.shadow_matrix * vec4<f32>(_e311.x, _e311.y, _e311.z, 1f));
    let _e319 = sn;
    let _e322 = sn;
    edge_n = max(abs(_e319.x), abs(_e322.y));
    let _e327 = edge_n;
    let _e330 = sn;
    let _e335 = sn;
    near_ok = (((_e327 < 1f) && (_e330.z > 0f)) && (_e335.z < 1f));
    let _e341 = near_ok;
    if _e341 {
        let _e344 = fast_1tap_1;
        if ((kCarPassMode == 1i) || _e344) {
            let _e346 = sn;
            let _e348 = sample_cascade_pcf_fast(_e346, 0f);
            local_21 = _e348;
        } else {
            let _e349 = sn;
            let _e351 = pcss_mode_2;
            let _e353 = sample_cascade_car(_e349, 0f, _e351, 1f);
            local_21 = _e353;
        }
        let _e355 = local_21;
        local_22 = _e355;
    } else {
        local_22 = 1f;
    }
    let _e358 = local_22;
    lit_n = _e358;
    let _e360 = three_c;
    if (kThreeCascades && _e360) {
        {
            let _e362 = near_ok;
            let _e363 = edge_n;
            if (_e362 && (_e363 < 0.8f)) {
                let _e367 = lit_n;
                return clamp(_e367, 0f, 1f);
            }
            let _e371 = frame;
            let _e373 = p_9;
            let _e374 = bias_unit;
            let _e375 = off_m;
            let _e377 = (_e373 + (_e374 * _e375));
            sm = (_e371.shadow_matrix_mid * vec4<f32>(_e377.x, _e377.y, _e377.z, 1f));
            let _e385 = sm;
            let _e388 = sm;
            edge_m = max(abs(_e385.x), abs(_e388.y));
            let _e393 = edge_m;
            let _e396 = sm;
            let _e401 = sm;
            mid_ok = (((_e393 < 1f) && (_e396.z > 0f)) && (_e401.z < 1f));
            let _e407 = mid_ok;
            if _e407 {
                let _e408 = fast_1tap_1;
                if _e408 {
                    let _e409 = sm;
                    let _e411 = sample_cascade_pcf_fast(_e409, 1f);
                    local_23 = _e411;
                } else {
                    let _e412 = sm;
                    let _e414 = pcss_mode_2;
                    let _e416 = sample_cascade_car(_e412, 1f, _e414, 0.7f);
                    local_23 = _e416;
                }
                let _e418 = local_23;
                local_24 = _e418;
            } else {
                local_24 = 1f;
            }
            let _e421 = local_24;
            lit_m = _e421;
            let _e423 = near_ok;
            if _e423 {
                {
                    let _e426 = edge_n;
                    bn = smoothstep(0.8f, 0.98f, _e426);
                    let _e429 = lit_n;
                    let _e430 = lit_m;
                    let _e431 = bn;
                    return clamp(mix(_e429, _e430, _e431), 0f, 1f);
                }
            }
            let _e436 = mid_ok;
            let _e437 = edge_m;
            if (_e436 && (_e437 < 0.8f)) {
                let _e441 = lit_m;
                return clamp(_e441, 0f, 1f);
            }
            let _e445 = frame;
            let _e447 = p_9;
            let _e448 = bias_unit;
            let _e449 = off_f;
            let _e451 = (_e447 + (_e448 * _e449));
            sf = (_e445.shadow_matrix_far * vec4<f32>(_e451.x, _e451.y, _e451.z, 1f));
            let _e459 = sf;
            let _e462 = sf;
            edge_f = max(abs(_e459.x), abs(_e462.y));
            let _e469 = edge_f;
            let _e472 = sf;
            let _e477 = sf;
            if (((_e469 < 1f) && (_e472.z > 0f)) && (_e477.z < 1f)) {
                {
                    let _e482 = sf;
                    let _e484 = sample_cascade_pcf_fast(_e482, 2f);
                    let _e488 = edge_f;
                    lit_f = mix(_e484, 1f, smoothstep(0.84f, 1f, _e488));
                }
            }
            let _e491 = mid_ok;
            if _e491 {
                let _e494 = edge_m;
                local_25 = smoothstep(0.8f, 0.98f, _e494);
            } else {
                local_25 = 1f;
            }
            let _e498 = local_25;
            bm = _e498;
            let _e500 = lit_m;
            let _e501 = lit_f;
            let _e502 = bm;
            return clamp(mix(_e500, _e501, _e502), 0f, 1f);
        }
    }
    let _e507 = frame;
    if (_e507.shadow_far_bias.y > 0.5f) {
        {
            let _e512 = near_ok;
            let _e513 = edge_n;
            if (_e512 && (_e513 < 0.78f)) {
                let _e517 = lit_n;
                return clamp(_e517, 0f, 1f);
            }
            let _e521 = frame;
            let _e523 = p_9;
            let _e524 = bias_unit;
            let _e525 = off_f;
            let _e527 = (_e523 + (_e524 * _e525));
            sf_1 = (_e521.shadow_matrix_far * vec4<f32>(_e527.x, _e527.y, _e527.z, 1f));
            let _e535 = sf_1;
            let _e538 = sf_1;
            edge_f_1 = max(abs(_e535.x), abs(_e538.y));
            let _e545 = edge_f_1;
            let _e548 = sf_1;
            let _e553 = sf_1;
            if (((_e545 < 1f) && (_e548.z > 0f)) && (_e553.z < 1f)) {
                {
                    let _e558 = sf_1;
                    let _e560 = sample_cascade_pcf_fast(_e558, 1f);
                    let _e564 = edge_f_1;
                    lit_f_1 = mix(_e560, 1f, smoothstep(0.82f, 1f, _e564));
                }
            }
            let _e567 = near_ok;
            if _e567 {
                let _e570 = edge_n;
                local_26 = smoothstep(0.78f, 0.98f, _e570);
            } else {
                local_26 = 1f;
            }
            let _e574 = local_26;
            blend = _e574;
            let _e576 = lit_n;
            let _e577 = lit_f_1;
            let _e578 = blend;
            return clamp(mix(_e576, _e577, _e578), 0f, 1f);
        }
    }
    let _e583 = near_ok;
    if !(_e583) {
        return 1f;
    }
    let _e586 = lit_n;
    let _e590 = edge_n;
    return clamp(mix(_e586, 1f, smoothstep(0.8f, 1f, _e590)), 0f, 1f);
}

fn env(dir_2: vec3<f32>, lod_3: f32) -> vec3<f32> {
    var dir_3: vec3<f32>;
    var lod_4: f32;
    var gdir: vec3<f32>;

    dir_3 = dir_2;
    lod_4 = lod_3;
    let _e209 = frame;
    if (kDriveMode || (_e209.drive.w > 0.5f)) {
        {
            let _e215 = frame;
            if (_e215.shadow_far_bias.z > 0.5f) {
                {
                    let _e220 = dir_3;
                    let _e221 = frame;
                    let _e225 = dir_3;
                    let _e226 = frame;
                    let _e230 = dir_3;
                    let _e231 = frame;
                    gdir = vec3<f32>(dot(_e220, _e221.env_basis_x.xyz), dot(_e225, _e226.env_basis_y.xyz), dot(_e230, _e231.env_basis_z.xyz));
                    let _e237 = gdir;
                    let _e238 = lod_4;
                    let _e239 = textureSampleLevel(environment_tex, environment_smp, _e237, _e238);
                    let _e242 = sanitize_hdr(_e239.xyz, 32f);
                    return _e242;
                }
            }
            let _e243 = dir_3;
            let _e244 = lod_4;
            let _e245 = drive_env(_e243, _e244);
            let _e247 = sanitize_hdr(_e245, 32f);
            return _e247;
        }
    }
    let _e248 = dir_3;
    let _e249 = lod_4;
    let _e250 = textureSampleLevel(static_environment_tex, static_environment_smp, _e248, _e249);
    let _e252 = frame;
    let _e257 = sanitize_hdr((_e250.xyz * _e252.options.y), 32f);
    return _e257;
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
    let _e213 = p_11;
    let _e214 = c_7;
    d_1 = abs((_e213 - _e214));
    let _e219 = hh_1;
    let _e222 = hh_1;
    let _e223 = d_1;
    let _e228 = hw_1;
    let _e231 = hw_1;
    let _e232 = d_1;
    let _e234 = d_1;
    return ((1f - smoothstep((_e219 * 0.45f), _e222, _e223.y)) * (1f - smoothstep((_e228 * 0.72f), _e231, (_e232.x + (_e234.y * 0.75f)))));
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
    let _e213 = p_13;
    let _e214 = c_9;
    d_2 = abs((_e213 - _e214));
    let _e219 = hw_3;
    let _e222 = hw_3;
    let _e223 = d_2;
    let _e228 = hh_3;
    let _e231 = hh_3;
    let _e232 = d_2;
    let _e234 = d_2;
    return ((1f - smoothstep((_e219 * 0.45f), _e222, _e223.x)) * (1f - smoothstep((_e228 * 0.72f), _e231, (_e232.y + (_e234.x * 0.75f)))));
}

fn mfd_digit(p_14: vec2<f32>, digit: i32) -> f32 {
    var p_15: vec2<f32>;
    var digit_1: i32;
    var kMask: array<i32, 12> = array<i32, 12>(63i, 6i, 91i, 79i, 102i, 109i, 125i, 7i, 127i, 111i, 55i, 80i);
    var m: i32;
    var v_3: f32 = 0f;

    p_15 = p_14;
    digit_1 = digit;
    let _e223 = digit_1;
    let _e228 = kMask[clamp(_e223, 0i, 11i)];
    m = _e228;
    let _e232 = m;
    if ((_e232 & 1i) != 0i) {
        let _e237 = v_3;
        let _e238 = p_15;
        let _e244 = mfd_seg_h(_e238, vec2<f32>(0.5f, 0.88f), 0.34f, 0.075f);
        v_3 = max(_e237, _e244);
    }
    let _e246 = m;
    if ((_e246 & 2i) != 0i) {
        let _e251 = v_3;
        let _e252 = p_15;
        let _e258 = mfd_seg_v(_e252, vec2<f32>(0.84f, 0.69f), 0.09f, 0.21f);
        v_3 = max(_e251, _e258);
    }
    let _e260 = m;
    if ((_e260 & 4i) != 0i) {
        let _e265 = v_3;
        let _e266 = p_15;
        let _e272 = mfd_seg_v(_e266, vec2<f32>(0.84f, 0.31f), 0.09f, 0.21f);
        v_3 = max(_e265, _e272);
    }
    let _e274 = m;
    if ((_e274 & 8i) != 0i) {
        let _e279 = v_3;
        let _e280 = p_15;
        let _e286 = mfd_seg_h(_e280, vec2<f32>(0.5f, 0.12f), 0.34f, 0.075f);
        v_3 = max(_e279, _e286);
    }
    let _e288 = m;
    if ((_e288 & 16i) != 0i) {
        let _e293 = v_3;
        let _e294 = p_15;
        let _e300 = mfd_seg_v(_e294, vec2<f32>(0.16f, 0.31f), 0.09f, 0.21f);
        v_3 = max(_e293, _e300);
    }
    let _e302 = m;
    if ((_e302 & 32i) != 0i) {
        let _e307 = v_3;
        let _e308 = p_15;
        let _e314 = mfd_seg_v(_e308, vec2<f32>(0.16f, 0.69f), 0.09f, 0.21f);
        v_3 = max(_e307, _e314);
    }
    let _e316 = m;
    if ((_e316 & 64i) != 0i) {
        let _e321 = v_3;
        let _e322 = p_15;
        let _e328 = mfd_seg_h(_e322, vec2<f32>(0.5f, 0.5f), 0.34f, 0.075f);
        v_3 = max(_e321, _e328);
    }
    let _e330 = v_3;
    return _e330;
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
    let _e207 = frame;
    spd_n = clamp(_e207.cockpit_mfd.x, 0f, 1f);
    let _e214 = frame;
    rpm_n = clamp(_e214.cockpit_mfd.y, 0.08f, 1f);
    let _e221 = frame;
    fuel_n = clamp(_e221.cockpit_mfd.z, 0.05f, 1f);
    let _e228 = frame;
    boost_n = clamp(_e228.cockpit_mfd.w, 0f, 1f);
    let _e235 = frame;
    mfd_flags = u32((max(_e235.cockpit_mfd_ext.z, 0f) + 0.5f));
    let _e244 = mfd_flags;
    has_live = ((_e244 & 256u) != 0u);
    let _e250 = has_live;
    let _e252 = mfd_flags;
    is_metric = (!(_e250) || ((_e252 & 1u) != 0u));
    let _e259 = mfd_flags;
    warn_abs = ((_e259 & 2u) != 0u);
    let _e265 = mfd_flags;
    warn_tcs = ((_e265 & 4u) != 0u);
    let _e271 = mfd_flags;
    warn_hb = ((_e271 & 8u) != 0u);
    let _e277 = mfd_flags;
    ind_highbeam = ((_e277 & 16u) != 0u);
    let _e283 = mfd_flags;
    ind_turn_l = ((_e283 & 32u) != 0u);
    let _e289 = mfd_flags;
    ind_turn_r = ((_e289 & 64u) != 0u);
    let _e295 = mfd_flags;
    shift_led = ((_e295 & 128u) != 0u);
    let _e301 = muv_1;
    dc = (_e301 - vec2(0.5f));
    let _e306 = dc;
    let _e311 = dc;
    bg_glow = exp((-(dot((_e306 * vec2<f32>(1.4f, 2f)), (_e311 * vec2<f32>(1.4f, 2f)))) * 2.2f));
    let _e324 = muv_1;
    scan = (0.92f + (0.08f * sin((_e324.y * 140f))));
    let _e340 = bg_glow;
    let _e343 = scan;
    col = (mix(vec3<f32>(0.012f, 0.02f, 0.034f), vec3<f32>(0.032f, 0.068f, 0.115f), vec3(_e340)) * _e343);
    let _e346 = muv_1;
    let _e349 = muv_1;
    bx = min(_e346.x, (1f - _e349.x));
    let _e354 = muv_1;
    let _e357 = muv_1;
    by = min(_e354.y, (1f - _e357.y));
    let _e365 = bx;
    let _e366 = by;
    let _e371 = bx;
    let _e372 = by;
    frame_line = ((1f - smoothstep(0.012f, 0.028f, min(_e365, _e366))) * step(0.006f, min(_e371, _e372)));
    let _e377 = col;
    let _e382 = frame_line;
    col = (_e377 + ((vec3<f32>(0.1f, 0.34f, 0.52f) * _e382) * 0.65f));
    let _e390 = muv_1;
    let _e398 = muv_1;
    let _e402 = muv_1;
    div_top = (((1f - smoothstep(0.004f, 0.014f, abs((_e390.y - 0.72f)))) * step(0.05f, _e398.x)) * step(_e402.x, 0.95f));
    let _e411 = muv_1;
    let _e419 = muv_1;
    let _e423 = muv_1;
    div_bot = (((1f - smoothstep(0.004f, 0.014f, abs((_e411.y - 0.24f)))) * step(0.05f, _e419.x)) * step(_e423.x, 0.95f));
    let _e429 = col;
    let _e434 = div_top;
    let _e435 = div_bot;
    col = (_e429 + ((vec3<f32>(0.12f, 0.32f, 0.46f) * max(_e434, _e435)) * 0.55f));
    let _e441 = muv_1;
    let _e445 = muv_1;
    if ((_e441.y > 0.76f) && (_e445.y < 0.91f)) {
        {
            let _e450 = muv_1;
            let _e454 = muv_1;
            if ((_e450.x > 0.04f) && (_e454.x < 0.11f)) {
                {
                    let _e459 = muv_1;
                    let _e465 = muv_1;
                    ap = vec2<f32>(((_e459.x - 0.04f) / 0.07f), ((_e465.y - 0.76f) / 0.15f));
                    let _e473 = ap;
                    let _e480 = ap;
                    tri = step((abs((_e473.y - 0.5f)) * 1.4f), _e480.x);
                    let _e484 = col;
                    let _e485 = ind_turn_l;
                    if _e485 {
                        let _e490 = tri;
                        local_27 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e490) * 1.1f);
                    } else {
                        let _e498 = tri;
                        local_27 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e498);
                    }
                    let _e501 = local_27;
                    col = (_e484 + _e501);
                }
            } else {
                let _e503 = muv_1;
                let _e507 = muv_1;
                if ((_e503.x > 0.89f) && (_e507.x < 0.96f)) {
                    {
                        let _e512 = muv_1;
                        let _e518 = muv_1;
                        ap_1 = vec2<f32>(((_e512.x - 0.89f) / 0.07f), ((_e518.y - 0.76f) / 0.15f));
                        let _e526 = ap_1;
                        let _e534 = ap_1;
                        tri_1 = step((abs((_e526.y - 0.5f)) * 1.4f), (1f - _e534.x));
                        let _e539 = col;
                        let _e540 = ind_turn_r;
                        if _e540 {
                            let _e545 = tri_1;
                            local_28 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e545) * 1.1f);
                        } else {
                            let _e553 = tri_1;
                            local_28 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e553);
                        }
                        let _e556 = local_28;
                        col = (_e539 + _e556);
                    }
                } else {
                    let _e558 = muv_1;
                    let _e562 = muv_1;
                    if ((_e558.x > 0.12f) && (_e562.x < 0.88f)) {
                        {
                            let _e567 = muv_1;
                            tx = ((_e567.x - 0.12f) / 0.76f);
                            let _e574 = tx;
                            seg_f = (_e574 * 16f);
                            let _e578 = seg_f;
                            seg_idx = floor(_e578);
                            let _e581 = seg_f;
                            seg_loc = fract(_e581);
                            let _e585 = seg_loc;
                            let _e587 = seg_loc;
                            in_seg = (step(0.12f, _e585) * step(_e587, 0.88f));
                            let _e592 = seg_idx;
                            seg_t = ((_e592 + 0.5f) / 16f);
                            let _e600 = seg_t;
                            seg_h = mix(0.38f, 1f, _e600);
                            let _e603 = muv_1;
                            ty = ((_e603.y - 0.76f) / 0.15f);
                            let _e610 = in_seg;
                            let _e613 = ty;
                            let _e617 = ty;
                            let _e618 = seg_h;
                            if (((_e610 > 0.5f) && (_e613 >= 0f)) && (_e617 <= _e618)) {
                                {
                                    let _e621 = seg_t;
                                    let _e622 = rpm_n;
                                    lit_1 = (_e621 <= max(_e622, 0.12f));
                                    let _e627 = seg_t;
                                    if (_e627 > 0.84f) {
                                        local_30 = vec3<f32>(1.15f, 0.14f, 0.08f);
                                    } else {
                                        let _e634 = seg_t;
                                        if (_e634 > 0.68f) {
                                            local_29 = vec3<f32>(1.05f, 0.58f, 0.06f);
                                        } else {
                                            local_29 = vec3<f32>(0.24f, 0.86f, 1.08f);
                                        }
                                        let _e646 = local_29;
                                        local_30 = _e646;
                                    }
                                    let _e648 = local_30;
                                    seg_col = _e648;
                                    let _e650 = shift_led;
                                    if _e650 {
                                        {
                                            let _e653 = frame;
                                            pulse = (0.65f + (0.35f * sin((_e653.env_basis_x.w * 28f))));
                                            let _e662 = seg_col;
                                            let _e668 = pulse;
                                            seg_col = mix(_e662, vec3<f32>(1.25f, 0.12f, 0.1f), vec3((0.75f * _e668)));
                                            lit_1 = true;
                                        }
                                    }
                                    let _e673 = col;
                                    let _e674 = lit_1;
                                    if _e674 {
                                        let _e675 = seg_col;
                                        local_31 = (_e675 * 0.95f);
                                    } else {
                                        local_31 = vec3<f32>(0.04f, 0.08f, 0.11f);
                                    }
                                    let _e683 = local_31;
                                    col = (_e673 + _e683);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e685 = has_live;
    if _e685 {
        let _e686 = frame;
        local_32 = i32(clamp(floor((_e686.cockpit_mfd_ext.y + 0.5f)), 0f, 499f));
    } else {
        let _e696 = spd_n;
        local_32 = i32(clamp(floor(((_e696 * 260f) + 0.5f)), 0f, 499f));
    }
    let _e707 = local_32;
    spd_val = _e707;
    let _e709 = spd_val;
    d_h = ((_e709 / 100i) % 10i);
    let _e715 = spd_val;
    d_t = ((_e715 / 10i) % 10i);
    let _e721 = spd_val;
    d_o = (_e721 % 10i);
    let _e725 = muv_1;
    let _e729 = muv_1;
    let _e734 = muv_1;
    let _e739 = muv_1;
    if ((((_e725.y > 0.28f) && (_e729.y < 0.68f)) && (_e734.x > 0.08f)) && (_e739.x < 0.65f)) {
        {
            let _e744 = muv_1;
            ly = ((_e744.y - 0.32f) / 0.34f);
            let _e751 = ly;
            let _e754 = ly;
            if ((_e751 >= 0f) && (_e754 <= 1f)) {
                {
                    let _e762 = muv_1;
                    let _e766 = muv_1;
                    if ((_e762.x >= 0.1f) && (_e766.x <= 0.26f)) {
                        {
                            let _e771 = muv_1;
                            let _e777 = ly;
                            dp = vec2<f32>(((_e771.x - 0.1f) / 0.16f), _e777);
                            let _e780 = dp;
                            let _e782 = mfd_digit(_e780, 8i);
                            ghost = _e782;
                            let _e783 = d_h;
                            if (_e783 > 0i) {
                                let _e786 = dp;
                                let _e787 = d_h;
                                let _e788 = mfd_digit(_e786, _e787);
                                dig = _e788;
                            }
                        }
                    } else {
                        let _e789 = muv_1;
                        let _e793 = muv_1;
                        if ((_e789.x >= 0.28f) && (_e793.x <= 0.44f)) {
                            {
                                let _e798 = muv_1;
                                let _e804 = ly;
                                dp_1 = vec2<f32>(((_e798.x - 0.28f) / 0.16f), _e804);
                                let _e807 = dp_1;
                                let _e809 = mfd_digit(_e807, 8i);
                                ghost = _e809;
                                let _e810 = d_h;
                                let _e813 = d_t;
                                if ((_e810 > 0i) || (_e813 > 0i)) {
                                    let _e817 = dp_1;
                                    let _e818 = d_t;
                                    let _e819 = mfd_digit(_e817, _e818);
                                    dig = _e819;
                                }
                            }
                        } else {
                            let _e820 = muv_1;
                            let _e824 = muv_1;
                            if ((_e820.x >= 0.46f) && (_e824.x <= 0.62f)) {
                                {
                                    let _e829 = muv_1;
                                    let _e835 = ly;
                                    dp_2 = vec2<f32>(((_e829.x - 0.46f) / 0.16f), _e835);
                                    let _e838 = dp_2;
                                    let _e840 = mfd_digit(_e838, 8i);
                                    ghost = _e840;
                                    let _e841 = dp_2;
                                    let _e842 = d_o;
                                    let _e843 = mfd_digit(_e841, _e842);
                                    dig = _e843;
                                }
                            }
                        }
                    }
                    let _e844 = col;
                    let _e849 = ghost;
                    col = (_e844 + (vec3<f32>(0.025f, 0.05f, 0.07f) * _e849));
                    let _e852 = col;
                    let _e857 = dig;
                    col = (_e852 + ((vec3<f32>(0.76f, 0.94f, 1.05f) * _e857) * 1.15f));
                }
            } else {
                let _e862 = muv_1;
                let _e866 = muv_1;
                let _e871 = muv_1;
                let _e876 = muv_1;
                if ((((_e862.y > 0.285f) && (_e866.y < 0.312f)) && (_e871.x >= 0.44f)) && (_e876.x <= 0.62f)) {
                    {
                        let _e881 = col;
                        let _e882 = is_metric;
                        if _e882 {
                            local_33 = vec3<f32>(0.16499999f, 0.54f, 0.7125f);
                        } else {
                            local_33 = vec3<f32>(0.7125f, 0.555f, 0.27f);
                        }
                        let _e904 = local_33;
                        col = (_e881 + _e904);
                    }
                }
            }
        }
    }
    let _e906 = muv_1;
    let _e910 = muv_1;
    let _e915 = muv_1;
    let _e920 = muv_1;
    if ((((_e906.y > 0.28f) && (_e910.y < 0.68f)) && (_e915.x > 0.7f)) && (_e920.x < 0.92f)) {
        {
            let _e925 = muv_1;
            let _e931 = muv_1;
            gp = vec2<f32>(((_e925.x - 0.7f) / 0.22f), ((_e931.y - 0.28f) / 0.4f));
            let _e942 = gp;
            let _e945 = gp;
            let _e949 = gp;
            let _e952 = gp;
            g_box = (1f - smoothstep(0.04f, 0.09f, min(min(_e942.x, (1f - _e945.x)), min(_e949.y, (1f - _e952.y)))));
            let _e960 = shift_led;
            if _e960 {
                local_34 = vec3<f32>(1.15f, 0.12f, 0.08f);
            } else {
                local_34 = vec3<f32>(0.85f, 0.2f, 0.08f);
            }
            let _e970 = local_34;
            box_col = _e970;
            let _e972 = col;
            let _e973 = box_col;
            let _e974 = g_box;
            col = (_e972 + ((_e973 * _e974) * 0.55f));
            let _e979 = has_live;
            if _e979 {
                let _e980 = frame;
                local_35 = i32(round(_e980.cockpit_mfd_ext.x));
            } else {
                local_35 = 0i;
            }
            let _e987 = local_35;
            raw_gear = _e987;
            let _e989 = raw_gear;
            if (_e989 < 0i) {
                local_37 = 11i;
            } else {
                let _e993 = raw_gear;
                if (_e993 == 0i) {
                    local_36 = 10i;
                } else {
                    let _e997 = raw_gear;
                    local_36 = clamp(_e997, 1i, 9i);
                }
                let _e1002 = local_36;
                local_37 = _e1002;
            }
            let _e1004 = local_37;
            gear_glyph = _e1004;
            let _e1006 = gp;
            dp_3 = clamp(((_e1006 - vec2<f32>(0.16f, 0.12f)) / vec2<f32>(0.68f, 0.76f)), vec2(0f), vec2(1f));
            let _e1021 = gp;
            let _e1025 = gp;
            let _e1030 = gp;
            let _e1035 = gp;
            if ((((_e1021.x > 0.16f) && (_e1025.x < 0.84f)) && (_e1030.y > 0.12f)) && (_e1035.y < 0.88f)) {
                {
                    let _e1040 = dp_3;
                    let _e1041 = gear_glyph;
                    let _e1042 = mfd_digit(_e1040, _e1041);
                    gd = _e1042;
                    let _e1044 = raw_gear;
                    if (_e1044 < 0i) {
                        local_38 = vec3<f32>(1.1f, 0.82f, 0.18f);
                    } else {
                        local_38 = vec3<f32>(1.15f, 0.34f, 0.1f);
                    }
                    let _e1056 = local_38;
                    gcol = _e1056;
                    let _e1058 = col;
                    let _e1059 = gcol;
                    let _e1060 = gd;
                    col = (_e1058 + ((_e1059 * _e1060) * 1.25f));
                }
            }
        }
    }
    let _e1065 = muv_1;
    let _e1069 = muv_1;
    if ((_e1065.y > 0.13f) && (_e1069.y < 0.2f)) {
        {
            let _e1074 = muv_1;
            let _e1078 = muv_1;
            if ((_e1074.x > 0.08f) && (_e1078.x < 0.46f)) {
                {
                    let _e1083 = muv_1;
                    fx = ((_e1083.x - 0.08f) / 0.38f);
                    let _e1090 = col;
                    let _e1091 = fx;
                    let _e1092 = fuel_n;
                    if (_e1091 <= _e1092) {
                        local_39 = vec3<f32>(0.135f, 0.585f, 0.315f);
                    } else {
                        local_39 = vec3<f32>(0.03f, 0.06f, 0.08f);
                    }
                    let _e1109 = local_39;
                    col = (_e1090 + _e1109);
                }
            } else {
                let _e1111 = muv_1;
                let _e1115 = muv_1;
                if ((_e1111.x > 0.54f) && (_e1115.x < 0.92f)) {
                    {
                        let _e1120 = muv_1;
                        px = ((_e1120.x - 0.54f) / 0.38f);
                        let _e1127 = boost_n;
                        let _e1128 = rpm_n;
                        bar = max(_e1127, (_e1128 * 0.75f));
                        let _e1133 = col;
                        let _e1134 = px;
                        let _e1135 = bar;
                        if (_e1134 <= _e1135) {
                            local_40 = vec3<f32>(0.78400004f, 0.49600002f, 0.112f);
                        } else {
                            local_40 = vec3<f32>(0.03f, 0.06f, 0.08f);
                        }
                        let _e1152 = local_40;
                        col = (_e1133 + _e1152);
                    }
                }
            }
        }
    } else {
        let _e1154 = muv_1;
        let _e1158 = muv_1;
        if ((_e1154.y > 0.05f) && (_e1158.y < 0.11f)) {
            {
                let _e1163 = muv_1;
                let _e1167 = muv_1;
                if ((_e1163.x > 0.1f) && (_e1167.x < 0.26f)) {
                    {
                        let _e1172 = col;
                        let _e1173 = warn_abs;
                        if _e1173 {
                            local_41 = vec3<f32>(1.0925f, 0.684f, 0.076f);
                        } else {
                            local_41 = vec3<f32>(0.03f, 0.04f, 0.05f);
                        }
                        let _e1189 = local_41;
                        col = (_e1172 + _e1189);
                    }
                } else {
                    let _e1191 = muv_1;
                    let _e1195 = muv_1;
                    if ((_e1191.x > 0.32f) && (_e1195.x < 0.48f)) {
                        {
                            let _e1200 = col;
                            let _e1201 = warn_tcs;
                            if _e1201 {
                                local_42 = vec3<f32>(1.0925f, 0.62700003f, 0.056999996f);
                            } else {
                                local_42 = vec3<f32>(0.03f, 0.04f, 0.05f);
                            }
                            let _e1217 = local_42;
                            col = (_e1200 + _e1217);
                        }
                    } else {
                        let _e1219 = muv_1;
                        let _e1223 = muv_1;
                        if ((_e1219.x > 0.54f) && (_e1223.x < 0.7f)) {
                            {
                                let _e1228 = col;
                                let _e1229 = warn_hb;
                                if _e1229 {
                                    local_43 = vec3<f32>(1.26f, 0.12599999f, 0.105f);
                                } else {
                                    local_43 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                }
                                let _e1245 = local_43;
                                col = (_e1228 + _e1245);
                            }
                        } else {
                            let _e1247 = muv_1;
                            let _e1251 = muv_1;
                            if ((_e1247.x > 0.76f) && (_e1251.x < 0.92f)) {
                                {
                                    let _e1256 = col;
                                    let _e1257 = ind_highbeam;
                                    if _e1257 {
                                        local_44 = vec3<f32>(0.189f, 0.60899997f, 1.4175f);
                                    } else {
                                        local_44 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                    }
                                    let _e1273 = local_44;
                                    col = (_e1256 + _e1273);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1275 = col;
    return _e1275;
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
    let _e219 = d_4;
    if (_e219 < 12f) {
        let _e222 = colour_1;
        return _e222;
    }
    let _e230 = frame;
    if (_e230.sun_color.w >= 0f) {
        {
            let _e235 = frame;
            fog_start = _e235.fog_color.w;
            let _e239 = frame;
            fog_dens = max(_e239.fog_params.x, 0f);
            let _e246 = d_4;
            let _e247 = fog_start;
            let _e252 = fog_dens;
            fog_dist = (1f - exp2((-(max((_e246 - _e247), 0f)) * _e252)));
            let _e257 = view_dir_1;
            vd_hp = _e257;
            let _e259 = up_2;
            up_hp = _e259;
            let _e261 = vd_hp;
            let _e262 = up_hp;
            let _e264 = d_4;
            let _e266 = frame;
            world_y = ((dot(_e261, _e262) * _e264) + _e266.car_light_bot.w);
            let _e271 = frame;
            let _e274 = frame;
            h_span = max((_e271.fog_params.z - _e274.fog_params.y), 1f);
            let _e281 = world_y;
            let _e282 = frame;
            let _e286 = h_span;
            h_u = f32(clamp(((_e281 - _e282.fog_params.y) / _e286), 0f, 1f));
            let _e293 = h_u;
            let _e294 = h_u;
            let _e298 = h_u;
            h_smooth = ((_e293 * _e294) * (3f - (2f * _e298)));
            let _e303 = fog_dist;
            let _e305 = h_smooth;
            let _e306 = frame;
            fog_amt = clamp((_e303 * (1f - (_e305 * _e306.fog_params.w))), 0f, 1f);
            let _e315 = fog_amt;
            let _e318 = d_4;
            fog_amt = max(_e315, smoothstep(6500f, 11500f, _e318));
            let _e321 = d_4;
            sc_dist = clamp((_e321 / 6000f), 0f, 1f);
            let _e328 = frame;
            fog_col = _e328.fog_color.xyz;
            let _e332 = sc_dist;
            if (!(kMobileFast) || (_e332 > 0.01f)) {
                {
                    let _e336 = view_dir_1;
                    let _e337 = sun_2;
                    let _e342 = frame;
                    sc_ang = pow(clamp(dot(_e336, _e337), 0f, 1f), max(_e342.fog_scatter.w, 1f));
                    let _e349 = fog_col;
                    let _e350 = frame;
                    let _e353 = sc_dist;
                    let _e354 = sc_ang;
                    fog_col = mix(_e349, _e350.fog_scatter.xyz, vec3((_e353 * _e354)));
                }
            }
        }
    } else {
        {
            let _e360 = d_4;
            fog_amt = (0.78f * (1f - exp((-(max((_e360 - 60f), 0f)) / 1400f))));
            let _e371 = view_dir_1;
            let _e372 = sun_2;
            sc_ang_1 = pow(clamp(dot(_e371, _e372), 0f, 1f), 6f);
            let _e388 = sc_ang_1;
            fog_col = mix(vec3<f32>(0.46f, 0.54f, 0.66f), vec3<f32>(0.95f, 0.85f, 0.68f), vec3((_e388 * 0.5f)));
        }
    }
    let _e393 = is_additive_1;
    if _e393 {
        let _e394 = colour_1;
        let _e396 = fog_amt;
        return (_e394 * (1f - _e396));
    }
    let _e399 = colour_1;
    let _e401 = fog_amt;
    let _e404 = fog_amt;
    let _e405 = fog_col;
    let _e407 = alpha_w_1;
    return ((_e399 * (1f - _e401)) + ((_e404 * _e405) * _e407));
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
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_159: f32;
    var local_160: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var is_add_pass: bool;
    var local_161: f32;
    var haze_alpha: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_162: f32;
    var local_163: f32;
    var encoded_rgb: vec3<f32>;

    let _e205 = draw;
    klass = u32(round(_e205.params.x));
    let _e211 = draw;
    flags = u32(round(_e211.params.y));
    let _e217 = draw;
    draw_tint = _e217.tint;
    if (kCarPassMode == 2i) {
        {
            let _e222 = flags;
            if ((_e222 & kFlagSlot1_) != 0u) {
                let _e228 = v_uv0_1;
                let _e229 = textureSample(slot1_tex, slot1_smp, _e228);
                local_45 = mix(vec3(1f), _e229.xyz, vec3(0.25f));
            } else {
                local_45 = vec3(1f);
            }
            let _e237 = local_45;
            lens_tex = _e237;
            let _e239 = draw_tint;
            let _e243 = draw_tint;
            is_red = ((_e239.x > 0.15f) && (_e243.y < 0.05f));
            let _e249 = draw_tint;
            let _e253 = draw_tint;
            let _e258 = draw_tint;
            is_amber = (((_e249.x > 0.35f) && (_e253.y > 0.1f)) && (_e258.z < 0.05f));
            let _e264 = is_red;
            if _e264 {
                local_47 = vec3<f32>(0.92f, 0.1f, 0.07f);
            } else {
                let _e269 = is_amber;
                if _e269 {
                    local_46 = vec3<f32>(0.95f, 0.54f, 0.09f);
                } else {
                    local_46 = vec3<f32>(0.88f, 0.9f, 0.93f);
                }
                let _e279 = local_46;
                local_47 = _e279;
            }
            let _e281 = local_47;
            trans = _e281;
            let _e283 = trans;
            let _e284 = lens_tex;
            let _e290 = clamp((_e283 * _e284), vec3(0.03f), vec3(1f));
            out_color = vec4<f32>(_e290.x, _e290.y, _e290.z, 1f);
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
            let _e329 = frame;
            stripe_rgb = _e329.stripe.xyz;
            let _e333 = draw;
            submat = u32((max(_e333.params.z, 0f) + 0.5f));
            let _e342 = kIsInstPass;
            let _e343 = kIsPlayerDrive;
            let _e345 = flags;
            if (_e342 || (!(_e343) && ((_e345 & kFlagInstanced) != 0u))) {
                {
                    let _e351 = v_instance_1;
                    let _e353 = global.car_instances[_e351];
                    stripe_rgb = _e353.stripe.xyz;
                    let _e356 = kIsGlassAdd;
                    if !(_e356) {
                        {
                            let _e358 = flags;
                            ch = ((_e358 >> 14u) & 31u);
                            let _e364 = ch;
                            let _e367 = ch;
                            if ((_e364 > 0u) && (_e367 < 30u)) {
                                {
                                    let _e371 = ch;
                                    let _e372 = v_instance_1;
                                    let _e376 = global.car_instances[_e372].lamp_rgb[_e371];
                                    lrgb = _e376.xyz;
                                    let _e379 = lrgb;
                                    let _e381 = lrgb;
                                    let _e383 = lrgb;
                                    if (max(_e379.x, max(_e381.y, _e383.z)) > 0.0001f) {
                                        {
                                            let _e389 = draw_tint;
                                            let _e391 = lrgb;
                                            draw_tint.x = _e391.x;
                                            draw_tint.y = _e391.y;
                                            draw_tint.z = _e391.z;
                                            let _e398 = flags;
                                            flags = (_e398 | kFlagLampEmissive);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e400 = kIsGlassAdd;
            let _e401 = flags;
            if (_e400 || ((_e401 & kFlagNoSlot0_) != 0u)) {
                local_48 = vec4<f32>(1f, 1f, 1f, 0f);
            } else {
                let _e411 = v_uv0_1;
                let _e412 = textureSample(slot0_tex, slot0_smp, _e411);
                local_48 = _e412;
            }
            let _e414 = local_48;
            t0_ = _e414;
            let _e419 = kIsGlassAdd;
            let _e421 = flags;
            if (!(_e419) && ((_e421 & kFlagSlot1_) != 0u)) {
                {
                    let _e426 = kAllowOpaqueMats;
                    let _e427 = klass;
                    if (_e426 && (_e427 == kCarbon)) {
                        let _e430 = v_uv1_1;
                        local_49 = (_e430 * 1.5f);
                    } else {
                        let _e433 = v_uv0_1;
                        local_49 = _e433;
                    }
                    let _e435 = local_49;
                    uv1_s = _e435;
                    let _e437 = uv1_s;
                    let _e438 = textureSample(slot1_tex, slot1_smp, _e437);
                    t1_ = _e438;
                }
            }
            let _e439 = frame;
            let _e442 = v_position_1;
            to_eye_car = (_e439.eye.xyz - _e442);
            let _e445 = to_eye_car;
            eye_dist = length(_e445);
            let _e448 = to_eye_car;
            let _e449 = eye_dist;
            view = vec3<f32>((_e448 / vec3(max(_e449, 0.0001f))));
            let _e456 = v_normal_1;
            let _e461 = safe_unit(_e456, vec3<f32>(0f, 1f, 0f));
            n_geom = _e461;
            let _e463 = n_geom;
            let _e464 = view;
            if (dot(_e463, _e464) < 0f) {
                local_50 = -1f;
            } else {
                local_50 = 1f;
            }
            let _e472 = local_50;
            flip_n = _e472;
            let _e474 = n_geom;
            let _e475 = flip_n;
            n_smooth = (_e474 * _e475);
            let _e478 = n_smooth;
            n_6 = _e478;
            let _e490 = flags;
            let _e495 = kIsInstPass;
            let _e498 = eye_dist;
            need_tb_nm = (((_e490 & kFlagNormalMap) != 0u) && ((!(kMobileFast) || !(_e495)) || (_e498 < 16f)));
            let _e504 = kAllowOpaqueMats;
            let _e505 = need_tb_nm;
            let _e506 = klass;
            let _e508 = kIsInstPass;
            let _e510 = flags;
            let _e518 = klass;
            let _e521 = klass;
            let _e523 = submat;
            let _e526 = submat;
            if (_e504 && (((_e505 || ((_e506 == kPaint) && (kEnableCarDetail || (!(_e508) && ((_e510 & kFlagCarbonTex) != 0u))))) || (_e518 == kCarbon)) || ((_e521 == kRim) && ((_e523 == 3u) || (_e526 == 13u))))) {
                {
                    let _e533 = n_6;
                    if (abs(_e533.y) < 0.95f) {
                        local_51 = vec3<f32>(0f, 1f, 0f);
                    } else {
                        local_51 = vec3<f32>(1f, 0f, 0f);
                    }
                    let _e547 = local_51;
                    up_ref = _e547;
                    let _e549 = up_ref;
                    let _e550 = n_6;
                    let _e556 = safe_unit(cross(_e549, _e550), vec3<f32>(1f, 0f, 0f));
                    T_fb = _e556;
                    let _e558 = n_6;
                    let _e559 = T_fb;
                    B_fb = cross(_e558, _e559);
                    let _e562 = v_tangent_1;
                    let _e563 = v_tangent_1;
                    let _e567 = v_bitangent_1;
                    let _e568 = v_bitangent_1;
                    if ((dot(_e562, _e563) > 0.0001f) && (dot(_e567, _e568) > 0.0001f)) {
                        {
                            let _e573 = v_tangent_1;
                            let _e574 = n_6;
                            let _e575 = v_tangent_1;
                            let _e576 = n_6;
                            let _e580 = T_fb;
                            let _e581 = safe_unit((_e573 - (_e574 * dot(_e575, _e576))), _e580);
                            T_frame = _e581;
                            let _e582 = v_bitangent_1;
                            let _e583 = n_6;
                            let _e584 = v_bitangent_1;
                            let _e585 = n_6;
                            let _e589 = B_fb;
                            let _e590 = safe_unit((_e582 - (_e583 * dot(_e584, _e585))), _e589);
                            B_frame = _e590;
                        }
                    } else {
                        {
                            let _e591 = T_fb;
                            T_frame = _e591;
                            let _e592 = B_fb;
                            B_frame = _e592;
                        }
                    }
                }
            }
            let _e593 = kAllowOpaqueMats;
            let _e596 = need_tb_nm;
            if ((_e593 && !(kEnvProbe)) && _e596) {
                {
                    let _e598 = klass;
                    if (_e598 == kCarbon) {
                        let _e600 = v_uv1_1;
                        local_53 = (_e600 * 1.5f);
                    } else {
                        let _e603 = flags;
                        if ((_e603 & kFlagNormalUv1_) != 0u) {
                            let _e607 = v_uv1_1;
                            local_52 = _e607;
                        } else {
                            let _e608 = v_uv0_1;
                            local_52 = _e608;
                        }
                        let _e610 = local_52;
                        local_53 = _e610;
                    }
                    let _e612 = local_53;
                    nm_uv = _e612;
                    let _e614 = nm_uv;
                    let _e615 = textureSample(normal_map_tex, normal_map_smp, _e614);
                    nm_xy = ((_e615.xy * 2f) - vec2(1f));
                    let _e623 = klass;
                    if (_e623 == kInterior) {
                        local_55 = 0.5f;
                    } else {
                        let _e626 = klass;
                        if (_e626 == kTyre) {
                            local_54 = 1.15f;
                        } else {
                            local_54 = 1f;
                        }
                        let _e631 = local_54;
                        local_55 = _e631;
                    }
                    let _e633 = local_55;
                    nm_strength = _e633;
                    let _e635 = nm_xy;
                    let _e636 = nm_strength;
                    nm_xy = (_e635 * _e636);
                    let _e639 = nm_xy;
                    let _e640 = nm_xy;
                    nz = sqrt(max((1f - dot(_e639, _e640)), 0.04f));
                    let _e647 = T_frame;
                    let _e648 = nm_xy;
                    let _e651 = B_frame;
                    let _e652 = nm_xy;
                    let _e656 = n_6;
                    let _e657 = nz;
                    n_6 = normalize((((_e647 * _e648.x) + (_e651 * _e652.y)) + (_e656 * _e657)));
                }
            }
            let _e661 = view;
            let _e663 = n_6;
            r = reflect(-(_e661), _e663);
            let _e666 = n_6;
            let _e667 = view;
            nv = clamp(dot(_e666, _e667), 0f, 1f);
            let _e673 = flags;
            if ((_e673 & kFlagFlat) != 0u) {
                let _e677 = draw_tint;
                local_56 = _e677.xyz;
            } else {
                let _e679 = t0_;
                local_56 = _e679.xyz;
            }
            let _e682 = local_56;
            base = _e682;
            let _e713 = kAllowOpaqueMats;
            let _e714 = flags;
            if (_e713 && ((_e714 & kFlagGrille) != 0u)) {
                {
                    let _e719 = flags;
                    if ((_e719 & kFlagCutout) != 0u) {
                        {
                            let _e723 = t1_;
                            if (_e723.w < 0.35f) {
                                discard;
                            }
                            let _e727 = t1_;
                            alpha_2 = _e727.w;
                        }
                    }
                    let _e729 = t1_;
                    base = _e729.xyz;
                }
            }
            let _e731 = kAllowOpaqueMats;
            let _e732 = klass;
            if (_e731 && (_e732 == kPaint)) {
                {
                    let _e735 = draw_tint;
                    paint_col = _e735.xyz;
                    let _e738 = kIsInstPass;
                    let _e739 = flags;
                    is_inst_paint = (_e738 || ((_e739 & kFlagInstanced) != 0u));
                    let _e745 = is_inst_paint;
                    let _e747 = v_instance_1;
                    let _e751 = global.car_instances[_e747].lamp_rgb[0];
                    if (_e745 && (_e751.w > 0.5f)) {
                        {
                            let _e757 = v_instance_1;
                            let _e761 = global.car_instances[_e757].lamp_rgb[0];
                            paint_col = _e761.xyz;
                        }
                    }
                    let _e763 = is_inst_paint;
                    if _e763 {
                        let _e764 = v_instance_1;
                        let _e766 = global.car_instances[_e764];
                        local_57 = _e766.stripe.w;
                    } else {
                        local_57 = 0f;
                    }
                    let _e771 = local_57;
                    inst_fin_enc = _e771;
                    let _e773 = kIsInstPass;
                    let _e775 = flags;
                    let _e780 = frame;
                    let _e788 = submat;
                    let _e792 = submat;
                    let _e796 = submat;
                    let _e801 = frame.region_finish[(_e796 - 1u)];
                    use_reg = ((((!(_e773) && (((_e775 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e780.drive.w < 0.5f)))) && (_e788 >= 1u)) && (_e792 <= 3u)) && (_e801.w > 0.5f));
                    let _e807 = use_reg;
                    if _e807 {
                        let _e808 = submat;
                        let _e813 = frame.region_finish[(_e808 - 1u)];
                        local_58 = _e813;
                    } else {
                        let _e814 = frame;
                        local_58 = _e814.paint_finish;
                    }
                    let _e817 = local_58;
                    reg_fin = _e817;
                    let _e819 = use_reg;
                    if _e819 {
                        let _e820 = submat;
                        let _e825 = frame.region_two_tone[(_e820 - 1u)];
                        local_59 = _e825;
                    } else {
                        let _e826 = frame;
                        local_59 = _e826.paint_two_tone;
                    }
                    let _e829 = local_59;
                    reg_tt = _e829;
                    let _e831 = kIsInstPass;
                    if _e831 {
                        let _e832 = inst_fin_enc;
                        if (_e832 > 0.5f) {
                            let _e835 = inst_fin_enc;
                            local_62 = (i32((_e835 + 0.5f)) - 1i);
                        } else {
                            let _e841 = draw;
                            if (_e841.params.w > 0.5f) {
                                let _e846 = draw;
                                local_61 = (i32((_e846.params.w + 0.5f)) - 1i);
                            } else {
                                let _e854 = flags;
                                if ((_e854 & kFlagMetallic) != 0u) {
                                    local_60 = 1i;
                                } else {
                                    local_60 = 0i;
                                }
                                let _e861 = local_60;
                                local_61 = _e861;
                            }
                            let _e863 = local_61;
                            local_62 = _e863;
                        }
                        let _e865 = local_62;
                        local_68 = _e865;
                    } else {
                        let _e866 = use_reg;
                        if _e866 {
                            let _e867 = reg_fin;
                            local_67 = i32((_e867.x + 0.5f));
                        } else {
                            let _e872 = draw;
                            if (_e872.params.w > 0.5f) {
                                let _e877 = draw;
                                local_66 = (i32((_e877.params.w + 0.5f)) - 1i);
                            } else {
                                let _e885 = flags;
                                let _e890 = frame;
                                if (((_e885 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e890.drive.w < 0.5f))) {
                                    let _e897 = frame;
                                    local_65 = i32((_e897.paint_finish.x + 0.5f));
                                } else {
                                    let _e903 = inst_fin_enc;
                                    if (_e903 > 0.5f) {
                                        let _e906 = inst_fin_enc;
                                        local_64 = (i32((_e906 + 0.5f)) - 1i);
                                    } else {
                                        let _e912 = flags;
                                        if ((_e912 & kFlagMetallic) != 0u) {
                                            local_63 = 1i;
                                        } else {
                                            local_63 = 0i;
                                        }
                                        let _e919 = local_63;
                                        local_64 = _e919;
                                    }
                                    let _e921 = local_64;
                                    local_65 = _e921;
                                }
                                let _e923 = local_65;
                                local_66 = _e923;
                            }
                            let _e925 = local_66;
                            local_67 = _e925;
                        }
                        let _e927 = local_67;
                        local_68 = _e927;
                    }
                    let _e929 = local_68;
                    finish = _e929;
                    let _e931 = draw_tint;
                    xml_paint_scale = clamp(_e931.w, 0.15f, 1.85f);
                    let _e937 = finish;
                    if (_e937 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e946 = finish;
                        if (_e946 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e950 = is_inst_paint;
                                let _e952 = use_reg;
                                use_matte_ubo = (!(_e950) && !(_e952));
                                let _e956 = use_matte_ubo;
                                if _e956 {
                                    let _e957 = frame;
                                    local_69 = clamp(_e957.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_69 = 1.32f;
                                }
                                let _e965 = local_69;
                                m_fidx = _e965;
                                let _e967 = use_matte_ubo;
                                if _e967 {
                                    let _e968 = frame;
                                    local_70 = clamp(_e968.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_70 = 0.3f;
                                }
                                let _e976 = local_70;
                                m_fscl = _e976;
                                let _e978 = use_matte_ubo;
                                if _e978 {
                                    let _e979 = frame;
                                    local_71 = clamp(_e979.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_71 = 0.25f;
                                }
                                let _e987 = local_71;
                                m_cube = _e987;
                                let _e989 = m_fidx;
                                let _e992 = m_fidx;
                                m_f0_ = ((_e989 - 1f) / (_e992 + 1f));
                                let _e997 = use_matte_ubo;
                                if _e997 {
                                    let _e998 = frame;
                                    local_72 = clamp(_e998.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_72 = 12f;
                                }
                                let _e1006 = local_72;
                                m_p2_ = _e1006;
                                metal = 0.04f;
                                let _e1010 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e1010) * 0.032f)), 0.14f, 0.42f);
                                let _e1018 = m_f0_;
                                let _e1019 = m_f0_;
                                let _e1021 = m_fscl;
                                let _e1025 = m_cube;
                                reflectivity = clamp(((((_e1018 * _e1019) * max(_e1021, 0.18f)) * max(_e1025, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1034 = kIsInstPass;
                            let _e1036 = finish;
                            if (!(_e1034) && (_e1036 == 3i)) {
                                {
                                    let _e1041 = nv;
                                    let _e1042 = nv;
                                    sin2_t = (max((1f - (_e1041 * _e1042)), 0f) / 2.4025f);
                                    let _e1053 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1053), 0f));
                                    let _e1059 = reg_fin;
                                    tt_scale = max(_e1059.y, 0.15f);
                                    let _e1064 = reg_fin;
                                    tt_bias = _e1064.z;
                                    let _e1067 = reg_tt;
                                    tt_pow = max(_e1067.w, 1f);
                                    let _e1073 = cos_t;
                                    let _e1075 = tt_pow;
                                    let _e1083 = tt_scale;
                                    let _e1088 = tt_bias;
                                    fres = clamp(((pow((1f - _e1073), clamp((_e1075 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1083 * 2.2f))) + _e1088), 0f, 1f);
                                    let _e1094 = paint_col;
                                    let _e1095 = reg_tt;
                                    let _e1097 = fres;
                                    paint_col = mix(_e1094, _e1095.xyz, vec3(_e1097));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1106 = finish;
                                if (_e1106 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1112 = kIsInstPass;
                                    let _e1114 = finish;
                                    if (!(_e1112) && (_e1114 == 5i)) {
                                        {
                                            let _e1118 = n_6;
                                            an_c = abs(_e1118);
                                            let _e1121 = an_c;
                                            let _e1123 = an_c;
                                            let _e1126 = an_c;
                                            let _e1128 = an_c;
                                            if ((_e1121.y >= _e1123.x) && (_e1126.y >= _e1128.z)) {
                                                let _e1132 = v_local_pos_1;
                                                local_74 = _e1132.xz;
                                            } else {
                                                let _e1134 = an_c;
                                                let _e1136 = an_c;
                                                if (_e1134.x >= _e1136.z) {
                                                    let _e1139 = v_local_pos_1;
                                                    local_73 = _e1139.zy;
                                                } else {
                                                    let _e1141 = v_local_pos_1;
                                                    local_73 = _e1141.xy;
                                                }
                                                let _e1144 = local_73;
                                                local_74 = _e1144;
                                            }
                                            let _e1146 = local_74;
                                            cuv = _e1146;
                                            let _e1148 = flags;
                                            if ((_e1148 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1152 = cuv;
                                                    cf_uv = (_e1152 * 12f);
                                                    let _e1156 = cf_uv;
                                                    let _e1157 = textureSample(slot1_tex, slot1_smp, _e1156);
                                                    cf_diff = _e1157.xyz;
                                                    let _e1160 = cf_uv;
                                                    let _e1161 = textureSample(normal_map_tex, normal_map_smp, _e1160);
                                                    cf_nm = (((_e1161.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1172 = cf_nm;
                                                    let _e1173 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1172, _e1173)), 0.04f));
                                                    let _e1180 = T_frame;
                                                    let _e1181 = cf_nm;
                                                    let _e1184 = B_frame;
                                                    let _e1185 = cf_nm;
                                                    let _e1189 = n_6;
                                                    let _e1190 = cf_nz;
                                                    n_6 = normalize((((_e1180 * _e1181.x) + (_e1184 * _e1185.y)) + (_e1189 * _e1190)));
                                                    let _e1194 = view;
                                                    let _e1196 = n_6;
                                                    r = reflect(-(_e1194), _e1196);
                                                    let _e1198 = n_6;
                                                    let _e1199 = view;
                                                    nv = clamp(dot(_e1198, _e1199), 0f, 1f);
                                                    let _e1204 = cf_diff;
                                                    let _e1207 = paint_col;
                                                    let _e1208 = cf_diff;
                                                    paint_col = mix((_e1204 * 0.65f), ((_e1207 * _e1208) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1215 = v_local_pos_1;
                                                    let _e1219 = v_local_pos_1;
                                                    wuv = ((_e1215.xz * 55f) + (_e1219.yy * 55f));
                                                    let _e1225 = wuv;
                                                    let _e1228 = wuv;
                                                    weave = (sin(_e1225.x) * cos(_e1228.y));
                                                    let _e1233 = paint_col;
                                                    let _e1236 = paint_col;
                                                    let _e1241 = weave;
                                                    paint_col = mix((_e1233 * 0.22f), (_e1236 * 0.52f), vec3((0.5f + (0.5f * _e1241))));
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
                                        let _e1252 = kAllowFullSpecial;
                                        let _e1253 = finish;
                                        if (_e1252 && (_e1253 == 6i)) {
                                            {
                                                let _e1257 = v_local_pos_1;
                                                let _e1261 = v_local_pos_1;
                                                let _e1265 = fbm((_e1261.xz * 6f));
                                                ring = sin((((_e1257.z * 16f) + (_e1265 * 4f)) * 3.14159f));
                                                let _e1273 = paint_col;
                                                let _e1276 = paint_col;
                                                let _e1281 = ring;
                                                paint_col = mix((_e1273 * 0.45f), (_e1276 * 1.05f), vec3((0.5f + (0.5f * _e1281))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1291 = kAllowFullSpecial;
                                            let _e1292 = finish;
                                            if (_e1291 && (_e1292 == 7i)) {
                                                {
                                                    let _e1296 = v_local_pos_1;
                                                    let _e1300 = v_local_pos_1;
                                                    let _e1306 = fbm(((_e1296.xz * 3.2f) + vec2((_e1300.y * 2.4f))));
                                                    c1_ = _e1306;
                                                    let _e1308 = v_local_pos_1;
                                                    let _e1312 = v_local_pos_1;
                                                    let _e1321 = fbm((((_e1308.xz * 5.8f) - vec2((_e1312.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1321;
                                                    let _e1323 = paint_col;
                                                    dark_c = (_e1323 * 0.3f);
                                                    let _e1327 = paint_col;
                                                    let _e1328 = reg_tt;
                                                    mid_c = mix(_e1327, _e1328.xyz, vec3(0.6f));
                                                    let _e1334 = c1_;
                                                    if (_e1334 < 0.42f) {
                                                        let _e1337 = dark_c;
                                                        local_76 = _e1337;
                                                    } else {
                                                        let _e1338 = c2_;
                                                        if (_e1338 > 0.56f) {
                                                            let _e1341 = mid_c;
                                                            local_75 = _e1341;
                                                        } else {
                                                            let _e1342 = paint_col;
                                                            local_75 = _e1342;
                                                        }
                                                        let _e1344 = local_75;
                                                        local_76 = _e1344;
                                                    }
                                                    let _e1346 = local_76;
                                                    paint_col = _e1346;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1353 = flags;
                                                    if ((_e1353 & kFlagMetallic) != 0u) {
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
                    let _e1360 = use_reg;
                    let _e1362 = finish;
                    let _e1365 = finish;
                    let _e1369 = finish;
                    if (!(_e1360) && (((_e1362 == 0i) || (_e1365 == 1i)) || (_e1369 == 2i))) {
                        {
                            let _e1374 = kIsInstPass;
                            let _e1376 = flags;
                            if (!(_e1374) && ((_e1376 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1381 = frame;
                                    m_scale = _e1381.paint_shader_d.y;
                                    let _e1385 = m_scale;
                                    if (_e1385 > 0.001f) {
                                        {
                                            let _e1388 = frame;
                                            m_pow = clamp(_e1388.paint_shader_c.w, 0.25f, 16f);
                                            let _e1395 = frame;
                                            m_bias = _e1395.paint_shader_d.x;
                                            let _e1400 = nv;
                                            let _e1402 = m_pow;
                                            let _e1404 = m_scale;
                                            let _e1406 = m_bias;
                                            m_t = clamp(((pow((1f - _e1400), _e1402) * _e1404) + _e1406), 0f, 1f);
                                            let _e1412 = paint_col;
                                            let _e1413 = frame;
                                            let _e1416 = m_t;
                                            let _e1418 = t0_;
                                            paint_col = mix(_e1412, _e1413.paint_shader_c.xyz, vec3((_e1416 * (1f - _e1418.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1424 = finish;
                                if (_e1424 == 1i) {
                                    {
                                        let _e1427 = paint_col;
                                        inst_flop = (_e1427 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1435 = nv;
                                        m_t_1 = clamp((pow((1f - _e1435), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1445 = paint_col;
                                        let _e1446 = inst_flop;
                                        let _e1447 = m_t_1;
                                        let _e1449 = t0_;
                                        paint_col = mix(_e1445, _e1446, vec3((_e1447 * (1f - _e1449.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1455 = flags;
                    if ((_e1455 & kFlagStripe) != 0u) {
                        let _e1459 = t0_;
                        let _e1461 = stripe_rgb;
                        local_77 = (_e1459.xyz * _e1461);
                    } else {
                        let _e1463 = t0_;
                        local_77 = _e1463.xyz;
                    }
                    let _e1466 = local_77;
                    texel = _e1466;
                    let _e1468 = paint_col;
                    let _e1469 = texel;
                    let _e1470 = t0_;
                    base = mix(_e1468, _e1469, vec3(_e1470.w));
                    let _e1474 = use_reg;
                    let _e1476 = draw;
                    let _e1482 = finish;
                    let _e1485 = finish;
                    let _e1489 = finish;
                    let _e1494 = xml_paint_scale;
                    if (((!(_e1474) && (_e1476.params.w <= 0.5f)) && (((_e1482 == 0i) || (_e1485 == 1i)) || (_e1489 == 2i))) && (abs((_e1494 - 1f)) > 0.01f)) {
                        {
                            let _e1501 = xml_paint_scale;
                            paint_scale = _e1501;
                        }
                    }
                    let _e1502 = paint_metallic;
                    let _e1504 = t0_;
                    paint_metallic = (_e1502 * (1f - _e1504.w));
                    let _e1508 = paint_scale;
                    let _e1510 = t0_;
                    paint_scale = mix(_e1508, 1f, _e1510.w);
                    let _e1513 = flags;
                    if ((_e1513 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1517 = t0_;
                            base = _e1517.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1521 = kIsInstPass;
                    if !(_e1521) {
                        {
                            let _e1523 = flags;
                            let _e1527 = frame;
                            if (((_e1523 & kFlagLivery) != 0u) && (_e1527.options.z > 1.5f)) {
                                {
                                    let _e1533 = v_uv0_1;
                                    let _e1534 = textureSample(livery_tex, livery_smp, _e1533);
                                    liv = _e1534;
                                    let _e1536 = liv;
                                    let _e1539 = t0_;
                                    mask_a = (_e1536.w * (1f - _e1539.w));
                                    let _e1544 = base;
                                    let _e1545 = liv;
                                    let _e1547 = mask_a;
                                    base = mix(_e1544, _e1545.xyz, vec3(_e1547));
                                    let _e1550 = paint_metallic;
                                    let _e1552 = mask_a;
                                    paint_metallic = (_e1550 * (1f - (_e1552 * 0.85f)));
                                    let _e1557 = paint_scale;
                                    let _e1559 = mask_a;
                                    paint_scale = mix(_e1557, 1f, _e1559);
                                    let _e1561 = metal;
                                    let _e1563 = mask_a;
                                    metal = mix(_e1561, 0.04f, (_e1563 * 0.85f));
                                    let _e1567 = gloss;
                                    let _e1569 = mask_a;
                                    gloss = mix(_e1567, 0.9f, (_e1569 * 0.75f));
                                }
                            } else {
                                let _e1573 = flags;
                                let _e1577 = frame;
                                if (((_e1573 & kFlagLivery) != 0u) && (_e1577.options.z > 0.5f)) {
                                    {
                                        let _e1583 = base;
                                        let _e1589 = v_uv0_1;
                                        let _e1590 = textureSample(livery_tex, livery_smp, _e1589);
                                        let _e1594 = t0_;
                                        base = mix(_e1583, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1590.x) * (1f - _e1594.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1600 = kAllowOpaqueMats;
                let _e1601 = klass;
                if (_e1600 && (_e1601 == kCaliper)) {
                    {
                        let _e1604 = draw_tint;
                        let _e1606 = t0_;
                        let _e1608 = t0_;
                        base = mix(_e1604.xyz, _e1606.xyz, vec3(_e1608.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1613 = kIsGlassAdd;
                    let _e1614 = kIsGlassBlend;
                    let _e1619 = klass;
                    if (((_e1613 || _e1614) || (kCarPassMode == 0i)) && (_e1619 == kGlass)) {
                        {
                            let _e1622 = kIsGlassAdd;
                            if _e1622 {
                                {
                                    let _e1623 = draw_tint;
                                    base = _e1623.xyz;
                                    gloss = 0.98f;
                                    alpha_2 = 1f;
                                }
                            } else {
                                let _e1627 = submat;
                                if (_e1627 == 6u) {
                                    {
                                        base = vec3<f32>(0.24f, 0.08f, 0.02f);
                                        reflectivity = 0.02f;
                                        gloss = 0.35f;
                                        alpha_2 = 0.24f;
                                    }
                                } else {
                                    let _e1637 = flags;
                                    if ((_e1637 & kFlagCover) != 0u) {
                                        {
                                            let _e1641 = draw_tint;
                                            let _e1645 = draw_tint;
                                            is_red_1 = ((_e1641.x > 0.15f) && (_e1645.y < 0.05f));
                                            let _e1651 = draw_tint;
                                            let _e1655 = draw_tint;
                                            let _e1660 = draw_tint;
                                            is_amber_1 = (((_e1651.x > 0.35f) && (_e1655.y > 0.1f)) && (_e1660.z < 0.05f));
                                            let _e1666 = submat;
                                            if (_e1666 == 7u) {
                                                {
                                                    let _e1669 = flags;
                                                    if ((_e1669 & kFlagSlot1_) != 0u) {
                                                        let _e1675 = t1_;
                                                        local_78 = mix(vec3(1f), _e1675.xyz, vec3(0.25f));
                                                    } else {
                                                        local_78 = vec3(1f);
                                                    }
                                                    let _e1683 = local_78;
                                                    lens_tex_1 = _e1683;
                                                    let _e1685 = is_red_1;
                                                    if _e1685 {
                                                        local_80 = vec3<f32>(0.92f, 0.1f, 0.07f);
                                                    } else {
                                                        let _e1690 = is_amber_1;
                                                        if _e1690 {
                                                            local_79 = vec3<f32>(0.95f, 0.54f, 0.09f);
                                                        } else {
                                                            local_79 = vec3<f32>(0.88f, 0.9f, 0.93f);
                                                        }
                                                        let _e1700 = local_79;
                                                        local_80 = _e1700;
                                                    }
                                                    let _e1702 = local_80;
                                                    trans_1 = _e1702;
                                                    let _e1704 = trans_1;
                                                    let _e1705 = lens_tex_1;
                                                    trans_1 = clamp((_e1704 * _e1705), vec3(0.03f), vec3(1f));
                                                    let _e1712 = trans_1;
                                                    out_color = vec4<f32>(_e1712.x, _e1712.y, _e1712.z, 1f);
                                                    return;
                                                }
                                            }
                                            let _e1718 = draw_tint;
                                            base = _e1718.xyz;
                                            let _e1720 = is_red_1;
                                            if _e1720 {
                                                local_82 = 0.06f;
                                            } else {
                                                let _e1722 = is_amber_1;
                                                if _e1722 {
                                                    local_81 = 0.05f;
                                                } else {
                                                    local_81 = 0.08f;
                                                }
                                                let _e1726 = local_81;
                                                local_82 = _e1726;
                                            }
                                            let _e1728 = local_82;
                                            reflectivity = _e1728;
                                            gloss = 0.98f;
                                            let _e1730 = is_red_1;
                                            if _e1730 {
                                                local_84 = 0.65f;
                                            } else {
                                                let _e1732 = is_amber_1;
                                                if _e1732 {
                                                    local_83 = 0.45f;
                                                } else {
                                                    local_83 = 0.16f;
                                                }
                                                let _e1736 = local_83;
                                                local_84 = _e1736;
                                            }
                                            let _e1738 = local_84;
                                            alpha_2 = _e1738;
                                        }
                                    } else {
                                        {
                                            let _e1739 = submat;
                                            is_windshield = (_e1739 == 20u);
                                            let _e1743 = frame;
                                            let _e1748 = flags;
                                            cockpit_interior_glass = ((_e1743.shadow_bias.y > 0.5f) && ((_e1748 & kFlagInstanced) == 0u));
                                            let _e1754 = flags;
                                            if ((_e1754 & kFlagInstanced) == 0u) {
                                                let _e1758 = frame;
                                                local_85 = clamp(_e1758.paint_finish.w, 0f, 1f);
                                            } else {
                                                local_85 = 0f;
                                            }
                                            let _e1766 = local_85;
                                            raw_wtint = _e1766;
                                            let _e1768 = is_windshield;
                                            if _e1768 {
                                                let _e1769 = raw_wtint;
                                                local_86 = (_e1769 * 0.15f);
                                            } else {
                                                let _e1772 = raw_wtint;
                                                local_86 = _e1772;
                                            }
                                            let _e1774 = local_86;
                                            wtint = _e1774;
                                            let _e1776 = cockpit_interior_glass;
                                            if _e1776 {
                                                {
                                                    let _e1777 = wtint;
                                                    wtint = (_e1777 * 0.25f);
                                                }
                                            }
                                            let _e1788 = wtint;
                                            base = mix(vec3<f32>(0f, 0.01f, 0.0072f), vec3<f32>(0.001f, 0.003f, 0.0025f), vec3(_e1788));
                                            let _e1791 = cockpit_interior_glass;
                                            if _e1791 {
                                                local_87 = 0.018f;
                                            } else {
                                                local_87 = 0.047f;
                                            }
                                            let _e1795 = local_87;
                                            reflectivity = _e1795;
                                            gloss = 0.97f;
                                            let _e1797 = is_windshield;
                                            if _e1797 {
                                                let _e1800 = raw_wtint;
                                                local_88 = mix(0.14f, 0.22f, _e1800);
                                            } else {
                                                let _e1804 = wtint;
                                                local_88 = mix(0.29f, 0.88f, _e1804);
                                            }
                                            let _e1807 = local_88;
                                            alpha_2 = _e1807;
                                            let _e1808 = cockpit_interior_glass;
                                            if _e1808 {
                                                {
                                                    let _e1809 = alpha_2;
                                                    let _e1810 = is_windshield;
                                                    if _e1810 {
                                                        local_89 = 0.35f;
                                                    } else {
                                                        local_89 = 0.45f;
                                                    }
                                                    let _e1814 = local_89;
                                                    alpha_2 = (_e1809 * _e1814);
                                                }
                                            }
                                            let _e1816 = flags;
                                            if ((_e1816 & kFlagLampEmissive) != 0u) {
                                                {
                                                    let _e1820 = draw_tint;
                                                    emissive = _e1820.xyz;
                                                }
                                            }
                                            let _e1822 = flags;
                                            let _e1826 = submat;
                                            if (((_e1822 & kFlagInstanced) == 0u) && (_e1826 != 9u)) {
                                                {
                                                    let _e1832 = submat;
                                                    if (_e1832 == 20u) {
                                                        {
                                                            let _e1835 = frame;
                                                            let _e1840 = frame;
                                                            win_dmg = max(_e1835.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1840.damage_zones.x));
                                                        }
                                                    } else {
                                                        let _e1845 = submat;
                                                        if (_e1845 == 21u) {
                                                            {
                                                                let _e1850 = frame;
                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1850.damage_zones.y);
                                                            }
                                                        } else {
                                                            let _e1854 = submat;
                                                            if (_e1854 == 22u) {
                                                                {
                                                                    let _e1859 = frame;
                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1859.damage_zones.z);
                                                                }
                                                            } else {
                                                                let _e1863 = submat;
                                                                if (_e1863 == 23u) {
                                                                    {
                                                                        let _e1868 = frame;
                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1868.damage_zones.w);
                                                                    }
                                                                } else {
                                                                    let _e1872 = v_uv0_1;
                                                                    if (_e1872.x < 0.5f) {
                                                                        {
                                                                            let _e1876 = frame;
                                                                            let _e1881 = frame;
                                                                            win_dmg = max(_e1876.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1881.damage_zones.x));
                                                                        }
                                                                    } else {
                                                                        let _e1886 = v_local_pos_1;
                                                                        let _e1890 = v_local_pos_1;
                                                                        if ((_e1886.z > 0.55f) && (abs(_e1890.x) < 0.65f)) {
                                                                            {
                                                                                let _e1898 = frame;
                                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1898.damage_zones.y);
                                                                            }
                                                                        } else {
                                                                            let _e1902 = v_local_pos_1;
                                                                            if (_e1902.x < -0.4f) {
                                                                                {
                                                                                    let _e1909 = frame;
                                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1909.damage_zones.z);
                                                                                }
                                                                            } else {
                                                                                let _e1913 = v_local_pos_1;
                                                                                if (_e1913.x > 0.4f) {
                                                                                    {
                                                                                        let _e1919 = frame;
                                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1919.damage_zones.w);
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e1923 = win_dmg;
                                                    if (_e1923 > 0.04f) {
                                                        {
                                                            let _e1926 = v_uv0_1;
                                                            guv = clamp(_e1926, vec2(0.002f), vec2(0.998f));
                                                            let _e1933 = guv;
                                                            let _e1934 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1933);
                                                            gt = _e1934;
                                                            let _e1936 = submat;
                                                            let _e1939 = submat;
                                                            let _e1943 = submat;
                                                            let _e1947 = guv;
                                                            tempered = ((((_e1936 == 21u) || (_e1939 == 22u)) || (_e1943 == 23u)) || (_e1947.x >= 0.5f));
                                                            let _e1953 = tempered;
                                                            let _e1954 = win_dmg;
                                                            let _e1958 = gt;
                                                            if ((_e1953 && (_e1954 > 0.72f)) && (_e1958.w < 0.5f)) {
                                                                {
                                                                    discard;
                                                                }
                                                            }
                                                            let _e1963 = gt;
                                                            let _e1965 = gt;
                                                            let _e1967 = gt;
                                                            crack_rgb = max(_e1963.x, max(_e1965.y, _e1967.z));
                                                            let _e1972 = tempered;
                                                            let _e1973 = win_dmg;
                                                            if (_e1972 && (_e1973 <= 0.72f)) {
                                                                {
                                                                    let _e1977 = guv;
                                                                    let _e1988 = guv;
                                                                    spider_uv = vec2<f32>(clamp((((_e1977.x - 0.5f) * 0.96f) + 0.02f), 0.004f, 0.496f), _e1988.y);
                                                                    let _e1992 = spider_uv;
                                                                    let _e1993 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1992);
                                                                    sp = _e1993.xyz;
                                                                    let _e1996 = crack_rgb;
                                                                    let _e1997 = sp;
                                                                    let _e1999 = sp;
                                                                    let _e2001 = sp;
                                                                    crack_rgb = max(_e1996, max(_e1997.x, max(_e1999.y, _e2001.z)));
                                                                }
                                                            }
                                                            let _e2008 = win_dmg;
                                                            dmg_vis = smoothstep(0.04f, 0.85f, _e2008);
                                                            let _e2013 = dmg_vis;
                                                            let _e2016 = crack_rgb;
                                                            let _e2018 = dmg_vis;
                                                            vein = (smoothstep(mix(0.3f, 0.08f, _e2013), 0.6f, _e2016) * _e2018);
                                                            let _e2021 = vein;
                                                            glass_crack_vein = _e2021;
                                                            let _e2022 = base;
                                                            let _e2027 = vein;
                                                            base = mix(_e2022, vec3<f32>(0.46f, 0.54f, 0.52f), vec3((_e2027 * 0.7f)));
                                                            let _e2032 = alpha_2;
                                                            let _e2033 = vein;
                                                            alpha_2 = clamp((_e2032 + (_e2033 * 0.36f)), 0f, 0.88f);
                                                            let _e2040 = gloss;
                                                            let _e2042 = vein;
                                                            gloss = mix(_e2040, 0.3f, _e2042);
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
                        let _e2044 = kAllowOpaqueMats;
                        let _e2045 = klass;
                        if (_e2044 && (_e2045 == kLamp)) {
                            {
                                let _e2048 = flags;
                                if ((_e2048 & kFlagSlot1_) != 0u) {
                                    let _e2052 = t1_;
                                    local_90 = _e2052.xyz;
                                } else {
                                    let _e2054 = t0_;
                                    local_90 = _e2054.xyz;
                                }
                                let _e2057 = local_90;
                                base = _e2057;
                                reflectivity = 0.3f;
                                gloss = 0.85f;
                                metal = 0.5f;
                                let _e2063 = kIsInstPass;
                                let _e2065 = flags;
                                if (!(_e2063) && ((_e2065 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e2070 = v_local_pos_1;
                                        is_front = (_e2070.z < 0f);
                                        let _e2075 = v_local_pos_1;
                                        is_left = (_e2075.x < 0f);
                                        let _e2080 = is_front;
                                        if _e2080 {
                                            let _e2081 = is_left;
                                            if _e2081 {
                                                let _e2082 = frame;
                                                local_91 = _e2082.damage_corners.x;
                                            } else {
                                                let _e2085 = frame;
                                                local_91 = _e2085.damage_corners.y;
                                            }
                                            let _e2089 = local_91;
                                            local_93 = _e2089;
                                        } else {
                                            let _e2090 = is_left;
                                            if _e2090 {
                                                let _e2091 = frame;
                                                local_92 = _e2091.damage_corners.z;
                                            } else {
                                                let _e2094 = frame;
                                                local_92 = _e2094.damage_corners.w;
                                            }
                                            let _e2098 = local_92;
                                            local_93 = _e2098;
                                        }
                                        let _e2100 = local_93;
                                        corner_dmg = _e2100;
                                        let _e2102 = corner_dmg;
                                        let _e2105 = frame;
                                        if ((_e2102 <= 0.001f) && (_e2105.damage_dirt.w > 0.01f)) {
                                            {
                                                let _e2113 = v_local_pos_1;
                                                let _e2117 = frame;
                                                lf = (smoothstep(0.55f, 1.75f, -(_e2113.z)) * _e2117.damage_zones.x);
                                                let _e2124 = v_local_pos_1;
                                                let _e2127 = frame;
                                                lr = (smoothstep(0.55f, 1.75f, _e2124.z) * _e2127.damage_zones.y);
                                                let _e2134 = v_local_pos_1;
                                                let _e2138 = frame;
                                                ll = (smoothstep(0.35f, 0.88f, -(_e2134.x)) * _e2138.damage_zones.z);
                                                let _e2145 = v_local_pos_1;
                                                let _e2148 = frame;
                                                lri = (smoothstep(0.35f, 0.88f, _e2145.x) * _e2148.damage_zones.w);
                                                let _e2153 = lf;
                                                let _e2154 = lr;
                                                let _e2158 = ll;
                                                let _e2159 = lri;
                                                let _e2167 = frame;
                                                corner_dmg = (clamp(((max(_e2153, _e2154) * 0.72f) + (max(_e2158, _e2159) * 0.35f)), 0f, 1f) * _e2167.damage_dirt.w);
                                            }
                                        }
                                        let _e2171 = corner_dmg;
                                        if (_e2171 >= 0.45f) {
                                            {
                                                let _e2176 = corner_dmg;
                                                shatter = smoothstep(0.45f, 0.78f, _e2176);
                                                lamp_alive = 0f;
                                                let _e2180 = base;
                                                let _e2183 = shatter;
                                                base = (_e2180 * mix(0.55f, 0.25f, _e2183));
                                                let _e2186 = gloss;
                                                let _e2189 = shatter;
                                                gloss = (_e2186 * mix(0.45f, 0.18f, _e2189));
                                            }
                                        } else {
                                            let _e2192 = corner_dmg;
                                            if (_e2192 > 0.22f) {
                                                {
                                                    let _e2199 = corner_dmg;
                                                    lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e2199));
                                                }
                                            }
                                        }
                                    }
                                }
                                let _e2202 = flags;
                                if ((_e2202 & kFlagLampEmissive) != 0u) {
                                    {
                                        let _e2206 = base;
                                        let _e2208 = base;
                                        let _e2210 = base;
                                        peak = max(_e2206.x, max(_e2208.y, _e2210.z));
                                        let _e2219 = peak;
                                        lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e2219));
                                        let _e2225 = nv;
                                        ang = (0.65f + (0.35f * pow(_e2225, 0.85f)));
                                        let _e2231 = draw_tint;
                                        let _e2233 = lens_detail;
                                        let _e2235 = ang;
                                        if kLinearOut {
                                            local_94 = 1.85f;
                                        } else {
                                            local_94 = 0.95f;
                                        }
                                        let _e2240 = local_94;
                                        let _e2242 = lamp_alive;
                                        emissive = ((((_e2231.xyz * _e2233) * _e2235) * _e2240) * _e2242);
                                    }
                                }
                            }
                        } else {
                            let _e2244 = kAllowOpaqueMats;
                            let _e2245 = klass;
                            let _e2247 = kAllowFullSpecial;
                            let _e2248 = klass;
                            if (_e2244 && ((_e2245 == kInterior) || (_e2247 && (_e2248 == kGauge)))) {
                                {
                                    let _e2253 = flags;
                                    let _e2257 = flags;
                                    let _e2262 = t1_;
                                    if ((((_e2253 & kFlagCutout) != 0u) && ((_e2257 & kFlagSlot1_) != 0u)) && (_e2262.w < 0.5f)) {
                                        discard;
                                    }
                                    let _e2267 = flags;
                                    if ((_e2267 & kFlagSlot1_) != 0u) {
                                        let _e2271 = t1_;
                                        local_95 = _e2271.xyz;
                                    } else {
                                        let _e2273 = t0_;
                                        local_95 = _e2273.xyz;
                                    }
                                    let _e2276 = local_95;
                                    base = _e2276;
                                    let _e2277 = frame;
                                    head_amt = clamp(_e2277.cockpit_mfd_ext.w, 0f, 1f);
                                    let _e2284 = frame;
                                    gauge_scale = clamp((_e2284.paint_shader_d.w / 3f), 0f, 3f);
                                    let _e2295 = frame;
                                    let _e2298 = frame;
                                    gauge_night_atten = mix(1f, 0.12f, clamp(max(_e2295.sky_color.w, _e2298.ground_color.w), 0f, 1f));
                                    let _e2307 = kAllowFullSpecial;
                                    let _e2308 = submat;
                                    if (_e2307 && (_e2308 == 15u)) {
                                        {
                                            let _e2316 = base;
                                            base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e2316, vec3(0.25f));
                                            let _e2320 = flags;
                                            if ((_e2320 & kFlagLampEmissive) != 0u) {
                                                let _e2324 = draw_tint;
                                                let _e2326 = draw_tint;
                                                let _e2328 = draw_tint;
                                                local_96 = (max(_e2324.x, max(_e2326.y, _e2328.z)) * 0.35f);
                                            } else {
                                                let _e2334 = head_amt;
                                                let _e2335 = gauge_scale;
                                                local_96 = (_e2334 * _e2335);
                                            }
                                            let _e2338 = local_96;
                                            needle_emit = _e2338;
                                            let _e2344 = needle_emit;
                                            if kLinearOut {
                                                local_97 = 0.85f;
                                            } else {
                                                local_97 = 0.65f;
                                            }
                                            let _e2349 = local_97;
                                            let _e2351 = gauge_night_atten;
                                            emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e2344) * _e2349) * _e2351);
                                            gloss = 0.35f;
                                        }
                                    } else {
                                        let _e2354 = kAllowFullSpecial;
                                        let _e2355 = submat;
                                        if (_e2354 && (_e2355 == 16u)) {
                                            {
                                                let _e2359 = draw;
                                                let _e2364 = draw;
                                                if ((_e2359.uv1_.y > 0.01f) && (_e2364.uv1_.w > 0.01f)) {
                                                    let _e2370 = v_local_pos_1;
                                                    let _e2372 = draw;
                                                    let _e2376 = draw;
                                                    local_98 = clamp(((_e2370.xy - _e2372.uv1_.xz) * _e2376.uv1_.yw), vec2(0f), vec2(1f));
                                                } else {
                                                    let _e2385 = v_uv0_1;
                                                    local_98 = clamp(_e2385, vec2(0f), vec2(1f));
                                                }
                                                let _e2392 = local_98;
                                                muv_2 = _e2392;
                                                let _e2394 = muv_2;
                                                let _e2395 = eval_cockpit_mfd(_e2394);
                                                mfd_lit = _e2395;
                                                let _e2401 = mfd_lit;
                                                base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2401 * 0.15f));
                                                if kLinearOut {
                                                    local_99 = 0.72f;
                                                } else {
                                                    local_99 = 0.65f;
                                                }
                                                let _e2408 = local_99;
                                                let _e2409 = gauge_night_atten;
                                                mfd_gain = (_e2408 * _e2409);
                                                let _e2412 = mfd_lit;
                                                let _e2413 = mfd_gain;
                                                emissive = (_e2412 * _e2413);
                                                gloss = 0.88f;
                                                reflectivity = 0.06f;
                                            }
                                        } else {
                                            let _e2417 = kAllowFullSpecial;
                                            let _e2418 = submat;
                                            if (_e2417 && (_e2418 == 17u)) {
                                                {
                                                    let _e2422 = flags;
                                                    if ((_e2422 & kFlagNoSlot0_) == 0u) {
                                                        let _e2426 = t0_;
                                                        local_100 = (_e2426.xyz * 0.35f);
                                                    } else {
                                                        local_100 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                    }
                                                    let _e2435 = local_100;
                                                    dial_bg = _e2435;
                                                    let _e2437 = flags;
                                                    if ((_e2437 & kFlagSlot1_) != 0u) {
                                                        let _e2441 = t1_;
                                                        local_101 = _e2441.xyz;
                                                    } else {
                                                        local_101 = vec3(0f);
                                                    }
                                                    let _e2446 = local_101;
                                                    mark = _e2446;
                                                    let _e2448 = dial_bg;
                                                    let _e2449 = mark;
                                                    base = max(_e2448, (_e2449 * 0.58f));
                                                    let _e2453 = flags;
                                                    if ((_e2453 & kFlagLampEmissive) != 0u) {
                                                        let _e2457 = draw_tint;
                                                        let _e2459 = draw_tint;
                                                        let _e2461 = draw_tint;
                                                        local_102 = (max(_e2457.x, max(_e2459.y, _e2461.z)) * 0.38f);
                                                    } else {
                                                        let _e2467 = head_amt;
                                                        let _e2468 = gauge_scale;
                                                        local_102 = (_e2467 * _e2468);
                                                    }
                                                    let _e2471 = local_102;
                                                    dial_emit = _e2471;
                                                    let _e2473 = mark;
                                                    let _e2474 = dial_emit;
                                                    if kLinearOut {
                                                        local_103 = 1.15f;
                                                    } else {
                                                        local_103 = 0.9f;
                                                    }
                                                    let _e2479 = local_103;
                                                    let _e2481 = gauge_night_atten;
                                                    emissive = (((_e2473 * _e2474) * _e2479) * _e2481);
                                                    gloss = 0.32f;
                                                }
                                            } else {
                                                let _e2484 = kAllowFullSpecial;
                                                let _e2486 = klass;
                                                if (!(_e2484) || (_e2486 == kInterior)) {
                                                    {
                                                        let _e2489 = flags;
                                                        if ((_e2489 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2493 = t1_;
                                                                let _e2495 = draw_tint;
                                                                base = (_e2493.xyz * _e2495.xyz);
                                                            }
                                                        } else {
                                                            {
                                                                let _e2498 = submat;
                                                                if (_e2498 == 5u) {
                                                                    local_104 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                                } else {
                                                                    local_104 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                                }
                                                                let _e2510 = local_104;
                                                                fallback_col = _e2510;
                                                                let _e2512 = fallback_col;
                                                                let _e2513 = draw_tint;
                                                                base = (_e2512 * _e2513.xyz);
                                                            }
                                                        }
                                                        let _e2516 = submat;
                                                        if (_e2516 == 5u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.4f;
                                                                reflectivity = 0.08f;
                                                            }
                                                        } else {
                                                            let _e2522 = submat;
                                                            if (_e2522 == 19u) {
                                                                {
                                                                    gloss = 0.62f;
                                                                    reflectivity = 0.05f;
                                                                }
                                                            } else {
                                                                let _e2527 = submat;
                                                                if (_e2527 == 23u) {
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
                                                        let _e2534 = flags;
                                                        if ((_e2534 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2540 = t1_;
                                                                surround_a = smoothstep(0.15f, 0.55f, _e2540.w);
                                                                let _e2546 = t1_;
                                                                let _e2548 = t1_;
                                                                let _e2556 = t1_;
                                                                let _e2562 = t1_;
                                                                mint_excess = ((smoothstep(0.04f, 0.16f, (_e2546.y - (_e2548.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2556.y)) * smoothstep(0.08f, 0.22f, _e2562.z));
                                                                let _e2567 = surround_a;
                                                                let _e2569 = mint_excess;
                                                                keep_dial = (_e2567 * (1f - (_e2569 * 0.94f)));
                                                                let _e2579 = base;
                                                                let _e2580 = keep_dial;
                                                                base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2579, vec3(_e2580));
                                                                let _e2583 = flags;
                                                                if ((_e2583 & kFlagLampEmissive) != 0u) {
                                                                    {
                                                                        let _e2587 = base;
                                                                        let _e2588 = draw_tint;
                                                                        let _e2591 = keep_dial;
                                                                        let _e2593 = gauge_night_atten;
                                                                        emissive = (((_e2587 * _e2588.xyz) * _e2591) * _e2593);
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            let _e2595 = flags;
                                                            if ((_e2595 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2599 = base;
                                                                    let _e2600 = draw_tint;
                                                                    let _e2603 = gauge_night_atten;
                                                                    emissive = ((_e2599 * _e2600.xyz) * _e2603);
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
                                let _e2606 = kAllowOpaqueMats;
                                let _e2607 = klass;
                                if (_e2606 && (_e2607 == kTyre)) {
                                    {
                                        let _e2610 = flags;
                                        if ((_e2610 & kFlagSlot1_) != 0u) {
                                            let _e2614 = t1_;
                                            local_105 = _e2614.xyz;
                                        } else {
                                            local_105 = vec3(0.035f);
                                        }
                                        let _e2619 = local_105;
                                        base = _e2619;
                                        let _e2622 = kIsInstPass;
                                        let _e2624 = flags;
                                        if (!(_e2622) && ((_e2624 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e2629 = frame;
                                                tyre_dirt_amt = _e2629.damage_dirt.y;
                                            }
                                        } else {
                                            let _e2632 = kIsInstPass;
                                            let _e2633 = flags;
                                            if (_e2632 || ((_e2633 & kFlagInstanced) != 0u)) {
                                                {
                                                    let _e2638 = v_instance_1;
                                                    let _e2640 = global.car_instances[_e2638];
                                                    td_bits = u32(round(max(_e2640.pad.w, 0f)));
                                                    let _e2648 = td_bits;
                                                    tyre_dirt_amt = (f32(((_e2648 >> 8u) & 255u)) * 0.003921569f);
                                                }
                                            }
                                        }
                                        let _e2658 = tyre_dirt_amt;
                                        if (_e2658 > 0.01f) {
                                            {
                                                let _e2661 = kIsPlayerDrive;
                                                let _e2662 = kIsInstPass;
                                                if (_e2661 || _e2662) {
                                                    let _e2666 = v_local_pos_1;
                                                    let _e2670 = v_local_pos_1;
                                                    let _e2677 = v_local_pos_1;
                                                    local_106 = (0.5f + ((0.5f * sin(((_e2666.y * 34f) + (_e2670.z * 29f)))) * cos((_e2677.x * 23f))));
                                                } else {
                                                    let _e2684 = v_local_pos_1;
                                                    let _e2688 = v_local_pos_1;
                                                    let _e2692 = v_local_pos_1;
                                                    let _e2699 = fbm(((_e2684.yz * 18f) + vec2<f32>((_e2688.x * 14f), (-(_e2692.x) * 11f))));
                                                    local_106 = _e2699;
                                                }
                                                let _e2701 = local_106;
                                                mud_n = _e2701;
                                                let _e2703 = tyre_dirt_amt;
                                                let _e2706 = mud_n;
                                                mud = clamp((_e2703 * (0.55f + (0.65f * _e2706))), 0f, 0.88f);
                                                let _e2714 = base;
                                                let _e2719 = mud;
                                                base = mix(_e2714, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2719));
                                            }
                                        }
                                        reflectivity = 0.035f;
                                        gloss = 0.18f;
                                    }
                                } else {
                                    let _e2724 = kAllowOpaqueMats;
                                    let _e2725 = kIsGlassBlend;
                                    let _e2727 = klass;
                                    if ((_e2724 || _e2725) && (_e2727 == kRim)) {
                                        {
                                            let _e2730 = submat;
                                            if (_e2730 == 1u) {
                                                local_111 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                            } else {
                                                let _e2737 = submat;
                                                if (_e2737 == 2u) {
                                                    local_110 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                                } else {
                                                    let _e2744 = submat;
                                                    let _e2747 = submat;
                                                    if ((_e2744 == 3u) || (_e2747 == 13u)) {
                                                        local_109 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                    } else {
                                                        let _e2755 = submat;
                                                        if (_e2755 == 14u) {
                                                            local_108 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                        } else {
                                                            let _e2762 = submat;
                                                            if (_e2762 == 4u) {
                                                                local_107 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                            } else {
                                                                local_107 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                            }
                                                            let _e2774 = local_107;
                                                            local_108 = _e2774;
                                                        }
                                                        let _e2776 = local_108;
                                                        local_109 = _e2776;
                                                    }
                                                    let _e2778 = local_109;
                                                    local_110 = _e2778;
                                                }
                                                let _e2780 = local_110;
                                                local_111 = _e2780;
                                            }
                                            let _e2782 = local_111;
                                            rim_default = _e2782;
                                            let _e2784 = kIsInstPass;
                                            let _e2786 = frame;
                                            let _e2792 = flags;
                                            if ((!(_e2784) && (_e2786.rim_shader.w > 0.5f)) && ((_e2792 & kFlagInstanced) == 0u)) {
                                                let _e2797 = frame;
                                                local_112 = _e2797.rim_tint_dirt.xyz;
                                            } else {
                                                local_112 = vec3(1f);
                                            }
                                            let _e2803 = local_112;
                                            rim_xml_tint = _e2803;
                                            let _e2805 = submat;
                                            let _e2808 = submat;
                                            let _e2812 = submat;
                                            let _e2816 = submat;
                                            let _e2820 = submat;
                                            if (((((_e2805 == 2u) || (_e2808 == 3u)) || (_e2812 == 4u)) || (_e2816 == 13u)) || (_e2820 == 14u)) {
                                                let _e2824 = rim_default;
                                                local_113 = _e2824;
                                            } else {
                                                let _e2825 = rim_default;
                                                let _e2826 = draw_tint;
                                                let _e2829 = rim_xml_tint;
                                                local_113 = ((_e2825 * _e2826.xyz) * _e2829);
                                            }
                                            let _e2832 = local_113;
                                            rim_paint = _e2832;
                                            let _e2834 = draw;
                                            wblur = clamp(_e2834.params.w, 0f, 1f);
                                            let _e2841 = flags;
                                            if ((_e2841 & kFlagBlurRim) != 0u) {
                                                {
                                                    let _e2847 = wblur;
                                                    let _e2849 = draw_tint;
                                                    blur_vis = (smoothstep(0.05f, 0.55f, _e2847) * clamp(_e2849.w, 0f, 1f));
                                                    let _e2856 = blur_vis;
                                                    if (_e2856 <= 0.004f) {
                                                        discard;
                                                    }
                                                    let _e2859 = flags;
                                                    if ((_e2859 & kFlagSlot1_) != 0u) {
                                                        let _e2863 = t1_;
                                                        local_114 = _e2863;
                                                    } else {
                                                        let _e2864 = t0_;
                                                        local_114 = _e2864;
                                                    }
                                                    let _e2866 = local_114;
                                                    btex = _e2866;
                                                    let _e2868 = rim_paint;
                                                    let _e2869 = btex;
                                                    let _e2871 = draw_tint;
                                                    let _e2874 = rim_xml_tint;
                                                    base = mix(_e2868, ((_e2869.xyz * _e2871.xyz) * _e2874), vec3(0.85f));
                                                    let _e2879 = btex;
                                                    let _e2881 = blur_vis;
                                                    alpha_2 = clamp((_e2879.w * _e2881), 0f, 1f);
                                                    let _e2886 = alpha_2;
                                                    if (_e2886 <= 0.01f) {
                                                        discard;
                                                    }
                                                }
                                            } else {
                                                let _e2889 = kAllowOpaqueMats;
                                                let _e2890 = kIsGlassBlend;
                                                if (_e2889 || _e2890) {
                                                    {
                                                        let _e2892 = flags;
                                                        if ((_e2892 & kFlagNoSlot0_) == 0u) {
                                                            {
                                                                let _e2896 = rim_paint;
                                                                let _e2897 = t0_;
                                                                let _e2899 = t0_;
                                                                base = mix(_e2896, _e2897.xyz, vec3(_e2899.w));
                                                            }
                                                        } else {
                                                            {
                                                                let _e2903 = rim_paint;
                                                                base = _e2903;
                                                            }
                                                        }
                                                        let _e2904 = kIsGlassBlend;
                                                        let _e2905 = flags;
                                                        let _e2910 = wblur;
                                                        if ((_e2904 && ((_e2905 & kFlagHasBlurMesh) != 0u)) && (_e2910 > 0.35f)) {
                                                            {
                                                                let _e2917 = wblur;
                                                                alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2917)), 0f, 1f);
                                                                is_fading_spoke = true;
                                                            }
                                                        }
                                                        let _e2924 = kAllowOpaqueMats;
                                                        let _e2927 = kIsInstPass;
                                                        let _e2930 = flags;
                                                        let _e2935 = wblur;
                                                        let _e2939 = flags;
                                                        if (((((_e2924 && !(kMobileFast)) && !(_e2927)) && ((_e2930 & kFlagHasBlurMesh) == 0u)) && (_e2935 > 0.01f)) && ((_e2939 & kFlagNoSlot0_) == 0u)) {
                                                            {
                                                                let _e2944 = v_uv0_1;
                                                                duv_1 = (_e2944 - vec2(0.5f));
                                                                let _e2949 = base;
                                                                acc = _e2949;
                                                                let _e2951 = wblur;
                                                                span = (_e2951 * 0.52f);
                                                                loop {
                                                                    let _e2958 = k_1;
                                                                    if !((_e2958 <= 3i)) {
                                                                        break;
                                                                    }
                                                                    {
                                                                        let _e2965 = k_1;
                                                                        if (_e2965 == 0i) {
                                                                            continue;
                                                                        }
                                                                        let _e2968 = k_1;
                                                                        let _e2970 = span;
                                                                        a_3 = (f32(_e2968) * (_e2970 / 3f));
                                                                        let _e2975 = a_3;
                                                                        ca = cos(_e2975);
                                                                        let _e2978 = a_3;
                                                                        sa = sin(_e2978);
                                                                        let _e2983 = ca;
                                                                        let _e2984 = duv_1;
                                                                        let _e2987 = sa;
                                                                        let _e2988 = duv_1;
                                                                        let _e2992 = sa;
                                                                        let _e2993 = duv_1;
                                                                        let _e2996 = ca;
                                                                        let _e2997 = duv_1;
                                                                        ruv = (vec2(0.5f) + vec2<f32>(((_e2983 * _e2984.x) - (_e2987 * _e2988.y)), ((_e2992 * _e2993.x) + (_e2996 * _e2997.y))));
                                                                        let _e3004 = ruv;
                                                                        let _e3005 = textureSample(slot0_tex, slot0_smp, _e3004);
                                                                        s0_1 = _e3005;
                                                                        let _e3007 = acc;
                                                                        let _e3008 = rim_paint;
                                                                        let _e3009 = s0_1;
                                                                        let _e3011 = s0_1;
                                                                        acc = (_e3007 + mix(_e3008, _e3009.xyz, vec3(_e3011.w)));
                                                                    }
                                                                    continuing {
                                                                        let _e2962 = k_1;
                                                                        k_1 = (_e2962 + 1i);
                                                                    }
                                                                }
                                                                let _e3016 = base;
                                                                let _e3017 = acc;
                                                                let _e3021 = wblur;
                                                                base = mix(_e3016, (_e3017 / vec3(7f)), vec3((_e3021 * 0.92f)));
                                                                let _e3026 = base;
                                                                let _e3027 = base;
                                                                let _e3036 = wblur;
                                                                base = mix(_e3026, (vec3(dot(_e3027, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e3036 * 0.22f)));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            let _e3041 = submat;
                                            if (_e3041 == 1u) {
                                                {
                                                    metal = 0.94f;
                                                    gloss = 0.96f;
                                                    reflectivity = 0.72f;
                                                }
                                            } else {
                                                let _e3047 = submat;
                                                if (_e3047 == 2u) {
                                                    {
                                                        metal = 0.12f;
                                                        gloss = 0.22f;
                                                        reflectivity = 0.03f;
                                                    }
                                                } else {
                                                    let _e3053 = submat;
                                                    let _e3056 = submat;
                                                    if ((_e3053 == 3u) || (_e3056 == 13u)) {
                                                        {
                                                            metal = 0.65f;
                                                            gloss = 0.52f;
                                                            reflectivity = 0.24f;
                                                        }
                                                    } else {
                                                        let _e3063 = submat;
                                                        if (_e3063 == 14u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.24f;
                                                                reflectivity = 0.06f;
                                                            }
                                                        } else {
                                                            let _e3069 = submat;
                                                            if (_e3069 == 4u) {
                                                                {
                                                                    metal = 0.72f;
                                                                    gloss = 0.7f;
                                                                    reflectivity = 0.35f;
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3077 = wblur;
                                                                    gloss = mix(0.8f, 0.9f, _e3077);
                                                                    metal = 0.66f;
                                                                    let _e3080 = kIsInstPass;
                                                                    let _e3082 = frame;
                                                                    let _e3088 = flags;
                                                                    if ((!(_e3080) && (_e3082.rim_shader.w > 0.5f)) && ((_e3088 & kFlagInstanced) == 0u)) {
                                                                        let _e3094 = frame;
                                                                        let _e3098 = frame;
                                                                        local_115 = clamp(((0.42f * _e3094.rim_shader.y) * _e3098.rim_shader.z), 0.08f, 0.9f);
                                                                    } else {
                                                                        local_115 = 0.42f;
                                                                    }
                                                                    let _e3107 = local_115;
                                                                    reflectivity = _e3107;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    } else {
                                        let _e3108 = kAllowOpaqueMats;
                                        let _e3109 = kIsGlassBlend;
                                        let _e3111 = klass;
                                        if ((_e3108 || _e3109) && (_e3111 == kChrome)) {
                                            {
                                                let _e3114 = draw;
                                                wblur_1 = clamp(_e3114.params.w, 0f, 1f);
                                                let _e3121 = flags;
                                                let _e3125 = flags;
                                                if (((_e3121 & kFlagCutout) != 0u) && ((_e3125 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e3130 = t0_;
                                                        if (_e3130.w < 0.35f) {
                                                            discard;
                                                        }
                                                        let _e3134 = t0_;
                                                        alpha_2 = _e3134.w;
                                                    }
                                                }
                                                let _e3136 = flags;
                                                if ((_e3136 & kFlagBlurRim) != 0u) {
                                                    {
                                                        let _e3142 = wblur_1;
                                                        let _e3144 = draw_tint;
                                                        blur_vis_1 = (smoothstep(0.05f, 0.55f, _e3142) * clamp(_e3144.w, 0f, 1f));
                                                        let _e3151 = blur_vis_1;
                                                        if (_e3151 <= 0.004f) {
                                                            discard;
                                                        }
                                                        let _e3154 = flags;
                                                        if ((_e3154 & kFlagSlot1_) != 0u) {
                                                            let _e3158 = t1_;
                                                            local_116 = _e3158;
                                                        } else {
                                                            let _e3159 = t0_;
                                                            local_116 = _e3159;
                                                        }
                                                        let _e3161 = local_116;
                                                        btex_1 = _e3161;
                                                        let _e3167 = btex_1;
                                                        base = mix(vec3<f32>(0.76f, 0.78f, 0.82f), _e3167.xyz, vec3(0.75f));
                                                        let _e3172 = btex_1;
                                                        let _e3174 = blur_vis_1;
                                                        alpha_2 = clamp((_e3172.w * _e3174), 0f, 1f);
                                                        let _e3179 = alpha_2;
                                                        if (_e3179 <= 0.01f) {
                                                            discard;
                                                        }
                                                    }
                                                } else {
                                                    let _e3182 = kAllowOpaqueMats;
                                                    let _e3183 = kIsGlassBlend;
                                                    if (_e3182 || _e3183) {
                                                        {
                                                            let _e3185 = kIsGlassBlend;
                                                            let _e3186 = flags;
                                                            let _e3191 = wblur_1;
                                                            if ((_e3185 && ((_e3186 & kFlagHasBlurMesh) != 0u)) && (_e3191 > 0.35f)) {
                                                                {
                                                                    let _e3198 = wblur_1;
                                                                    alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e3198)), 0f, 1f);
                                                                    is_fading_spoke = true;
                                                                }
                                                            }
                                                            let _e3205 = kAllowOpaqueMats;
                                                            let _e3208 = kIsInstPass;
                                                            let _e3211 = flags;
                                                            let _e3216 = wblur_1;
                                                            let _e3220 = flags;
                                                            if (((((_e3205 && !(kMobileFast)) && !(_e3208)) && ((_e3211 & kFlagHasBlurMesh) == 0u)) && (_e3216 > 0.01f)) && ((_e3220 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3225 = v_uv0_1;
                                                                    duv_2 = (_e3225 - vec2(0.5f));
                                                                    let _e3230 = t0_;
                                                                    acc_1 = _e3230.xyz;
                                                                    let _e3233 = wblur_1;
                                                                    span_1 = (_e3233 * 0.52f);
                                                                    loop {
                                                                        let _e3240 = k_2;
                                                                        if !((_e3240 <= 3i)) {
                                                                            break;
                                                                        }
                                                                        {
                                                                            let _e3247 = k_2;
                                                                            if (_e3247 == 0i) {
                                                                                continue;
                                                                            }
                                                                            let _e3250 = k_2;
                                                                            let _e3252 = span_1;
                                                                            a_4 = (f32(_e3250) * (_e3252 / 3f));
                                                                            let _e3257 = a_4;
                                                                            ca_1 = cos(_e3257);
                                                                            let _e3260 = a_4;
                                                                            sa_1 = sin(_e3260);
                                                                            let _e3265 = ca_1;
                                                                            let _e3266 = duv_2;
                                                                            let _e3269 = sa_1;
                                                                            let _e3270 = duv_2;
                                                                            let _e3274 = sa_1;
                                                                            let _e3275 = duv_2;
                                                                            let _e3278 = ca_1;
                                                                            let _e3279 = duv_2;
                                                                            ruv_1 = (vec2(0.5f) + vec2<f32>(((_e3265 * _e3266.x) - (_e3269 * _e3270.y)), ((_e3274 * _e3275.x) + (_e3278 * _e3279.y))));
                                                                            let _e3286 = acc_1;
                                                                            let _e3287 = ruv_1;
                                                                            let _e3288 = textureSample(slot0_tex, slot0_smp, _e3287);
                                                                            acc_1 = (_e3286 + _e3288.xyz);
                                                                        }
                                                                        continuing {
                                                                            let _e3244 = k_2;
                                                                            k_2 = (_e3244 + 1i);
                                                                        }
                                                                    }
                                                                    let _e3291 = base;
                                                                    let _e3292 = acc_1;
                                                                    let _e3296 = wblur_1;
                                                                    base = mix(_e3291, (_e3292 / vec3(7f)), vec3((_e3296 * 0.88f)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3301 = submat;
                                                if (_e3301 == 24u) {
                                                    {
                                                        let _e3304 = flags;
                                                        if ((_e3304 & kFlagSlot1_) != 0u) {
                                                            let _e3308 = t1_;
                                                            local_117 = (_e3308.xyz * 0.55f);
                                                        } else {
                                                            local_117 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                        }
                                                        let _e3317 = local_117;
                                                        base = _e3317;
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
                                            let _e3324 = kAllowOpaqueMats;
                                            let _e3325 = klass;
                                            if (_e3324 && (_e3325 == kWorld)) {
                                                {
                                                    let _e3328 = draw_tint;
                                                    base = _e3328.xyz;
                                                    reflectivity = 0.02f;
                                                    gloss = 0.05f;
                                                }
                                            } else {
                                                let _e3332 = kAllowOpaqueMats;
                                                let _e3333 = klass;
                                                if (_e3332 && (_e3333 == kCarbon)) {
                                                    {
                                                        let _e3336 = t0_;
                                                        let _e3338 = flags;
                                                        if ((_e3338 & kFlagSlot1_) != 0u) {
                                                            let _e3342 = t1_;
                                                            local_118 = _e3342.xyz;
                                                        } else {
                                                            local_118 = vec3(1f);
                                                        }
                                                        let _e3347 = local_118;
                                                        base = (_e3336.xyz * _e3347);
                                                        is_clearcoat = true;
                                                        coat_uses_smooth_normal = true;
                                                        paint_metallic = 0.12f;
                                                        paint_scale = 0.85f;
                                                        reflectivity = 0.06f;
                                                        gloss = 0.88f;
                                                    }
                                                } else {
                                                    let _e3355 = kAllowOpaqueMats;
                                                    let _e3356 = klass;
                                                    if (_e3355 && (_e3356 == kOpaque)) {
                                                        {
                                                            let _e3359 = flags;
                                                            let _e3363 = flags;
                                                            let _e3368 = flags;
                                                            if ((((_e3359 & kFlagCutout) != 0u) && ((_e3363 & kFlagGrille) == 0u)) && ((_e3368 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3373 = t0_;
                                                                    if (_e3373.w < 0.35f) {
                                                                        discard;
                                                                    }
                                                                    let _e3377 = t0_;
                                                                    alpha_2 = _e3377.w;
                                                                }
                                                            }
                                                            let _e3379 = flags;
                                                            if ((_e3379 & kFlagGrille) != 0u) {
                                                                {
                                                                    gloss = 0.25f;
                                                                    reflectivity = 0.04f;
                                                                }
                                                            } else {
                                                                let _e3385 = flags;
                                                                if ((_e3385 & kFlagFlat) != 0u) {
                                                                    {
                                                                        gloss = 0.15f;
                                                                        reflectivity = 0.03f;
                                                                    }
                                                                } else {
                                                                    let _e3391 = submat;
                                                                    if (_e3391 == 18u) {
                                                                        {
                                                                            let _e3394 = flags;
                                                                            if ((_e3394 & kFlagNoSlot0_) == 0u) {
                                                                                let _e3400 = t0_;
                                                                                local_119 = mix(vec3(0.35f), clamp(_e3400.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                            } else {
                                                                                local_119 = vec3(1f);
                                                                            }
                                                                            let _e3413 = local_119;
                                                                            ao = _e3413;
                                                                            let _e3415 = flags;
                                                                            if ((_e3415 & kFlagSlot1_) != 0u) {
                                                                                let _e3423 = t1_;
                                                                                local_120 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3423.xyz * 0.35f), vec3(0.7f));
                                                                            } else {
                                                                                local_120 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                            }
                                                                            let _e3435 = local_120;
                                                                            uc = _e3435;
                                                                            let _e3437 = uc;
                                                                            let _e3438 = ao;
                                                                            base = (_e3437 * _e3438);
                                                                            gloss = 0.1f;
                                                                            reflectivity = 0.02f;
                                                                        }
                                                                    } else {
                                                                        let _e3442 = flags;
                                                                        if ((_e3442 & kFlagNoSlot0_) != 0u) {
                                                                            {
                                                                                base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                gloss = 0.15f;
                                                                                reflectivity = 0.025f;
                                                                            }
                                                                        } else {
                                                                            let _e3452 = t0_;
                                                                            let _e3456 = n_geom;
                                                                            if ((_e3452.w < 0.1f) && (_e3456.y < -0.45f)) {
                                                                                {
                                                                                    let _e3468 = t0_;
                                                                                    base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3468.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e3481 = kAllowOpaqueMats;
            let _e3482 = klass;
            let _e3484 = klass;
            let _e3487 = klass;
            let _e3490 = klass;
            let _e3493 = klass;
            let _e3495 = flags;
            if (_e3481 && (((((_e3482 == kPaint) || (_e3484 == kOpaque)) || (_e3487 == kCarbon)) || (_e3490 == kRim)) || ((_e3493 == kLamp) && ((_e3495 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3502 = kIsInstPass;
                    let _e3503 = flags;
                    inst_dd = (_e3502 || ((_e3503 & kFlagInstanced) != 0u));
                    let _e3509 = frame;
                    dmg_zones_v = _e3509.damage_zones;
                    let _e3512 = frame;
                    dmg_scratch_v = _e3512.damage_dirt.w;
                    let _e3516 = frame;
                    body_dirt_v = _e3516.damage_dirt.x;
                    let _e3520 = inst_dd;
                    if _e3520 {
                        {
                            let _e3521 = v_instance_1;
                            let _e3523 = global.car_instances[_e3521];
                            zbits = u32(round(max(_e3523.pad.y, 0f)));
                            let _e3531 = zbits;
                            let _e3535 = zbits;
                            let _e3541 = zbits;
                            let _e3547 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e3531 & 63u)), f32(((_e3535 >> 6u) & 63u)), f32(((_e3541 >> 12u) & 63u)), f32(((_e3547 >> 18u) & 63u))) * 0.015873017f);
                            let _e3558 = v_instance_1;
                            let _e3560 = global.car_instances[_e3558];
                            dmg_scratch_v = clamp(_e3560.pad.z, 0f, 1f);
                            let _e3566 = v_instance_1;
                            let _e3568 = global.car_instances[_e3566];
                            dbits = u32(round(max(_e3568.pad.w, 0f)));
                            let _e3576 = dbits;
                            body_dirt_v = (f32((_e3576 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3586 = v_local_pos_1;
                    let _e3590 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3586.z)) * _e3590.x);
                    let _e3596 = v_local_pos_1;
                    let _e3599 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3596.z) * _e3599.y);
                    let _e3605 = v_local_pos_1;
                    let _e3609 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3605.x)) * _e3609.z);
                    let _e3615 = v_local_pos_1;
                    let _e3618 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3615.x) * _e3618.w);
                    let _e3622 = z_front;
                    let _e3623 = z_rear;
                    let _e3625 = x_left;
                    let _e3626 = x_right;
                    local_dmg = clamp(max(max(_e3622, _e3623), max(_e3625, _e3626)), 0f, 1f);
                    let _e3633 = local_dmg;
                    let _e3636 = dmg_scratch_v;
                    if ((_e3633 > 0.02f) && (_e3636 > 0.01f)) {
                        {
                            let _e3640 = local_dmg;
                            let _e3641 = dmg_scratch_v;
                            dmg_amt = clamp((_e3640 * _e3641), 0f, 1f);
                            let _e3647 = kIsPlayerDrive;
                            let _e3649 = inst_dd;
                            if ((kMobileFast || _e3647) || _e3649) {
                                local_121 = 0.55f;
                            } else {
                                let _e3654 = v_local_pos_1;
                                let _e3658 = v_local_pos_1;
                                let _e3663 = v_local_pos_1;
                                let _e3668 = fbm(vec2<f32>(((_e3654.z * 7.5f) + (_e3658.x * 3f)), (_e3663.y * 22f)));
                                local_121 = smoothstep(0.48f, 0.84f, _e3668);
                            }
                            let _e3671 = local_121;
                            streak = _e3671;
                            let _e3680 = flags;
                            if ((_e3680 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3684 = v_uv0_1;
                                    let _e3685 = textureSample(damage_map_tex, damage_map_smp, _e3684);
                                    dm = _e3685;
                                    let _e3687 = dm;
                                    let _e3689 = t0_;
                                    alpha_delta = clamp((_e3687.w - _e3689.w), 0f, 1f);
                                    let _e3698 = dm;
                                    let _e3700 = t0_;
                                    let _e3706 = t0_;
                                    let _e3708 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3698.xyz - _e3700.xyz))) * step(0.95f, min(_e3706.w, _e3708.w)));
                                    let _e3714 = alpha_delta;
                                    let _e3715 = opaque_delta;
                                    tex_dmg = max(_e3714, _e3715);
                                    let _e3718 = tex_dmg;
                                    let _e3721 = dmg_amt;
                                    let _e3726 = dmg_amt;
                                    scratch_mask = clamp(((_e3718 * smoothstep(0.02f, 0.55f, _e3721)) * (0.45f + (0.55f * _e3726))), 0f, 0.92f);
                                    let _e3733 = dm;
                                    dm_safe = min(_e3733.xyz, vec3(0.36f));
                                    let _e3749 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3749)));
                                    let _e3754 = dm_safe;
                                    let _e3755 = bare_metal;
                                    let _e3758 = tex_dmg;
                                    dmg_col = mix(_e3754, _e3755, vec3((smoothstep(0.5f, 0.9f, _e3758) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3764 = v_uv0_1;
                                    let _e3767 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3764 * 4f));
                                    dp_4 = _e3767.xyz;
                                    let _e3770 = streak;
                                    let _e3771 = dmg_amt;
                                    scratch_mask = clamp(((_e3770 * _e3771) * 0.65f), 0f, 0.65f);
                                    let _e3782 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3782, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3789 = base;
                            let _e3790 = dmg_col;
                            let _e3791 = scratch_mask;
                            base = mix(_e3789, _e3790, vec3(_e3791));
                            let _e3794 = gloss;
                            let _e3796 = scratch_mask;
                            gloss = mix(_e3794, 0.14f, (_e3796 * 0.85f));
                            let _e3800 = metal;
                            let _e3804 = scratch_mask;
                            metal = mix(_e3800, 0.45f, smoothstep(0.5f, 0.88f, _e3804));
                            let _e3807 = coat_mask;
                            let _e3809 = scratch_mask;
                            coat_mask = (_e3807 * (1f - (_e3809 * 0.92f)));
                        }
                    }
                    let _e3814 = body_dirt_v;
                    if (_e3814 > 0.01f) {
                        {
                            let _e3820 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3820.y));
                            let _e3825 = v_local_pos_1;
                            let _e3829 = v_local_pos_1;
                            let _e3833 = v_local_pos_1;
                            dirt_uv = ((_e3825.xz * 0.75f) + vec2<f32>((_e3829.y * 0.9f), (_e3833.y * 0.6f)));
                            let _e3840 = dirt_uv;
                            let _e3843 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3840 * 2.5f));
                            dpat = _e3843;
                            let _e3845 = inst_dd;
                            let _e3847 = frame;
                            has_car_dirt = (!(_e3845) && ((u32((max(_e3847.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3865 = has_car_dirt;
                            let _e3866 = flags;
                            let _e3871 = klass;
                            if ((_e3865 && ((_e3866 & kFlagNoSlot0_) == 0u)) && (_e3871 != kRim)) {
                                {
                                    let _e3874 = v_uv0_1;
                                    let _e3875 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3874);
                                    dmsk = _e3875;
                                    let _e3877 = dmsk;
                                    let _e3879 = dmsk;
                                    let _e3881 = dmsk;
                                    m_1 = clamp(max(_e3877.x, max(_e3879.y, _e3881.w)), 0.05f, 1f);
                                    let _e3888 = body_dirt_v;
                                    let _e3891 = low_mask;
                                    let _e3894 = m_1;
                                    dirt = clamp(((_e3888 * mix(0.45f, 1.05f, _e3891)) * _e3894), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3899 = dirt_uv;
                                    let _e3902 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3899 * 1.2f));
                                    dmsk_1 = _e3902;
                                    let _e3904 = dmsk_1;
                                    let _e3906 = dmsk_1;
                                    m_1 = clamp(max(_e3904.x, _e3906.w), 0.15f, 1f);
                                    let _e3912 = body_dirt_v;
                                    let _e3913 = low_mask;
                                    let _e3919 = m_1;
                                    dirt = clamp(((_e3912 * ((_e3913 * 0.85f) + 0.2f)) * _e3919), 0f, 0.88f);
                                }
                            }
                            let _e3928 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3928.xyz * 0.45f), vec3(0.65f));
                            let _e3936 = base;
                            let _e3937 = mud_col;
                            let _e3938 = dirt;
                            base = mix(_e3936, _e3937, vec3(_e3938));
                            let _e3941 = gloss;
                            let _e3943 = dirt;
                            gloss = mix(_e3941, 0.08f, (_e3943 * 0.92f));
                            let _e3947 = metal;
                            let _e3949 = dirt;
                            metal = mix(_e3947, 0f, (_e3949 * 0.95f));
                            let _e3953 = coat_mask;
                            let _e3955 = dirt;
                            coat_mask = (_e3953 * (1f - (_e3955 * 0.95f)));
                        }
                    }
                }
            }
            let _e3962 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3962);
            let _e3965 = klass;
            let _e3967 = klass;
            let _e3970 = klass;
            let _e3972 = submat;
            if (((_e3965 == kInterior) || (_e3967 == kGauge)) || ((_e3970 == kChrome) && (_e3972 == 24u))) {
                let _e3977 = occlusion;
                occlusion = (_e3977 * 0.72f);
            }
            let _e3980 = frame;
            let _e3987 = safe_unit(_e3980.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e3987;
            let _e3989 = view;
            let _e3990 = key;
            let _e3991 = safe_half_vec(_e3989, _e3990);
            h_6 = _e3991;
            let _e3993 = n_6;
            let _e3994 = h_6;
            nh_3 = clamp(dot(_e3993, _e3994), 0f, 1f);
            let _e4000 = n_6;
            let _e4001 = key;
            ndl = clamp(dot(_e4000, _e4001), 0f, 1f);
            let _e4021 = occlusion;
            occ_refl = _e4021;
            let _e4028 = frame;
            if (kDriveMode || (_e4028.drive.w > 0.5f)) {
                {
                    let _e4034 = frame;
                    let _e4037 = frame;
                    if (dot(_e4034.drive.xyz, _e4037.drive.xyz) > 0.000001f) {
                        let _e4043 = frame;
                        local_122 = normalize(_e4043.drive.xyz);
                    } else {
                        local_122 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e4052 = local_122;
                    up_3 = _e4052;
                    let _e4053 = frame;
                    if (_e4053.car_sun_color.w >= 0f) {
                        let _e4058 = frame;
                        local_124 = _e4058.car_sun_color.xyz;
                    } else {
                        let _e4061 = frame;
                        if (_e4061.sun_color.w >= 0f) {
                            let _e4066 = frame;
                            local_123 = (_e4066.sun_color.xyz * 0.48f);
                        } else {
                            local_123 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e4082 = local_123;
                        local_124 = _e4082;
                    }
                    let _e4084 = local_124;
                    sun_col_1 = _e4084;
                    let _e4086 = frame;
                    if (_e4086.sun_color.w >= 0f) {
                        let _e4091 = frame;
                        local_125 = _e4091.car_light_top.xyz;
                    } else {
                        local_125 = kSkyColour;
                    }
                    let _e4095 = local_125;
                    sky_col = _e4095;
                    let _e4097 = frame;
                    if (_e4097.sun_color.w >= 0f) {
                        let _e4102 = frame;
                        local_126 = _e4102.car_light_bot.xyz;
                    } else {
                        local_126 = kGroundColour;
                    }
                    let _e4106 = local_126;
                    gnd_col_1 = _e4106;
                    let _e4108 = gnd_col_1;
                    if (dot(_e4108, vec3(1f)) < 0.02f) {
                        {
                            let _e4114 = frame;
                            if (_e4114.sun_color.w >= 0f) {
                                let _e4119 = frame;
                                local_127 = _e4119.ground_color.xyz;
                            } else {
                                local_127 = kGroundColour;
                            }
                            let _e4123 = local_127;
                            world_gnd = _e4123;
                            let _e4125 = world_gnd;
                            let _e4128 = sky_col;
                            gnd_col_1 = max((_e4125 * 0.45f), (_e4128 * 0.16f));
                        }
                    }
                    let _e4132 = frame;
                    if (_e4132.sun_color.w >= 0f) {
                        let _e4137 = frame;
                        local_128 = clamp(_e4137.sun_color.w, 0f, 1f);
                    } else {
                        let _e4143 = frame;
                        local_128 = clamp(_e4143.shadow.z, 0f, 1f);
                    }
                    let _e4150 = local_128;
                    shadow_scale = _e4150;
                    let _e4152 = kIsInstPass;
                    let _e4153 = kIsGlassBlend;
                    let _e4155 = flags;
                    fast_car_sh = (_e4152 || ((kMobileFast && _e4153) && ((_e4155 & kFlagInstanced) != 0u)));
                    let _e4162 = shadow_scale;
                    let _e4165 = ndl;
                    if ((_e4162 > 0.001f) && (_e4165 > 0f)) {
                        let _e4169 = v_position_1;
                        let _e4170 = n_geom;
                        let _e4171 = fast_car_sh;
                        let _e4172 = drive_shadow(_e4169, _e4170, _e4171);
                        local_129 = _e4172;
                    } else {
                        local_129 = 1f;
                    }
                    let _e4175 = local_129;
                    raw_lit = _e4175;
                    let _e4179 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e4179);
                    let _e4184 = raw_lit;
                    let _e4185 = term_w;
                    let _e4187 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e4184, _e4185), _e4187);
                    let _e4189 = frame;
                    if (_e4189.sun_color.w >= 0f) {
                        let _e4194 = frame;
                        local_130 = max(_e4194.car_light_top.w, 0.01f);
                    } else {
                        local_130 = 1f;
                    }
                    let _e4201 = local_130;
                    ibl_amb = _e4201;
                    let _e4204 = lit_2;
                    let _e4206 = shadow_scale;
                    let _e4208 = shadow_ambient_tint(((1f - _e4204) * _e4206));
                    sh_amb_tint = _e4208;
                    let _e4210 = sun_col_1;
                    let _e4211 = ndl;
                    let _e4213 = lit_2;
                    let _e4217 = occlusion;
                    let _e4220 = gnd_col_1;
                    let _e4221 = sky_col;
                    let _e4224 = n_6;
                    let _e4225 = up_3;
                    let _e4231 = ibl_amb;
                    let _e4233 = occlusion;
                    let _e4235 = sh_amb_tint;
                    diffuse_light = ((((_e4210 * _e4211) * _e4213) * mix(0.6f, 1f, _e4217)) + (((mix(_e4220, _e4221, vec3((0.5f + (0.5f * dot(_e4224, _e4225))))) * _e4231) * _e4233) * _e4235));
                    let _e4238 = kIsGlassBlend;
                    let _e4240 = flags;
                    skip_inst_glass_lights = ((kMobileFast && _e4238) && ((_e4240 & kFlagInstanced) != 0u));
                    if kMobileFast {
                        let _e4246 = kIsInstPass;
                        if _e4246 {
                            local_131 = 2i;
                        } else {
                            local_131 = 4i;
                        }
                        let _e4250 = local_131;
                        local_132 = _e4250;
                    } else {
                        local_132 = 24i;
                    }
                    let _e4253 = local_132;
                    hl_cap = _e4253;
                    let _e4255 = headlights;
                    let _e4261 = hl_cap;
                    hl_count = min(i32((_e4255.count_night.x + 0.5f)), _e4261);
                    let _e4264 = headlights;
                    hl_night = _e4264.count_night.y;
                    let _e4268 = skip_inst_glass_lights;
                    let _e4270 = hl_count;
                    let _e4274 = hl_night;
                    if kMobileFast {
                        local_133 = 0.02f;
                    } else {
                        local_133 = 0.004f;
                    }
                    let _e4278 = local_133;
                    let _e4282 = kIsInstPass;
                    let _e4285 = eye_dist;
                    if (((!(_e4268) && (_e4270 > 0i)) && (_e4274 > _e4278)) && ((!(kMobileFast) || !(_e4282)) || (_e4285 < 36f))) {
                        {
                            loop {
                                let _e4295 = i_3;
                                let _e4296 = hl_count;
                                if !((_e4295 < _e4296)) {
                                    break;
                                }
                                {
                                    let _e4302 = i_3;
                                    let _e4305 = headlights.beams[_e4302];
                                    origin = _e4305.origin_range.xyz;
                                    let _e4309 = i_3;
                                    let _e4312 = headlights.beams[_e4309];
                                    range = _e4312.origin_range.w;
                                    let _e4316 = v_position_1;
                                    let _e4317 = origin;
                                    to_p = (_e4316 - _e4317);
                                    let _e4320 = to_p;
                                    let _e4321 = to_p;
                                    d2_1 = dot(_e4320, _e4321);
                                    let _e4324 = d2_1;
                                    let _e4325 = range;
                                    let _e4326 = range;
                                    let _e4329 = d2_1;
                                    if ((_e4324 >= (_e4325 * _e4326)) || (_e4329 < 1.2f)) {
                                        continue;
                                    }
                                    let _e4333 = i_3;
                                    let _e4336 = headlights.beams[_e4333];
                                    bdir = _e4336.dir_power.xyz;
                                    let _e4340 = to_p;
                                    let _e4341 = bdir;
                                    if (dot(_e4340, _e4341) <= 0.35f) {
                                        continue;
                                    }
                                    let _e4345 = i_3;
                                    let _e4348 = headlights.beams[_e4345];
                                    let _e4350 = v_position_1;
                                    c_10 = (_e4348.proj * vec4<f32>(_e4350.x, _e4350.y, _e4350.z, 1f));
                                    let _e4358 = c_10;
                                    if (_e4358.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e4362 = c_10;
                                    let _e4364 = c_10;
                                    buv = (((_e4362.xy / vec2(_e4364.w)) * 0.5f) + vec2(0.5f));
                                    let _e4374 = buv;
                                    let _e4378 = buv;
                                    let _e4383 = buv;
                                    let _e4388 = buv;
                                    if ((((_e4374.x <= 0f) || (_e4378.x >= 1f)) || (_e4383.y <= 0f)) || (_e4388.y >= 1f)) {
                                        continue;
                                    }
                                    let _e4393 = buv;
                                    let _e4394 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4393);
                                    ck = _e4394;
                                    let _e4396 = ck;
                                    let _e4398 = ck;
                                    let _e4401 = ck;
                                    let _e4404 = ck;
                                    pattern = (max(max(_e4396.x, _e4398.y), _e4401.z) * max(_e4404.w, 0.25f));
                                    let _e4410 = d2_1;
                                    dist = sqrt(_e4410);
                                    let _e4414 = dist;
                                    let _e4415 = range;
                                    att = pow(clamp(f32((1f - (_e4414 / _e4415))), 0f, 1f), 1.45f);
                                    let _e4427 = buv;
                                    let _e4434 = buv;
                                    let _e4442 = buv;
                                    let _e4450 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4427.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4434.x)))) * smoothstep(0f, 0.08f, f32(_e4442.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4450.y))));
                                    let _e4457 = n_6;
                                    let _e4458 = to_p;
                                    let _e4460 = dist;
                                    facing = max(dot(_e4457, vec3<f32>((-(_e4458) / vec3(_e4460)))), 0f);
                                    let _e4468 = hl_sum;
                                    let _e4469 = i_3;
                                    let _e4472 = headlights.beams[_e4469];
                                    let _e4475 = pattern;
                                    let _e4477 = att;
                                    let _e4479 = edge_1;
                                    let _e4481 = facing;
                                    let _e4483 = i_3;
                                    let _e4486 = headlights.beams[_e4483];
                                    hl_sum = (_e4468 + (((((_e4472.color.xyz * _e4475) * _e4477) * _e4479) * _e4481) * _e4486.dir_power.w));
                                }
                                continuing {
                                    let _e4299 = i_3;
                                    i_3 = (_e4299 + 1i);
                                }
                            }
                            let _e4491 = diffuse_light;
                            let _e4492 = hl_sum;
                            let _e4493 = hl_night;
                            diffuse_light = (_e4491 + ((_e4492 * _e4493) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_134 = 2i;
                    } else {
                        local_134 = 6i;
                    }
                    let _e4501 = local_134;
                    dyn_cap = _e4501;
                    let _e4503 = frame;
                    let _e4510 = dyn_cap;
                    dyn_count = clamp(i32((_e4503.dyn_light_meta.x + 0.5f)), 0i, _e4510);
                    let _e4513 = skip_inst_glass_lights;
                    let _e4515 = dyn_count;
                    if (!(_e4513) && (_e4515 > 0i)) {
                        {
                            let _e4524 = gloss;
                            std_pow = mix(12f, 220f, _e4524);
                            loop {
                                let _e4529 = i_4;
                                let _e4530 = dyn_count;
                                if !((_e4529 < _e4530)) {
                                    break;
                                }
                                {
                                    let _e4536 = i_4;
                                    let _e4539 = frame.dyn_light_pos[_e4536];
                                    lpos = _e4539.xyz;
                                    let _e4542 = i_4;
                                    let _e4545 = frame.dyn_light_pos[_e4542];
                                    radius_1 = max(_e4545.w, 0.5f);
                                    let _e4550 = lpos;
                                    let _e4551 = v_position_1;
                                    to_l = (_e4550 - _e4551);
                                    let _e4554 = to_l;
                                    let _e4555 = to_l;
                                    d2_2 = dot(_e4554, _e4555);
                                    let _e4558 = radius_1;
                                    let _e4559 = radius_1;
                                    r2_ = (_e4558 * _e4559);
                                    let _e4562 = d2_2;
                                    let _e4563 = r2_;
                                    let _e4565 = d2_2;
                                    if ((_e4562 >= _e4563) || (_e4565 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4569 = d2_2;
                                    dist_1 = sqrt(_e4569);
                                    let _e4572 = to_l;
                                    let _e4573 = dist_1;
                                    L = vec3<f32>((_e4572 / vec3(_e4573)));
                                    let _e4578 = n_6;
                                    let _e4579 = L;
                                    ndl_l = max(dot(_e4578, _e4579), 0f);
                                    let _e4584 = ndl_l;
                                    if (_e4584 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4587 = d2_2;
                                    let _e4588 = r2_;
                                    ratio = f32((_e4587 / _e4588));
                                    let _e4593 = ratio;
                                    let _e4594 = ratio;
                                    win = clamp((1f - (_e4593 * _e4594)), 0f, 1f);
                                    let _e4601 = win;
                                    let _e4602 = win;
                                    let _e4606 = d2_2;
                                    att_1 = ((_e4601 * _e4602) / f32((1f + (0.28f * _e4606))));
                                    let _e4612 = i_4;
                                    let _e4615 = frame.dyn_light_col[_e4612];
                                    let _e4617 = att_1;
                                    lcol = (_e4615.xyz * _e4617);
                                    let _e4620 = i_4;
                                    let _e4623 = frame.dyn_light_col[_e4620];
                                    spec_s = max(_e4623.w, 0f);
                                    let _e4628 = dyn_diff;
                                    let _e4629 = lcol;
                                    let _e4630 = ndl_l;
                                    dyn_diff = (_e4628 + (_e4629 * _e4630));
                                    if !(kMobileFast) {
                                        {
                                            let _e4634 = L;
                                            let _e4635 = view;
                                            let _e4636 = safe_half_vec(_e4634, _e4635);
                                            H_l = _e4636;
                                            let _e4638 = n_6;
                                            let _e4639 = H_l;
                                            nh_l = clamp(dot(_e4638, _e4639), 0f, 1f);
                                            let _e4645 = dyn_spec_coat;
                                            let _e4646 = lcol;
                                            let _e4647 = nh_l;
                                            let _e4649 = ggx_d(_e4647, 0.09f);
                                            let _e4653 = ndl_l;
                                            let _e4655 = spec_s;
                                            dyn_spec_coat = (_e4645 + (((_e4646 * (_e4649 * 0.045f)) * _e4653) * _e4655));
                                            let _e4658 = dyn_spec_std;
                                            let _e4659 = lcol;
                                            let _e4660 = nh_l;
                                            let _e4661 = std_pow;
                                            let _e4662 = safe_spec_pow(_e4660, _e4661);
                                            let _e4665 = std_pow;
                                            let _e4671 = ndl_l;
                                            let _e4673 = gloss;
                                            let _e4675 = spec_s;
                                            dyn_spec_std = (_e4658 + (((((_e4659 * f32(_e4662)) * ((_e4665 + 8f) * 0.035f)) * _e4671) * _e4673) * _e4675));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4533 = i_4;
                                    i_4 = (_e4533 + 1i);
                                }
                            }
                            let _e4678 = diffuse_light;
                            let _e4679 = dyn_diff;
                            diffuse_light = (_e4678 + _e4679);
                        }
                    }
                    let _e4681 = sun_col_1;
                    direct_col = _e4681;
                    let _e4682 = klass;
                    let _e4684 = submat;
                    if ((_e4682 == kChrome) && (_e4684 != 24u)) {
                        local_135 = 0.5f;
                    } else {
                        local_135 = 0.3f;
                    }
                    let _e4691 = local_135;
                    damp = _e4691;
                    let _e4693 = occlusion;
                    let _e4694 = damp;
                    let _e4696 = lit_2;
                    occ_refl = (_e4693 * mix(_e4694, 1f, _e4696));
                }
            } else {
                {
                    let _e4699 = frame;
                    fill = normalize(_e4699.fill_light.xyz);
                    let _e4704 = n_6;
                    let _e4706 = env(_e4704, 6f);
                    let _e4707 = frame;
                    let _e4711 = occlusion;
                    let _e4713 = frame;
                    let _e4716 = ndl;
                    let _e4720 = occlusion;
                    let _e4723 = frame;
                    let _e4726 = n_6;
                    let _e4727 = fill;
                    let _e4732 = occlusion;
                    let _e4735 = frame;
                    diffuse_light = (((_e4706 * _e4707.tint_light.xyz) * _e4711) + ((((_e4713.key_light.w * _e4716) * mix(0.5f, 1f, _e4720)) + ((_e4723.fill_light.w * max(dot(_e4726, _e4727), 0f)) * _e4732)) * _e4735.tint_light.xyz));
                    let _e4740 = frame;
                    let _e4743 = frame;
                    direct_col = (_e4740.key_light.w * _e4743.tint_light.xyz);
                }
            }
            let _e4750 = flags;
            if ((kCarPassMode == 0i) && ((_e4750 & kFlagMirror) != 0u)) {
                {
                    let _e4755 = frame;
                    let _e4760 = draw;
                    let _e4766 = draw;
                    if (((_e4755.shadow_far_bias.w > 0.5f) && (_e4760.uv1_.y > 0f)) && (_e4766.uv1_.w > 0f)) {
                        {
                            let _e4776 = submat;
                            if (_e4776 == 10u) {
                                {
                                    u_lo = 0.004f;
                                    u_hi = 0.329f;
                                }
                            } else {
                                let _e4781 = submat;
                                if (_e4781 == 12u) {
                                    {
                                        u_lo = 0.671f;
                                        u_hi = 0.996f;
                                    }
                                }
                            }
                            let _e4786 = draw;
                            mir_mode = u32((max(_e4786.params.w, 0f) + 0.5f));
                            let _e4799 = mir_mode;
                            if ((_e4799 & 1u) != 0u) {
                                {
                                    let _e4804 = v_uv0_1;
                                    let _e4806 = draw;
                                    let _e4810 = draw;
                                    u_loc = clamp(((_e4804.x - _e4806.uv1_.x) * _e4810.uv1_.y), 0f, 1f);
                                    let _e4817 = mir_mode;
                                    if ((_e4817 & 2u) != 0u) {
                                        let _e4823 = u_loc;
                                        u_loc = (1f - _e4823);
                                    }
                                    let _e4825 = v_uv0_1;
                                    let _e4827 = draw;
                                    let _e4831 = draw;
                                    v_loc = clamp(((_e4825.y - _e4827.uv1_.z) * _e4831.uv1_.w), 0f, 1f);
                                    let _e4838 = mir_mode;
                                    if ((_e4838 & 4u) != 0u) {
                                        let _e4844 = v_loc;
                                        v_loc = (1f - _e4844);
                                    }
                                }
                            } else {
                                {
                                    let _e4846 = v_position_1;
                                    let _e4848 = draw;
                                    let _e4852 = draw;
                                    u_loc = clamp(((_e4846.x - _e4848.uv1_.x) * _e4852.uv1_.y), 0f, 1f);
                                    let _e4860 = v_position_1;
                                    let _e4862 = draw;
                                    let _e4866 = draw;
                                    v_loc = clamp((1f - ((_e4860.y - _e4862.uv1_.z) * _e4866.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4874 = u_lo;
                            let _e4875 = u_hi;
                            let _e4877 = u_loc;
                            let _e4880 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4874, _e4875, (1f - _e4877)), clamp(_e4880, 0.01f, 0.99f));
                            let _e4886 = muv_3;
                            let _e4887 = textureSample(mirror_map_tex, mirror_map_smp, _e4886);
                            colour_2 = (_e4887.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4891 = r;
                            let _e4893 = env(_e4891, 0.25f);
                            colour_2 = (_e4893 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4897 = kIsGlassAdd;
                let _e4898 = kIsGlassBlend;
                let _e4902 = klass;
                if (_e4897 || ((_e4898 || (kCarPassMode == 0i)) && (_e4902 == kGlass))) {
                    {
                        let _e4906 = kIsGlassAdd;
                        let _e4907 = flags;
                        let _e4911 = submat;
                        if (_e4906 || (((_e4907 & kFlagCover) != 0u) && (_e4911 == 8u))) {
                            {
                                let _e4916 = draw;
                                let _e4921 = draw;
                                is_red_2 = ((_e4916.tint.x > 0.15f) && (_e4921.tint.y < 0.05f));
                                let _e4928 = draw;
                                let _e4933 = draw;
                                let _e4939 = draw;
                                is_amber_2 = (((_e4928.tint.x > 0.35f) && (_e4933.tint.y > 0.1f)) && (_e4939.tint.z < 0.05f));
                                let _e4949 = nv;
                                F_cov = mix(0.1f, 0.4f, pow((1f - _e4949), 5f));
                                let _e4955 = occlusion;
                                let _e4958 = lit_2;
                                cov_occ = (_e4955 * mix(0.85f, 1f, _e4958));
                                let _e4962 = r;
                                let _e4964 = env(_e4962, 0f);
                                let _e4965 = frame;
                                let _e4969 = cov_occ;
                                cov_refl = ((_e4964 * _e4965.reflect_tint.xyz) * _e4969);
                                let _e4972 = direct_col;
                                let _e4973 = nh_3;
                                let _e4975 = safe_spec_pow(_e4973, 128f);
                                let _e4980 = ndl;
                                let _e4982 = lit_2;
                                let _e4984 = dyn_spec_coat;
                                cov_spec = (((((_e4972 * f32(_e4975)) * 1.4f) * _e4980) * _e4982) + (_e4984 * 0.65f));
                                let _e4989 = is_red_2;
                                if _e4989 {
                                    let _e4994 = diffuse_light;
                                    local_137 = (vec3<f32>(0.065f, 0.002f, 0.002f) * _e4994);
                                } else {
                                    let _e4996 = is_amber_2;
                                    if _e4996 {
                                        let _e5001 = diffuse_light;
                                        local_136 = (vec3<f32>(0.14f, 0.055f, 0.004f) * _e5001);
                                    } else {
                                        local_136 = vec3(0f);
                                    }
                                    let _e5006 = local_136;
                                    local_137 = _e5006;
                                }
                                let _e5008 = local_137;
                                lens_diff = _e5008;
                                let _e5010 = lens_diff;
                                let _e5011 = F_cov;
                                let _e5012 = cov_refl;
                                let _e5015 = cov_spec;
                                colour_2 = ((_e5010 + (_e5011 * _e5012)) + _e5015);
                                alpha_2 = 1f;
                            }
                        } else {
                            let _e5018 = submat;
                            if (_e5018 == 6u) {
                                {
                                    let _e5021 = base;
                                    let _e5022 = diffuse_light;
                                    colour_2 = (_e5021 * (_e5022 + vec3(0.02f)));
                                }
                            } else {
                                {
                                    let _e5027 = frame;
                                    let _e5032 = flags;
                                    cockpit_interior_glass_1 = ((_e5027.shadow_bias.y > 0.5f) && ((_e5032 & kFlagInstanced) == 0u));
                                    let _e5041 = nv;
                                    F_glass = clamp((0.047f + (0.7f * pow((1f - _e5041), 4.35f))), 0.047f, 0.92f);
                                    let _e5051 = cockpit_interior_glass_1;
                                    if _e5051 {
                                        local_138 = 0.18f;
                                    } else {
                                        local_138 = 1f;
                                    }
                                    let _e5055 = local_138;
                                    cockpit_refl_damp = _e5055;
                                    let _e5057 = r;
                                    let _e5059 = env(_e5057, 0f);
                                    let _e5060 = frame;
                                    let _e5064 = occ_refl;
                                    let _e5067 = glass_crack_vein;
                                    let _e5072 = cockpit_refl_damp;
                                    glass_refl = ((((_e5059 * _e5060.reflect_tint.xyz) * _e5064) * (1f - (_e5067 * 0.55f))) * _e5072);
                                    let _e5075 = direct_col;
                                    let _e5076 = nh_3;
                                    let _e5078 = safe_spec_pow(_e5076, 180f);
                                    let _e5083 = ndl;
                                    let _e5085 = lit_2;
                                    let _e5088 = glass_crack_vein;
                                    let _e5093 = cockpit_interior_glass_1;
                                    if _e5093 {
                                        local_139 = 0.35f;
                                    } else {
                                        local_139 = 1f;
                                    }
                                    let _e5097 = local_139;
                                    sun_glass_spec = ((((((_e5075 * f32(_e5078)) * 1.45f) * _e5083) * _e5085) * (1f - (_e5088 * 0.6f))) * _e5097);
                                    let _e5100 = sun_glass_spec;
                                    let _e5101 = dyn_spec_coat;
                                    let _e5103 = glass_crack_vein;
                                    glass_spec = (_e5100 + (_e5101 * (1f - (_e5103 * 0.5f))));
                                    let _e5114 = diffuse_light;
                                    let _e5115 = direct_col;
                                    let _e5120 = glass_crack_vein;
                                    crack_scatter = (((vec3<f32>(0.48f, 0.56f, 0.54f) * (_e5114 + (_e5115 * 0.25f))) * _e5120) * 0.42f);
                                    if kLinearOut {
                                        let _e5125 = alpha_2;
                                        local_140 = _e5125;
                                    } else {
                                        let _e5126 = alpha_2;
                                        local_140 = pow(clamp(_e5126, 0f, 1f), 2.2f);
                                    }
                                    let _e5133 = local_140;
                                    glass_premul = _e5133;
                                    let _e5135 = base;
                                    let _e5136 = diffuse_light;
                                    let _e5138 = glass_premul;
                                    let _e5140 = F_glass;
                                    let _e5141 = glass_refl;
                                    let _e5144 = glass_spec;
                                    let _e5146 = crack_scatter;
                                    let _e5148 = emissive;
                                    colour_2 = ((((((_e5135 * _e5136) * _e5138) + (_e5140 * _e5141)) + _e5144) + _e5146) + _e5148);
                                    let _e5150 = alpha_2;
                                    let _e5151 = F_glass;
                                    let _e5152 = cockpit_interior_glass_1;
                                    if _e5152 {
                                        local_141 = 0.18f;
                                    } else {
                                        local_141 = 0.65f;
                                    }
                                    let _e5156 = local_141;
                                    alpha_2 = clamp((_e5150 + (_e5151 * _e5156)), 0f, 0.96f);
                                }
                            }
                        }
                    }
                } else {
                    let _e5162 = kAllowOpaqueMats;
                    let _e5163 = is_clearcoat;
                    if (_e5162 && _e5163) {
                        {
                            let _e5165 = coat_uses_smooth_normal;
                            if _e5165 {
                                let _e5166 = n_smooth;
                                local_142 = _e5166;
                            } else {
                                let _e5167 = n_6;
                                local_142 = _e5167;
                            }
                            let _e5169 = local_142;
                            n_coat = _e5169;
                            let _e5173 = kIsInstPass;
                            let _e5176 = coat_uses_smooth_normal;
                            let _e5179 = frame;
                            let _e5185 = eye_dist;
                            let _e5189 = coat_mask;
                            if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e5173)) && !(_e5176)) && (_e5179.phase_b_params.x > 0.5f)) && (_e5185 < 4f)) && (_e5189 > 0.05f)) {
                                {
                                    let _e5196 = eye_dist;
                                    let _e5199 = coat_mask;
                                    peel_fade = ((1f - smoothstep(1.8f, 4f, _e5196)) * _e5199);
                                    let _e5202 = n_6;
                                    an_p = abs(_e5202);
                                    let _e5205 = an_p;
                                    let _e5207 = an_p;
                                    let _e5210 = an_p;
                                    let _e5212 = an_p;
                                    if ((_e5205.y >= _e5207.x) && (_e5210.y >= _e5212.z)) {
                                        let _e5216 = v_local_pos_1;
                                        local_144 = _e5216.xz;
                                    } else {
                                        let _e5218 = an_p;
                                        let _e5220 = an_p;
                                        if (_e5218.x >= _e5220.z) {
                                            let _e5223 = v_local_pos_1;
                                            local_143 = _e5223.zy;
                                        } else {
                                            let _e5225 = v_local_pos_1;
                                            local_143 = _e5225.xy;
                                        }
                                        let _e5228 = local_143;
                                        local_144 = _e5228;
                                    }
                                    let _e5230 = local_144;
                                    puv = _e5230;
                                    let _e5232 = puv;
                                    gp_1 = (_e5232 * 115f);
                                    let _e5236 = gp_1;
                                    let _e5237 = vnoise(_e5236);
                                    p0_ = _e5237;
                                    let _e5239 = gp_1;
                                    let _e5244 = vnoise((_e5239 + vec2<f32>(0.35f, 0f)));
                                    let _e5245 = p0_;
                                    let _e5247 = gp_1;
                                    let _e5252 = vnoise((_e5247 + vec2<f32>(0f, 0.35f)));
                                    let _e5253 = p0_;
                                    g_peel = vec2<f32>((_e5244 - _e5245), (_e5252 - _e5253));
                                    let _e5257 = n_6;
                                    let _e5258 = T_frame;
                                    let _e5259 = g_peel;
                                    let _e5262 = B_frame;
                                    let _e5263 = g_peel;
                                    let _e5268 = peel_fade;
                                    n_coat = normalize((_e5257 + (((_e5258 * _e5259.x) + (_e5262 * _e5263.y)) * (0.045f * _e5268))));
                                }
                            }
                            let _e5273 = view;
                            let _e5275 = n_coat;
                            r_coat = reflect(-(_e5273), _e5275);
                            let _e5278 = n_coat;
                            let _e5279 = view;
                            nv_c = clamp(dot(_e5278, _e5279), 0f, 1f);
                            let _e5285 = n_coat;
                            let _e5286 = key;
                            nl_c = clamp(dot(_e5285, _e5286), 0f, 1f);
                            let _e5292 = n_coat;
                            let _e5293 = h_6;
                            nh_c = clamp(dot(_e5292, _e5293), 0f, 1f);
                            let _e5299 = kIsInstPass;
                            let _e5300 = flags;
                            is_inst = (_e5299 || ((_e5300 & kFlagInstanced) != 0u));
                            let _e5306 = is_inst;
                            if _e5306 {
                                local_145 = 1.55f;
                            } else {
                                let _e5308 = frame;
                                local_145 = clamp(_e5308.paint_shader_a.x, 1f, 5f);
                            }
                            let _e5315 = local_145;
                            p_fidx = _e5315;
                            let _e5317 = is_inst;
                            if _e5317 {
                                local_146 = 0.9f;
                            } else {
                                let _e5319 = frame;
                                local_146 = clamp(_e5319.paint_shader_a.y, 0f, 1.5f);
                            }
                            let _e5326 = local_146;
                            p_fscl = _e5326;
                            let _e5328 = is_inst;
                            if _e5328 {
                                local_147 = 1f;
                            } else {
                                let _e5330 = frame;
                                local_147 = clamp(_e5330.paint_shader_a.z, 0.05f, 2f);
                            }
                            let _e5337 = local_147;
                            p_cube = _e5337;
                            let _e5339 = p_fidx;
                            let _e5342 = p_fidx;
                            f0_ratio = ((_e5339 - 1f) / (_e5342 + 1f));
                            let _e5347 = f0_ratio;
                            let _e5348 = f0_ratio;
                            F0_coat = clamp((_e5347 * _e5348), 0.02f, 0.35f);
                            let _e5355 = nv_c;
                            omv_c = (1f - _e5355);
                            let _e5358 = omv_c;
                            let _e5359 = omv_c;
                            omv_c2_ = (_e5358 * _e5359);
                            let _e5363 = nl_c;
                            oml_c = (1f - _e5363);
                            let _e5366 = oml_c;
                            let _e5367 = oml_c;
                            oml_c2_ = (_e5366 * _e5367);
                            let _e5370 = F0_coat;
                            let _e5372 = F0_coat;
                            let _e5374 = p_fscl;
                            let _e5376 = omv_c2_;
                            let _e5377 = omv_c2_;
                            let _e5379 = omv_c;
                            let _e5383 = F0_coat;
                            let _e5386 = coat_mask;
                            F_coat_v = (clamp((_e5370 + (((1f - _e5372) * _e5374) * ((_e5376 * _e5377) * _e5379))), _e5383, 0.9f) * _e5386);
                            let _e5389 = F0_coat;
                            let _e5391 = F0_coat;
                            let _e5393 = p_fscl;
                            let _e5395 = oml_c2_;
                            let _e5396 = oml_c2_;
                            let _e5398 = oml_c;
                            let _e5402 = F0_coat;
                            let _e5405 = coat_mask;
                            F_coat_l = (clamp((_e5389 + (((1f - _e5391) * _e5393) * ((_e5395 * _e5396) * _e5398))), _e5402, 0.9f) * _e5405);
                            let _e5408 = frame;
                            if (kDriveMode || (_e5408.drive.w > 0.5f)) {
                                local_148 = 0.58f;
                            } else {
                                local_148 = 0.72f;
                            }
                            let _e5417 = local_148;
                            let _e5418 = p_cube;
                            coat_env_scale = (_e5417 * _e5418);
                            let _e5421 = r_coat;
                            let _e5423 = env(_e5421, 0.65f);
                            let _e5424 = frame;
                            let _e5428 = occ_refl;
                            let _e5430 = coat_env_scale;
                            coat_refl = (((_e5423 * _e5424.reflect_tint.xyz) * _e5428) * _e5430);
                            let _e5433 = nh_c;
                            let _e5435 = ggx_d(_e5433, 0.065f);
                            coat_ggx = (f32(_e5435) * 0.022f);
                            let _e5440 = is_inst;
                            let _e5442 = frame;
                            if (!(_e5440) && (_e5442.paint_shader_a.w > 0.001f)) {
                                let _e5448 = nh_c;
                                let _e5449 = frame;
                                let _e5455 = safe_spec_pow(_e5448, clamp(_e5449.paint_shader_d.z, 8f, 256f));
                                let _e5457 = frame;
                                local_149 = ((f32(_e5455) * _e5457.paint_shader_a.w) * 0.35f);
                            } else {
                                local_149 = 0f;
                            }
                            let _e5465 = local_149;
                            xml_spec1_ = _e5465;
                            let _e5467 = direct_col;
                            let _e5468 = coat_ggx;
                            let _e5469 = xml_spec1_;
                            let _e5472 = nl_c;
                            let _e5474 = lit_2;
                            let _e5476 = dyn_spec_coat;
                            let _e5478 = coat_mask;
                            coat_spec = (((((_e5467 * (_e5468 + _e5469)) * _e5472) * _e5474) + _e5476) * _e5478);
                            let _e5482 = F_coat_v;
                            let _e5485 = F_coat_l;
                            base_atten_direct = ((1f - _e5482) * (1f - _e5485));
                            let _e5490 = F_coat_v;
                            base_atten_ibl = (1f - _e5490);
                            let _e5493 = base;
                            let _e5494 = paint_scale;
                            let _e5496 = diffuse_light;
                            let _e5498 = base_atten_ibl;
                            basecoat = (((_e5493 * _e5494) * _e5496) * _e5498);
                            let _e5501 = paint_metallic;
                            if (_e5501 > 0.01f) {
                                {
                                    let _e5504 = is_inst;
                                    let _e5506 = coat_uses_smooth_normal;
                                    if ((kMobileFast && _e5504) && !(_e5506)) {
                                        let _e5509 = coat_refl;
                                        let _e5510 = p_cube;
                                        let _e5511 = coat_env_scale;
                                        local_150 = (_e5509 * (_e5510 / max(_e5511, 0.05f)));
                                    } else {
                                        let _e5516 = r;
                                        let _e5518 = env(_e5516, 3.4f);
                                        let _e5519 = frame;
                                        let _e5523 = occ_refl;
                                        let _e5525 = p_cube;
                                        local_150 = (((_e5518 * _e5519.reflect_tint.xyz) * _e5523) * _e5525);
                                    }
                                    let _e5528 = local_150;
                                    met_cube = _e5528;
                                    let _e5530 = is_inst;
                                    if _e5530 {
                                        local_151 = vec4<f32>(3f, 12f, 2f, 4f);
                                    } else {
                                        let _e5536 = frame;
                                        local_151 = _e5536.paint_shader_b;
                                    }
                                    let _e5539 = local_151;
                                    ps_b = _e5539;
                                    let _e5541 = ps_b;
                                    s2_gain = clamp((_e5541.x / 7f), 0.25f, 2.2f);
                                    let _e5550 = ps_b;
                                    s2_alpha = clamp((sqrt((2f / max((_e5550.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                    let _e5564 = nh_3;
                                    let _e5565 = s2_alpha;
                                    let _e5566 = ggx_d(_e5564, _e5565);
                                    let _e5570 = s2_gain;
                                    lobe_mid = ((f32(_e5566) * 0.15f) * _e5570);
                                    let _e5575 = is_inst;
                                    if !((kMobileFast && _e5575)) {
                                        {
                                            let _e5578 = ps_b;
                                            s3_gain = clamp((_e5578.z / 6f), 0.25f, 2.2f);
                                            let _e5587 = ps_b;
                                            s3_alpha = clamp((sqrt((2f / max((_e5587.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                            let _e5601 = nh_3;
                                            let _e5602 = s3_alpha;
                                            let _e5603 = ggx_d(_e5601, _e5602);
                                            let _e5607 = s3_gain;
                                            lobe_broad = ((f32(_e5603) * 0.24f) * _e5607);
                                        }
                                    }
                                    let _e5609 = base;
                                    flake_tint = mix(_e5609, vec3(0.95f), vec3(0.35f));
                                    let _e5616 = basecoat;
                                    let _e5617 = base;
                                    let _e5618 = met_cube;
                                    let _e5622 = paint_metallic;
                                    let _e5624 = base_atten_ibl;
                                    basecoat = (_e5616 + ((((_e5617 * _e5618) * 0.36f) * _e5622) * _e5624));
                                    let _e5627 = basecoat;
                                    let _e5628 = base;
                                    let _e5629 = direct_col;
                                    let _e5631 = lobe_mid;
                                    let _e5632 = lobe_broad;
                                    let _e5635 = ndl;
                                    let _e5637 = lit_2;
                                    let _e5639 = paint_metallic;
                                    let _e5641 = base_atten_direct;
                                    basecoat = (_e5627 + ((((((_e5628 * _e5629) * (_e5631 + _e5632)) * _e5635) * _e5637) * _e5639) * _e5641));
                                    let _e5648 = is_inst;
                                    let _e5651 = flake_boost;
                                    if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5648)) && (_e5651 > 0.01f)) {
                                        {
                                            let _e5655 = v_local_pos_1;
                                            let _e5656 = n_6;
                                            let _e5657 = h_6;
                                            let _e5658 = T_frame;
                                            let _e5659 = B_frame;
                                            let _e5661 = frame;
                                            let _e5664 = eval_multiscale_flake(_e5655, _e5656, _e5657, _e5658, _e5659, 220f, _e5661.phase_b_params.x);
                                            glint = _e5664;
                                            let _e5666 = basecoat;
                                            let _e5667 = flake_tint;
                                            let _e5668 = direct_col;
                                            let _e5670 = glint;
                                            let _e5672 = flake_boost;
                                            let _e5674 = ndl;
                                            let _e5676 = lit_2;
                                            let _e5678 = paint_metallic;
                                            let _e5680 = base_atten_direct;
                                            basecoat = (_e5666 + (((((((_e5667 * _e5668) * _e5670) * _e5672) * _e5674) * _e5676) * _e5678) * _e5680));
                                        }
                                    }
                                }
                            }
                            let _e5683 = basecoat;
                            let _e5684 = F_coat_v;
                            let _e5685 = coat_refl;
                            let _e5688 = coat_spec;
                            let _e5690 = emissive;
                            colour_2 = (((_e5683 + (_e5684 * _e5685)) + _e5688) + _e5690);
                        }
                    } else {
                        let _e5692 = kAllowOpaqueMats;
                        let _e5693 = klass;
                        let _e5696 = submat;
                        let _e5699 = submat;
                        if ((_e5692 && (_e5693 == kRim)) && ((_e5696 == 3u) || (_e5699 == 13u))) {
                            {
                                let _e5704 = v_hub_radial_1;
                                let _e5705 = n_6;
                                let _e5706 = v_hub_radial_1;
                                let _e5707 = n_6;
                                rad_v = (_e5704 - (_e5705 * dot(_e5706, _e5707)));
                                let _e5712 = rad_v;
                                rlen = length(_e5712);
                                let _e5715 = rlen;
                                if (_e5715 > 0.0001f) {
                                    let _e5718 = rad_v;
                                    let _e5719 = rlen;
                                    local_152 = (_e5718 / vec3(_e5719));
                                } else {
                                    let _e5722 = T_frame;
                                    local_152 = _e5722;
                                }
                                let _e5724 = local_152;
                                R_axis = _e5724;
                                let _e5726 = n_6;
                                let _e5727 = R_axis;
                                T_axis = normalize(cross(_e5726, _e5727));
                                let _e5731 = n_6;
                                let _e5732 = h_6;
                                let _e5733 = T_axis;
                                let _e5734 = R_axis;
                                let _e5737 = aniso_ggx_d(_e5731, _e5732, _e5733, _e5734, 0.09f, 0.45f);
                                d_aniso = _e5737;
                                let _e5741 = base;
                                let _e5744 = metal;
                                rotor_f0_ = mix(vec3(0.04f), (_e5741 * 1.15f), vec3(_e5744));
                                let _e5749 = nv;
                                omv_rot = (1f - _e5749);
                                let _e5752 = omv_rot;
                                let _e5753 = omv_rot;
                                omv_rot2_ = (_e5752 * _e5753);
                                let _e5756 = rotor_f0_;
                                let _e5759 = rotor_f0_;
                                let _e5761 = omv_rot2_;
                                let _e5762 = omv_rot2_;
                                let _e5764 = omv_rot;
                                rotor_f = (_e5756 + ((vec3(1f) - _e5759) * ((_e5761 * _e5762) * _e5764)));
                                let _e5769 = direct_col;
                                let _e5770 = rotor_f;
                                let _e5772 = d_aniso;
                                let _e5776 = ndl;
                                let _e5778 = lit_2;
                                let _e5780 = dyn_spec_std;
                                aniso_spec = (((((_e5769 * _e5770) * (_e5772 * 0.18f)) * _e5776) * _e5778) + (_e5780 * 0.45f));
                                let _e5788 = kIsInstPass;
                                if !(_e5788) {
                                    {
                                        let _e5792 = flags;
                                        if ((_e5792 & kFlagInstanced) == 0u) {
                                            {
                                                let _e5796 = v_local_pos_1;
                                                disc_r = length(_e5796.yz);
                                                let _e5800 = draw;
                                                let _e5805 = draw;
                                                if ((_e5800.params.w >= 0.08f) && (_e5805.params.w <= 0.3f)) {
                                                    let _e5811 = draw;
                                                    local_153 = _e5811.params.w;
                                                } else {
                                                    local_153 = 0.175f;
                                                }
                                                let _e5816 = local_153;
                                                rotor_r = _e5816;
                                                let _e5818 = rotor_r;
                                                let _e5821 = rotor_r;
                                                let _e5824 = disc_r;
                                                let _e5827 = rotor_r;
                                                let _e5830 = rotor_r;
                                                let _e5833 = disc_r;
                                                pad_ring = (smoothstep((_e5818 * 0.42f), (_e5821 * 0.64f), _e5824) * (1f - smoothstep((_e5827 * 0.94f), (_e5830 * 1.18f), _e5833)));
                                                let _e5838 = submat;
                                                let _e5841 = v_position_1;
                                                is_rear_rotor = ((_e5838 == 13u) || (_e5841.z > 0.15f));
                                                let _e5847 = frame;
                                                let _e5850 = frame;
                                                front_h = max(_e5847.dyn_light_meta.y, _e5850.phase_b_params.y);
                                                let _e5855 = frame;
                                                let _e5860 = frame;
                                                if ((_e5855.dyn_light_meta.y > 0.0001f) || (_e5860.dyn_light_meta.z > 0.0001f)) {
                                                    let _e5866 = frame;
                                                    local_154 = _e5866.dyn_light_meta.z;
                                                } else {
                                                    let _e5869 = frame;
                                                    local_154 = (_e5869.phase_b_params.y * 0.4286f);
                                                }
                                                let _e5875 = local_154;
                                                rear_h = _e5875;
                                                let _e5877 = is_rear_rotor;
                                                if _e5877 {
                                                    let _e5878 = rear_h;
                                                    local_155 = _e5878;
                                                } else {
                                                    let _e5879 = front_h;
                                                    local_155 = _e5879;
                                                }
                                                let _e5881 = local_155;
                                                rotor_heat = _e5881;
                                                let _e5882 = rotor_heat;
                                                let _e5883 = blackbody_rotor_rgb(_e5882);
                                                let _e5884 = pad_ring;
                                                thermal_glow = (_e5883 * _e5884);
                                            }
                                        }
                                    }
                                }
                                let _e5886 = r;
                                let _e5888 = gloss;
                                let _e5892 = env(_e5886, ((1f - _e5888) * 6f));
                                let _e5893 = frame;
                                let _e5897 = occ_refl;
                                reflection = ((_e5892 * _e5893.reflect_tint.xyz) * _e5897);
                                let _e5900 = base;
                                let _e5902 = metal;
                                let _e5905 = diffuse_light;
                                let _e5907 = rotor_f;
                                let _e5908 = reflection;
                                let _e5913 = aniso_spec;
                                let _e5915 = thermal_glow;
                                let _e5917 = emissive;
                                colour_2 = ((((((_e5900 * (1f - _e5902)) * _e5905) + ((_e5907 * _e5908) * 0.85f)) + _e5913) + _e5915) + _e5917);
                            }
                        } else {
                            {
                                let _e5920 = nv;
                                omv_std = (1f - _e5920);
                                let _e5923 = omv_std;
                                let _e5924 = omv_std;
                                omv_std2_ = (_e5923 * _e5924);
                                let _e5927 = reflectivity;
                                let _e5928 = gloss;
                                let _e5929 = reflectivity;
                                let _e5931 = reflectivity;
                                let _e5933 = omv_std2_;
                                let _e5934 = omv_std2_;
                                let _e5936 = omv_std;
                                fresnel = (_e5927 + ((max(_e5928, _e5929) - _e5931) * ((_e5933 * _e5934) * _e5936)));
                                let _e5941 = fresnel;
                                let _e5943 = base;
                                let _e5946 = fresnel;
                                let _e5949 = metal;
                                specular_colour = mix(vec3(_e5941), (_e5943 * mix(0.5f, 1f, _e5946)), vec3(_e5949));
                                let _e5955 = gloss;
                                let _e5956 = gloss;
                                env_gain = mix(0.12f, 1f, (_e5955 * _e5956));
                                let _e5960 = klass;
                                if (_e5960 == kInterior) {
                                    {
                                        let _e5962 = submat;
                                        if (_e5962 == 23u) {
                                            local_158 = 0f;
                                        } else {
                                            let _e5966 = submat;
                                            if (_e5966 == 19u) {
                                                local_157 = 0.18f;
                                            } else {
                                                let _e5970 = submat;
                                                if (_e5970 == 5u) {
                                                    local_156 = 0.1f;
                                                } else {
                                                    local_156 = 0.02f;
                                                }
                                                let _e5976 = local_156;
                                                local_157 = _e5976;
                                            }
                                            let _e5978 = local_157;
                                            local_158 = _e5978;
                                        }
                                        let _e5980 = local_158;
                                        env_gain = _e5980;
                                    }
                                } else {
                                    let _e5981 = klass;
                                    let _e5983 = submat;
                                    if ((_e5981 == kChrome) && (_e5983 == 24u)) {
                                        {
                                            env_gain = 0.3f;
                                        }
                                    } else {
                                        let _e5988 = is_matte_paint;
                                        let _e5989 = kIsInstPass;
                                        let _e5992 = flags;
                                        if ((_e5988 && !(_e5989)) && ((_e5992 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e5997 = frame;
                                                env_gain = clamp((_e5997.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                            }
                                        }
                                    }
                                }
                                let _e6005 = r;
                                let _e6007 = gloss;
                                let _e6011 = env(_e6005, ((1f - _e6007) * 6f));
                                let _e6012 = frame;
                                let _e6016 = occ_refl;
                                let _e6018 = env_gain;
                                reflection_1 = (((_e6011 * _e6012.reflect_tint.xyz) * _e6016) * _e6018);
                                let _e6023 = gloss;
                                spec_exp = mix(8f, 400f, _e6023);
                                let _e6026 = gloss;
                                spec_gain = _e6026;
                                let _e6028 = klass;
                                if (_e6028 == kInterior) {
                                    {
                                        let _e6030 = submat;
                                        if (_e6030 == 23u) {
                                            {
                                                spec_gain = 0f;
                                            }
                                        } else {
                                            let _e6034 = submat;
                                            let _e6037 = submat;
                                            if ((_e6034 == 5u) || (_e6037 == 19u)) {
                                                {
                                                    let _e6043 = gloss;
                                                    spec_exp = mix(16f, 120f, _e6043);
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
                                    let _e6047 = is_matte_paint;
                                    let _e6048 = kIsInstPass;
                                    let _e6051 = flags;
                                    if ((_e6047 && !(_e6048)) && ((_e6051 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e6056 = frame;
                                            spec_exp = clamp(_e6056.paint_shader_b.y, 4f, 64f);
                                            let _e6062 = frame;
                                            spec_gain = clamp((_e6062.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                        }
                                    }
                                }
                                let _e6070 = nh_3;
                                let _e6071 = spec_exp;
                                let _e6072 = safe_spec_pow(_e6070, _e6071);
                                spec_pow_v = f32(_e6072);
                                let _e6075 = frame;
                                if (kDriveMode || (_e6075.drive.w > 0.5f)) {
                                    let _e6081 = direct_col;
                                    let _e6082 = spec_pow_v;
                                    let _e6084 = spec_exp;
                                    let _e6092 = ndl;
                                    let _e6094 = lit_2;
                                    let _e6096 = spec_gain;
                                    let _e6098 = dyn_spec_std;
                                    let _e6099 = klass;
                                    if (_e6099 == kInterior) {
                                        let _e6101 = spec_gain;
                                        local_159 = _e6101;
                                    } else {
                                        local_159 = 1f;
                                    }
                                    let _e6104 = local_159;
                                    local_160 = ((((((_e6081 * _e6082) * min(((_e6084 + 8f) * 0.04f), 12f)) * _e6092) * _e6094) * _e6096) + (_e6098 * _e6104));
                                } else {
                                    let _e6107 = spec_pow_v;
                                    let _e6108 = direct_col;
                                    let _e6110 = spec_gain;
                                    local_160 = ((_e6107 * _e6108) * _e6110);
                                }
                                let _e6113 = local_160;
                                highlight = _e6113;
                                let _e6115 = base;
                                let _e6117 = metal;
                                let _e6120 = diffuse_light;
                                let _e6122 = specular_colour;
                                let _e6123 = reflection_1;
                                let _e6124 = highlight;
                                let _e6128 = emissive;
                                colour_2 = ((((_e6115 * (1f - _e6117)) * _e6120) + (_e6122 * (_e6123 + _e6124))) + _e6128);
                                let _e6130 = kAllowOpaqueMats;
                                let _e6131 = klass;
                                if (_e6130 && (_e6131 == kTyre)) {
                                    {
                                        let _e6134 = nh_3;
                                        let _e6135 = nh_3;
                                        nh2_ = (_e6134 * _e6135);
                                        let _e6138 = nh2_;
                                        let _e6139 = nh2_;
                                        let _e6141 = nh_3;
                                        let _e6145 = ndl;
                                        let _e6147 = lit_2;
                                        rubber_spec = (((((_e6138 * _e6139) * _e6141) * 0.16f) * _e6145) * _e6147);
                                        let _e6150 = omv_std2_;
                                        let _e6151 = omv_std;
                                        rubber_rim = ((_e6150 * _e6151) * 0.06f);
                                        let _e6156 = colour_2;
                                        let _e6157 = direct_col;
                                        let _e6158 = rubber_spec;
                                        let _e6160 = n_6;
                                        let _e6162 = env(_e6160, 5f);
                                        let _e6163 = rubber_rim;
                                        let _e6165 = occlusion;
                                        colour_2 = (_e6156 + ((_e6157 * _e6158) + ((_e6162 * _e6163) * _e6165)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e6169 = frame;
            let _e6177 = flags;
            if ((kDriveMode || (_e6169.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e6177 & kFlagMirror) == 0u))) {
                {
                    let _e6183 = kIsGlassAdd;
                    let _e6184 = klass;
                    let _e6186 = flags;
                    let _e6191 = submat;
                    is_add_pass = (_e6183 || (((_e6184 == kGlass) && ((_e6186 & kFlagCover) != 0u)) && (_e6191 == 8u)));
                    let _e6197 = is_add_pass;
                    let _e6199 = klass;
                    let _e6201 = is_fading_spoke;
                    if (!(_e6197) && ((_e6199 == kGlass) || _e6201)) {
                        let _e6204 = alpha_2;
                        local_161 = _e6204;
                    } else {
                        local_161 = 1f;
                    }
                    let _e6207 = local_161;
                    haze_alpha = _e6207;
                    let _e6209 = colour_2;
                    let _e6210 = eye_dist;
                    let _e6211 = view;
                    let _e6213 = up_3;
                    let _e6214 = key;
                    let _e6215 = haze_alpha;
                    let _e6216 = is_add_pass;
                    let _e6217 = apply_car_haze_dir(_e6209, _e6210, -(_e6211), _e6213, _e6214, _e6215, _e6216);
                    colour_2 = _e6217;
                }
            }
            let _e6218 = colour_2;
            let _e6219 = frame;
            colour_2 = (_e6218 * _e6219.options.x);
            let _e6223 = alpha_2;
            out_a = _e6223;
            let _e6227 = kIsGlassAdd;
            let _e6229 = flags;
            let _e6233 = is_fading_spoke;
            let _e6235 = klass;
            let _e6237 = submat;
            if (!(_e6227) && ((((_e6229 & kFlagBlurRim) != 0u) || _e6233) || ((_e6235 == kGlass) && (_e6237 == 6u)))) {
                {
                    post_premul = true;
                    let _e6244 = alpha_2;
                    out_a = _e6244;
                }
            } else {
                let _e6246 = kAllowOpaqueMats;
                let _e6248 = klass;
                let _e6251 = flags;
                let _e6258 = flags;
                if (((((kLinearOut && kEnableSsr) && _e6246) && (_e6248 != kGlass)) && ((_e6251 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e6258 & kFlagMirror) == 0u))) {
                    {
                        let _e6264 = is_clearcoat;
                        if _e6264 {
                            {
                                let _e6266 = coat_mask;
                                out_a = clamp((0.52f * _e6266), 0f, 0.58f);
                            }
                        } else {
                            let _e6271 = klass;
                            let _e6273 = submat;
                            if ((_e6271 == kChrome) && (_e6273 != 24u)) {
                                {
                                    out_a = 0.95f;
                                }
                            } else {
                                let _e6278 = klass;
                                if (_e6278 == kRim) {
                                    {
                                        let _e6280 = submat;
                                        if (_e6280 == 1u) {
                                            local_163 = 0.85f;
                                        } else {
                                            let _e6284 = submat;
                                            let _e6287 = submat;
                                            if ((_e6284 == 2u) || (_e6287 == 14u)) {
                                                local_162 = 0f;
                                            } else {
                                                local_162 = 0.45f;
                                            }
                                            let _e6294 = local_162;
                                            local_163 = _e6294;
                                        }
                                        let _e6296 = local_163;
                                        out_a = _e6296;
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
            let _e6298 = colour_2;
            let _e6299 = out_rgb(_e6298);
            encoded_rgb = _e6299;
            let _e6301 = post_premul;
            if _e6301 {
                let _e6302 = encoded_rgb;
                let _e6303 = out_a;
                encoded_rgb = (_e6302 * _e6303);
            }
            let _e6305 = encoded_rgb;
            let _e6306 = out_a;
            out_color = vec4<f32>(_e6305.x, _e6305.y, _e6305.z, _e6306);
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
    let _e312 = out_color;
    return FragmentOutput(_e312);
}
