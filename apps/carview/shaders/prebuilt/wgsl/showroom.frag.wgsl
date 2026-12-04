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
var shadow_map_tex: texture_depth_2d;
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
var shadow_depth_raw_tex: texture_2d<f32>;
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

fn sample_cascade_pcf(s_2: vec4<f32>, x_off: f32, inv_cascades: f32) -> f32 {
    var s_3: vec4<f32>;
    var x_off_1: f32;
    var inv_cascades_1: f32;
    var uv: vec2<f32>;
    var u_lo: f32;
    var u_hi: f32;
    var tx: f32;
    var ty: f32;
    var uv0_: vec2<f32>;
    var uv1_: vec2<f32>;
    var uv2_: vec2<f32>;
    var uv3_: vec2<f32>;
    var uvc: vec2<f32>;

    s_3 = s_2;
    x_off_1 = x_off;
    inv_cascades_1 = inv_cascades;
    let _e211 = s_3;
    let _e217 = inv_cascades_1;
    let _e219 = x_off_1;
    let _e221 = s_3;
    uv = vec2<f32>(((((_e211.x * 0.5f) + 0.5f) * _e217) + _e219), ((_e221.y * 0.5f) + 0.5f));
    let _e229 = x_off_1;
    let _e230 = frame;
    let _e233 = inv_cascades_1;
    u_lo = (_e229 + (_e230.shadow.y * _e233));
    let _e237 = x_off_1;
    let _e238 = inv_cascades_1;
    let _e240 = frame;
    let _e243 = inv_cascades_1;
    u_hi = ((_e237 + _e238) - (_e240.shadow.y * _e243));
    let _e247 = frame;
    if (_e247.shadow.w > 1.5f) {
        {
            let _e252 = frame;
            let _e255 = inv_cascades_1;
            tx = ((_e252.shadow.y * _e255) * 0.75f);
            let _e260 = frame;
            ty = (_e260.shadow.y * 0.75f);
            let _e266 = uv;
            let _e268 = tx;
            let _e270 = u_lo;
            let _e271 = u_hi;
            let _e273 = uv;
            let _e275 = ty;
            uv0_ = vec2<f32>(clamp((_e266.x - _e268), _e270, _e271), clamp((_e273.y - _e275), 0.0005f, 0.9995f));
            let _e282 = uv;
            let _e284 = tx;
            let _e286 = u_lo;
            let _e287 = u_hi;
            let _e289 = uv;
            let _e291 = ty;
            uv1_ = vec2<f32>(clamp((_e282.x + _e284), _e286, _e287), clamp((_e289.y - _e291), 0.0005f, 0.9995f));
            let _e298 = uv;
            let _e300 = tx;
            let _e302 = u_lo;
            let _e303 = u_hi;
            let _e305 = uv;
            let _e307 = ty;
            uv2_ = vec2<f32>(clamp((_e298.x - _e300), _e302, _e303), clamp((_e305.y + _e307), 0.0005f, 0.9995f));
            let _e314 = uv;
            let _e316 = tx;
            let _e318 = u_lo;
            let _e319 = u_hi;
            let _e321 = uv;
            let _e323 = ty;
            uv3_ = vec2<f32>(clamp((_e314.x + _e316), _e318, _e319), clamp((_e321.y + _e323), 0.0005f, 0.9995f));
            let _e331 = uv0_;
            let _e332 = s_3;
            let _e336 = vec3<f32>(_e331.x, _e331.y, _e332.z);
            let _e339 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e336.xy, _e336.z);
            let _e340 = uv1_;
            let _e341 = s_3;
            let _e345 = vec3<f32>(_e340.x, _e340.y, _e341.z);
            let _e348 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e345.xy, _e345.z);
            let _e350 = uv2_;
            let _e351 = s_3;
            let _e355 = vec3<f32>(_e350.x, _e350.y, _e351.z);
            let _e358 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e355.xy, _e355.z);
            let _e360 = uv3_;
            let _e361 = s_3;
            let _e365 = vec3<f32>(_e360.x, _e360.y, _e361.z);
            let _e368 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e365.xy, _e365.z);
            return (0.25f * (((_e339 + _e348) + _e358) + _e368));
        }
    }
    let _e371 = uv;
    let _e373 = u_lo;
    let _e374 = u_hi;
    let _e376 = uv;
    uvc = vec2<f32>(clamp(_e371.x, _e373, _e374), clamp(_e376.y, 0.0005f, 0.9995f));
    let _e383 = uvc;
    let _e384 = s_3;
    let _e388 = vec3<f32>(_e383.x, _e383.y, _e384.z);
    let _e391 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e388.xy, _e388.z);
    return _e391;
}

fn sample_cascade_car(s_4: vec4<f32>, x_off_2: f32, inv_cascades_2: f32, pcss_mode: f32, cascade_scale: f32) -> f32 {
    var s_5: vec4<f32>;
    var x_off_3: f32;
    var inv_cascades_3: f32;
    var pcss_mode_1: f32;
    var cascade_scale_1: f32;
    var uv_1: vec2<f32>;
    var texel_x: f32;
    var texel_y: f32;
    var u_lo_1: f32;
    var u_hi_1: f32;
    var local_14: f32;
    var radius: f32;
    var filter_uv: vec2<f32>;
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
    x_off_3 = x_off_2;
    inv_cascades_3 = inv_cascades_2;
    pcss_mode_1 = pcss_mode;
    cascade_scale_1 = cascade_scale;
    let _e215 = pcss_mode_1;
    if (kMobileFast || (_e215 < 0.5f)) {
        let _e219 = s_5;
        let _e220 = x_off_3;
        let _e221 = inv_cascades_3;
        let _e222 = sample_cascade_pcf(_e219, _e220, _e221);
        return _e222;
    }
    let _e223 = s_5;
    let _e229 = inv_cascades_3;
    let _e231 = x_off_3;
    let _e233 = s_5;
    uv_1 = vec2<f32>(((((_e223.x * 0.5f) + 0.5f) * _e229) + _e231), ((_e233.y * 0.5f) + 0.5f));
    let _e241 = frame;
    let _e244 = inv_cascades_3;
    texel_x = (_e241.shadow.y * _e244);
    let _e247 = frame;
    texel_y = _e247.shadow.y;
    let _e251 = x_off_3;
    let _e252 = texel_x;
    u_lo_1 = (_e251 + _e252);
    let _e255 = x_off_3;
    let _e256 = inv_cascades_3;
    let _e258 = texel_x;
    u_hi_1 = ((_e255 + _e256) - _e258);
    let _e261 = pcss_mode_1;
    if (_e261 > 1.5f) {
        local_14 = 1.85f;
    } else {
        local_14 = 1.5f;
    }
    let _e267 = local_14;
    let _e268 = cascade_scale_1;
    radius = (_e267 * _e268);
    let _e271 = texel_x;
    let _e272 = texel_y;
    let _e274 = radius;
    filter_uv = (vec2<f32>(_e271, _e272) * _e274);
    let _e277 = pcss_mode_1;
    if (_e277 > 1.5f) {
        local_15 = 16i;
    } else {
        local_15 = 12i;
    }
    let _e283 = local_15;
    taps = _e283;
    loop {
        let _e291 = i_2;
        let _e292 = taps;
        if !((_e291 < _e292)) {
            break;
        }
        {
            let _e298 = i_2;
            if (_e298 < 4i) {
                local_17 = 1.35f;
            } else {
                let _e302 = i_2;
                if (_e302 < 12i) {
                    local_16 = 0.85f;
                } else {
                    local_16 = 1.05f;
                }
                let _e308 = local_16;
                local_17 = _e308;
            }
            let _e310 = local_17;
            w_1 = _e310;
            let _e312 = i_2;
            let _e316 = local_18[_e312];
            let _e318 = filter_uv;
            o = (vec2<f32>(_e316) * _e318);
            let _e321 = uv_1;
            let _e323 = o;
            let _e326 = u_lo_1;
            let _e327 = u_hi_1;
            let _e329 = uv_1;
            let _e331 = o;
            suv = vec2<f32>(clamp((_e321.x + _e323.x), _e326, _e327), clamp((_e329.y + _e331.y), 0.0005f, 0.9995f));
            let _e339 = lit;
            let _e340 = suv;
            let _e341 = s_5;
            let _e345 = vec3<f32>(_e340.x, _e340.y, _e341.z);
            let _e348 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e345.xy, _e345.z);
            let _e349 = w_1;
            lit = (_e339 + (_e348 * _e349));
            let _e352 = wsum;
            let _e353 = w_1;
            wsum = (_e352 + _e353);
        }
        continuing {
            let _e295 = i_2;
            i_2 = (_e295 + 1i);
        }
    }
    let _e355 = lit;
    let _e356 = wsum;
    return (_e355 / _e356);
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

fn sample_cascade_pcf_fast(s_6: vec4<f32>, x_off_4: f32, inv_cascades_4: f32) -> f32 {
    var s_7: vec4<f32>;
    var x_off_5: f32;
    var inv_cascades_5: f32;
    var uv_2: vec2<f32>;
    var u_lo_2: f32;
    var u_hi_2: f32;
    var uvc_1: vec2<f32>;

    s_7 = s_6;
    x_off_5 = x_off_4;
    inv_cascades_5 = inv_cascades_4;
    let _e211 = s_7;
    let _e217 = inv_cascades_5;
    let _e219 = x_off_5;
    let _e221 = s_7;
    uv_2 = vec2<f32>(((((_e211.x * 0.5f) + 0.5f) * _e217) + _e219), ((_e221.y * 0.5f) + 0.5f));
    let _e229 = x_off_5;
    let _e230 = frame;
    let _e233 = inv_cascades_5;
    u_lo_2 = (_e229 + (_e230.shadow.y * _e233));
    let _e237 = x_off_5;
    let _e238 = inv_cascades_5;
    let _e240 = frame;
    let _e243 = inv_cascades_5;
    u_hi_2 = ((_e237 + _e238) - (_e240.shadow.y * _e243));
    let _e247 = uv_2;
    let _e249 = u_lo_2;
    let _e250 = u_hi_2;
    let _e252 = uv_2;
    uvc_1 = vec2<f32>(clamp(_e247.x, _e249, _e250), clamp(_e252.y, 0.0005f, 0.9995f));
    let _e259 = uvc_1;
    let _e260 = s_7;
    let _e264 = vec3<f32>(_e259.x, _e259.y, _e260.z);
    let _e267 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e264.xy, _e264.z);
    return _e267;
}

fn drive_shadow(p_8: vec3<f32>, n_4: vec3<f32>) -> f32 {
    var p_9: vec3<f32>;
    var n_5: vec3<f32>;
    var three_c: bool;
    var local_20: f32;
    var inv_c: f32;
    var local_21: f32;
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
    var local_22: f32;
    var local_23: f32;
    var lit_n: f32;
    var sm: vec4<f32>;
    var edge_m: f32;
    var mid_ok: bool;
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
    let _e209 = frame;
    if (_e209.shadow.x < 0.5f) {
        return 1f;
    }
    let _e215 = frame;
    three_c = (kThreeCascades && (_e215.shadow_mid_bias.y > 0.5f));
    let _e222 = three_c;
    if _e222 {
        local_20 = 0.33333334f;
    } else {
        local_20 = 0.5f;
    }
    let _e228 = local_20;
    inv_c = _e228;
    if kMobileFast {
        local_21 = 0f;
    } else {
        let _e231 = frame;
        local_21 = _e231.shadow_mid_bias.z;
    }
    let _e235 = local_21;
    pcss_mode_2 = _e235;
    let _e237 = frame;
    sun_dir = normalize(_e237.key_light.xyz);
    let _e242 = n_5;
    let _e243 = sun_dir;
    ndl_s = clamp(dot(_e242, _e243), 0f, 1f);
    let _e250 = ndl_s;
    let _e251 = ndl_s;
    sin_t = sqrt(max((1f - (_e250 * _e251)), 0f));
    let _e258 = n_5;
    let _e261 = sin_t;
    let _e265 = sun_dir;
    let _e269 = ndl_s;
    bias_dir = vec3<f32>(((_e258 * (0.95f + (1.35f * _e261))) + (_e265 * (0.85f + (1.25f * (1f - _e269))))));
    let _e277 = bias_dir;
    bias_len = max(length(_e277), 0.0001f);
    let _e282 = bias_dir;
    let _e283 = bias_len;
    bias_unit = (_e282 / vec3(_e283));
    let _e287 = bias_len;
    let _e288 = frame;
    off_n = min((_e287 * _e288.shadow_bias.x), 0.045f);
    let _e295 = bias_len;
    let _e296 = frame;
    off_m = min((_e295 * _e296.shadow_mid_bias.x), 0.1f);
    let _e303 = bias_len;
    let _e304 = frame;
    off_f = min((_e303 * _e304.shadow_far_bias.x), 0.24f);
    let _e311 = frame;
    let _e313 = p_9;
    let _e314 = bias_unit;
    let _e315 = off_n;
    let _e317 = (_e313 + (_e314 * _e315));
    sn = (_e311.shadow_matrix * vec4<f32>(_e317.x, _e317.y, _e317.z, 1f));
    let _e325 = sn;
    let _e328 = sn;
    edge_n = max(abs(_e325.x), abs(_e328.y));
    let _e333 = edge_n;
    let _e336 = sn;
    let _e341 = sn;
    near_ok = (((_e333 < 1f) && (_e336.z > 0f)) && (_e341.z < 1f));
    let _e347 = near_ok;
    if _e347 {
        if (kCarPassMode == 1i) {
            let _e350 = sn;
            let _e352 = inv_c;
            let _e353 = sample_cascade_pcf_fast(_e350, 0f, _e352);
            local_22 = _e353;
        } else {
            let _e354 = sn;
            let _e356 = inv_c;
            let _e357 = pcss_mode_2;
            let _e359 = sample_cascade_car(_e354, 0f, _e356, _e357, 1f);
            local_22 = _e359;
        }
        let _e361 = local_22;
        local_23 = _e361;
    } else {
        local_23 = 1f;
    }
    let _e364 = local_23;
    lit_n = _e364;
    let _e366 = three_c;
    if (kThreeCascades && _e366) {
        {
            let _e368 = near_ok;
            let _e369 = edge_n;
            if (_e368 && (_e369 < 0.8f)) {
                let _e373 = lit_n;
                return clamp(_e373, 0f, 1f);
            }
            let _e377 = frame;
            let _e379 = p_9;
            let _e380 = bias_unit;
            let _e381 = off_m;
            let _e383 = (_e379 + (_e380 * _e381));
            sm = (_e377.shadow_matrix_mid * vec4<f32>(_e383.x, _e383.y, _e383.z, 1f));
            let _e391 = sm;
            let _e394 = sm;
            edge_m = max(abs(_e391.x), abs(_e394.y));
            let _e399 = edge_m;
            let _e402 = sm;
            let _e407 = sm;
            mid_ok = (((_e399 < 1f) && (_e402.z > 0f)) && (_e407.z < 1f));
            let _e413 = mid_ok;
            if _e413 {
                let _e414 = sm;
                let _e415 = inv_c;
                let _e416 = inv_c;
                let _e417 = pcss_mode_2;
                let _e419 = sample_cascade_car(_e414, _e415, _e416, _e417, 0.7f);
                local_24 = _e419;
            } else {
                local_24 = 1f;
            }
            let _e422 = local_24;
            lit_m = _e422;
            let _e424 = near_ok;
            if _e424 {
                {
                    let _e427 = edge_n;
                    bn = smoothstep(0.8f, 0.98f, _e427);
                    let _e430 = lit_n;
                    let _e431 = lit_m;
                    let _e432 = bn;
                    return clamp(mix(_e430, _e431, _e432), 0f, 1f);
                }
            }
            let _e437 = mid_ok;
            let _e438 = edge_m;
            if (_e437 && (_e438 < 0.8f)) {
                let _e442 = lit_m;
                return clamp(_e442, 0f, 1f);
            }
            let _e446 = frame;
            let _e448 = p_9;
            let _e449 = bias_unit;
            let _e450 = off_f;
            let _e452 = (_e448 + (_e449 * _e450));
            sf = (_e446.shadow_matrix_far * vec4<f32>(_e452.x, _e452.y, _e452.z, 1f));
            let _e460 = sf;
            let _e463 = sf;
            edge_f = max(abs(_e460.x), abs(_e463.y));
            let _e470 = edge_f;
            let _e473 = sf;
            let _e478 = sf;
            if (((_e470 < 1f) && (_e473.z > 0f)) && (_e478.z < 1f)) {
                {
                    let _e483 = sf;
                    let _e485 = inv_c;
                    let _e487 = inv_c;
                    let _e488 = sample_cascade_pcf_fast(_e483, (2f * _e485), _e487);
                    let _e492 = edge_f;
                    lit_f = mix(_e488, 1f, smoothstep(0.84f, 1f, _e492));
                }
            }
            let _e495 = mid_ok;
            if _e495 {
                let _e498 = edge_m;
                local_25 = smoothstep(0.8f, 0.98f, _e498);
            } else {
                local_25 = 1f;
            }
            let _e502 = local_25;
            bm = _e502;
            let _e504 = lit_m;
            let _e505 = lit_f;
            let _e506 = bm;
            return clamp(mix(_e504, _e505, _e506), 0f, 1f);
        }
    }
    let _e511 = frame;
    if (_e511.shadow_far_bias.y > 0.5f) {
        {
            let _e516 = near_ok;
            let _e517 = edge_n;
            if (_e516 && (_e517 < 0.78f)) {
                let _e521 = lit_n;
                return clamp(_e521, 0f, 1f);
            }
            let _e525 = frame;
            let _e527 = p_9;
            let _e528 = bias_unit;
            let _e529 = off_f;
            let _e531 = (_e527 + (_e528 * _e529));
            sf_1 = (_e525.shadow_matrix_far * vec4<f32>(_e531.x, _e531.y, _e531.z, 1f));
            let _e539 = sf_1;
            let _e542 = sf_1;
            edge_f_1 = max(abs(_e539.x), abs(_e542.y));
            let _e549 = edge_f_1;
            let _e552 = sf_1;
            let _e557 = sf_1;
            if (((_e549 < 1f) && (_e552.z > 0f)) && (_e557.z < 1f)) {
                {
                    let _e562 = sf_1;
                    let _e565 = sample_cascade_pcf_fast(_e562, 0.5f, 0.5f);
                    let _e569 = edge_f_1;
                    lit_f_1 = mix(_e565, 1f, smoothstep(0.82f, 1f, _e569));
                }
            }
            let _e572 = near_ok;
            if _e572 {
                let _e575 = edge_n;
                local_26 = smoothstep(0.78f, 0.98f, _e575);
            } else {
                local_26 = 1f;
            }
            let _e579 = local_26;
            blend = _e579;
            let _e581 = lit_n;
            let _e582 = lit_f_1;
            let _e583 = blend;
            return clamp(mix(_e581, _e582, _e583), 0f, 1f);
        }
    }
    let _e588 = near_ok;
    if !(_e588) {
        return 1f;
    }
    let _e591 = lit_n;
    let _e595 = edge_n;
    return clamp(mix(_e591, 1f, smoothstep(0.8f, 1f, _e595)), 0f, 1f);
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
    var tx_1: f32;
    var seg_f: f32;
    var seg_idx: f32;
    var seg_loc: f32;
    var in_seg: f32;
    var seg_t: f32;
    var seg_h: f32;
    var ty_1: f32;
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
                            tx_1 = ((_e567.x - 0.12f) / 0.76f);
                            let _e574 = tx_1;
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
                            ty_1 = ((_e603.y - 0.76f) / 0.15f);
                            let _e610 = in_seg;
                            let _e613 = ty_1;
                            let _e617 = ty_1;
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
            let _e328 = view_dir_1;
            let _e329 = sun_2;
            let _e334 = frame;
            sc_ang = pow(clamp(dot(_e328, _e329), 0f, 1f), max(_e334.fog_scatter.w, 1f));
            let _e341 = frame;
            let _e344 = frame;
            let _e347 = sc_dist;
            let _e348 = sc_ang;
            fog_col = mix(_e341.fog_color.xyz, _e344.fog_scatter.xyz, vec3((_e347 * _e348)));
        }
    } else {
        {
            let _e354 = d_4;
            fog_amt = (0.78f * (1f - exp((-(max((_e354 - 60f), 0f)) / 1400f))));
            let _e365 = view_dir_1;
            let _e366 = sun_2;
            sc_ang_1 = pow(clamp(dot(_e365, _e366), 0f, 1f), 6f);
            let _e382 = sc_ang_1;
            fog_col = mix(vec3<f32>(0.46f, 0.54f, 0.66f), vec3<f32>(0.95f, 0.85f, 0.68f), vec3((_e382 * 0.5f)));
        }
    }
    let _e387 = is_additive_1;
    if _e387 {
        let _e388 = colour_1;
        let _e390 = fog_amt;
        return (_e388 * (1f - _e390));
    }
    let _e393 = colour_1;
    let _e395 = fog_amt;
    let _e398 = fog_amt;
    let _e399 = fog_col;
    let _e401 = alpha_w_1;
    return ((_e393 * (1f - _e395)) + ((_e398 * _e399) * _e401));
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
    var local_129: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_130: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var local_131: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_132: f32;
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
    var local_133: i32;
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
    var local_134: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo_3: f32 = 0.338f;
    var u_hi_3: f32 = 0.662f;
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
    var local_135: vec3<f32>;
    var local_136: vec3<f32>;
    var lens_diff: vec3<f32>;
    var cockpit_interior_glass_1: bool;
    var F_glass: f32;
    var local_137: f32;
    var cockpit_refl_damp: f32;
    var glass_refl: vec3<f32>;
    var local_138: f32;
    var sun_glass_spec: vec3<f32>;
    var glass_spec: vec3<f32>;
    var crack_scatter: vec3<f32>;
    var local_139: f32;
    var glass_premul: f32;
    var local_140: f32;
    var local_141: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_142: vec2<f32>;
    var local_143: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_144: f32;
    var p_fidx: f32;
    var local_145: f32;
    var p_fscl: f32;
    var local_146: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_147: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_148: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_149: vec4<f32>;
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
    var local_150: vec3<f32>;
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
    var local_151: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_152: f32;
    var rear_h: f32;
    var local_153: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_154: f32;
    var local_155: f32;
    var local_156: f32;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_157: f32;
    var local_158: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var is_add_pass: bool;
    var local_159: f32;
    var haze_alpha: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_160: f32;
    var local_161: f32;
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
            let _e490 = kAllowOpaqueMats;
            let _e491 = flags;
            let _e495 = klass;
            let _e497 = kIsInstPass;
            let _e499 = flags;
            let _e507 = klass;
            let _e510 = klass;
            let _e512 = submat;
            let _e515 = submat;
            if (_e490 && (((((_e491 & kFlagNormalMap) != 0u) || ((_e495 == kPaint) && (kEnableCarDetail || (!(_e497) && ((_e499 & kFlagCarbonTex) != 0u))))) || (_e507 == kCarbon)) || ((_e510 == kRim) && ((_e512 == 3u) || (_e515 == 13u))))) {
                {
                    let _e522 = n_6;
                    if (abs(_e522.y) < 0.95f) {
                        local_51 = vec3<f32>(0f, 1f, 0f);
                    } else {
                        local_51 = vec3<f32>(1f, 0f, 0f);
                    }
                    let _e536 = local_51;
                    up_ref = _e536;
                    let _e538 = up_ref;
                    let _e539 = n_6;
                    let _e545 = safe_unit(cross(_e538, _e539), vec3<f32>(1f, 0f, 0f));
                    T_fb = _e545;
                    let _e547 = n_6;
                    let _e548 = T_fb;
                    B_fb = cross(_e547, _e548);
                    let _e551 = v_tangent_1;
                    let _e552 = v_tangent_1;
                    let _e556 = v_bitangent_1;
                    let _e557 = v_bitangent_1;
                    if ((dot(_e551, _e552) > 0.0001f) && (dot(_e556, _e557) > 0.0001f)) {
                        {
                            let _e562 = v_tangent_1;
                            let _e563 = n_6;
                            let _e564 = v_tangent_1;
                            let _e565 = n_6;
                            let _e569 = T_fb;
                            let _e570 = safe_unit((_e562 - (_e563 * dot(_e564, _e565))), _e569);
                            T_frame = _e570;
                            let _e571 = v_bitangent_1;
                            let _e572 = n_6;
                            let _e573 = v_bitangent_1;
                            let _e574 = n_6;
                            let _e578 = B_fb;
                            let _e579 = safe_unit((_e571 - (_e572 * dot(_e573, _e574))), _e578);
                            B_frame = _e579;
                        }
                    } else {
                        {
                            let _e580 = T_fb;
                            T_frame = _e580;
                            let _e581 = B_fb;
                            B_frame = _e581;
                        }
                    }
                }
            }
            let _e582 = kAllowOpaqueMats;
            let _e585 = flags;
            if ((_e582 && !(kEnvProbe)) && ((_e585 & kFlagNormalMap) != 0u)) {
                {
                    let _e590 = klass;
                    if (_e590 == kCarbon) {
                        let _e592 = v_uv1_1;
                        local_53 = (_e592 * 1.5f);
                    } else {
                        let _e595 = flags;
                        if ((_e595 & kFlagNormalUv1_) != 0u) {
                            let _e599 = v_uv1_1;
                            local_52 = _e599;
                        } else {
                            let _e600 = v_uv0_1;
                            local_52 = _e600;
                        }
                        let _e602 = local_52;
                        local_53 = _e602;
                    }
                    let _e604 = local_53;
                    nm_uv = _e604;
                    let _e606 = nm_uv;
                    let _e607 = textureSample(normal_map_tex, normal_map_smp, _e606);
                    nm_xy = ((_e607.xy * 2f) - vec2(1f));
                    let _e615 = klass;
                    if (_e615 == kInterior) {
                        local_55 = 0.5f;
                    } else {
                        let _e618 = klass;
                        if (_e618 == kTyre) {
                            local_54 = 1.15f;
                        } else {
                            local_54 = 1f;
                        }
                        let _e623 = local_54;
                        local_55 = _e623;
                    }
                    let _e625 = local_55;
                    nm_strength = _e625;
                    let _e627 = nm_xy;
                    let _e628 = nm_strength;
                    nm_xy = (_e627 * _e628);
                    let _e631 = nm_xy;
                    let _e632 = nm_xy;
                    nz = sqrt(max((1f - dot(_e631, _e632)), 0.04f));
                    let _e639 = T_frame;
                    let _e640 = nm_xy;
                    let _e643 = B_frame;
                    let _e644 = nm_xy;
                    let _e648 = n_6;
                    let _e649 = nz;
                    n_6 = normalize((((_e639 * _e640.x) + (_e643 * _e644.y)) + (_e648 * _e649)));
                }
            }
            let _e653 = view;
            let _e655 = n_6;
            r = reflect(-(_e653), _e655);
            let _e658 = n_6;
            let _e659 = view;
            nv = clamp(dot(_e658, _e659), 0f, 1f);
            let _e665 = flags;
            if ((_e665 & kFlagFlat) != 0u) {
                let _e669 = draw_tint;
                local_56 = _e669.xyz;
            } else {
                let _e671 = t0_;
                local_56 = _e671.xyz;
            }
            let _e674 = local_56;
            base = _e674;
            let _e705 = kAllowOpaqueMats;
            let _e706 = flags;
            if (_e705 && ((_e706 & kFlagGrille) != 0u)) {
                {
                    let _e711 = flags;
                    if ((_e711 & kFlagCutout) != 0u) {
                        {
                            let _e715 = t1_;
                            if (_e715.w < 0.35f) {
                                discard;
                            }
                            let _e719 = t1_;
                            alpha_2 = _e719.w;
                        }
                    }
                    let _e721 = t1_;
                    base = _e721.xyz;
                }
            }
            let _e723 = kAllowOpaqueMats;
            let _e724 = klass;
            if (_e723 && (_e724 == kPaint)) {
                {
                    let _e727 = draw_tint;
                    paint_col = _e727.xyz;
                    let _e730 = kIsInstPass;
                    let _e731 = flags;
                    is_inst_paint = (_e730 || ((_e731 & kFlagInstanced) != 0u));
                    let _e737 = is_inst_paint;
                    let _e739 = v_instance_1;
                    let _e743 = global.car_instances[_e739].lamp_rgb[0];
                    if (_e737 && (_e743.w > 0.5f)) {
                        {
                            let _e749 = v_instance_1;
                            let _e753 = global.car_instances[_e749].lamp_rgb[0];
                            paint_col = _e753.xyz;
                        }
                    }
                    let _e755 = is_inst_paint;
                    if _e755 {
                        let _e756 = v_instance_1;
                        let _e758 = global.car_instances[_e756];
                        local_57 = _e758.stripe.w;
                    } else {
                        local_57 = 0f;
                    }
                    let _e763 = local_57;
                    inst_fin_enc = _e763;
                    let _e765 = kIsInstPass;
                    let _e767 = flags;
                    let _e772 = frame;
                    let _e780 = submat;
                    let _e784 = submat;
                    let _e788 = submat;
                    let _e793 = frame.region_finish[(_e788 - 1u)];
                    use_reg = ((((!(_e765) && (((_e767 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e772.drive.w < 0.5f)))) && (_e780 >= 1u)) && (_e784 <= 3u)) && (_e793.w > 0.5f));
                    let _e799 = use_reg;
                    if _e799 {
                        let _e800 = submat;
                        let _e805 = frame.region_finish[(_e800 - 1u)];
                        local_58 = _e805;
                    } else {
                        let _e806 = frame;
                        local_58 = _e806.paint_finish;
                    }
                    let _e809 = local_58;
                    reg_fin = _e809;
                    let _e811 = use_reg;
                    if _e811 {
                        let _e812 = submat;
                        let _e817 = frame.region_two_tone[(_e812 - 1u)];
                        local_59 = _e817;
                    } else {
                        let _e818 = frame;
                        local_59 = _e818.paint_two_tone;
                    }
                    let _e821 = local_59;
                    reg_tt = _e821;
                    let _e823 = kIsInstPass;
                    if _e823 {
                        let _e824 = inst_fin_enc;
                        if (_e824 > 0.5f) {
                            let _e827 = inst_fin_enc;
                            local_62 = (i32((_e827 + 0.5f)) - 1i);
                        } else {
                            let _e833 = draw;
                            if (_e833.params.w > 0.5f) {
                                let _e838 = draw;
                                local_61 = (i32((_e838.params.w + 0.5f)) - 1i);
                            } else {
                                let _e846 = flags;
                                if ((_e846 & kFlagMetallic) != 0u) {
                                    local_60 = 1i;
                                } else {
                                    local_60 = 0i;
                                }
                                let _e853 = local_60;
                                local_61 = _e853;
                            }
                            let _e855 = local_61;
                            local_62 = _e855;
                        }
                        let _e857 = local_62;
                        local_68 = _e857;
                    } else {
                        let _e858 = use_reg;
                        if _e858 {
                            let _e859 = reg_fin;
                            local_67 = i32((_e859.x + 0.5f));
                        } else {
                            let _e864 = draw;
                            if (_e864.params.w > 0.5f) {
                                let _e869 = draw;
                                local_66 = (i32((_e869.params.w + 0.5f)) - 1i);
                            } else {
                                let _e877 = flags;
                                let _e882 = frame;
                                if (((_e877 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e882.drive.w < 0.5f))) {
                                    let _e889 = frame;
                                    local_65 = i32((_e889.paint_finish.x + 0.5f));
                                } else {
                                    let _e895 = inst_fin_enc;
                                    if (_e895 > 0.5f) {
                                        let _e898 = inst_fin_enc;
                                        local_64 = (i32((_e898 + 0.5f)) - 1i);
                                    } else {
                                        let _e904 = flags;
                                        if ((_e904 & kFlagMetallic) != 0u) {
                                            local_63 = 1i;
                                        } else {
                                            local_63 = 0i;
                                        }
                                        let _e911 = local_63;
                                        local_64 = _e911;
                                    }
                                    let _e913 = local_64;
                                    local_65 = _e913;
                                }
                                let _e915 = local_65;
                                local_66 = _e915;
                            }
                            let _e917 = local_66;
                            local_67 = _e917;
                        }
                        let _e919 = local_67;
                        local_68 = _e919;
                    }
                    let _e921 = local_68;
                    finish = _e921;
                    let _e923 = draw_tint;
                    xml_paint_scale = clamp(_e923.w, 0.15f, 1.85f);
                    let _e929 = finish;
                    if (_e929 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e938 = finish;
                        if (_e938 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e942 = is_inst_paint;
                                let _e944 = use_reg;
                                use_matte_ubo = (!(_e942) && !(_e944));
                                let _e948 = use_matte_ubo;
                                if _e948 {
                                    let _e949 = frame;
                                    local_69 = clamp(_e949.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_69 = 1.32f;
                                }
                                let _e957 = local_69;
                                m_fidx = _e957;
                                let _e959 = use_matte_ubo;
                                if _e959 {
                                    let _e960 = frame;
                                    local_70 = clamp(_e960.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_70 = 0.3f;
                                }
                                let _e968 = local_70;
                                m_fscl = _e968;
                                let _e970 = use_matte_ubo;
                                if _e970 {
                                    let _e971 = frame;
                                    local_71 = clamp(_e971.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_71 = 0.25f;
                                }
                                let _e979 = local_71;
                                m_cube = _e979;
                                let _e981 = m_fidx;
                                let _e984 = m_fidx;
                                m_f0_ = ((_e981 - 1f) / (_e984 + 1f));
                                let _e989 = use_matte_ubo;
                                if _e989 {
                                    let _e990 = frame;
                                    local_72 = clamp(_e990.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_72 = 12f;
                                }
                                let _e998 = local_72;
                                m_p2_ = _e998;
                                metal = 0.04f;
                                let _e1002 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e1002) * 0.032f)), 0.14f, 0.42f);
                                let _e1010 = m_f0_;
                                let _e1011 = m_f0_;
                                let _e1013 = m_fscl;
                                let _e1017 = m_cube;
                                reflectivity = clamp(((((_e1010 * _e1011) * max(_e1013, 0.18f)) * max(_e1017, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1026 = kIsInstPass;
                            let _e1028 = finish;
                            if (!(_e1026) && (_e1028 == 3i)) {
                                {
                                    let _e1033 = nv;
                                    let _e1034 = nv;
                                    sin2_t = (max((1f - (_e1033 * _e1034)), 0f) / 2.4025f);
                                    let _e1045 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1045), 0f));
                                    let _e1051 = reg_fin;
                                    tt_scale = max(_e1051.y, 0.15f);
                                    let _e1056 = reg_fin;
                                    tt_bias = _e1056.z;
                                    let _e1059 = reg_tt;
                                    tt_pow = max(_e1059.w, 1f);
                                    let _e1065 = cos_t;
                                    let _e1067 = tt_pow;
                                    let _e1075 = tt_scale;
                                    let _e1080 = tt_bias;
                                    fres = clamp(((pow((1f - _e1065), clamp((_e1067 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1075 * 2.2f))) + _e1080), 0f, 1f);
                                    let _e1086 = paint_col;
                                    let _e1087 = reg_tt;
                                    let _e1089 = fres;
                                    paint_col = mix(_e1086, _e1087.xyz, vec3(_e1089));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1098 = finish;
                                if (_e1098 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1104 = kIsInstPass;
                                    let _e1106 = finish;
                                    if (!(_e1104) && (_e1106 == 5i)) {
                                        {
                                            let _e1110 = n_6;
                                            an_c = abs(_e1110);
                                            let _e1113 = an_c;
                                            let _e1115 = an_c;
                                            let _e1118 = an_c;
                                            let _e1120 = an_c;
                                            if ((_e1113.y >= _e1115.x) && (_e1118.y >= _e1120.z)) {
                                                let _e1124 = v_local_pos_1;
                                                local_74 = _e1124.xz;
                                            } else {
                                                let _e1126 = an_c;
                                                let _e1128 = an_c;
                                                if (_e1126.x >= _e1128.z) {
                                                    let _e1131 = v_local_pos_1;
                                                    local_73 = _e1131.zy;
                                                } else {
                                                    let _e1133 = v_local_pos_1;
                                                    local_73 = _e1133.xy;
                                                }
                                                let _e1136 = local_73;
                                                local_74 = _e1136;
                                            }
                                            let _e1138 = local_74;
                                            cuv = _e1138;
                                            let _e1140 = flags;
                                            if ((_e1140 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1144 = cuv;
                                                    cf_uv = (_e1144 * 12f);
                                                    let _e1148 = cf_uv;
                                                    let _e1149 = textureSample(slot1_tex, slot1_smp, _e1148);
                                                    cf_diff = _e1149.xyz;
                                                    let _e1152 = cf_uv;
                                                    let _e1153 = textureSample(normal_map_tex, normal_map_smp, _e1152);
                                                    cf_nm = (((_e1153.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1164 = cf_nm;
                                                    let _e1165 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1164, _e1165)), 0.04f));
                                                    let _e1172 = T_frame;
                                                    let _e1173 = cf_nm;
                                                    let _e1176 = B_frame;
                                                    let _e1177 = cf_nm;
                                                    let _e1181 = n_6;
                                                    let _e1182 = cf_nz;
                                                    n_6 = normalize((((_e1172 * _e1173.x) + (_e1176 * _e1177.y)) + (_e1181 * _e1182)));
                                                    let _e1186 = view;
                                                    let _e1188 = n_6;
                                                    r = reflect(-(_e1186), _e1188);
                                                    let _e1190 = n_6;
                                                    let _e1191 = view;
                                                    nv = clamp(dot(_e1190, _e1191), 0f, 1f);
                                                    let _e1196 = cf_diff;
                                                    let _e1199 = paint_col;
                                                    let _e1200 = cf_diff;
                                                    paint_col = mix((_e1196 * 0.65f), ((_e1199 * _e1200) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1207 = v_local_pos_1;
                                                    let _e1211 = v_local_pos_1;
                                                    wuv = ((_e1207.xz * 55f) + (_e1211.yy * 55f));
                                                    let _e1217 = wuv;
                                                    let _e1220 = wuv;
                                                    weave = (sin(_e1217.x) * cos(_e1220.y));
                                                    let _e1225 = paint_col;
                                                    let _e1228 = paint_col;
                                                    let _e1233 = weave;
                                                    paint_col = mix((_e1225 * 0.22f), (_e1228 * 0.52f), vec3((0.5f + (0.5f * _e1233))));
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
                                        let _e1244 = kAllowFullSpecial;
                                        let _e1245 = finish;
                                        if (_e1244 && (_e1245 == 6i)) {
                                            {
                                                let _e1249 = v_local_pos_1;
                                                let _e1253 = v_local_pos_1;
                                                let _e1257 = fbm((_e1253.xz * 6f));
                                                ring = sin((((_e1249.z * 16f) + (_e1257 * 4f)) * 3.14159f));
                                                let _e1265 = paint_col;
                                                let _e1268 = paint_col;
                                                let _e1273 = ring;
                                                paint_col = mix((_e1265 * 0.45f), (_e1268 * 1.05f), vec3((0.5f + (0.5f * _e1273))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1283 = kAllowFullSpecial;
                                            let _e1284 = finish;
                                            if (_e1283 && (_e1284 == 7i)) {
                                                {
                                                    let _e1288 = v_local_pos_1;
                                                    let _e1292 = v_local_pos_1;
                                                    let _e1298 = fbm(((_e1288.xz * 3.2f) + vec2((_e1292.y * 2.4f))));
                                                    c1_ = _e1298;
                                                    let _e1300 = v_local_pos_1;
                                                    let _e1304 = v_local_pos_1;
                                                    let _e1313 = fbm((((_e1300.xz * 5.8f) - vec2((_e1304.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1313;
                                                    let _e1315 = paint_col;
                                                    dark_c = (_e1315 * 0.3f);
                                                    let _e1319 = paint_col;
                                                    let _e1320 = reg_tt;
                                                    mid_c = mix(_e1319, _e1320.xyz, vec3(0.6f));
                                                    let _e1326 = c1_;
                                                    if (_e1326 < 0.42f) {
                                                        let _e1329 = dark_c;
                                                        local_76 = _e1329;
                                                    } else {
                                                        let _e1330 = c2_;
                                                        if (_e1330 > 0.56f) {
                                                            let _e1333 = mid_c;
                                                            local_75 = _e1333;
                                                        } else {
                                                            let _e1334 = paint_col;
                                                            local_75 = _e1334;
                                                        }
                                                        let _e1336 = local_75;
                                                        local_76 = _e1336;
                                                    }
                                                    let _e1338 = local_76;
                                                    paint_col = _e1338;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1345 = flags;
                                                    if ((_e1345 & kFlagMetallic) != 0u) {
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
                    let _e1352 = use_reg;
                    let _e1354 = finish;
                    let _e1357 = finish;
                    let _e1361 = finish;
                    if (!(_e1352) && (((_e1354 == 0i) || (_e1357 == 1i)) || (_e1361 == 2i))) {
                        {
                            let _e1366 = kIsInstPass;
                            let _e1368 = flags;
                            if (!(_e1366) && ((_e1368 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1373 = frame;
                                    m_scale = _e1373.paint_shader_d.y;
                                    let _e1377 = m_scale;
                                    if (_e1377 > 0.001f) {
                                        {
                                            let _e1380 = frame;
                                            m_pow = clamp(_e1380.paint_shader_c.w, 0.25f, 16f);
                                            let _e1387 = frame;
                                            m_bias = _e1387.paint_shader_d.x;
                                            let _e1392 = nv;
                                            let _e1394 = m_pow;
                                            let _e1396 = m_scale;
                                            let _e1398 = m_bias;
                                            m_t = clamp(((pow((1f - _e1392), _e1394) * _e1396) + _e1398), 0f, 1f);
                                            let _e1404 = paint_col;
                                            let _e1405 = frame;
                                            let _e1408 = m_t;
                                            let _e1410 = t0_;
                                            paint_col = mix(_e1404, _e1405.paint_shader_c.xyz, vec3((_e1408 * (1f - _e1410.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1416 = finish;
                                if (_e1416 == 1i) {
                                    {
                                        let _e1419 = paint_col;
                                        inst_flop = (_e1419 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1427 = nv;
                                        m_t_1 = clamp((pow((1f - _e1427), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1437 = paint_col;
                                        let _e1438 = inst_flop;
                                        let _e1439 = m_t_1;
                                        let _e1441 = t0_;
                                        paint_col = mix(_e1437, _e1438, vec3((_e1439 * (1f - _e1441.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1447 = flags;
                    if ((_e1447 & kFlagStripe) != 0u) {
                        let _e1451 = t0_;
                        let _e1453 = stripe_rgb;
                        local_77 = (_e1451.xyz * _e1453);
                    } else {
                        let _e1455 = t0_;
                        local_77 = _e1455.xyz;
                    }
                    let _e1458 = local_77;
                    texel = _e1458;
                    let _e1460 = paint_col;
                    let _e1461 = texel;
                    let _e1462 = t0_;
                    base = mix(_e1460, _e1461, vec3(_e1462.w));
                    let _e1466 = use_reg;
                    let _e1468 = draw;
                    let _e1474 = finish;
                    let _e1477 = finish;
                    let _e1481 = finish;
                    let _e1486 = xml_paint_scale;
                    if (((!(_e1466) && (_e1468.params.w <= 0.5f)) && (((_e1474 == 0i) || (_e1477 == 1i)) || (_e1481 == 2i))) && (abs((_e1486 - 1f)) > 0.01f)) {
                        {
                            let _e1493 = xml_paint_scale;
                            paint_scale = _e1493;
                        }
                    }
                    let _e1494 = paint_metallic;
                    let _e1496 = t0_;
                    paint_metallic = (_e1494 * (1f - _e1496.w));
                    let _e1500 = paint_scale;
                    let _e1502 = t0_;
                    paint_scale = mix(_e1500, 1f, _e1502.w);
                    let _e1505 = flags;
                    if ((_e1505 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1509 = t0_;
                            base = _e1509.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1513 = kIsInstPass;
                    if !(_e1513) {
                        {
                            let _e1515 = flags;
                            let _e1519 = frame;
                            if (((_e1515 & kFlagLivery) != 0u) && (_e1519.options.z > 1.5f)) {
                                {
                                    let _e1525 = v_uv0_1;
                                    let _e1526 = textureSample(livery_tex, livery_smp, _e1525);
                                    liv = _e1526;
                                    let _e1528 = liv;
                                    let _e1531 = t0_;
                                    mask_a = (_e1528.w * (1f - _e1531.w));
                                    let _e1536 = base;
                                    let _e1537 = liv;
                                    let _e1539 = mask_a;
                                    base = mix(_e1536, _e1537.xyz, vec3(_e1539));
                                    let _e1542 = paint_metallic;
                                    let _e1544 = mask_a;
                                    paint_metallic = (_e1542 * (1f - (_e1544 * 0.85f)));
                                    let _e1549 = paint_scale;
                                    let _e1551 = mask_a;
                                    paint_scale = mix(_e1549, 1f, _e1551);
                                    let _e1553 = metal;
                                    let _e1555 = mask_a;
                                    metal = mix(_e1553, 0.04f, (_e1555 * 0.85f));
                                    let _e1559 = gloss;
                                    let _e1561 = mask_a;
                                    gloss = mix(_e1559, 0.9f, (_e1561 * 0.75f));
                                }
                            } else {
                                let _e1565 = flags;
                                let _e1569 = frame;
                                if (((_e1565 & kFlagLivery) != 0u) && (_e1569.options.z > 0.5f)) {
                                    {
                                        let _e1575 = base;
                                        let _e1581 = v_uv0_1;
                                        let _e1582 = textureSample(livery_tex, livery_smp, _e1581);
                                        let _e1586 = t0_;
                                        base = mix(_e1575, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1582.x) * (1f - _e1586.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1592 = kAllowOpaqueMats;
                let _e1593 = klass;
                if (_e1592 && (_e1593 == kCaliper)) {
                    {
                        let _e1596 = draw_tint;
                        let _e1598 = t0_;
                        let _e1600 = t0_;
                        base = mix(_e1596.xyz, _e1598.xyz, vec3(_e1600.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1605 = kIsGlassAdd;
                    let _e1606 = kIsGlassBlend;
                    let _e1611 = klass;
                    if (((_e1605 || _e1606) || (kCarPassMode == 0i)) && (_e1611 == kGlass)) {
                        {
                            let _e1614 = kIsGlassAdd;
                            if _e1614 {
                                {
                                    let _e1615 = draw_tint;
                                    base = _e1615.xyz;
                                    gloss = 0.98f;
                                    alpha_2 = 1f;
                                }
                            } else {
                                let _e1619 = submat;
                                if (_e1619 == 6u) {
                                    {
                                        base = vec3<f32>(0.24f, 0.08f, 0.02f);
                                        reflectivity = 0.02f;
                                        gloss = 0.35f;
                                        alpha_2 = 0.24f;
                                    }
                                } else {
                                    let _e1629 = flags;
                                    if ((_e1629 & kFlagCover) != 0u) {
                                        {
                                            let _e1633 = draw_tint;
                                            let _e1637 = draw_tint;
                                            is_red_1 = ((_e1633.x > 0.15f) && (_e1637.y < 0.05f));
                                            let _e1643 = draw_tint;
                                            let _e1647 = draw_tint;
                                            let _e1652 = draw_tint;
                                            is_amber_1 = (((_e1643.x > 0.35f) && (_e1647.y > 0.1f)) && (_e1652.z < 0.05f));
                                            let _e1658 = submat;
                                            if (_e1658 == 7u) {
                                                {
                                                    let _e1661 = flags;
                                                    if ((_e1661 & kFlagSlot1_) != 0u) {
                                                        let _e1667 = t1_;
                                                        local_78 = mix(vec3(1f), _e1667.xyz, vec3(0.25f));
                                                    } else {
                                                        local_78 = vec3(1f);
                                                    }
                                                    let _e1675 = local_78;
                                                    lens_tex_1 = _e1675;
                                                    let _e1677 = is_red_1;
                                                    if _e1677 {
                                                        local_80 = vec3<f32>(0.92f, 0.1f, 0.07f);
                                                    } else {
                                                        let _e1682 = is_amber_1;
                                                        if _e1682 {
                                                            local_79 = vec3<f32>(0.95f, 0.54f, 0.09f);
                                                        } else {
                                                            local_79 = vec3<f32>(0.88f, 0.9f, 0.93f);
                                                        }
                                                        let _e1692 = local_79;
                                                        local_80 = _e1692;
                                                    }
                                                    let _e1694 = local_80;
                                                    trans_1 = _e1694;
                                                    let _e1696 = trans_1;
                                                    let _e1697 = lens_tex_1;
                                                    trans_1 = clamp((_e1696 * _e1697), vec3(0.03f), vec3(1f));
                                                    let _e1704 = trans_1;
                                                    out_color = vec4<f32>(_e1704.x, _e1704.y, _e1704.z, 1f);
                                                    return;
                                                }
                                            }
                                            let _e1710 = draw_tint;
                                            base = _e1710.xyz;
                                            let _e1712 = is_red_1;
                                            if _e1712 {
                                                local_82 = 0.06f;
                                            } else {
                                                let _e1714 = is_amber_1;
                                                if _e1714 {
                                                    local_81 = 0.05f;
                                                } else {
                                                    local_81 = 0.08f;
                                                }
                                                let _e1718 = local_81;
                                                local_82 = _e1718;
                                            }
                                            let _e1720 = local_82;
                                            reflectivity = _e1720;
                                            gloss = 0.98f;
                                            let _e1722 = is_red_1;
                                            if _e1722 {
                                                local_84 = 0.65f;
                                            } else {
                                                let _e1724 = is_amber_1;
                                                if _e1724 {
                                                    local_83 = 0.45f;
                                                } else {
                                                    local_83 = 0.16f;
                                                }
                                                let _e1728 = local_83;
                                                local_84 = _e1728;
                                            }
                                            let _e1730 = local_84;
                                            alpha_2 = _e1730;
                                        }
                                    } else {
                                        {
                                            let _e1731 = submat;
                                            is_windshield = (_e1731 == 20u);
                                            let _e1735 = frame;
                                            let _e1740 = flags;
                                            cockpit_interior_glass = ((_e1735.shadow_bias.y > 0.5f) && ((_e1740 & kFlagInstanced) == 0u));
                                            let _e1746 = flags;
                                            if ((_e1746 & kFlagInstanced) == 0u) {
                                                let _e1750 = frame;
                                                local_85 = clamp(_e1750.paint_finish.w, 0f, 1f);
                                            } else {
                                                local_85 = 0f;
                                            }
                                            let _e1758 = local_85;
                                            raw_wtint = _e1758;
                                            let _e1760 = is_windshield;
                                            if _e1760 {
                                                let _e1761 = raw_wtint;
                                                local_86 = (_e1761 * 0.15f);
                                            } else {
                                                let _e1764 = raw_wtint;
                                                local_86 = _e1764;
                                            }
                                            let _e1766 = local_86;
                                            wtint = _e1766;
                                            let _e1768 = cockpit_interior_glass;
                                            if _e1768 {
                                                {
                                                    let _e1769 = wtint;
                                                    wtint = (_e1769 * 0.25f);
                                                }
                                            }
                                            let _e1780 = wtint;
                                            base = mix(vec3<f32>(0f, 0.01f, 0.0072f), vec3<f32>(0.001f, 0.003f, 0.0025f), vec3(_e1780));
                                            let _e1783 = cockpit_interior_glass;
                                            if _e1783 {
                                                local_87 = 0.018f;
                                            } else {
                                                local_87 = 0.047f;
                                            }
                                            let _e1787 = local_87;
                                            reflectivity = _e1787;
                                            gloss = 0.97f;
                                            let _e1789 = is_windshield;
                                            if _e1789 {
                                                let _e1792 = raw_wtint;
                                                local_88 = mix(0.14f, 0.22f, _e1792);
                                            } else {
                                                let _e1796 = wtint;
                                                local_88 = mix(0.29f, 0.88f, _e1796);
                                            }
                                            let _e1799 = local_88;
                                            alpha_2 = _e1799;
                                            let _e1800 = cockpit_interior_glass;
                                            if _e1800 {
                                                {
                                                    let _e1801 = alpha_2;
                                                    let _e1802 = is_windshield;
                                                    if _e1802 {
                                                        local_89 = 0.35f;
                                                    } else {
                                                        local_89 = 0.45f;
                                                    }
                                                    let _e1806 = local_89;
                                                    alpha_2 = (_e1801 * _e1806);
                                                }
                                            }
                                            let _e1808 = flags;
                                            if ((_e1808 & kFlagLampEmissive) != 0u) {
                                                {
                                                    let _e1812 = draw_tint;
                                                    emissive = _e1812.xyz;
                                                }
                                            }
                                            let _e1814 = flags;
                                            let _e1818 = submat;
                                            if (((_e1814 & kFlagInstanced) == 0u) && (_e1818 != 9u)) {
                                                {
                                                    let _e1824 = submat;
                                                    if (_e1824 == 20u) {
                                                        {
                                                            let _e1827 = frame;
                                                            let _e1832 = frame;
                                                            win_dmg = max(_e1827.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1832.damage_zones.x));
                                                        }
                                                    } else {
                                                        let _e1837 = submat;
                                                        if (_e1837 == 21u) {
                                                            {
                                                                let _e1842 = frame;
                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1842.damage_zones.y);
                                                            }
                                                        } else {
                                                            let _e1846 = submat;
                                                            if (_e1846 == 22u) {
                                                                {
                                                                    let _e1851 = frame;
                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1851.damage_zones.z);
                                                                }
                                                            } else {
                                                                let _e1855 = submat;
                                                                if (_e1855 == 23u) {
                                                                    {
                                                                        let _e1860 = frame;
                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1860.damage_zones.w);
                                                                    }
                                                                } else {
                                                                    let _e1864 = v_uv0_1;
                                                                    if (_e1864.x < 0.5f) {
                                                                        {
                                                                            let _e1868 = frame;
                                                                            let _e1873 = frame;
                                                                            win_dmg = max(_e1868.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1873.damage_zones.x));
                                                                        }
                                                                    } else {
                                                                        let _e1878 = v_local_pos_1;
                                                                        let _e1882 = v_local_pos_1;
                                                                        if ((_e1878.z > 0.55f) && (abs(_e1882.x) < 0.65f)) {
                                                                            {
                                                                                let _e1890 = frame;
                                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1890.damage_zones.y);
                                                                            }
                                                                        } else {
                                                                            let _e1894 = v_local_pos_1;
                                                                            if (_e1894.x < -0.4f) {
                                                                                {
                                                                                    let _e1901 = frame;
                                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1901.damage_zones.z);
                                                                                }
                                                                            } else {
                                                                                let _e1905 = v_local_pos_1;
                                                                                if (_e1905.x > 0.4f) {
                                                                                    {
                                                                                        let _e1911 = frame;
                                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1911.damage_zones.w);
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e1915 = win_dmg;
                                                    if (_e1915 > 0.04f) {
                                                        {
                                                            let _e1918 = v_uv0_1;
                                                            guv = clamp(_e1918, vec2(0.002f), vec2(0.998f));
                                                            let _e1925 = guv;
                                                            let _e1926 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1925);
                                                            gt = _e1926;
                                                            let _e1928 = submat;
                                                            let _e1931 = submat;
                                                            let _e1935 = submat;
                                                            let _e1939 = guv;
                                                            tempered = ((((_e1928 == 21u) || (_e1931 == 22u)) || (_e1935 == 23u)) || (_e1939.x >= 0.5f));
                                                            let _e1945 = tempered;
                                                            let _e1946 = win_dmg;
                                                            let _e1950 = gt;
                                                            if ((_e1945 && (_e1946 > 0.72f)) && (_e1950.w < 0.5f)) {
                                                                {
                                                                    discard;
                                                                }
                                                            }
                                                            let _e1955 = gt;
                                                            let _e1957 = gt;
                                                            let _e1959 = gt;
                                                            crack_rgb = max(_e1955.x, max(_e1957.y, _e1959.z));
                                                            let _e1964 = tempered;
                                                            let _e1965 = win_dmg;
                                                            if (_e1964 && (_e1965 <= 0.72f)) {
                                                                {
                                                                    let _e1969 = guv;
                                                                    let _e1980 = guv;
                                                                    spider_uv = vec2<f32>(clamp((((_e1969.x - 0.5f) * 0.96f) + 0.02f), 0.004f, 0.496f), _e1980.y);
                                                                    let _e1984 = spider_uv;
                                                                    let _e1985 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1984);
                                                                    sp = _e1985.xyz;
                                                                    let _e1988 = crack_rgb;
                                                                    let _e1989 = sp;
                                                                    let _e1991 = sp;
                                                                    let _e1993 = sp;
                                                                    crack_rgb = max(_e1988, max(_e1989.x, max(_e1991.y, _e1993.z)));
                                                                }
                                                            }
                                                            let _e2000 = win_dmg;
                                                            dmg_vis = smoothstep(0.04f, 0.85f, _e2000);
                                                            let _e2005 = dmg_vis;
                                                            let _e2008 = crack_rgb;
                                                            let _e2010 = dmg_vis;
                                                            vein = (smoothstep(mix(0.3f, 0.08f, _e2005), 0.6f, _e2008) * _e2010);
                                                            let _e2013 = vein;
                                                            glass_crack_vein = _e2013;
                                                            let _e2014 = base;
                                                            let _e2019 = vein;
                                                            base = mix(_e2014, vec3<f32>(0.46f, 0.54f, 0.52f), vec3((_e2019 * 0.7f)));
                                                            let _e2024 = alpha_2;
                                                            let _e2025 = vein;
                                                            alpha_2 = clamp((_e2024 + (_e2025 * 0.36f)), 0f, 0.88f);
                                                            let _e2032 = gloss;
                                                            let _e2034 = vein;
                                                            gloss = mix(_e2032, 0.3f, _e2034);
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
                        let _e2036 = kAllowOpaqueMats;
                        let _e2037 = klass;
                        if (_e2036 && (_e2037 == kLamp)) {
                            {
                                let _e2040 = flags;
                                if ((_e2040 & kFlagSlot1_) != 0u) {
                                    let _e2044 = t1_;
                                    local_90 = _e2044.xyz;
                                } else {
                                    let _e2046 = t0_;
                                    local_90 = _e2046.xyz;
                                }
                                let _e2049 = local_90;
                                base = _e2049;
                                reflectivity = 0.3f;
                                gloss = 0.85f;
                                metal = 0.5f;
                                let _e2055 = kIsInstPass;
                                let _e2057 = flags;
                                if (!(_e2055) && ((_e2057 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e2062 = v_local_pos_1;
                                        is_front = (_e2062.z < 0f);
                                        let _e2067 = v_local_pos_1;
                                        is_left = (_e2067.x < 0f);
                                        let _e2072 = is_front;
                                        if _e2072 {
                                            let _e2073 = is_left;
                                            if _e2073 {
                                                let _e2074 = frame;
                                                local_91 = _e2074.damage_corners.x;
                                            } else {
                                                let _e2077 = frame;
                                                local_91 = _e2077.damage_corners.y;
                                            }
                                            let _e2081 = local_91;
                                            local_93 = _e2081;
                                        } else {
                                            let _e2082 = is_left;
                                            if _e2082 {
                                                let _e2083 = frame;
                                                local_92 = _e2083.damage_corners.z;
                                            } else {
                                                let _e2086 = frame;
                                                local_92 = _e2086.damage_corners.w;
                                            }
                                            let _e2090 = local_92;
                                            local_93 = _e2090;
                                        }
                                        let _e2092 = local_93;
                                        corner_dmg = _e2092;
                                        let _e2094 = corner_dmg;
                                        let _e2097 = frame;
                                        if ((_e2094 <= 0.001f) && (_e2097.damage_dirt.w > 0.01f)) {
                                            {
                                                let _e2105 = v_local_pos_1;
                                                let _e2109 = frame;
                                                lf = (smoothstep(0.55f, 1.75f, -(_e2105.z)) * _e2109.damage_zones.x);
                                                let _e2116 = v_local_pos_1;
                                                let _e2119 = frame;
                                                lr = (smoothstep(0.55f, 1.75f, _e2116.z) * _e2119.damage_zones.y);
                                                let _e2126 = v_local_pos_1;
                                                let _e2130 = frame;
                                                ll = (smoothstep(0.35f, 0.88f, -(_e2126.x)) * _e2130.damage_zones.z);
                                                let _e2137 = v_local_pos_1;
                                                let _e2140 = frame;
                                                lri = (smoothstep(0.35f, 0.88f, _e2137.x) * _e2140.damage_zones.w);
                                                let _e2145 = lf;
                                                let _e2146 = lr;
                                                let _e2150 = ll;
                                                let _e2151 = lri;
                                                let _e2159 = frame;
                                                corner_dmg = (clamp(((max(_e2145, _e2146) * 0.72f) + (max(_e2150, _e2151) * 0.35f)), 0f, 1f) * _e2159.damage_dirt.w);
                                            }
                                        }
                                        let _e2163 = corner_dmg;
                                        if (_e2163 >= 0.45f) {
                                            {
                                                let _e2168 = corner_dmg;
                                                shatter = smoothstep(0.45f, 0.78f, _e2168);
                                                lamp_alive = 0f;
                                                let _e2172 = base;
                                                let _e2175 = shatter;
                                                base = (_e2172 * mix(0.55f, 0.25f, _e2175));
                                                let _e2178 = gloss;
                                                let _e2181 = shatter;
                                                gloss = (_e2178 * mix(0.45f, 0.18f, _e2181));
                                            }
                                        } else {
                                            let _e2184 = corner_dmg;
                                            if (_e2184 > 0.22f) {
                                                {
                                                    let _e2191 = corner_dmg;
                                                    lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e2191));
                                                }
                                            }
                                        }
                                    }
                                }
                                let _e2194 = flags;
                                if ((_e2194 & kFlagLampEmissive) != 0u) {
                                    {
                                        let _e2198 = base;
                                        let _e2200 = base;
                                        let _e2202 = base;
                                        peak = max(_e2198.x, max(_e2200.y, _e2202.z));
                                        let _e2211 = peak;
                                        lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e2211));
                                        let _e2217 = nv;
                                        ang = (0.65f + (0.35f * pow(_e2217, 0.85f)));
                                        let _e2223 = draw_tint;
                                        let _e2225 = lens_detail;
                                        let _e2227 = ang;
                                        if kLinearOut {
                                            local_94 = 1.85f;
                                        } else {
                                            local_94 = 0.95f;
                                        }
                                        let _e2232 = local_94;
                                        let _e2234 = lamp_alive;
                                        emissive = ((((_e2223.xyz * _e2225) * _e2227) * _e2232) * _e2234);
                                    }
                                }
                            }
                        } else {
                            let _e2236 = kAllowOpaqueMats;
                            let _e2237 = klass;
                            let _e2239 = kAllowFullSpecial;
                            let _e2240 = klass;
                            if (_e2236 && ((_e2237 == kInterior) || (_e2239 && (_e2240 == kGauge)))) {
                                {
                                    let _e2245 = flags;
                                    let _e2249 = flags;
                                    let _e2254 = t1_;
                                    if ((((_e2245 & kFlagCutout) != 0u) && ((_e2249 & kFlagSlot1_) != 0u)) && (_e2254.w < 0.5f)) {
                                        discard;
                                    }
                                    let _e2259 = flags;
                                    if ((_e2259 & kFlagSlot1_) != 0u) {
                                        let _e2263 = t1_;
                                        local_95 = _e2263.xyz;
                                    } else {
                                        let _e2265 = t0_;
                                        local_95 = _e2265.xyz;
                                    }
                                    let _e2268 = local_95;
                                    base = _e2268;
                                    let _e2269 = frame;
                                    head_amt = clamp(_e2269.cockpit_mfd_ext.w, 0f, 1f);
                                    let _e2276 = frame;
                                    gauge_scale = clamp((_e2276.paint_shader_d.w / 3f), 0f, 3f);
                                    let _e2287 = frame;
                                    let _e2290 = frame;
                                    gauge_night_atten = mix(1f, 0.12f, clamp(max(_e2287.sky_color.w, _e2290.ground_color.w), 0f, 1f));
                                    let _e2299 = kAllowFullSpecial;
                                    let _e2300 = submat;
                                    if (_e2299 && (_e2300 == 15u)) {
                                        {
                                            let _e2308 = base;
                                            base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e2308, vec3(0.25f));
                                            let _e2312 = flags;
                                            if ((_e2312 & kFlagLampEmissive) != 0u) {
                                                let _e2316 = draw_tint;
                                                let _e2318 = draw_tint;
                                                let _e2320 = draw_tint;
                                                local_96 = (max(_e2316.x, max(_e2318.y, _e2320.z)) * 0.35f);
                                            } else {
                                                let _e2326 = head_amt;
                                                let _e2327 = gauge_scale;
                                                local_96 = (_e2326 * _e2327);
                                            }
                                            let _e2330 = local_96;
                                            needle_emit = _e2330;
                                            let _e2336 = needle_emit;
                                            if kLinearOut {
                                                local_97 = 0.85f;
                                            } else {
                                                local_97 = 0.65f;
                                            }
                                            let _e2341 = local_97;
                                            let _e2343 = gauge_night_atten;
                                            emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e2336) * _e2341) * _e2343);
                                            gloss = 0.35f;
                                        }
                                    } else {
                                        let _e2346 = kAllowFullSpecial;
                                        let _e2347 = submat;
                                        if (_e2346 && (_e2347 == 16u)) {
                                            {
                                                let _e2351 = draw;
                                                let _e2356 = draw;
                                                if ((_e2351.uv1_.y > 0.01f) && (_e2356.uv1_.w > 0.01f)) {
                                                    let _e2362 = v_local_pos_1;
                                                    let _e2364 = draw;
                                                    let _e2368 = draw;
                                                    local_98 = clamp(((_e2362.xy - _e2364.uv1_.xz) * _e2368.uv1_.yw), vec2(0f), vec2(1f));
                                                } else {
                                                    let _e2377 = v_uv0_1;
                                                    local_98 = clamp(_e2377, vec2(0f), vec2(1f));
                                                }
                                                let _e2384 = local_98;
                                                muv_2 = _e2384;
                                                let _e2386 = muv_2;
                                                let _e2387 = eval_cockpit_mfd(_e2386);
                                                mfd_lit = _e2387;
                                                let _e2393 = mfd_lit;
                                                base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2393 * 0.15f));
                                                if kLinearOut {
                                                    local_99 = 0.72f;
                                                } else {
                                                    local_99 = 0.65f;
                                                }
                                                let _e2400 = local_99;
                                                let _e2401 = gauge_night_atten;
                                                mfd_gain = (_e2400 * _e2401);
                                                let _e2404 = mfd_lit;
                                                let _e2405 = mfd_gain;
                                                emissive = (_e2404 * _e2405);
                                                gloss = 0.88f;
                                                reflectivity = 0.06f;
                                            }
                                        } else {
                                            let _e2409 = kAllowFullSpecial;
                                            let _e2410 = submat;
                                            if (_e2409 && (_e2410 == 17u)) {
                                                {
                                                    let _e2414 = flags;
                                                    if ((_e2414 & kFlagNoSlot0_) == 0u) {
                                                        let _e2418 = t0_;
                                                        local_100 = (_e2418.xyz * 0.35f);
                                                    } else {
                                                        local_100 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                    }
                                                    let _e2427 = local_100;
                                                    dial_bg = _e2427;
                                                    let _e2429 = flags;
                                                    if ((_e2429 & kFlagSlot1_) != 0u) {
                                                        let _e2433 = t1_;
                                                        local_101 = _e2433.xyz;
                                                    } else {
                                                        local_101 = vec3(0f);
                                                    }
                                                    let _e2438 = local_101;
                                                    mark = _e2438;
                                                    let _e2440 = dial_bg;
                                                    let _e2441 = mark;
                                                    base = max(_e2440, (_e2441 * 0.58f));
                                                    let _e2445 = flags;
                                                    if ((_e2445 & kFlagLampEmissive) != 0u) {
                                                        let _e2449 = draw_tint;
                                                        let _e2451 = draw_tint;
                                                        let _e2453 = draw_tint;
                                                        local_102 = (max(_e2449.x, max(_e2451.y, _e2453.z)) * 0.38f);
                                                    } else {
                                                        let _e2459 = head_amt;
                                                        let _e2460 = gauge_scale;
                                                        local_102 = (_e2459 * _e2460);
                                                    }
                                                    let _e2463 = local_102;
                                                    dial_emit = _e2463;
                                                    let _e2465 = mark;
                                                    let _e2466 = dial_emit;
                                                    if kLinearOut {
                                                        local_103 = 1.15f;
                                                    } else {
                                                        local_103 = 0.9f;
                                                    }
                                                    let _e2471 = local_103;
                                                    let _e2473 = gauge_night_atten;
                                                    emissive = (((_e2465 * _e2466) * _e2471) * _e2473);
                                                    gloss = 0.32f;
                                                }
                                            } else {
                                                let _e2476 = kAllowFullSpecial;
                                                let _e2478 = klass;
                                                if (!(_e2476) || (_e2478 == kInterior)) {
                                                    {
                                                        let _e2481 = flags;
                                                        if ((_e2481 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2485 = t1_;
                                                                let _e2487 = draw_tint;
                                                                base = (_e2485.xyz * _e2487.xyz);
                                                            }
                                                        } else {
                                                            {
                                                                let _e2490 = submat;
                                                                if (_e2490 == 5u) {
                                                                    local_104 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                                } else {
                                                                    local_104 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                                }
                                                                let _e2502 = local_104;
                                                                fallback_col = _e2502;
                                                                let _e2504 = fallback_col;
                                                                let _e2505 = draw_tint;
                                                                base = (_e2504 * _e2505.xyz);
                                                            }
                                                        }
                                                        let _e2508 = submat;
                                                        if (_e2508 == 5u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.4f;
                                                                reflectivity = 0.08f;
                                                            }
                                                        } else {
                                                            let _e2514 = submat;
                                                            if (_e2514 == 19u) {
                                                                {
                                                                    gloss = 0.62f;
                                                                    reflectivity = 0.05f;
                                                                }
                                                            } else {
                                                                let _e2519 = submat;
                                                                if (_e2519 == 23u) {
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
                                                        let _e2526 = flags;
                                                        if ((_e2526 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2532 = t1_;
                                                                surround_a = smoothstep(0.15f, 0.55f, _e2532.w);
                                                                let _e2538 = t1_;
                                                                let _e2540 = t1_;
                                                                let _e2548 = t1_;
                                                                let _e2554 = t1_;
                                                                mint_excess = ((smoothstep(0.04f, 0.16f, (_e2538.y - (_e2540.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2548.y)) * smoothstep(0.08f, 0.22f, _e2554.z));
                                                                let _e2559 = surround_a;
                                                                let _e2561 = mint_excess;
                                                                keep_dial = (_e2559 * (1f - (_e2561 * 0.94f)));
                                                                let _e2571 = base;
                                                                let _e2572 = keep_dial;
                                                                base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2571, vec3(_e2572));
                                                                let _e2575 = flags;
                                                                if ((_e2575 & kFlagLampEmissive) != 0u) {
                                                                    {
                                                                        let _e2579 = base;
                                                                        let _e2580 = draw_tint;
                                                                        let _e2583 = keep_dial;
                                                                        let _e2585 = gauge_night_atten;
                                                                        emissive = (((_e2579 * _e2580.xyz) * _e2583) * _e2585);
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            let _e2587 = flags;
                                                            if ((_e2587 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2591 = base;
                                                                    let _e2592 = draw_tint;
                                                                    let _e2595 = gauge_night_atten;
                                                                    emissive = ((_e2591 * _e2592.xyz) * _e2595);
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
                                let _e2598 = kAllowOpaqueMats;
                                let _e2599 = klass;
                                if (_e2598 && (_e2599 == kTyre)) {
                                    {
                                        let _e2602 = flags;
                                        if ((_e2602 & kFlagSlot1_) != 0u) {
                                            let _e2606 = t1_;
                                            local_105 = _e2606.xyz;
                                        } else {
                                            local_105 = vec3(0.035f);
                                        }
                                        let _e2611 = local_105;
                                        base = _e2611;
                                        let _e2614 = kIsInstPass;
                                        let _e2616 = flags;
                                        if (!(_e2614) && ((_e2616 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e2621 = frame;
                                                tyre_dirt_amt = _e2621.damage_dirt.y;
                                            }
                                        } else {
                                            let _e2624 = kIsInstPass;
                                            let _e2625 = flags;
                                            if (_e2624 || ((_e2625 & kFlagInstanced) != 0u)) {
                                                {
                                                    let _e2630 = v_instance_1;
                                                    let _e2632 = global.car_instances[_e2630];
                                                    td_bits = u32(round(max(_e2632.pad.w, 0f)));
                                                    let _e2640 = td_bits;
                                                    tyre_dirt_amt = (f32(((_e2640 >> 8u) & 255u)) * 0.003921569f);
                                                }
                                            }
                                        }
                                        let _e2650 = tyre_dirt_amt;
                                        if (_e2650 > 0.01f) {
                                            {
                                                let _e2653 = kIsPlayerDrive;
                                                let _e2654 = kIsInstPass;
                                                if (_e2653 || _e2654) {
                                                    let _e2658 = v_local_pos_1;
                                                    let _e2662 = v_local_pos_1;
                                                    let _e2669 = v_local_pos_1;
                                                    local_106 = (0.5f + ((0.5f * sin(((_e2658.y * 34f) + (_e2662.z * 29f)))) * cos((_e2669.x * 23f))));
                                                } else {
                                                    let _e2676 = v_local_pos_1;
                                                    let _e2680 = v_local_pos_1;
                                                    let _e2684 = v_local_pos_1;
                                                    let _e2691 = fbm(((_e2676.yz * 18f) + vec2<f32>((_e2680.x * 14f), (-(_e2684.x) * 11f))));
                                                    local_106 = _e2691;
                                                }
                                                let _e2693 = local_106;
                                                mud_n = _e2693;
                                                let _e2695 = tyre_dirt_amt;
                                                let _e2698 = mud_n;
                                                mud = clamp((_e2695 * (0.55f + (0.65f * _e2698))), 0f, 0.88f);
                                                let _e2706 = base;
                                                let _e2711 = mud;
                                                base = mix(_e2706, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2711));
                                            }
                                        }
                                        reflectivity = 0.035f;
                                        gloss = 0.18f;
                                    }
                                } else {
                                    let _e2716 = kAllowOpaqueMats;
                                    let _e2717 = kIsGlassBlend;
                                    let _e2719 = klass;
                                    if ((_e2716 || _e2717) && (_e2719 == kRim)) {
                                        {
                                            let _e2722 = submat;
                                            if (_e2722 == 1u) {
                                                local_111 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                            } else {
                                                let _e2729 = submat;
                                                if (_e2729 == 2u) {
                                                    local_110 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                                } else {
                                                    let _e2736 = submat;
                                                    let _e2739 = submat;
                                                    if ((_e2736 == 3u) || (_e2739 == 13u)) {
                                                        local_109 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                    } else {
                                                        let _e2747 = submat;
                                                        if (_e2747 == 14u) {
                                                            local_108 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                        } else {
                                                            let _e2754 = submat;
                                                            if (_e2754 == 4u) {
                                                                local_107 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                            } else {
                                                                local_107 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                            }
                                                            let _e2766 = local_107;
                                                            local_108 = _e2766;
                                                        }
                                                        let _e2768 = local_108;
                                                        local_109 = _e2768;
                                                    }
                                                    let _e2770 = local_109;
                                                    local_110 = _e2770;
                                                }
                                                let _e2772 = local_110;
                                                local_111 = _e2772;
                                            }
                                            let _e2774 = local_111;
                                            rim_default = _e2774;
                                            let _e2776 = kIsInstPass;
                                            let _e2778 = frame;
                                            let _e2784 = flags;
                                            if ((!(_e2776) && (_e2778.rim_shader.w > 0.5f)) && ((_e2784 & kFlagInstanced) == 0u)) {
                                                let _e2789 = frame;
                                                local_112 = _e2789.rim_tint_dirt.xyz;
                                            } else {
                                                local_112 = vec3(1f);
                                            }
                                            let _e2795 = local_112;
                                            rim_xml_tint = _e2795;
                                            let _e2797 = submat;
                                            let _e2800 = submat;
                                            let _e2804 = submat;
                                            let _e2808 = submat;
                                            let _e2812 = submat;
                                            if (((((_e2797 == 2u) || (_e2800 == 3u)) || (_e2804 == 4u)) || (_e2808 == 13u)) || (_e2812 == 14u)) {
                                                let _e2816 = rim_default;
                                                local_113 = _e2816;
                                            } else {
                                                let _e2817 = rim_default;
                                                let _e2818 = draw_tint;
                                                let _e2821 = rim_xml_tint;
                                                local_113 = ((_e2817 * _e2818.xyz) * _e2821);
                                            }
                                            let _e2824 = local_113;
                                            rim_paint = _e2824;
                                            let _e2826 = draw;
                                            wblur = clamp(_e2826.params.w, 0f, 1f);
                                            let _e2833 = flags;
                                            if ((_e2833 & kFlagBlurRim) != 0u) {
                                                {
                                                    let _e2839 = wblur;
                                                    let _e2841 = draw_tint;
                                                    blur_vis = (smoothstep(0.05f, 0.55f, _e2839) * clamp(_e2841.w, 0f, 1f));
                                                    let _e2848 = blur_vis;
                                                    if (_e2848 <= 0.004f) {
                                                        discard;
                                                    }
                                                    let _e2851 = flags;
                                                    if ((_e2851 & kFlagSlot1_) != 0u) {
                                                        let _e2855 = t1_;
                                                        local_114 = _e2855;
                                                    } else {
                                                        let _e2856 = t0_;
                                                        local_114 = _e2856;
                                                    }
                                                    let _e2858 = local_114;
                                                    btex = _e2858;
                                                    let _e2860 = rim_paint;
                                                    let _e2861 = btex;
                                                    let _e2863 = draw_tint;
                                                    let _e2866 = rim_xml_tint;
                                                    base = mix(_e2860, ((_e2861.xyz * _e2863.xyz) * _e2866), vec3(0.85f));
                                                    let _e2871 = btex;
                                                    let _e2873 = blur_vis;
                                                    alpha_2 = clamp((_e2871.w * _e2873), 0f, 1f);
                                                    let _e2878 = alpha_2;
                                                    if (_e2878 <= 0.01f) {
                                                        discard;
                                                    }
                                                }
                                            } else {
                                                let _e2881 = kAllowOpaqueMats;
                                                let _e2882 = kIsGlassBlend;
                                                if (_e2881 || _e2882) {
                                                    {
                                                        let _e2884 = flags;
                                                        if ((_e2884 & kFlagNoSlot0_) == 0u) {
                                                            {
                                                                let _e2888 = rim_paint;
                                                                let _e2889 = t0_;
                                                                let _e2891 = t0_;
                                                                base = mix(_e2888, _e2889.xyz, vec3(_e2891.w));
                                                            }
                                                        } else {
                                                            {
                                                                let _e2895 = rim_paint;
                                                                base = _e2895;
                                                            }
                                                        }
                                                        let _e2896 = kIsGlassBlend;
                                                        let _e2897 = flags;
                                                        let _e2902 = wblur;
                                                        if ((_e2896 && ((_e2897 & kFlagHasBlurMesh) != 0u)) && (_e2902 > 0.35f)) {
                                                            {
                                                                let _e2909 = wblur;
                                                                alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2909)), 0f, 1f);
                                                                is_fading_spoke = true;
                                                            }
                                                        }
                                                        let _e2916 = kAllowOpaqueMats;
                                                        let _e2919 = kIsInstPass;
                                                        let _e2922 = flags;
                                                        let _e2927 = wblur;
                                                        let _e2931 = flags;
                                                        if (((((_e2916 && !(kMobileFast)) && !(_e2919)) && ((_e2922 & kFlagHasBlurMesh) == 0u)) && (_e2927 > 0.01f)) && ((_e2931 & kFlagNoSlot0_) == 0u)) {
                                                            {
                                                                let _e2936 = v_uv0_1;
                                                                duv_1 = (_e2936 - vec2(0.5f));
                                                                let _e2941 = base;
                                                                acc = _e2941;
                                                                let _e2943 = wblur;
                                                                span = (_e2943 * 0.52f);
                                                                loop {
                                                                    let _e2950 = k_1;
                                                                    if !((_e2950 <= 3i)) {
                                                                        break;
                                                                    }
                                                                    {
                                                                        let _e2957 = k_1;
                                                                        if (_e2957 == 0i) {
                                                                            continue;
                                                                        }
                                                                        let _e2960 = k_1;
                                                                        let _e2962 = span;
                                                                        a_3 = (f32(_e2960) * (_e2962 / 3f));
                                                                        let _e2967 = a_3;
                                                                        ca = cos(_e2967);
                                                                        let _e2970 = a_3;
                                                                        sa = sin(_e2970);
                                                                        let _e2975 = ca;
                                                                        let _e2976 = duv_1;
                                                                        let _e2979 = sa;
                                                                        let _e2980 = duv_1;
                                                                        let _e2984 = sa;
                                                                        let _e2985 = duv_1;
                                                                        let _e2988 = ca;
                                                                        let _e2989 = duv_1;
                                                                        ruv = (vec2(0.5f) + vec2<f32>(((_e2975 * _e2976.x) - (_e2979 * _e2980.y)), ((_e2984 * _e2985.x) + (_e2988 * _e2989.y))));
                                                                        let _e2996 = ruv;
                                                                        let _e2997 = textureSample(slot0_tex, slot0_smp, _e2996);
                                                                        s0_1 = _e2997;
                                                                        let _e2999 = acc;
                                                                        let _e3000 = rim_paint;
                                                                        let _e3001 = s0_1;
                                                                        let _e3003 = s0_1;
                                                                        acc = (_e2999 + mix(_e3000, _e3001.xyz, vec3(_e3003.w)));
                                                                    }
                                                                    continuing {
                                                                        let _e2954 = k_1;
                                                                        k_1 = (_e2954 + 1i);
                                                                    }
                                                                }
                                                                let _e3008 = base;
                                                                let _e3009 = acc;
                                                                let _e3013 = wblur;
                                                                base = mix(_e3008, (_e3009 / vec3(7f)), vec3((_e3013 * 0.92f)));
                                                                let _e3018 = base;
                                                                let _e3019 = base;
                                                                let _e3028 = wblur;
                                                                base = mix(_e3018, (vec3(dot(_e3019, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e3028 * 0.22f)));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            let _e3033 = submat;
                                            if (_e3033 == 1u) {
                                                {
                                                    metal = 0.94f;
                                                    gloss = 0.96f;
                                                    reflectivity = 0.72f;
                                                }
                                            } else {
                                                let _e3039 = submat;
                                                if (_e3039 == 2u) {
                                                    {
                                                        metal = 0.12f;
                                                        gloss = 0.22f;
                                                        reflectivity = 0.03f;
                                                    }
                                                } else {
                                                    let _e3045 = submat;
                                                    let _e3048 = submat;
                                                    if ((_e3045 == 3u) || (_e3048 == 13u)) {
                                                        {
                                                            metal = 0.65f;
                                                            gloss = 0.52f;
                                                            reflectivity = 0.24f;
                                                        }
                                                    } else {
                                                        let _e3055 = submat;
                                                        if (_e3055 == 14u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.24f;
                                                                reflectivity = 0.06f;
                                                            }
                                                        } else {
                                                            let _e3061 = submat;
                                                            if (_e3061 == 4u) {
                                                                {
                                                                    metal = 0.72f;
                                                                    gloss = 0.7f;
                                                                    reflectivity = 0.35f;
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3069 = wblur;
                                                                    gloss = mix(0.8f, 0.9f, _e3069);
                                                                    metal = 0.66f;
                                                                    let _e3072 = kIsInstPass;
                                                                    let _e3074 = frame;
                                                                    let _e3080 = flags;
                                                                    if ((!(_e3072) && (_e3074.rim_shader.w > 0.5f)) && ((_e3080 & kFlagInstanced) == 0u)) {
                                                                        let _e3086 = frame;
                                                                        let _e3090 = frame;
                                                                        local_115 = clamp(((0.42f * _e3086.rim_shader.y) * _e3090.rim_shader.z), 0.08f, 0.9f);
                                                                    } else {
                                                                        local_115 = 0.42f;
                                                                    }
                                                                    let _e3099 = local_115;
                                                                    reflectivity = _e3099;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    } else {
                                        let _e3100 = kAllowOpaqueMats;
                                        let _e3101 = kIsGlassBlend;
                                        let _e3103 = klass;
                                        if ((_e3100 || _e3101) && (_e3103 == kChrome)) {
                                            {
                                                let _e3106 = draw;
                                                wblur_1 = clamp(_e3106.params.w, 0f, 1f);
                                                let _e3113 = flags;
                                                let _e3117 = flags;
                                                if (((_e3113 & kFlagCutout) != 0u) && ((_e3117 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e3122 = t0_;
                                                        if (_e3122.w < 0.35f) {
                                                            discard;
                                                        }
                                                        let _e3126 = t0_;
                                                        alpha_2 = _e3126.w;
                                                    }
                                                }
                                                let _e3128 = flags;
                                                if ((_e3128 & kFlagBlurRim) != 0u) {
                                                    {
                                                        let _e3134 = wblur_1;
                                                        let _e3136 = draw_tint;
                                                        blur_vis_1 = (smoothstep(0.05f, 0.55f, _e3134) * clamp(_e3136.w, 0f, 1f));
                                                        let _e3143 = blur_vis_1;
                                                        if (_e3143 <= 0.004f) {
                                                            discard;
                                                        }
                                                        let _e3146 = flags;
                                                        if ((_e3146 & kFlagSlot1_) != 0u) {
                                                            let _e3150 = t1_;
                                                            local_116 = _e3150;
                                                        } else {
                                                            let _e3151 = t0_;
                                                            local_116 = _e3151;
                                                        }
                                                        let _e3153 = local_116;
                                                        btex_1 = _e3153;
                                                        let _e3159 = btex_1;
                                                        base = mix(vec3<f32>(0.76f, 0.78f, 0.82f), _e3159.xyz, vec3(0.75f));
                                                        let _e3164 = btex_1;
                                                        let _e3166 = blur_vis_1;
                                                        alpha_2 = clamp((_e3164.w * _e3166), 0f, 1f);
                                                        let _e3171 = alpha_2;
                                                        if (_e3171 <= 0.01f) {
                                                            discard;
                                                        }
                                                    }
                                                } else {
                                                    let _e3174 = kAllowOpaqueMats;
                                                    let _e3175 = kIsGlassBlend;
                                                    if (_e3174 || _e3175) {
                                                        {
                                                            let _e3177 = kIsGlassBlend;
                                                            let _e3178 = flags;
                                                            let _e3183 = wblur_1;
                                                            if ((_e3177 && ((_e3178 & kFlagHasBlurMesh) != 0u)) && (_e3183 > 0.35f)) {
                                                                {
                                                                    let _e3190 = wblur_1;
                                                                    alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e3190)), 0f, 1f);
                                                                    is_fading_spoke = true;
                                                                }
                                                            }
                                                            let _e3197 = kAllowOpaqueMats;
                                                            let _e3200 = kIsInstPass;
                                                            let _e3203 = flags;
                                                            let _e3208 = wblur_1;
                                                            let _e3212 = flags;
                                                            if (((((_e3197 && !(kMobileFast)) && !(_e3200)) && ((_e3203 & kFlagHasBlurMesh) == 0u)) && (_e3208 > 0.01f)) && ((_e3212 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3217 = v_uv0_1;
                                                                    duv_2 = (_e3217 - vec2(0.5f));
                                                                    let _e3222 = t0_;
                                                                    acc_1 = _e3222.xyz;
                                                                    let _e3225 = wblur_1;
                                                                    span_1 = (_e3225 * 0.52f);
                                                                    loop {
                                                                        let _e3232 = k_2;
                                                                        if !((_e3232 <= 3i)) {
                                                                            break;
                                                                        }
                                                                        {
                                                                            let _e3239 = k_2;
                                                                            if (_e3239 == 0i) {
                                                                                continue;
                                                                            }
                                                                            let _e3242 = k_2;
                                                                            let _e3244 = span_1;
                                                                            a_4 = (f32(_e3242) * (_e3244 / 3f));
                                                                            let _e3249 = a_4;
                                                                            ca_1 = cos(_e3249);
                                                                            let _e3252 = a_4;
                                                                            sa_1 = sin(_e3252);
                                                                            let _e3257 = ca_1;
                                                                            let _e3258 = duv_2;
                                                                            let _e3261 = sa_1;
                                                                            let _e3262 = duv_2;
                                                                            let _e3266 = sa_1;
                                                                            let _e3267 = duv_2;
                                                                            let _e3270 = ca_1;
                                                                            let _e3271 = duv_2;
                                                                            ruv_1 = (vec2(0.5f) + vec2<f32>(((_e3257 * _e3258.x) - (_e3261 * _e3262.y)), ((_e3266 * _e3267.x) + (_e3270 * _e3271.y))));
                                                                            let _e3278 = acc_1;
                                                                            let _e3279 = ruv_1;
                                                                            let _e3280 = textureSample(slot0_tex, slot0_smp, _e3279);
                                                                            acc_1 = (_e3278 + _e3280.xyz);
                                                                        }
                                                                        continuing {
                                                                            let _e3236 = k_2;
                                                                            k_2 = (_e3236 + 1i);
                                                                        }
                                                                    }
                                                                    let _e3283 = base;
                                                                    let _e3284 = acc_1;
                                                                    let _e3288 = wblur_1;
                                                                    base = mix(_e3283, (_e3284 / vec3(7f)), vec3((_e3288 * 0.88f)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3293 = submat;
                                                if (_e3293 == 24u) {
                                                    {
                                                        let _e3296 = flags;
                                                        if ((_e3296 & kFlagSlot1_) != 0u) {
                                                            let _e3300 = t1_;
                                                            local_117 = (_e3300.xyz * 0.55f);
                                                        } else {
                                                            local_117 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                        }
                                                        let _e3309 = local_117;
                                                        base = _e3309;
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
                                            let _e3316 = kAllowOpaqueMats;
                                            let _e3317 = klass;
                                            if (_e3316 && (_e3317 == kWorld)) {
                                                {
                                                    let _e3320 = draw_tint;
                                                    base = _e3320.xyz;
                                                    reflectivity = 0.02f;
                                                    gloss = 0.05f;
                                                }
                                            } else {
                                                let _e3324 = kAllowOpaqueMats;
                                                let _e3325 = klass;
                                                if (_e3324 && (_e3325 == kCarbon)) {
                                                    {
                                                        let _e3328 = t0_;
                                                        let _e3330 = flags;
                                                        if ((_e3330 & kFlagSlot1_) != 0u) {
                                                            let _e3334 = t1_;
                                                            local_118 = _e3334.xyz;
                                                        } else {
                                                            local_118 = vec3(1f);
                                                        }
                                                        let _e3339 = local_118;
                                                        base = (_e3328.xyz * _e3339);
                                                        is_clearcoat = true;
                                                        coat_uses_smooth_normal = true;
                                                        paint_metallic = 0.12f;
                                                        paint_scale = 0.85f;
                                                        reflectivity = 0.06f;
                                                        gloss = 0.88f;
                                                    }
                                                } else {
                                                    let _e3347 = kAllowOpaqueMats;
                                                    let _e3348 = klass;
                                                    if (_e3347 && (_e3348 == kOpaque)) {
                                                        {
                                                            let _e3351 = flags;
                                                            let _e3355 = flags;
                                                            let _e3360 = flags;
                                                            if ((((_e3351 & kFlagCutout) != 0u) && ((_e3355 & kFlagGrille) == 0u)) && ((_e3360 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3365 = t0_;
                                                                    if (_e3365.w < 0.35f) {
                                                                        discard;
                                                                    }
                                                                    let _e3369 = t0_;
                                                                    alpha_2 = _e3369.w;
                                                                }
                                                            }
                                                            let _e3371 = flags;
                                                            if ((_e3371 & kFlagGrille) != 0u) {
                                                                {
                                                                    gloss = 0.25f;
                                                                    reflectivity = 0.04f;
                                                                }
                                                            } else {
                                                                let _e3377 = flags;
                                                                if ((_e3377 & kFlagFlat) != 0u) {
                                                                    {
                                                                        gloss = 0.15f;
                                                                        reflectivity = 0.03f;
                                                                    }
                                                                } else {
                                                                    let _e3383 = submat;
                                                                    if (_e3383 == 18u) {
                                                                        {
                                                                            let _e3386 = flags;
                                                                            if ((_e3386 & kFlagNoSlot0_) == 0u) {
                                                                                let _e3392 = t0_;
                                                                                local_119 = mix(vec3(0.35f), clamp(_e3392.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                            } else {
                                                                                local_119 = vec3(1f);
                                                                            }
                                                                            let _e3405 = local_119;
                                                                            ao = _e3405;
                                                                            let _e3407 = flags;
                                                                            if ((_e3407 & kFlagSlot1_) != 0u) {
                                                                                let _e3415 = t1_;
                                                                                local_120 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3415.xyz * 0.35f), vec3(0.7f));
                                                                            } else {
                                                                                local_120 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                            }
                                                                            let _e3427 = local_120;
                                                                            uc = _e3427;
                                                                            let _e3429 = uc;
                                                                            let _e3430 = ao;
                                                                            base = (_e3429 * _e3430);
                                                                            gloss = 0.1f;
                                                                            reflectivity = 0.02f;
                                                                        }
                                                                    } else {
                                                                        let _e3434 = flags;
                                                                        if ((_e3434 & kFlagNoSlot0_) != 0u) {
                                                                            {
                                                                                base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                gloss = 0.15f;
                                                                                reflectivity = 0.025f;
                                                                            }
                                                                        } else {
                                                                            let _e3444 = t0_;
                                                                            let _e3448 = n_geom;
                                                                            if ((_e3444.w < 0.1f) && (_e3448.y < -0.45f)) {
                                                                                {
                                                                                    let _e3460 = t0_;
                                                                                    base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3460.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e3473 = kAllowOpaqueMats;
            let _e3474 = klass;
            let _e3476 = klass;
            let _e3479 = klass;
            let _e3482 = klass;
            let _e3485 = klass;
            let _e3487 = flags;
            if (_e3473 && (((((_e3474 == kPaint) || (_e3476 == kOpaque)) || (_e3479 == kCarbon)) || (_e3482 == kRim)) || ((_e3485 == kLamp) && ((_e3487 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3494 = kIsInstPass;
                    let _e3495 = flags;
                    inst_dd = (_e3494 || ((_e3495 & kFlagInstanced) != 0u));
                    let _e3501 = frame;
                    dmg_zones_v = _e3501.damage_zones;
                    let _e3504 = frame;
                    dmg_scratch_v = _e3504.damage_dirt.w;
                    let _e3508 = frame;
                    body_dirt_v = _e3508.damage_dirt.x;
                    let _e3512 = inst_dd;
                    if _e3512 {
                        {
                            let _e3513 = v_instance_1;
                            let _e3515 = global.car_instances[_e3513];
                            zbits = u32(round(max(_e3515.pad.y, 0f)));
                            let _e3523 = zbits;
                            let _e3527 = zbits;
                            let _e3533 = zbits;
                            let _e3539 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e3523 & 63u)), f32(((_e3527 >> 6u) & 63u)), f32(((_e3533 >> 12u) & 63u)), f32(((_e3539 >> 18u) & 63u))) * 0.015873017f);
                            let _e3550 = v_instance_1;
                            let _e3552 = global.car_instances[_e3550];
                            dmg_scratch_v = clamp(_e3552.pad.z, 0f, 1f);
                            let _e3558 = v_instance_1;
                            let _e3560 = global.car_instances[_e3558];
                            dbits = u32(round(max(_e3560.pad.w, 0f)));
                            let _e3568 = dbits;
                            body_dirt_v = (f32((_e3568 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3578 = v_local_pos_1;
                    let _e3582 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3578.z)) * _e3582.x);
                    let _e3588 = v_local_pos_1;
                    let _e3591 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3588.z) * _e3591.y);
                    let _e3597 = v_local_pos_1;
                    let _e3601 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3597.x)) * _e3601.z);
                    let _e3607 = v_local_pos_1;
                    let _e3610 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3607.x) * _e3610.w);
                    let _e3614 = z_front;
                    let _e3615 = z_rear;
                    let _e3617 = x_left;
                    let _e3618 = x_right;
                    local_dmg = clamp(max(max(_e3614, _e3615), max(_e3617, _e3618)), 0f, 1f);
                    let _e3625 = local_dmg;
                    let _e3628 = dmg_scratch_v;
                    if ((_e3625 > 0.02f) && (_e3628 > 0.01f)) {
                        {
                            let _e3632 = local_dmg;
                            let _e3633 = dmg_scratch_v;
                            dmg_amt = clamp((_e3632 * _e3633), 0f, 1f);
                            let _e3639 = kIsPlayerDrive;
                            let _e3641 = inst_dd;
                            if ((kMobileFast || _e3639) || _e3641) {
                                local_121 = 0.55f;
                            } else {
                                let _e3646 = v_local_pos_1;
                                let _e3650 = v_local_pos_1;
                                let _e3655 = v_local_pos_1;
                                let _e3660 = fbm(vec2<f32>(((_e3646.z * 7.5f) + (_e3650.x * 3f)), (_e3655.y * 22f)));
                                local_121 = smoothstep(0.48f, 0.84f, _e3660);
                            }
                            let _e3663 = local_121;
                            streak = _e3663;
                            let _e3672 = flags;
                            if ((_e3672 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3676 = v_uv0_1;
                                    let _e3677 = textureSample(damage_map_tex, damage_map_smp, _e3676);
                                    dm = _e3677;
                                    let _e3679 = dm;
                                    let _e3681 = t0_;
                                    alpha_delta = clamp((_e3679.w - _e3681.w), 0f, 1f);
                                    let _e3690 = dm;
                                    let _e3692 = t0_;
                                    let _e3698 = t0_;
                                    let _e3700 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3690.xyz - _e3692.xyz))) * step(0.95f, min(_e3698.w, _e3700.w)));
                                    let _e3706 = alpha_delta;
                                    let _e3707 = opaque_delta;
                                    tex_dmg = max(_e3706, _e3707);
                                    let _e3710 = tex_dmg;
                                    let _e3713 = dmg_amt;
                                    let _e3718 = dmg_amt;
                                    scratch_mask = clamp(((_e3710 * smoothstep(0.02f, 0.55f, _e3713)) * (0.45f + (0.55f * _e3718))), 0f, 0.92f);
                                    let _e3725 = dm;
                                    dm_safe = min(_e3725.xyz, vec3(0.36f));
                                    let _e3741 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3741)));
                                    let _e3746 = dm_safe;
                                    let _e3747 = bare_metal;
                                    let _e3750 = tex_dmg;
                                    dmg_col = mix(_e3746, _e3747, vec3((smoothstep(0.5f, 0.9f, _e3750) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3756 = v_uv0_1;
                                    let _e3759 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3756 * 4f));
                                    dp_4 = _e3759.xyz;
                                    let _e3762 = streak;
                                    let _e3763 = dmg_amt;
                                    scratch_mask = clamp(((_e3762 * _e3763) * 0.65f), 0f, 0.65f);
                                    let _e3774 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3774, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3781 = base;
                            let _e3782 = dmg_col;
                            let _e3783 = scratch_mask;
                            base = mix(_e3781, _e3782, vec3(_e3783));
                            let _e3786 = gloss;
                            let _e3788 = scratch_mask;
                            gloss = mix(_e3786, 0.14f, (_e3788 * 0.85f));
                            let _e3792 = metal;
                            let _e3796 = scratch_mask;
                            metal = mix(_e3792, 0.45f, smoothstep(0.5f, 0.88f, _e3796));
                            let _e3799 = coat_mask;
                            let _e3801 = scratch_mask;
                            coat_mask = (_e3799 * (1f - (_e3801 * 0.92f)));
                        }
                    }
                    let _e3806 = body_dirt_v;
                    if (_e3806 > 0.01f) {
                        {
                            let _e3812 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3812.y));
                            let _e3817 = v_local_pos_1;
                            let _e3821 = v_local_pos_1;
                            let _e3825 = v_local_pos_1;
                            dirt_uv = ((_e3817.xz * 0.75f) + vec2<f32>((_e3821.y * 0.9f), (_e3825.y * 0.6f)));
                            let _e3832 = dirt_uv;
                            let _e3835 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3832 * 2.5f));
                            dpat = _e3835;
                            let _e3837 = inst_dd;
                            let _e3839 = frame;
                            has_car_dirt = (!(_e3837) && ((u32((max(_e3839.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3857 = has_car_dirt;
                            let _e3858 = flags;
                            let _e3863 = klass;
                            if ((_e3857 && ((_e3858 & kFlagNoSlot0_) == 0u)) && (_e3863 != kRim)) {
                                {
                                    let _e3866 = v_uv0_1;
                                    let _e3867 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3866);
                                    dmsk = _e3867;
                                    let _e3869 = dmsk;
                                    let _e3871 = dmsk;
                                    let _e3873 = dmsk;
                                    m_1 = clamp(max(_e3869.x, max(_e3871.y, _e3873.w)), 0.05f, 1f);
                                    let _e3880 = body_dirt_v;
                                    let _e3883 = low_mask;
                                    let _e3886 = m_1;
                                    dirt = clamp(((_e3880 * mix(0.45f, 1.05f, _e3883)) * _e3886), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3891 = dirt_uv;
                                    let _e3894 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3891 * 1.2f));
                                    dmsk_1 = _e3894;
                                    let _e3896 = dmsk_1;
                                    let _e3898 = dmsk_1;
                                    m_1 = clamp(max(_e3896.x, _e3898.w), 0.15f, 1f);
                                    let _e3904 = body_dirt_v;
                                    let _e3905 = low_mask;
                                    let _e3911 = m_1;
                                    dirt = clamp(((_e3904 * ((_e3905 * 0.85f) + 0.2f)) * _e3911), 0f, 0.88f);
                                }
                            }
                            let _e3920 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3920.xyz * 0.45f), vec3(0.65f));
                            let _e3928 = base;
                            let _e3929 = mud_col;
                            let _e3930 = dirt;
                            base = mix(_e3928, _e3929, vec3(_e3930));
                            let _e3933 = gloss;
                            let _e3935 = dirt;
                            gloss = mix(_e3933, 0.08f, (_e3935 * 0.92f));
                            let _e3939 = metal;
                            let _e3941 = dirt;
                            metal = mix(_e3939, 0f, (_e3941 * 0.95f));
                            let _e3945 = coat_mask;
                            let _e3947 = dirt;
                            coat_mask = (_e3945 * (1f - (_e3947 * 0.95f)));
                        }
                    }
                }
            }
            let _e3954 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3954);
            let _e3957 = klass;
            let _e3959 = klass;
            let _e3962 = klass;
            let _e3964 = submat;
            if (((_e3957 == kInterior) || (_e3959 == kGauge)) || ((_e3962 == kChrome) && (_e3964 == 24u))) {
                let _e3969 = occlusion;
                occlusion = (_e3969 * 0.72f);
            }
            let _e3972 = frame;
            let _e3979 = safe_unit(_e3972.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e3979;
            let _e3981 = view;
            let _e3982 = key;
            let _e3983 = safe_half_vec(_e3981, _e3982);
            h_6 = _e3983;
            let _e3985 = n_6;
            let _e3986 = h_6;
            nh_3 = clamp(dot(_e3985, _e3986), 0f, 1f);
            let _e3992 = n_6;
            let _e3993 = key;
            ndl = clamp(dot(_e3992, _e3993), 0f, 1f);
            let _e4013 = occlusion;
            occ_refl = _e4013;
            let _e4020 = frame;
            if (kDriveMode || (_e4020.drive.w > 0.5f)) {
                {
                    let _e4026 = frame;
                    let _e4029 = frame;
                    if (dot(_e4026.drive.xyz, _e4029.drive.xyz) > 0.000001f) {
                        let _e4035 = frame;
                        local_122 = normalize(_e4035.drive.xyz);
                    } else {
                        local_122 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e4044 = local_122;
                    up_3 = _e4044;
                    let _e4045 = frame;
                    if (_e4045.car_sun_color.w >= 0f) {
                        let _e4050 = frame;
                        local_124 = _e4050.car_sun_color.xyz;
                    } else {
                        let _e4053 = frame;
                        if (_e4053.sun_color.w >= 0f) {
                            let _e4058 = frame;
                            local_123 = (_e4058.sun_color.xyz * 0.48f);
                        } else {
                            local_123 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e4074 = local_123;
                        local_124 = _e4074;
                    }
                    let _e4076 = local_124;
                    sun_col_1 = _e4076;
                    let _e4078 = frame;
                    if (_e4078.sun_color.w >= 0f) {
                        let _e4083 = frame;
                        local_125 = _e4083.car_light_top.xyz;
                    } else {
                        local_125 = kSkyColour;
                    }
                    let _e4087 = local_125;
                    sky_col = _e4087;
                    let _e4089 = frame;
                    if (_e4089.sun_color.w >= 0f) {
                        let _e4094 = frame;
                        local_126 = _e4094.car_light_bot.xyz;
                    } else {
                        local_126 = kGroundColour;
                    }
                    let _e4098 = local_126;
                    gnd_col_1 = _e4098;
                    let _e4100 = gnd_col_1;
                    if (dot(_e4100, vec3(1f)) < 0.02f) {
                        {
                            let _e4106 = frame;
                            if (_e4106.sun_color.w >= 0f) {
                                let _e4111 = frame;
                                local_127 = _e4111.ground_color.xyz;
                            } else {
                                local_127 = kGroundColour;
                            }
                            let _e4115 = local_127;
                            world_gnd = _e4115;
                            let _e4117 = world_gnd;
                            let _e4120 = sky_col;
                            gnd_col_1 = max((_e4117 * 0.45f), (_e4120 * 0.16f));
                        }
                    }
                    let _e4124 = frame;
                    if (_e4124.sun_color.w >= 0f) {
                        let _e4129 = frame;
                        local_128 = clamp(_e4129.sun_color.w, 0f, 1f);
                    } else {
                        let _e4135 = frame;
                        local_128 = clamp(_e4135.shadow.z, 0f, 1f);
                    }
                    let _e4142 = local_128;
                    shadow_scale = _e4142;
                    let _e4144 = shadow_scale;
                    let _e4147 = ndl;
                    if ((_e4144 > 0.001f) && (_e4147 > 0f)) {
                        let _e4151 = v_position_1;
                        let _e4152 = n_geom;
                        let _e4153 = drive_shadow(_e4151, _e4152);
                        local_129 = _e4153;
                    } else {
                        local_129 = 1f;
                    }
                    let _e4156 = local_129;
                    raw_lit = _e4156;
                    let _e4160 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e4160);
                    let _e4165 = raw_lit;
                    let _e4166 = term_w;
                    let _e4168 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e4165, _e4166), _e4168);
                    let _e4170 = frame;
                    if (_e4170.sun_color.w >= 0f) {
                        let _e4175 = frame;
                        local_130 = max(_e4175.car_light_top.w, 0.01f);
                    } else {
                        local_130 = 1f;
                    }
                    let _e4182 = local_130;
                    ibl_amb = _e4182;
                    let _e4185 = lit_2;
                    let _e4187 = shadow_scale;
                    let _e4189 = shadow_ambient_tint(((1f - _e4185) * _e4187));
                    sh_amb_tint = _e4189;
                    let _e4191 = sun_col_1;
                    let _e4192 = ndl;
                    let _e4194 = lit_2;
                    let _e4198 = occlusion;
                    let _e4201 = gnd_col_1;
                    let _e4202 = sky_col;
                    let _e4205 = n_6;
                    let _e4206 = up_3;
                    let _e4212 = ibl_amb;
                    let _e4214 = occlusion;
                    let _e4216 = sh_amb_tint;
                    diffuse_light = ((((_e4191 * _e4192) * _e4194) * mix(0.6f, 1f, _e4198)) + (((mix(_e4201, _e4202, vec3((0.5f + (0.5f * dot(_e4205, _e4206))))) * _e4212) * _e4214) * _e4216));
                    if kMobileFast {
                        local_131 = 4i;
                    } else {
                        local_131 = 24i;
                    }
                    let _e4222 = local_131;
                    hl_cap = _e4222;
                    let _e4224 = headlights;
                    let _e4230 = hl_cap;
                    hl_count = min(i32((_e4224.count_night.x + 0.5f)), _e4230);
                    let _e4233 = headlights;
                    hl_night = _e4233.count_night.y;
                    let _e4237 = hl_count;
                    let _e4240 = hl_night;
                    if kMobileFast {
                        local_132 = 0.02f;
                    } else {
                        local_132 = 0.004f;
                    }
                    let _e4244 = local_132;
                    if ((_e4237 > 0i) && (_e4240 > _e4244)) {
                        {
                            loop {
                                let _e4252 = i_3;
                                let _e4253 = hl_count;
                                if !((_e4252 < _e4253)) {
                                    break;
                                }
                                {
                                    let _e4259 = i_3;
                                    let _e4262 = headlights.beams[_e4259];
                                    origin = _e4262.origin_range.xyz;
                                    let _e4266 = i_3;
                                    let _e4269 = headlights.beams[_e4266];
                                    range = _e4269.origin_range.w;
                                    let _e4273 = v_position_1;
                                    let _e4274 = origin;
                                    to_p = (_e4273 - _e4274);
                                    let _e4277 = to_p;
                                    let _e4278 = to_p;
                                    d2_1 = dot(_e4277, _e4278);
                                    let _e4281 = d2_1;
                                    let _e4282 = range;
                                    let _e4283 = range;
                                    let _e4286 = d2_1;
                                    if ((_e4281 >= (_e4282 * _e4283)) || (_e4286 < 1.2f)) {
                                        continue;
                                    }
                                    let _e4290 = i_3;
                                    let _e4293 = headlights.beams[_e4290];
                                    bdir = _e4293.dir_power.xyz;
                                    let _e4297 = to_p;
                                    let _e4298 = bdir;
                                    if (dot(_e4297, _e4298) <= 0.35f) {
                                        continue;
                                    }
                                    let _e4302 = i_3;
                                    let _e4305 = headlights.beams[_e4302];
                                    let _e4307 = v_position_1;
                                    c_10 = (_e4305.proj * vec4<f32>(_e4307.x, _e4307.y, _e4307.z, 1f));
                                    let _e4315 = c_10;
                                    if (_e4315.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e4319 = c_10;
                                    let _e4321 = c_10;
                                    buv = (((_e4319.xy / vec2(_e4321.w)) * 0.5f) + vec2(0.5f));
                                    let _e4331 = buv;
                                    let _e4335 = buv;
                                    let _e4340 = buv;
                                    let _e4345 = buv;
                                    if ((((_e4331.x <= 0f) || (_e4335.x >= 1f)) || (_e4340.y <= 0f)) || (_e4345.y >= 1f)) {
                                        continue;
                                    }
                                    let _e4350 = buv;
                                    let _e4351 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4350);
                                    ck = _e4351;
                                    let _e4353 = ck;
                                    let _e4355 = ck;
                                    let _e4358 = ck;
                                    let _e4361 = ck;
                                    pattern = (max(max(_e4353.x, _e4355.y), _e4358.z) * max(_e4361.w, 0.25f));
                                    let _e4367 = d2_1;
                                    dist = sqrt(_e4367);
                                    let _e4371 = dist;
                                    let _e4372 = range;
                                    att = pow(clamp(f32((1f - (_e4371 / _e4372))), 0f, 1f), 1.45f);
                                    let _e4384 = buv;
                                    let _e4391 = buv;
                                    let _e4399 = buv;
                                    let _e4407 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4384.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4391.x)))) * smoothstep(0f, 0.08f, f32(_e4399.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4407.y))));
                                    let _e4414 = n_6;
                                    let _e4415 = to_p;
                                    let _e4417 = dist;
                                    facing = max(dot(_e4414, vec3<f32>((-(_e4415) / vec3(_e4417)))), 0f);
                                    let _e4425 = hl_sum;
                                    let _e4426 = i_3;
                                    let _e4429 = headlights.beams[_e4426];
                                    let _e4432 = pattern;
                                    let _e4434 = att;
                                    let _e4436 = edge_1;
                                    let _e4438 = facing;
                                    let _e4440 = i_3;
                                    let _e4443 = headlights.beams[_e4440];
                                    hl_sum = (_e4425 + (((((_e4429.color.xyz * _e4432) * _e4434) * _e4436) * _e4438) * _e4443.dir_power.w));
                                }
                                continuing {
                                    let _e4256 = i_3;
                                    i_3 = (_e4256 + 1i);
                                }
                            }
                            let _e4448 = diffuse_light;
                            let _e4449 = hl_sum;
                            let _e4450 = hl_night;
                            diffuse_light = (_e4448 + ((_e4449 * _e4450) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_133 = 2i;
                    } else {
                        local_133 = 6i;
                    }
                    let _e4458 = local_133;
                    dyn_cap = _e4458;
                    let _e4460 = frame;
                    let _e4467 = dyn_cap;
                    dyn_count = clamp(i32((_e4460.dyn_light_meta.x + 0.5f)), 0i, _e4467);
                    let _e4470 = dyn_count;
                    if (_e4470 > 0i) {
                        {
                            let _e4478 = gloss;
                            std_pow = mix(12f, 220f, _e4478);
                            loop {
                                let _e4483 = i_4;
                                let _e4484 = dyn_count;
                                if !((_e4483 < _e4484)) {
                                    break;
                                }
                                {
                                    let _e4490 = i_4;
                                    let _e4493 = frame.dyn_light_pos[_e4490];
                                    lpos = _e4493.xyz;
                                    let _e4496 = i_4;
                                    let _e4499 = frame.dyn_light_pos[_e4496];
                                    radius_1 = max(_e4499.w, 0.5f);
                                    let _e4504 = lpos;
                                    let _e4505 = v_position_1;
                                    to_l = (_e4504 - _e4505);
                                    let _e4508 = to_l;
                                    let _e4509 = to_l;
                                    d2_2 = dot(_e4508, _e4509);
                                    let _e4512 = radius_1;
                                    let _e4513 = radius_1;
                                    r2_ = (_e4512 * _e4513);
                                    let _e4516 = d2_2;
                                    let _e4517 = r2_;
                                    let _e4519 = d2_2;
                                    if ((_e4516 >= _e4517) || (_e4519 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4523 = d2_2;
                                    dist_1 = sqrt(_e4523);
                                    let _e4526 = to_l;
                                    let _e4527 = dist_1;
                                    L = vec3<f32>((_e4526 / vec3(_e4527)));
                                    let _e4532 = n_6;
                                    let _e4533 = L;
                                    ndl_l = max(dot(_e4532, _e4533), 0f);
                                    let _e4538 = ndl_l;
                                    if (_e4538 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4541 = d2_2;
                                    let _e4542 = r2_;
                                    ratio = f32((_e4541 / _e4542));
                                    let _e4547 = ratio;
                                    let _e4548 = ratio;
                                    win = clamp((1f - (_e4547 * _e4548)), 0f, 1f);
                                    let _e4555 = win;
                                    let _e4556 = win;
                                    let _e4560 = d2_2;
                                    att_1 = ((_e4555 * _e4556) / f32((1f + (0.28f * _e4560))));
                                    let _e4566 = i_4;
                                    let _e4569 = frame.dyn_light_col[_e4566];
                                    let _e4571 = att_1;
                                    lcol = (_e4569.xyz * _e4571);
                                    let _e4574 = i_4;
                                    let _e4577 = frame.dyn_light_col[_e4574];
                                    spec_s = max(_e4577.w, 0f);
                                    let _e4582 = dyn_diff;
                                    let _e4583 = lcol;
                                    let _e4584 = ndl_l;
                                    dyn_diff = (_e4582 + (_e4583 * _e4584));
                                    if !(kMobileFast) {
                                        {
                                            let _e4588 = L;
                                            let _e4589 = view;
                                            let _e4590 = safe_half_vec(_e4588, _e4589);
                                            H_l = _e4590;
                                            let _e4592 = n_6;
                                            let _e4593 = H_l;
                                            nh_l = clamp(dot(_e4592, _e4593), 0f, 1f);
                                            let _e4599 = dyn_spec_coat;
                                            let _e4600 = lcol;
                                            let _e4601 = nh_l;
                                            let _e4603 = ggx_d(_e4601, 0.09f);
                                            let _e4607 = ndl_l;
                                            let _e4609 = spec_s;
                                            dyn_spec_coat = (_e4599 + (((_e4600 * (_e4603 * 0.045f)) * _e4607) * _e4609));
                                            let _e4612 = dyn_spec_std;
                                            let _e4613 = lcol;
                                            let _e4614 = nh_l;
                                            let _e4615 = std_pow;
                                            let _e4616 = safe_spec_pow(_e4614, _e4615);
                                            let _e4619 = std_pow;
                                            let _e4625 = ndl_l;
                                            let _e4627 = gloss;
                                            let _e4629 = spec_s;
                                            dyn_spec_std = (_e4612 + (((((_e4613 * f32(_e4616)) * ((_e4619 + 8f) * 0.035f)) * _e4625) * _e4627) * _e4629));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4487 = i_4;
                                    i_4 = (_e4487 + 1i);
                                }
                            }
                            let _e4632 = diffuse_light;
                            let _e4633 = dyn_diff;
                            diffuse_light = (_e4632 + _e4633);
                        }
                    }
                    let _e4635 = sun_col_1;
                    direct_col = _e4635;
                    let _e4636 = klass;
                    let _e4638 = submat;
                    if ((_e4636 == kChrome) && (_e4638 != 24u)) {
                        local_134 = 0.5f;
                    } else {
                        local_134 = 0.3f;
                    }
                    let _e4645 = local_134;
                    damp = _e4645;
                    let _e4647 = occlusion;
                    let _e4648 = damp;
                    let _e4650 = lit_2;
                    occ_refl = (_e4647 * mix(_e4648, 1f, _e4650));
                }
            } else {
                {
                    let _e4653 = frame;
                    fill = normalize(_e4653.fill_light.xyz);
                    let _e4658 = n_6;
                    let _e4660 = env(_e4658, 6f);
                    let _e4661 = frame;
                    let _e4665 = occlusion;
                    let _e4667 = frame;
                    let _e4670 = ndl;
                    let _e4674 = occlusion;
                    let _e4677 = frame;
                    let _e4680 = n_6;
                    let _e4681 = fill;
                    let _e4686 = occlusion;
                    let _e4689 = frame;
                    diffuse_light = (((_e4660 * _e4661.tint_light.xyz) * _e4665) + ((((_e4667.key_light.w * _e4670) * mix(0.5f, 1f, _e4674)) + ((_e4677.fill_light.w * max(dot(_e4680, _e4681), 0f)) * _e4686)) * _e4689.tint_light.xyz));
                    let _e4694 = frame;
                    let _e4697 = frame;
                    direct_col = (_e4694.key_light.w * _e4697.tint_light.xyz);
                }
            }
            let _e4704 = flags;
            if ((kCarPassMode == 0i) && ((_e4704 & kFlagMirror) != 0u)) {
                {
                    let _e4709 = frame;
                    let _e4714 = draw;
                    let _e4720 = draw;
                    if (((_e4709.shadow_far_bias.w > 0.5f) && (_e4714.uv1_.y > 0f)) && (_e4720.uv1_.w > 0f)) {
                        {
                            let _e4730 = submat;
                            if (_e4730 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e4735 = submat;
                                if (_e4735 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e4740 = draw;
                            mir_mode = u32((max(_e4740.params.w, 0f) + 0.5f));
                            let _e4753 = mir_mode;
                            if ((_e4753 & 1u) != 0u) {
                                {
                                    let _e4758 = v_uv0_1;
                                    let _e4760 = draw;
                                    let _e4764 = draw;
                                    u_loc = clamp(((_e4758.x - _e4760.uv1_.x) * _e4764.uv1_.y), 0f, 1f);
                                    let _e4771 = mir_mode;
                                    if ((_e4771 & 2u) != 0u) {
                                        let _e4777 = u_loc;
                                        u_loc = (1f - _e4777);
                                    }
                                    let _e4779 = v_uv0_1;
                                    let _e4781 = draw;
                                    let _e4785 = draw;
                                    v_loc = clamp(((_e4779.y - _e4781.uv1_.z) * _e4785.uv1_.w), 0f, 1f);
                                    let _e4792 = mir_mode;
                                    if ((_e4792 & 4u) != 0u) {
                                        let _e4798 = v_loc;
                                        v_loc = (1f - _e4798);
                                    }
                                }
                            } else {
                                {
                                    let _e4800 = v_position_1;
                                    let _e4802 = draw;
                                    let _e4806 = draw;
                                    u_loc = clamp(((_e4800.x - _e4802.uv1_.x) * _e4806.uv1_.y), 0f, 1f);
                                    let _e4814 = v_position_1;
                                    let _e4816 = draw;
                                    let _e4820 = draw;
                                    v_loc = clamp((1f - ((_e4814.y - _e4816.uv1_.z) * _e4820.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4828 = u_lo_3;
                            let _e4829 = u_hi_3;
                            let _e4831 = u_loc;
                            let _e4834 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4828, _e4829, (1f - _e4831)), clamp(_e4834, 0.01f, 0.99f));
                            let _e4840 = muv_3;
                            let _e4841 = textureSample(mirror_map_tex, mirror_map_smp, _e4840);
                            colour_2 = (_e4841.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4845 = r;
                            let _e4847 = env(_e4845, 0.25f);
                            colour_2 = (_e4847 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4851 = kIsGlassAdd;
                let _e4852 = kIsGlassBlend;
                let _e4856 = klass;
                if (_e4851 || ((_e4852 || (kCarPassMode == 0i)) && (_e4856 == kGlass))) {
                    {
                        let _e4860 = kIsGlassAdd;
                        let _e4861 = flags;
                        let _e4865 = submat;
                        if (_e4860 || (((_e4861 & kFlagCover) != 0u) && (_e4865 == 8u))) {
                            {
                                let _e4870 = draw;
                                let _e4875 = draw;
                                is_red_2 = ((_e4870.tint.x > 0.15f) && (_e4875.tint.y < 0.05f));
                                let _e4882 = draw;
                                let _e4887 = draw;
                                let _e4893 = draw;
                                is_amber_2 = (((_e4882.tint.x > 0.35f) && (_e4887.tint.y > 0.1f)) && (_e4893.tint.z < 0.05f));
                                let _e4903 = nv;
                                F_cov = mix(0.1f, 0.4f, pow((1f - _e4903), 5f));
                                let _e4909 = occlusion;
                                let _e4912 = lit_2;
                                cov_occ = (_e4909 * mix(0.85f, 1f, _e4912));
                                let _e4916 = r;
                                let _e4918 = env(_e4916, 0f);
                                let _e4919 = frame;
                                let _e4923 = cov_occ;
                                cov_refl = ((_e4918 * _e4919.reflect_tint.xyz) * _e4923);
                                let _e4926 = direct_col;
                                let _e4927 = nh_3;
                                let _e4929 = safe_spec_pow(_e4927, 128f);
                                let _e4934 = ndl;
                                let _e4936 = lit_2;
                                let _e4938 = dyn_spec_coat;
                                cov_spec = (((((_e4926 * f32(_e4929)) * 1.4f) * _e4934) * _e4936) + (_e4938 * 0.65f));
                                let _e4943 = is_red_2;
                                if _e4943 {
                                    let _e4948 = diffuse_light;
                                    local_136 = (vec3<f32>(0.065f, 0.002f, 0.002f) * _e4948);
                                } else {
                                    let _e4950 = is_amber_2;
                                    if _e4950 {
                                        let _e4955 = diffuse_light;
                                        local_135 = (vec3<f32>(0.14f, 0.055f, 0.004f) * _e4955);
                                    } else {
                                        local_135 = vec3(0f);
                                    }
                                    let _e4960 = local_135;
                                    local_136 = _e4960;
                                }
                                let _e4962 = local_136;
                                lens_diff = _e4962;
                                let _e4964 = lens_diff;
                                let _e4965 = F_cov;
                                let _e4966 = cov_refl;
                                let _e4969 = cov_spec;
                                colour_2 = ((_e4964 + (_e4965 * _e4966)) + _e4969);
                                alpha_2 = 1f;
                            }
                        } else {
                            let _e4972 = submat;
                            if (_e4972 == 6u) {
                                {
                                    let _e4975 = base;
                                    let _e4976 = diffuse_light;
                                    colour_2 = (_e4975 * (_e4976 + vec3(0.02f)));
                                }
                            } else {
                                {
                                    let _e4981 = frame;
                                    let _e4986 = flags;
                                    cockpit_interior_glass_1 = ((_e4981.shadow_bias.y > 0.5f) && ((_e4986 & kFlagInstanced) == 0u));
                                    let _e4995 = nv;
                                    F_glass = clamp((0.047f + (0.7f * pow((1f - _e4995), 4.35f))), 0.047f, 0.92f);
                                    let _e5005 = cockpit_interior_glass_1;
                                    if _e5005 {
                                        local_137 = 0.18f;
                                    } else {
                                        local_137 = 1f;
                                    }
                                    let _e5009 = local_137;
                                    cockpit_refl_damp = _e5009;
                                    let _e5011 = r;
                                    let _e5013 = env(_e5011, 0f);
                                    let _e5014 = frame;
                                    let _e5018 = occ_refl;
                                    let _e5021 = glass_crack_vein;
                                    let _e5026 = cockpit_refl_damp;
                                    glass_refl = ((((_e5013 * _e5014.reflect_tint.xyz) * _e5018) * (1f - (_e5021 * 0.55f))) * _e5026);
                                    let _e5029 = direct_col;
                                    let _e5030 = nh_3;
                                    let _e5032 = safe_spec_pow(_e5030, 180f);
                                    let _e5037 = ndl;
                                    let _e5039 = lit_2;
                                    let _e5042 = glass_crack_vein;
                                    let _e5047 = cockpit_interior_glass_1;
                                    if _e5047 {
                                        local_138 = 0.35f;
                                    } else {
                                        local_138 = 1f;
                                    }
                                    let _e5051 = local_138;
                                    sun_glass_spec = ((((((_e5029 * f32(_e5032)) * 1.45f) * _e5037) * _e5039) * (1f - (_e5042 * 0.6f))) * _e5051);
                                    let _e5054 = sun_glass_spec;
                                    let _e5055 = dyn_spec_coat;
                                    let _e5057 = glass_crack_vein;
                                    glass_spec = (_e5054 + (_e5055 * (1f - (_e5057 * 0.5f))));
                                    let _e5068 = diffuse_light;
                                    let _e5069 = direct_col;
                                    let _e5074 = glass_crack_vein;
                                    crack_scatter = (((vec3<f32>(0.48f, 0.56f, 0.54f) * (_e5068 + (_e5069 * 0.25f))) * _e5074) * 0.42f);
                                    if kLinearOut {
                                        let _e5079 = alpha_2;
                                        local_139 = _e5079;
                                    } else {
                                        let _e5080 = alpha_2;
                                        local_139 = pow(clamp(_e5080, 0f, 1f), 2.2f);
                                    }
                                    let _e5087 = local_139;
                                    glass_premul = _e5087;
                                    let _e5089 = base;
                                    let _e5090 = diffuse_light;
                                    let _e5092 = glass_premul;
                                    let _e5094 = F_glass;
                                    let _e5095 = glass_refl;
                                    let _e5098 = glass_spec;
                                    let _e5100 = crack_scatter;
                                    let _e5102 = emissive;
                                    colour_2 = ((((((_e5089 * _e5090) * _e5092) + (_e5094 * _e5095)) + _e5098) + _e5100) + _e5102);
                                    let _e5104 = alpha_2;
                                    let _e5105 = F_glass;
                                    let _e5106 = cockpit_interior_glass_1;
                                    if _e5106 {
                                        local_140 = 0.18f;
                                    } else {
                                        local_140 = 0.65f;
                                    }
                                    let _e5110 = local_140;
                                    alpha_2 = clamp((_e5104 + (_e5105 * _e5110)), 0f, 0.96f);
                                }
                            }
                        }
                    }
                } else {
                    let _e5116 = kAllowOpaqueMats;
                    let _e5117 = is_clearcoat;
                    if (_e5116 && _e5117) {
                        {
                            let _e5119 = coat_uses_smooth_normal;
                            if _e5119 {
                                let _e5120 = n_smooth;
                                local_141 = _e5120;
                            } else {
                                let _e5121 = n_6;
                                local_141 = _e5121;
                            }
                            let _e5123 = local_141;
                            n_coat = _e5123;
                            let _e5127 = kIsInstPass;
                            let _e5130 = coat_uses_smooth_normal;
                            let _e5133 = frame;
                            let _e5139 = eye_dist;
                            let _e5143 = coat_mask;
                            if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e5127)) && !(_e5130)) && (_e5133.phase_b_params.x > 0.5f)) && (_e5139 < 4f)) && (_e5143 > 0.05f)) {
                                {
                                    let _e5150 = eye_dist;
                                    let _e5153 = coat_mask;
                                    peel_fade = ((1f - smoothstep(1.8f, 4f, _e5150)) * _e5153);
                                    let _e5156 = n_6;
                                    an_p = abs(_e5156);
                                    let _e5159 = an_p;
                                    let _e5161 = an_p;
                                    let _e5164 = an_p;
                                    let _e5166 = an_p;
                                    if ((_e5159.y >= _e5161.x) && (_e5164.y >= _e5166.z)) {
                                        let _e5170 = v_local_pos_1;
                                        local_143 = _e5170.xz;
                                    } else {
                                        let _e5172 = an_p;
                                        let _e5174 = an_p;
                                        if (_e5172.x >= _e5174.z) {
                                            let _e5177 = v_local_pos_1;
                                            local_142 = _e5177.zy;
                                        } else {
                                            let _e5179 = v_local_pos_1;
                                            local_142 = _e5179.xy;
                                        }
                                        let _e5182 = local_142;
                                        local_143 = _e5182;
                                    }
                                    let _e5184 = local_143;
                                    puv = _e5184;
                                    let _e5186 = puv;
                                    gp_1 = (_e5186 * 115f);
                                    let _e5190 = gp_1;
                                    let _e5191 = vnoise(_e5190);
                                    p0_ = _e5191;
                                    let _e5193 = gp_1;
                                    let _e5198 = vnoise((_e5193 + vec2<f32>(0.35f, 0f)));
                                    let _e5199 = p0_;
                                    let _e5201 = gp_1;
                                    let _e5206 = vnoise((_e5201 + vec2<f32>(0f, 0.35f)));
                                    let _e5207 = p0_;
                                    g_peel = vec2<f32>((_e5198 - _e5199), (_e5206 - _e5207));
                                    let _e5211 = n_6;
                                    let _e5212 = T_frame;
                                    let _e5213 = g_peel;
                                    let _e5216 = B_frame;
                                    let _e5217 = g_peel;
                                    let _e5222 = peel_fade;
                                    n_coat = normalize((_e5211 + (((_e5212 * _e5213.x) + (_e5216 * _e5217.y)) * (0.045f * _e5222))));
                                }
                            }
                            let _e5227 = view;
                            let _e5229 = n_coat;
                            r_coat = reflect(-(_e5227), _e5229);
                            let _e5232 = n_coat;
                            let _e5233 = view;
                            nv_c = clamp(dot(_e5232, _e5233), 0f, 1f);
                            let _e5239 = n_coat;
                            let _e5240 = key;
                            nl_c = clamp(dot(_e5239, _e5240), 0f, 1f);
                            let _e5246 = n_coat;
                            let _e5247 = h_6;
                            nh_c = clamp(dot(_e5246, _e5247), 0f, 1f);
                            let _e5253 = kIsInstPass;
                            let _e5254 = flags;
                            is_inst = (_e5253 || ((_e5254 & kFlagInstanced) != 0u));
                            let _e5260 = is_inst;
                            if _e5260 {
                                local_144 = 1.55f;
                            } else {
                                let _e5262 = frame;
                                local_144 = clamp(_e5262.paint_shader_a.x, 1f, 5f);
                            }
                            let _e5269 = local_144;
                            p_fidx = _e5269;
                            let _e5271 = is_inst;
                            if _e5271 {
                                local_145 = 0.9f;
                            } else {
                                let _e5273 = frame;
                                local_145 = clamp(_e5273.paint_shader_a.y, 0f, 1.5f);
                            }
                            let _e5280 = local_145;
                            p_fscl = _e5280;
                            let _e5282 = is_inst;
                            if _e5282 {
                                local_146 = 1f;
                            } else {
                                let _e5284 = frame;
                                local_146 = clamp(_e5284.paint_shader_a.z, 0.05f, 2f);
                            }
                            let _e5291 = local_146;
                            p_cube = _e5291;
                            let _e5293 = p_fidx;
                            let _e5296 = p_fidx;
                            f0_ratio = ((_e5293 - 1f) / (_e5296 + 1f));
                            let _e5301 = f0_ratio;
                            let _e5302 = f0_ratio;
                            F0_coat = clamp((_e5301 * _e5302), 0.02f, 0.35f);
                            let _e5309 = nv_c;
                            omv_c = (1f - _e5309);
                            let _e5312 = omv_c;
                            let _e5313 = omv_c;
                            omv_c2_ = (_e5312 * _e5313);
                            let _e5317 = nl_c;
                            oml_c = (1f - _e5317);
                            let _e5320 = oml_c;
                            let _e5321 = oml_c;
                            oml_c2_ = (_e5320 * _e5321);
                            let _e5324 = F0_coat;
                            let _e5326 = F0_coat;
                            let _e5328 = p_fscl;
                            let _e5330 = omv_c2_;
                            let _e5331 = omv_c2_;
                            let _e5333 = omv_c;
                            let _e5337 = F0_coat;
                            let _e5340 = coat_mask;
                            F_coat_v = (clamp((_e5324 + (((1f - _e5326) * _e5328) * ((_e5330 * _e5331) * _e5333))), _e5337, 0.9f) * _e5340);
                            let _e5343 = F0_coat;
                            let _e5345 = F0_coat;
                            let _e5347 = p_fscl;
                            let _e5349 = oml_c2_;
                            let _e5350 = oml_c2_;
                            let _e5352 = oml_c;
                            let _e5356 = F0_coat;
                            let _e5359 = coat_mask;
                            F_coat_l = (clamp((_e5343 + (((1f - _e5345) * _e5347) * ((_e5349 * _e5350) * _e5352))), _e5356, 0.9f) * _e5359);
                            let _e5362 = frame;
                            if (kDriveMode || (_e5362.drive.w > 0.5f)) {
                                local_147 = 0.58f;
                            } else {
                                local_147 = 0.72f;
                            }
                            let _e5371 = local_147;
                            let _e5372 = p_cube;
                            coat_env_scale = (_e5371 * _e5372);
                            let _e5375 = r_coat;
                            let _e5377 = env(_e5375, 0.65f);
                            let _e5378 = frame;
                            let _e5382 = occ_refl;
                            let _e5384 = coat_env_scale;
                            coat_refl = (((_e5377 * _e5378.reflect_tint.xyz) * _e5382) * _e5384);
                            let _e5387 = nh_c;
                            let _e5389 = ggx_d(_e5387, 0.065f);
                            coat_ggx = (f32(_e5389) * 0.022f);
                            let _e5394 = is_inst;
                            let _e5396 = frame;
                            if (!(_e5394) && (_e5396.paint_shader_a.w > 0.001f)) {
                                let _e5402 = nh_c;
                                let _e5403 = frame;
                                let _e5409 = safe_spec_pow(_e5402, clamp(_e5403.paint_shader_d.z, 8f, 256f));
                                let _e5411 = frame;
                                local_148 = ((f32(_e5409) * _e5411.paint_shader_a.w) * 0.35f);
                            } else {
                                local_148 = 0f;
                            }
                            let _e5419 = local_148;
                            xml_spec1_ = _e5419;
                            let _e5421 = direct_col;
                            let _e5422 = coat_ggx;
                            let _e5423 = xml_spec1_;
                            let _e5426 = nl_c;
                            let _e5428 = lit_2;
                            let _e5430 = dyn_spec_coat;
                            let _e5432 = coat_mask;
                            coat_spec = (((((_e5421 * (_e5422 + _e5423)) * _e5426) * _e5428) + _e5430) * _e5432);
                            let _e5436 = F_coat_v;
                            let _e5439 = F_coat_l;
                            base_atten_direct = ((1f - _e5436) * (1f - _e5439));
                            let _e5444 = F_coat_v;
                            base_atten_ibl = (1f - _e5444);
                            let _e5447 = base;
                            let _e5448 = paint_scale;
                            let _e5450 = diffuse_light;
                            let _e5452 = base_atten_ibl;
                            basecoat = (((_e5447 * _e5448) * _e5450) * _e5452);
                            let _e5455 = paint_metallic;
                            if (_e5455 > 0.01f) {
                                {
                                    let _e5458 = r;
                                    let _e5460 = env(_e5458, 3.4f);
                                    let _e5461 = frame;
                                    let _e5465 = occ_refl;
                                    let _e5467 = p_cube;
                                    met_cube = (((_e5460 * _e5461.reflect_tint.xyz) * _e5465) * _e5467);
                                    let _e5470 = is_inst;
                                    if _e5470 {
                                        local_149 = vec4<f32>(3f, 12f, 2f, 4f);
                                    } else {
                                        let _e5476 = frame;
                                        local_149 = _e5476.paint_shader_b;
                                    }
                                    let _e5479 = local_149;
                                    ps_b = _e5479;
                                    let _e5481 = ps_b;
                                    s2_gain = clamp((_e5481.x / 7f), 0.25f, 2.2f);
                                    let _e5490 = ps_b;
                                    s2_alpha = clamp((sqrt((2f / max((_e5490.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                    let _e5504 = nh_3;
                                    let _e5505 = s2_alpha;
                                    let _e5506 = ggx_d(_e5504, _e5505);
                                    let _e5510 = s2_gain;
                                    lobe_mid = ((f32(_e5506) * 0.15f) * _e5510);
                                    let _e5515 = is_inst;
                                    if !((kMobileFast && _e5515)) {
                                        {
                                            let _e5518 = ps_b;
                                            s3_gain = clamp((_e5518.z / 6f), 0.25f, 2.2f);
                                            let _e5527 = ps_b;
                                            s3_alpha = clamp((sqrt((2f / max((_e5527.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                            let _e5541 = nh_3;
                                            let _e5542 = s3_alpha;
                                            let _e5543 = ggx_d(_e5541, _e5542);
                                            let _e5547 = s3_gain;
                                            lobe_broad = ((f32(_e5543) * 0.24f) * _e5547);
                                        }
                                    }
                                    let _e5549 = base;
                                    flake_tint = mix(_e5549, vec3(0.95f), vec3(0.35f));
                                    let _e5556 = basecoat;
                                    let _e5557 = base;
                                    let _e5558 = met_cube;
                                    let _e5562 = paint_metallic;
                                    let _e5564 = base_atten_ibl;
                                    basecoat = (_e5556 + ((((_e5557 * _e5558) * 0.36f) * _e5562) * _e5564));
                                    let _e5567 = basecoat;
                                    let _e5568 = base;
                                    let _e5569 = direct_col;
                                    let _e5571 = lobe_mid;
                                    let _e5572 = lobe_broad;
                                    let _e5575 = ndl;
                                    let _e5577 = lit_2;
                                    let _e5579 = paint_metallic;
                                    let _e5581 = base_atten_direct;
                                    basecoat = (_e5567 + ((((((_e5568 * _e5569) * (_e5571 + _e5572)) * _e5575) * _e5577) * _e5579) * _e5581));
                                    let _e5588 = is_inst;
                                    let _e5591 = flake_boost;
                                    if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5588)) && (_e5591 > 0.01f)) {
                                        {
                                            let _e5595 = v_local_pos_1;
                                            let _e5596 = n_6;
                                            let _e5597 = h_6;
                                            let _e5598 = T_frame;
                                            let _e5599 = B_frame;
                                            let _e5601 = frame;
                                            let _e5604 = eval_multiscale_flake(_e5595, _e5596, _e5597, _e5598, _e5599, 220f, _e5601.phase_b_params.x);
                                            glint = _e5604;
                                            let _e5606 = basecoat;
                                            let _e5607 = flake_tint;
                                            let _e5608 = direct_col;
                                            let _e5610 = glint;
                                            let _e5612 = flake_boost;
                                            let _e5614 = ndl;
                                            let _e5616 = lit_2;
                                            let _e5618 = paint_metallic;
                                            let _e5620 = base_atten_direct;
                                            basecoat = (_e5606 + (((((((_e5607 * _e5608) * _e5610) * _e5612) * _e5614) * _e5616) * _e5618) * _e5620));
                                        }
                                    }
                                }
                            }
                            let _e5623 = basecoat;
                            let _e5624 = F_coat_v;
                            let _e5625 = coat_refl;
                            let _e5628 = coat_spec;
                            let _e5630 = emissive;
                            colour_2 = (((_e5623 + (_e5624 * _e5625)) + _e5628) + _e5630);
                        }
                    } else {
                        let _e5632 = kAllowOpaqueMats;
                        let _e5633 = klass;
                        let _e5636 = submat;
                        let _e5639 = submat;
                        if ((_e5632 && (_e5633 == kRim)) && ((_e5636 == 3u) || (_e5639 == 13u))) {
                            {
                                let _e5644 = v_hub_radial_1;
                                let _e5645 = n_6;
                                let _e5646 = v_hub_radial_1;
                                let _e5647 = n_6;
                                rad_v = (_e5644 - (_e5645 * dot(_e5646, _e5647)));
                                let _e5652 = rad_v;
                                rlen = length(_e5652);
                                let _e5655 = rlen;
                                if (_e5655 > 0.0001f) {
                                    let _e5658 = rad_v;
                                    let _e5659 = rlen;
                                    local_150 = (_e5658 / vec3(_e5659));
                                } else {
                                    let _e5662 = T_frame;
                                    local_150 = _e5662;
                                }
                                let _e5664 = local_150;
                                R_axis = _e5664;
                                let _e5666 = n_6;
                                let _e5667 = R_axis;
                                T_axis = normalize(cross(_e5666, _e5667));
                                let _e5671 = n_6;
                                let _e5672 = h_6;
                                let _e5673 = T_axis;
                                let _e5674 = R_axis;
                                let _e5677 = aniso_ggx_d(_e5671, _e5672, _e5673, _e5674, 0.09f, 0.45f);
                                d_aniso = _e5677;
                                let _e5681 = base;
                                let _e5684 = metal;
                                rotor_f0_ = mix(vec3(0.04f), (_e5681 * 1.15f), vec3(_e5684));
                                let _e5689 = nv;
                                omv_rot = (1f - _e5689);
                                let _e5692 = omv_rot;
                                let _e5693 = omv_rot;
                                omv_rot2_ = (_e5692 * _e5693);
                                let _e5696 = rotor_f0_;
                                let _e5699 = rotor_f0_;
                                let _e5701 = omv_rot2_;
                                let _e5702 = omv_rot2_;
                                let _e5704 = omv_rot;
                                rotor_f = (_e5696 + ((vec3(1f) - _e5699) * ((_e5701 * _e5702) * _e5704)));
                                let _e5709 = direct_col;
                                let _e5710 = rotor_f;
                                let _e5712 = d_aniso;
                                let _e5716 = ndl;
                                let _e5718 = lit_2;
                                let _e5720 = dyn_spec_std;
                                aniso_spec = (((((_e5709 * _e5710) * (_e5712 * 0.18f)) * _e5716) * _e5718) + (_e5720 * 0.45f));
                                let _e5728 = kIsInstPass;
                                if !(_e5728) {
                                    {
                                        let _e5732 = flags;
                                        if ((_e5732 & kFlagInstanced) == 0u) {
                                            {
                                                let _e5736 = v_local_pos_1;
                                                disc_r = length(_e5736.yz);
                                                let _e5740 = draw;
                                                let _e5745 = draw;
                                                if ((_e5740.params.w >= 0.08f) && (_e5745.params.w <= 0.3f)) {
                                                    let _e5751 = draw;
                                                    local_151 = _e5751.params.w;
                                                } else {
                                                    local_151 = 0.175f;
                                                }
                                                let _e5756 = local_151;
                                                rotor_r = _e5756;
                                                let _e5758 = rotor_r;
                                                let _e5761 = rotor_r;
                                                let _e5764 = disc_r;
                                                let _e5767 = rotor_r;
                                                let _e5770 = rotor_r;
                                                let _e5773 = disc_r;
                                                pad_ring = (smoothstep((_e5758 * 0.42f), (_e5761 * 0.64f), _e5764) * (1f - smoothstep((_e5767 * 0.94f), (_e5770 * 1.18f), _e5773)));
                                                let _e5778 = submat;
                                                let _e5781 = v_position_1;
                                                is_rear_rotor = ((_e5778 == 13u) || (_e5781.z > 0.15f));
                                                let _e5787 = frame;
                                                let _e5790 = frame;
                                                front_h = max(_e5787.dyn_light_meta.y, _e5790.phase_b_params.y);
                                                let _e5795 = frame;
                                                let _e5800 = frame;
                                                if ((_e5795.dyn_light_meta.y > 0.0001f) || (_e5800.dyn_light_meta.z > 0.0001f)) {
                                                    let _e5806 = frame;
                                                    local_152 = _e5806.dyn_light_meta.z;
                                                } else {
                                                    let _e5809 = frame;
                                                    local_152 = (_e5809.phase_b_params.y * 0.4286f);
                                                }
                                                let _e5815 = local_152;
                                                rear_h = _e5815;
                                                let _e5817 = is_rear_rotor;
                                                if _e5817 {
                                                    let _e5818 = rear_h;
                                                    local_153 = _e5818;
                                                } else {
                                                    let _e5819 = front_h;
                                                    local_153 = _e5819;
                                                }
                                                let _e5821 = local_153;
                                                rotor_heat = _e5821;
                                                let _e5822 = rotor_heat;
                                                let _e5823 = blackbody_rotor_rgb(_e5822);
                                                let _e5824 = pad_ring;
                                                thermal_glow = (_e5823 * _e5824);
                                            }
                                        }
                                    }
                                }
                                let _e5826 = r;
                                let _e5828 = gloss;
                                let _e5832 = env(_e5826, ((1f - _e5828) * 6f));
                                let _e5833 = frame;
                                let _e5837 = occ_refl;
                                reflection = ((_e5832 * _e5833.reflect_tint.xyz) * _e5837);
                                let _e5840 = base;
                                let _e5842 = metal;
                                let _e5845 = diffuse_light;
                                let _e5847 = rotor_f;
                                let _e5848 = reflection;
                                let _e5853 = aniso_spec;
                                let _e5855 = thermal_glow;
                                let _e5857 = emissive;
                                colour_2 = ((((((_e5840 * (1f - _e5842)) * _e5845) + ((_e5847 * _e5848) * 0.85f)) + _e5853) + _e5855) + _e5857);
                            }
                        } else {
                            {
                                let _e5860 = nv;
                                omv_std = (1f - _e5860);
                                let _e5863 = omv_std;
                                let _e5864 = omv_std;
                                omv_std2_ = (_e5863 * _e5864);
                                let _e5867 = reflectivity;
                                let _e5868 = gloss;
                                let _e5869 = reflectivity;
                                let _e5871 = reflectivity;
                                let _e5873 = omv_std2_;
                                let _e5874 = omv_std2_;
                                let _e5876 = omv_std;
                                fresnel = (_e5867 + ((max(_e5868, _e5869) - _e5871) * ((_e5873 * _e5874) * _e5876)));
                                let _e5881 = fresnel;
                                let _e5883 = base;
                                let _e5886 = fresnel;
                                let _e5889 = metal;
                                specular_colour = mix(vec3(_e5881), (_e5883 * mix(0.5f, 1f, _e5886)), vec3(_e5889));
                                let _e5895 = gloss;
                                let _e5896 = gloss;
                                env_gain = mix(0.12f, 1f, (_e5895 * _e5896));
                                let _e5900 = klass;
                                if (_e5900 == kInterior) {
                                    {
                                        let _e5902 = submat;
                                        if (_e5902 == 23u) {
                                            local_156 = 0f;
                                        } else {
                                            let _e5906 = submat;
                                            if (_e5906 == 19u) {
                                                local_155 = 0.18f;
                                            } else {
                                                let _e5910 = submat;
                                                if (_e5910 == 5u) {
                                                    local_154 = 0.1f;
                                                } else {
                                                    local_154 = 0.02f;
                                                }
                                                let _e5916 = local_154;
                                                local_155 = _e5916;
                                            }
                                            let _e5918 = local_155;
                                            local_156 = _e5918;
                                        }
                                        let _e5920 = local_156;
                                        env_gain = _e5920;
                                    }
                                } else {
                                    let _e5921 = klass;
                                    let _e5923 = submat;
                                    if ((_e5921 == kChrome) && (_e5923 == 24u)) {
                                        {
                                            env_gain = 0.3f;
                                        }
                                    } else {
                                        let _e5928 = is_matte_paint;
                                        let _e5929 = kIsInstPass;
                                        let _e5932 = flags;
                                        if ((_e5928 && !(_e5929)) && ((_e5932 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e5937 = frame;
                                                env_gain = clamp((_e5937.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                            }
                                        }
                                    }
                                }
                                let _e5945 = r;
                                let _e5947 = gloss;
                                let _e5951 = env(_e5945, ((1f - _e5947) * 6f));
                                let _e5952 = frame;
                                let _e5956 = occ_refl;
                                let _e5958 = env_gain;
                                reflection_1 = (((_e5951 * _e5952.reflect_tint.xyz) * _e5956) * _e5958);
                                let _e5963 = gloss;
                                spec_exp = mix(8f, 400f, _e5963);
                                let _e5966 = gloss;
                                spec_gain = _e5966;
                                let _e5968 = klass;
                                if (_e5968 == kInterior) {
                                    {
                                        let _e5970 = submat;
                                        if (_e5970 == 23u) {
                                            {
                                                spec_gain = 0f;
                                            }
                                        } else {
                                            let _e5974 = submat;
                                            let _e5977 = submat;
                                            if ((_e5974 == 5u) || (_e5977 == 19u)) {
                                                {
                                                    let _e5983 = gloss;
                                                    spec_exp = mix(16f, 120f, _e5983);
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
                                    let _e5987 = is_matte_paint;
                                    let _e5988 = kIsInstPass;
                                    let _e5991 = flags;
                                    if ((_e5987 && !(_e5988)) && ((_e5991 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e5996 = frame;
                                            spec_exp = clamp(_e5996.paint_shader_b.y, 4f, 64f);
                                            let _e6002 = frame;
                                            spec_gain = clamp((_e6002.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                        }
                                    }
                                }
                                let _e6010 = nh_3;
                                let _e6011 = spec_exp;
                                let _e6012 = safe_spec_pow(_e6010, _e6011);
                                spec_pow_v = f32(_e6012);
                                let _e6015 = frame;
                                if (kDriveMode || (_e6015.drive.w > 0.5f)) {
                                    let _e6021 = direct_col;
                                    let _e6022 = spec_pow_v;
                                    let _e6024 = spec_exp;
                                    let _e6032 = ndl;
                                    let _e6034 = lit_2;
                                    let _e6036 = spec_gain;
                                    let _e6038 = dyn_spec_std;
                                    let _e6039 = klass;
                                    if (_e6039 == kInterior) {
                                        let _e6041 = spec_gain;
                                        local_157 = _e6041;
                                    } else {
                                        local_157 = 1f;
                                    }
                                    let _e6044 = local_157;
                                    local_158 = ((((((_e6021 * _e6022) * min(((_e6024 + 8f) * 0.04f), 12f)) * _e6032) * _e6034) * _e6036) + (_e6038 * _e6044));
                                } else {
                                    let _e6047 = spec_pow_v;
                                    let _e6048 = direct_col;
                                    let _e6050 = spec_gain;
                                    local_158 = ((_e6047 * _e6048) * _e6050);
                                }
                                let _e6053 = local_158;
                                highlight = _e6053;
                                let _e6055 = base;
                                let _e6057 = metal;
                                let _e6060 = diffuse_light;
                                let _e6062 = specular_colour;
                                let _e6063 = reflection_1;
                                let _e6064 = highlight;
                                let _e6068 = emissive;
                                colour_2 = ((((_e6055 * (1f - _e6057)) * _e6060) + (_e6062 * (_e6063 + _e6064))) + _e6068);
                                let _e6070 = kAllowOpaqueMats;
                                let _e6071 = klass;
                                if (_e6070 && (_e6071 == kTyre)) {
                                    {
                                        let _e6074 = nh_3;
                                        let _e6075 = nh_3;
                                        nh2_ = (_e6074 * _e6075);
                                        let _e6078 = nh2_;
                                        let _e6079 = nh2_;
                                        let _e6081 = nh_3;
                                        let _e6085 = ndl;
                                        let _e6087 = lit_2;
                                        rubber_spec = (((((_e6078 * _e6079) * _e6081) * 0.16f) * _e6085) * _e6087);
                                        let _e6090 = omv_std2_;
                                        let _e6091 = omv_std;
                                        rubber_rim = ((_e6090 * _e6091) * 0.06f);
                                        let _e6096 = colour_2;
                                        let _e6097 = direct_col;
                                        let _e6098 = rubber_spec;
                                        let _e6100 = n_6;
                                        let _e6102 = env(_e6100, 5f);
                                        let _e6103 = rubber_rim;
                                        let _e6105 = occlusion;
                                        colour_2 = (_e6096 + ((_e6097 * _e6098) + ((_e6102 * _e6103) * _e6105)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e6109 = frame;
            let _e6117 = flags;
            if ((kDriveMode || (_e6109.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e6117 & kFlagMirror) == 0u))) {
                {
                    let _e6123 = kIsGlassAdd;
                    let _e6124 = klass;
                    let _e6126 = flags;
                    let _e6131 = submat;
                    is_add_pass = (_e6123 || (((_e6124 == kGlass) && ((_e6126 & kFlagCover) != 0u)) && (_e6131 == 8u)));
                    let _e6137 = is_add_pass;
                    let _e6139 = klass;
                    let _e6141 = is_fading_spoke;
                    if (!(_e6137) && ((_e6139 == kGlass) || _e6141)) {
                        let _e6144 = alpha_2;
                        local_159 = _e6144;
                    } else {
                        local_159 = 1f;
                    }
                    let _e6147 = local_159;
                    haze_alpha = _e6147;
                    let _e6149 = colour_2;
                    let _e6150 = eye_dist;
                    let _e6151 = view;
                    let _e6153 = up_3;
                    let _e6154 = key;
                    let _e6155 = haze_alpha;
                    let _e6156 = is_add_pass;
                    let _e6157 = apply_car_haze_dir(_e6149, _e6150, -(_e6151), _e6153, _e6154, _e6155, _e6156);
                    colour_2 = _e6157;
                }
            }
            let _e6158 = colour_2;
            let _e6159 = frame;
            colour_2 = (_e6158 * _e6159.options.x);
            let _e6163 = alpha_2;
            out_a = _e6163;
            let _e6167 = kIsGlassAdd;
            let _e6169 = flags;
            let _e6173 = is_fading_spoke;
            let _e6175 = klass;
            let _e6177 = submat;
            if (!(_e6167) && ((((_e6169 & kFlagBlurRim) != 0u) || _e6173) || ((_e6175 == kGlass) && (_e6177 == 6u)))) {
                {
                    post_premul = true;
                    let _e6184 = alpha_2;
                    out_a = _e6184;
                }
            } else {
                let _e6186 = kAllowOpaqueMats;
                let _e6188 = klass;
                let _e6191 = flags;
                let _e6198 = flags;
                if (((((kLinearOut && kEnableSsr) && _e6186) && (_e6188 != kGlass)) && ((_e6191 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e6198 & kFlagMirror) == 0u))) {
                    {
                        let _e6204 = is_clearcoat;
                        if _e6204 {
                            {
                                let _e6206 = coat_mask;
                                out_a = clamp((0.52f * _e6206), 0f, 0.58f);
                            }
                        } else {
                            let _e6211 = klass;
                            let _e6213 = submat;
                            if ((_e6211 == kChrome) && (_e6213 != 24u)) {
                                {
                                    out_a = 0.95f;
                                }
                            } else {
                                let _e6218 = klass;
                                if (_e6218 == kRim) {
                                    {
                                        let _e6220 = submat;
                                        if (_e6220 == 1u) {
                                            local_161 = 0.85f;
                                        } else {
                                            let _e6224 = submat;
                                            let _e6227 = submat;
                                            if ((_e6224 == 2u) || (_e6227 == 14u)) {
                                                local_160 = 0f;
                                            } else {
                                                local_160 = 0.45f;
                                            }
                                            let _e6234 = local_160;
                                            local_161 = _e6234;
                                        }
                                        let _e6236 = local_161;
                                        out_a = _e6236;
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
            let _e6238 = colour_2;
            let _e6239 = out_rgb(_e6238);
            encoded_rgb = _e6239;
            let _e6241 = post_premul;
            if _e6241 {
                let _e6242 = encoded_rgb;
                let _e6243 = out_a;
                encoded_rgb = (_e6242 * _e6243);
            }
            let _e6245 = encoded_rgb;
            let _e6246 = out_a;
            out_color = vec4<f32>(_e6245.x, _e6245.y, _e6245.z, _e6246);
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
