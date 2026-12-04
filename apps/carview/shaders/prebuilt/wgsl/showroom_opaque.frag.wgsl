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
    var local_78: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_79: f32;
    var local_80: f32;
    var local_81: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_82: f32;
    var local_83: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var gauge_night_atten: f32;
    var local_84: f32;
    var needle_emit: f32;
    var local_85: f32;
    var local_86: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_87: f32;
    var mfd_gain: f32;
    var local_88: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_89: vec3<f32>;
    var mark: vec3<f32>;
    var local_90: f32;
    var dial_emit: f32;
    var local_91: f32;
    var local_92: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_93: vec3<f32>;
    var tyre_dirt_amt: f32 = 0f;
    var td_bits: u32;
    var local_94: f32;
    var mud_n: f32;
    var mud: f32;
    var local_95: vec3<f32>;
    var local_96: vec3<f32>;
    var local_97: vec3<f32>;
    var local_98: vec3<f32>;
    var local_99: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_100: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var local_101: vec3<f32>;
    var rim_paint: vec3<f32>;
    var wblur: f32;
    var duv_1: vec2<f32>;
    var acc: vec3<f32>;
    var span: f32;
    var k_1: i32 = -3i;
    var a_3: f32;
    var ca: f32;
    var sa: f32;
    var ruv: vec2<f32>;
    var s0_1: vec4<f32>;
    var local_102: f32;
    var wblur_1: f32;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_4: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_103: vec3<f32>;
    var local_104: vec3<f32>;
    var local_105: vec3<f32>;
    var ao: vec3<f32>;
    var local_106: vec3<f32>;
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
    var local_107: f32;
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
    var local_108: vec3<f32>;
    var local_109: vec3<f32>;
    var local_110: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_111: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_112: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_113: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_114: f32;
    var shadow_scale: f32;
    var local_115: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_116: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var local_117: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_118: f32;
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
    var local_119: i32;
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
    var local_120: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo_3: f32 = 0.338f;
    var u_hi_3: f32 = 0.662f;
    var mir_mode: u32;
    var u_loc: f32 = 0.5f;
    var v_loc: f32 = 0.5f;
    var muv_3: vec2<f32>;
    var local_121: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_122: vec2<f32>;
    var local_123: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_124: f32;
    var p_fidx: f32;
    var local_125: f32;
    var p_fscl: f32;
    var local_126: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_127: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_128: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_129: vec4<f32>;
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
    var local_130: vec3<f32>;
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
    var local_131: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_132: f32;
    var rear_h: f32;
    var local_133: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_134: f32;
    var local_135: f32;
    var local_136: f32;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_137: f32;
    var local_138: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_139: f32;
    var local_140: f32;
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
                    let _e711 = t1_;
                    base = _e711.xyz;
                }
            }
            let _e713 = kAllowOpaqueMats;
            let _e714 = klass;
            if (_e713 && (_e714 == kPaint)) {
                {
                    let _e717 = draw_tint;
                    paint_col = _e717.xyz;
                    let _e720 = kIsInstPass;
                    let _e721 = flags;
                    is_inst_paint = (_e720 || ((_e721 & kFlagInstanced) != 0u));
                    let _e727 = is_inst_paint;
                    let _e729 = v_instance_1;
                    let _e733 = global.car_instances[_e729].lamp_rgb[0];
                    if (_e727 && (_e733.w > 0.5f)) {
                        {
                            let _e739 = v_instance_1;
                            let _e743 = global.car_instances[_e739].lamp_rgb[0];
                            paint_col = _e743.xyz;
                        }
                    }
                    let _e745 = is_inst_paint;
                    if _e745 {
                        let _e746 = v_instance_1;
                        let _e748 = global.car_instances[_e746];
                        local_57 = _e748.stripe.w;
                    } else {
                        local_57 = 0f;
                    }
                    let _e753 = local_57;
                    inst_fin_enc = _e753;
                    let _e755 = kIsInstPass;
                    let _e757 = flags;
                    let _e762 = frame;
                    let _e770 = submat;
                    let _e774 = submat;
                    let _e778 = submat;
                    let _e783 = frame.region_finish[(_e778 - 1u)];
                    use_reg = ((((!(_e755) && (((_e757 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e762.drive.w < 0.5f)))) && (_e770 >= 1u)) && (_e774 <= 3u)) && (_e783.w > 0.5f));
                    let _e789 = use_reg;
                    if _e789 {
                        let _e790 = submat;
                        let _e795 = frame.region_finish[(_e790 - 1u)];
                        local_58 = _e795;
                    } else {
                        let _e796 = frame;
                        local_58 = _e796.paint_finish;
                    }
                    let _e799 = local_58;
                    reg_fin = _e799;
                    let _e801 = use_reg;
                    if _e801 {
                        let _e802 = submat;
                        let _e807 = frame.region_two_tone[(_e802 - 1u)];
                        local_59 = _e807;
                    } else {
                        let _e808 = frame;
                        local_59 = _e808.paint_two_tone;
                    }
                    let _e811 = local_59;
                    reg_tt = _e811;
                    let _e813 = kIsInstPass;
                    if _e813 {
                        let _e814 = inst_fin_enc;
                        if (_e814 > 0.5f) {
                            let _e817 = inst_fin_enc;
                            local_62 = (i32((_e817 + 0.5f)) - 1i);
                        } else {
                            let _e823 = draw;
                            if (_e823.params.w > 0.5f) {
                                let _e828 = draw;
                                local_61 = (i32((_e828.params.w + 0.5f)) - 1i);
                            } else {
                                let _e836 = flags;
                                if ((_e836 & kFlagMetallic) != 0u) {
                                    local_60 = 1i;
                                } else {
                                    local_60 = 0i;
                                }
                                let _e843 = local_60;
                                local_61 = _e843;
                            }
                            let _e845 = local_61;
                            local_62 = _e845;
                        }
                        let _e847 = local_62;
                        local_68 = _e847;
                    } else {
                        let _e848 = use_reg;
                        if _e848 {
                            let _e849 = reg_fin;
                            local_67 = i32((_e849.x + 0.5f));
                        } else {
                            let _e854 = draw;
                            if (_e854.params.w > 0.5f) {
                                let _e859 = draw;
                                local_66 = (i32((_e859.params.w + 0.5f)) - 1i);
                            } else {
                                let _e867 = flags;
                                let _e872 = frame;
                                if (((_e867 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e872.drive.w < 0.5f))) {
                                    let _e879 = frame;
                                    local_65 = i32((_e879.paint_finish.x + 0.5f));
                                } else {
                                    let _e885 = inst_fin_enc;
                                    if (_e885 > 0.5f) {
                                        let _e888 = inst_fin_enc;
                                        local_64 = (i32((_e888 + 0.5f)) - 1i);
                                    } else {
                                        let _e894 = flags;
                                        if ((_e894 & kFlagMetallic) != 0u) {
                                            local_63 = 1i;
                                        } else {
                                            local_63 = 0i;
                                        }
                                        let _e901 = local_63;
                                        local_64 = _e901;
                                    }
                                    let _e903 = local_64;
                                    local_65 = _e903;
                                }
                                let _e905 = local_65;
                                local_66 = _e905;
                            }
                            let _e907 = local_66;
                            local_67 = _e907;
                        }
                        let _e909 = local_67;
                        local_68 = _e909;
                    }
                    let _e911 = local_68;
                    finish = _e911;
                    let _e913 = draw_tint;
                    xml_paint_scale = clamp(_e913.w, 0.15f, 1.85f);
                    let _e919 = finish;
                    if (_e919 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e928 = finish;
                        if (_e928 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e932 = is_inst_paint;
                                let _e934 = use_reg;
                                use_matte_ubo = (!(_e932) && !(_e934));
                                let _e938 = use_matte_ubo;
                                if _e938 {
                                    let _e939 = frame;
                                    local_69 = clamp(_e939.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_69 = 1.32f;
                                }
                                let _e947 = local_69;
                                m_fidx = _e947;
                                let _e949 = use_matte_ubo;
                                if _e949 {
                                    let _e950 = frame;
                                    local_70 = clamp(_e950.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_70 = 0.3f;
                                }
                                let _e958 = local_70;
                                m_fscl = _e958;
                                let _e960 = use_matte_ubo;
                                if _e960 {
                                    let _e961 = frame;
                                    local_71 = clamp(_e961.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_71 = 0.25f;
                                }
                                let _e969 = local_71;
                                m_cube = _e969;
                                let _e971 = m_fidx;
                                let _e974 = m_fidx;
                                m_f0_ = ((_e971 - 1f) / (_e974 + 1f));
                                let _e979 = use_matte_ubo;
                                if _e979 {
                                    let _e980 = frame;
                                    local_72 = clamp(_e980.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_72 = 12f;
                                }
                                let _e988 = local_72;
                                m_p2_ = _e988;
                                metal = 0.04f;
                                let _e992 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e992) * 0.032f)), 0.14f, 0.42f);
                                let _e1000 = m_f0_;
                                let _e1001 = m_f0_;
                                let _e1003 = m_fscl;
                                let _e1007 = m_cube;
                                reflectivity = clamp(((((_e1000 * _e1001) * max(_e1003, 0.18f)) * max(_e1007, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1016 = kIsInstPass;
                            let _e1018 = finish;
                            if (!(_e1016) && (_e1018 == 3i)) {
                                {
                                    let _e1023 = nv;
                                    let _e1024 = nv;
                                    sin2_t = (max((1f - (_e1023 * _e1024)), 0f) / 2.4025f);
                                    let _e1035 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1035), 0f));
                                    let _e1041 = reg_fin;
                                    tt_scale = max(_e1041.y, 0.15f);
                                    let _e1046 = reg_fin;
                                    tt_bias = _e1046.z;
                                    let _e1049 = reg_tt;
                                    tt_pow = max(_e1049.w, 1f);
                                    let _e1055 = cos_t;
                                    let _e1057 = tt_pow;
                                    let _e1065 = tt_scale;
                                    let _e1070 = tt_bias;
                                    fres = clamp(((pow((1f - _e1055), clamp((_e1057 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1065 * 2.2f))) + _e1070), 0f, 1f);
                                    let _e1076 = paint_col;
                                    let _e1077 = reg_tt;
                                    let _e1079 = fres;
                                    paint_col = mix(_e1076, _e1077.xyz, vec3(_e1079));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1088 = finish;
                                if (_e1088 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1094 = kIsInstPass;
                                    let _e1096 = finish;
                                    if (!(_e1094) && (_e1096 == 5i)) {
                                        {
                                            let _e1100 = n_6;
                                            an_c = abs(_e1100);
                                            let _e1103 = an_c;
                                            let _e1105 = an_c;
                                            let _e1108 = an_c;
                                            let _e1110 = an_c;
                                            if ((_e1103.y >= _e1105.x) && (_e1108.y >= _e1110.z)) {
                                                let _e1114 = v_local_pos_1;
                                                local_74 = _e1114.xz;
                                            } else {
                                                let _e1116 = an_c;
                                                let _e1118 = an_c;
                                                if (_e1116.x >= _e1118.z) {
                                                    let _e1121 = v_local_pos_1;
                                                    local_73 = _e1121.zy;
                                                } else {
                                                    let _e1123 = v_local_pos_1;
                                                    local_73 = _e1123.xy;
                                                }
                                                let _e1126 = local_73;
                                                local_74 = _e1126;
                                            }
                                            let _e1128 = local_74;
                                            cuv = _e1128;
                                            let _e1130 = flags;
                                            if ((_e1130 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1134 = cuv;
                                                    cf_uv = (_e1134 * 12f);
                                                    let _e1138 = cf_uv;
                                                    let _e1139 = textureSample(slot1_tex, slot1_smp, _e1138);
                                                    cf_diff = _e1139.xyz;
                                                    let _e1142 = cf_uv;
                                                    let _e1143 = textureSample(normal_map_tex, normal_map_smp, _e1142);
                                                    cf_nm = (((_e1143.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1154 = cf_nm;
                                                    let _e1155 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1154, _e1155)), 0.04f));
                                                    let _e1162 = T_frame;
                                                    let _e1163 = cf_nm;
                                                    let _e1166 = B_frame;
                                                    let _e1167 = cf_nm;
                                                    let _e1171 = n_6;
                                                    let _e1172 = cf_nz;
                                                    n_6 = normalize((((_e1162 * _e1163.x) + (_e1166 * _e1167.y)) + (_e1171 * _e1172)));
                                                    let _e1176 = view;
                                                    let _e1178 = n_6;
                                                    r = reflect(-(_e1176), _e1178);
                                                    let _e1180 = n_6;
                                                    let _e1181 = view;
                                                    nv = clamp(dot(_e1180, _e1181), 0f, 1f);
                                                    let _e1186 = cf_diff;
                                                    let _e1189 = paint_col;
                                                    let _e1190 = cf_diff;
                                                    paint_col = mix((_e1186 * 0.65f), ((_e1189 * _e1190) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1197 = v_local_pos_1;
                                                    let _e1201 = v_local_pos_1;
                                                    wuv = ((_e1197.xz * 55f) + (_e1201.yy * 55f));
                                                    let _e1207 = wuv;
                                                    let _e1210 = wuv;
                                                    weave = (sin(_e1207.x) * cos(_e1210.y));
                                                    let _e1215 = paint_col;
                                                    let _e1218 = paint_col;
                                                    let _e1223 = weave;
                                                    paint_col = mix((_e1215 * 0.22f), (_e1218 * 0.52f), vec3((0.5f + (0.5f * _e1223))));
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
                                        let _e1234 = kAllowFullSpecial;
                                        let _e1235 = finish;
                                        if (_e1234 && (_e1235 == 6i)) {
                                            {
                                                let _e1239 = v_local_pos_1;
                                                let _e1243 = v_local_pos_1;
                                                let _e1247 = fbm((_e1243.xz * 6f));
                                                ring = sin((((_e1239.z * 16f) + (_e1247 * 4f)) * 3.14159f));
                                                let _e1255 = paint_col;
                                                let _e1258 = paint_col;
                                                let _e1263 = ring;
                                                paint_col = mix((_e1255 * 0.45f), (_e1258 * 1.05f), vec3((0.5f + (0.5f * _e1263))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1273 = kAllowFullSpecial;
                                            let _e1274 = finish;
                                            if (_e1273 && (_e1274 == 7i)) {
                                                {
                                                    let _e1278 = v_local_pos_1;
                                                    let _e1282 = v_local_pos_1;
                                                    let _e1288 = fbm(((_e1278.xz * 3.2f) + vec2((_e1282.y * 2.4f))));
                                                    c1_ = _e1288;
                                                    let _e1290 = v_local_pos_1;
                                                    let _e1294 = v_local_pos_1;
                                                    let _e1303 = fbm((((_e1290.xz * 5.8f) - vec2((_e1294.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1303;
                                                    let _e1305 = paint_col;
                                                    dark_c = (_e1305 * 0.3f);
                                                    let _e1309 = paint_col;
                                                    let _e1310 = reg_tt;
                                                    mid_c = mix(_e1309, _e1310.xyz, vec3(0.6f));
                                                    let _e1316 = c1_;
                                                    if (_e1316 < 0.42f) {
                                                        let _e1319 = dark_c;
                                                        local_76 = _e1319;
                                                    } else {
                                                        let _e1320 = c2_;
                                                        if (_e1320 > 0.56f) {
                                                            let _e1323 = mid_c;
                                                            local_75 = _e1323;
                                                        } else {
                                                            let _e1324 = paint_col;
                                                            local_75 = _e1324;
                                                        }
                                                        let _e1326 = local_75;
                                                        local_76 = _e1326;
                                                    }
                                                    let _e1328 = local_76;
                                                    paint_col = _e1328;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1335 = flags;
                                                    if ((_e1335 & kFlagMetallic) != 0u) {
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
                    let _e1342 = use_reg;
                    let _e1344 = finish;
                    let _e1347 = finish;
                    let _e1351 = finish;
                    if (!(_e1342) && (((_e1344 == 0i) || (_e1347 == 1i)) || (_e1351 == 2i))) {
                        {
                            let _e1356 = kIsInstPass;
                            let _e1358 = flags;
                            if (!(_e1356) && ((_e1358 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1363 = frame;
                                    m_scale = _e1363.paint_shader_d.y;
                                    let _e1367 = m_scale;
                                    if (_e1367 > 0.001f) {
                                        {
                                            let _e1370 = frame;
                                            m_pow = clamp(_e1370.paint_shader_c.w, 0.25f, 16f);
                                            let _e1377 = frame;
                                            m_bias = _e1377.paint_shader_d.x;
                                            let _e1382 = nv;
                                            let _e1384 = m_pow;
                                            let _e1386 = m_scale;
                                            let _e1388 = m_bias;
                                            m_t = clamp(((pow((1f - _e1382), _e1384) * _e1386) + _e1388), 0f, 1f);
                                            let _e1394 = paint_col;
                                            let _e1395 = frame;
                                            let _e1398 = m_t;
                                            let _e1400 = t0_;
                                            paint_col = mix(_e1394, _e1395.paint_shader_c.xyz, vec3((_e1398 * (1f - _e1400.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1406 = finish;
                                if (_e1406 == 1i) {
                                    {
                                        let _e1409 = paint_col;
                                        inst_flop = (_e1409 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1417 = nv;
                                        m_t_1 = clamp((pow((1f - _e1417), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1427 = paint_col;
                                        let _e1428 = inst_flop;
                                        let _e1429 = m_t_1;
                                        let _e1431 = t0_;
                                        paint_col = mix(_e1427, _e1428, vec3((_e1429 * (1f - _e1431.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1437 = flags;
                    if ((_e1437 & kFlagStripe) != 0u) {
                        let _e1441 = t0_;
                        let _e1443 = stripe_rgb;
                        local_77 = (_e1441.xyz * _e1443);
                    } else {
                        let _e1445 = t0_;
                        local_77 = _e1445.xyz;
                    }
                    let _e1448 = local_77;
                    texel = _e1448;
                    let _e1450 = paint_col;
                    let _e1451 = texel;
                    let _e1452 = t0_;
                    base = mix(_e1450, _e1451, vec3(_e1452.w));
                    let _e1456 = use_reg;
                    let _e1458 = draw;
                    let _e1464 = finish;
                    let _e1467 = finish;
                    let _e1471 = finish;
                    let _e1476 = xml_paint_scale;
                    if (((!(_e1456) && (_e1458.params.w <= 0.5f)) && (((_e1464 == 0i) || (_e1467 == 1i)) || (_e1471 == 2i))) && (abs((_e1476 - 1f)) > 0.01f)) {
                        {
                            let _e1483 = xml_paint_scale;
                            paint_scale = _e1483;
                        }
                    }
                    let _e1484 = paint_metallic;
                    let _e1486 = t0_;
                    paint_metallic = (_e1484 * (1f - _e1486.w));
                    let _e1490 = paint_scale;
                    let _e1492 = t0_;
                    paint_scale = mix(_e1490, 1f, _e1492.w);
                    let _e1495 = flags;
                    if ((_e1495 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1499 = t0_;
                            base = _e1499.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1503 = kIsInstPass;
                    if !(_e1503) {
                        {
                            let _e1505 = flags;
                            let _e1509 = frame;
                            if (((_e1505 & kFlagLivery) != 0u) && (_e1509.options.z > 1.5f)) {
                                {
                                    let _e1515 = v_uv0_1;
                                    let _e1516 = textureSample(livery_tex, livery_smp, _e1515);
                                    liv = _e1516;
                                    let _e1518 = liv;
                                    let _e1521 = t0_;
                                    mask_a = (_e1518.w * (1f - _e1521.w));
                                    let _e1526 = base;
                                    let _e1527 = liv;
                                    let _e1529 = mask_a;
                                    base = mix(_e1526, _e1527.xyz, vec3(_e1529));
                                    let _e1532 = paint_metallic;
                                    let _e1534 = mask_a;
                                    paint_metallic = (_e1532 * (1f - (_e1534 * 0.85f)));
                                    let _e1539 = paint_scale;
                                    let _e1541 = mask_a;
                                    paint_scale = mix(_e1539, 1f, _e1541);
                                    let _e1543 = metal;
                                    let _e1545 = mask_a;
                                    metal = mix(_e1543, 0.04f, (_e1545 * 0.85f));
                                    let _e1549 = gloss;
                                    let _e1551 = mask_a;
                                    gloss = mix(_e1549, 0.9f, (_e1551 * 0.75f));
                                }
                            } else {
                                let _e1555 = flags;
                                let _e1559 = frame;
                                if (((_e1555 & kFlagLivery) != 0u) && (_e1559.options.z > 0.5f)) {
                                    {
                                        let _e1565 = base;
                                        let _e1571 = v_uv0_1;
                                        let _e1572 = textureSample(livery_tex, livery_smp, _e1571);
                                        let _e1576 = t0_;
                                        base = mix(_e1565, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1572.x) * (1f - _e1576.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1582 = kAllowOpaqueMats;
                let _e1583 = klass;
                if (_e1582 && (_e1583 == kCaliper)) {
                    {
                        let _e1586 = draw_tint;
                        let _e1588 = t0_;
                        let _e1590 = t0_;
                        base = mix(_e1586.xyz, _e1588.xyz, vec3(_e1590.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1595 = kAllowOpaqueMats;
                    let _e1596 = klass;
                    if (_e1595 && (_e1596 == kLamp)) {
                        {
                            let _e1599 = flags;
                            if ((_e1599 & kFlagSlot1_) != 0u) {
                                let _e1603 = t1_;
                                local_78 = _e1603.xyz;
                            } else {
                                let _e1605 = t0_;
                                local_78 = _e1605.xyz;
                            }
                            let _e1608 = local_78;
                            base = _e1608;
                            reflectivity = 0.3f;
                            gloss = 0.85f;
                            metal = 0.5f;
                            let _e1614 = kIsInstPass;
                            let _e1616 = flags;
                            if (!(_e1614) && ((_e1616 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1621 = v_local_pos_1;
                                    is_front = (_e1621.z < 0f);
                                    let _e1626 = v_local_pos_1;
                                    is_left = (_e1626.x < 0f);
                                    let _e1631 = is_front;
                                    if _e1631 {
                                        let _e1632 = is_left;
                                        if _e1632 {
                                            let _e1633 = frame;
                                            local_79 = _e1633.damage_corners.x;
                                        } else {
                                            let _e1636 = frame;
                                            local_79 = _e1636.damage_corners.y;
                                        }
                                        let _e1640 = local_79;
                                        local_81 = _e1640;
                                    } else {
                                        let _e1641 = is_left;
                                        if _e1641 {
                                            let _e1642 = frame;
                                            local_80 = _e1642.damage_corners.z;
                                        } else {
                                            let _e1645 = frame;
                                            local_80 = _e1645.damage_corners.w;
                                        }
                                        let _e1649 = local_80;
                                        local_81 = _e1649;
                                    }
                                    let _e1651 = local_81;
                                    corner_dmg = _e1651;
                                    let _e1653 = corner_dmg;
                                    let _e1656 = frame;
                                    if ((_e1653 <= 0.001f) && (_e1656.damage_dirt.w > 0.01f)) {
                                        {
                                            let _e1664 = v_local_pos_1;
                                            let _e1668 = frame;
                                            lf = (smoothstep(0.55f, 1.75f, -(_e1664.z)) * _e1668.damage_zones.x);
                                            let _e1675 = v_local_pos_1;
                                            let _e1678 = frame;
                                            lr = (smoothstep(0.55f, 1.75f, _e1675.z) * _e1678.damage_zones.y);
                                            let _e1685 = v_local_pos_1;
                                            let _e1689 = frame;
                                            ll = (smoothstep(0.35f, 0.88f, -(_e1685.x)) * _e1689.damage_zones.z);
                                            let _e1696 = v_local_pos_1;
                                            let _e1699 = frame;
                                            lri = (smoothstep(0.35f, 0.88f, _e1696.x) * _e1699.damage_zones.w);
                                            let _e1704 = lf;
                                            let _e1705 = lr;
                                            let _e1709 = ll;
                                            let _e1710 = lri;
                                            let _e1718 = frame;
                                            corner_dmg = (clamp(((max(_e1704, _e1705) * 0.72f) + (max(_e1709, _e1710) * 0.35f)), 0f, 1f) * _e1718.damage_dirt.w);
                                        }
                                    }
                                    let _e1722 = corner_dmg;
                                    if (_e1722 >= 0.45f) {
                                        {
                                            let _e1727 = corner_dmg;
                                            shatter = smoothstep(0.45f, 0.78f, _e1727);
                                            lamp_alive = 0f;
                                            let _e1731 = base;
                                            let _e1734 = shatter;
                                            base = (_e1731 * mix(0.55f, 0.25f, _e1734));
                                            let _e1737 = gloss;
                                            let _e1740 = shatter;
                                            gloss = (_e1737 * mix(0.45f, 0.18f, _e1740));
                                        }
                                    } else {
                                        let _e1743 = corner_dmg;
                                        if (_e1743 > 0.22f) {
                                            {
                                                let _e1750 = corner_dmg;
                                                lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e1750));
                                            }
                                        }
                                    }
                                }
                            }
                            let _e1753 = flags;
                            if ((_e1753 & kFlagLampEmissive) != 0u) {
                                {
                                    let _e1757 = base;
                                    let _e1759 = base;
                                    let _e1761 = base;
                                    peak = max(_e1757.x, max(_e1759.y, _e1761.z));
                                    let _e1770 = peak;
                                    lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e1770));
                                    let _e1776 = nv;
                                    ang = (0.65f + (0.35f * pow(_e1776, 0.85f)));
                                    let _e1782 = draw_tint;
                                    let _e1784 = lens_detail;
                                    let _e1786 = ang;
                                    if kLinearOut {
                                        local_82 = 1.85f;
                                    } else {
                                        local_82 = 0.95f;
                                    }
                                    let _e1791 = local_82;
                                    let _e1793 = lamp_alive;
                                    emissive = ((((_e1782.xyz * _e1784) * _e1786) * _e1791) * _e1793);
                                }
                            }
                        }
                    } else {
                        let _e1795 = kAllowOpaqueMats;
                        let _e1796 = klass;
                        let _e1798 = kAllowFullSpecial;
                        let _e1799 = klass;
                        if (_e1795 && ((_e1796 == kInterior) || (_e1798 && (_e1799 == kGauge)))) {
                            {
                                let _e1804 = flags;
                                if ((_e1804 & kFlagSlot1_) != 0u) {
                                    let _e1808 = t1_;
                                    local_83 = _e1808.xyz;
                                } else {
                                    let _e1810 = t0_;
                                    local_83 = _e1810.xyz;
                                }
                                let _e1813 = local_83;
                                base = _e1813;
                                let _e1814 = frame;
                                head_amt = clamp(_e1814.cockpit_mfd_ext.w, 0f, 1f);
                                let _e1821 = frame;
                                gauge_scale = clamp((_e1821.paint_shader_d.w / 3f), 0f, 3f);
                                let _e1832 = frame;
                                let _e1835 = frame;
                                gauge_night_atten = mix(1f, 0.12f, clamp(max(_e1832.sky_color.w, _e1835.ground_color.w), 0f, 1f));
                                let _e1844 = kAllowFullSpecial;
                                let _e1845 = submat;
                                if (_e1844 && (_e1845 == 15u)) {
                                    {
                                        let _e1853 = base;
                                        base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e1853, vec3(0.25f));
                                        let _e1857 = flags;
                                        if ((_e1857 & kFlagLampEmissive) != 0u) {
                                            let _e1861 = draw_tint;
                                            let _e1863 = draw_tint;
                                            let _e1865 = draw_tint;
                                            local_84 = (max(_e1861.x, max(_e1863.y, _e1865.z)) * 0.35f);
                                        } else {
                                            let _e1871 = head_amt;
                                            let _e1872 = gauge_scale;
                                            local_84 = (_e1871 * _e1872);
                                        }
                                        let _e1875 = local_84;
                                        needle_emit = _e1875;
                                        let _e1881 = needle_emit;
                                        if kLinearOut {
                                            local_85 = 0.85f;
                                        } else {
                                            local_85 = 0.65f;
                                        }
                                        let _e1886 = local_85;
                                        let _e1888 = gauge_night_atten;
                                        emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e1881) * _e1886) * _e1888);
                                        gloss = 0.35f;
                                    }
                                } else {
                                    let _e1891 = kAllowFullSpecial;
                                    let _e1892 = submat;
                                    if (_e1891 && (_e1892 == 16u)) {
                                        {
                                            let _e1896 = draw;
                                            let _e1901 = draw;
                                            if ((_e1896.uv1_.y > 0.01f) && (_e1901.uv1_.w > 0.01f)) {
                                                let _e1907 = v_local_pos_1;
                                                let _e1909 = draw;
                                                let _e1913 = draw;
                                                local_86 = clamp(((_e1907.xy - _e1909.uv1_.xz) * _e1913.uv1_.yw), vec2(0f), vec2(1f));
                                            } else {
                                                let _e1922 = v_uv0_1;
                                                local_86 = clamp(_e1922, vec2(0f), vec2(1f));
                                            }
                                            let _e1929 = local_86;
                                            muv_2 = _e1929;
                                            let _e1931 = muv_2;
                                            let _e1932 = eval_cockpit_mfd(_e1931);
                                            mfd_lit = _e1932;
                                            let _e1938 = mfd_lit;
                                            base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e1938 * 0.15f));
                                            if kLinearOut {
                                                local_87 = 0.72f;
                                            } else {
                                                local_87 = 0.65f;
                                            }
                                            let _e1945 = local_87;
                                            let _e1946 = gauge_night_atten;
                                            mfd_gain = (_e1945 * _e1946);
                                            let _e1949 = mfd_lit;
                                            let _e1950 = mfd_gain;
                                            emissive = (_e1949 * _e1950);
                                            gloss = 0.88f;
                                            reflectivity = 0.06f;
                                        }
                                    } else {
                                        let _e1954 = kAllowFullSpecial;
                                        let _e1955 = submat;
                                        if (_e1954 && (_e1955 == 17u)) {
                                            {
                                                let _e1959 = flags;
                                                if ((_e1959 & kFlagNoSlot0_) == 0u) {
                                                    let _e1963 = t0_;
                                                    local_88 = (_e1963.xyz * 0.35f);
                                                } else {
                                                    local_88 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                }
                                                let _e1972 = local_88;
                                                dial_bg = _e1972;
                                                let _e1974 = flags;
                                                if ((_e1974 & kFlagSlot1_) != 0u) {
                                                    let _e1978 = t1_;
                                                    local_89 = _e1978.xyz;
                                                } else {
                                                    local_89 = vec3(0f);
                                                }
                                                let _e1983 = local_89;
                                                mark = _e1983;
                                                let _e1985 = dial_bg;
                                                let _e1986 = mark;
                                                base = max(_e1985, (_e1986 * 0.58f));
                                                let _e1990 = flags;
                                                if ((_e1990 & kFlagLampEmissive) != 0u) {
                                                    let _e1994 = draw_tint;
                                                    let _e1996 = draw_tint;
                                                    let _e1998 = draw_tint;
                                                    local_90 = (max(_e1994.x, max(_e1996.y, _e1998.z)) * 0.38f);
                                                } else {
                                                    let _e2004 = head_amt;
                                                    let _e2005 = gauge_scale;
                                                    local_90 = (_e2004 * _e2005);
                                                }
                                                let _e2008 = local_90;
                                                dial_emit = _e2008;
                                                let _e2010 = mark;
                                                let _e2011 = dial_emit;
                                                if kLinearOut {
                                                    local_91 = 1.15f;
                                                } else {
                                                    local_91 = 0.9f;
                                                }
                                                let _e2016 = local_91;
                                                let _e2018 = gauge_night_atten;
                                                emissive = (((_e2010 * _e2011) * _e2016) * _e2018);
                                                gloss = 0.32f;
                                            }
                                        } else {
                                            let _e2021 = kAllowFullSpecial;
                                            let _e2023 = klass;
                                            if (!(_e2021) || (_e2023 == kInterior)) {
                                                {
                                                    let _e2026 = flags;
                                                    if ((_e2026 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2030 = t1_;
                                                            let _e2032 = draw_tint;
                                                            base = (_e2030.xyz * _e2032.xyz);
                                                        }
                                                    } else {
                                                        {
                                                            let _e2035 = submat;
                                                            if (_e2035 == 5u) {
                                                                local_92 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                            } else {
                                                                local_92 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                            }
                                                            let _e2047 = local_92;
                                                            fallback_col = _e2047;
                                                            let _e2049 = fallback_col;
                                                            let _e2050 = draw_tint;
                                                            base = (_e2049 * _e2050.xyz);
                                                        }
                                                    }
                                                    let _e2053 = submat;
                                                    if (_e2053 == 5u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.4f;
                                                            reflectivity = 0.08f;
                                                        }
                                                    } else {
                                                        let _e2059 = submat;
                                                        if (_e2059 == 19u) {
                                                            {
                                                                gloss = 0.62f;
                                                                reflectivity = 0.05f;
                                                            }
                                                        } else {
                                                            let _e2064 = submat;
                                                            if (_e2064 == 23u) {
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
                                                    let _e2071 = flags;
                                                    if ((_e2071 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2077 = t1_;
                                                            surround_a = smoothstep(0.15f, 0.55f, _e2077.w);
                                                            let _e2083 = t1_;
                                                            let _e2085 = t1_;
                                                            let _e2093 = t1_;
                                                            let _e2099 = t1_;
                                                            mint_excess = ((smoothstep(0.04f, 0.16f, (_e2083.y - (_e2085.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2093.y)) * smoothstep(0.08f, 0.22f, _e2099.z));
                                                            let _e2104 = surround_a;
                                                            let _e2106 = mint_excess;
                                                            keep_dial = (_e2104 * (1f - (_e2106 * 0.94f)));
                                                            let _e2116 = base;
                                                            let _e2117 = keep_dial;
                                                            base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2116, vec3(_e2117));
                                                            let _e2120 = flags;
                                                            if ((_e2120 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2124 = base;
                                                                    let _e2125 = draw_tint;
                                                                    let _e2128 = keep_dial;
                                                                    let _e2130 = gauge_night_atten;
                                                                    emissive = (((_e2124 * _e2125.xyz) * _e2128) * _e2130);
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        let _e2132 = flags;
                                                        if ((_e2132 & kFlagLampEmissive) != 0u) {
                                                            {
                                                                let _e2136 = base;
                                                                let _e2137 = draw_tint;
                                                                let _e2140 = gauge_night_atten;
                                                                emissive = ((_e2136 * _e2137.xyz) * _e2140);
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
                            let _e2143 = kAllowOpaqueMats;
                            let _e2144 = klass;
                            if (_e2143 && (_e2144 == kTyre)) {
                                {
                                    let _e2147 = flags;
                                    if ((_e2147 & kFlagSlot1_) != 0u) {
                                        let _e2151 = t1_;
                                        local_93 = _e2151.xyz;
                                    } else {
                                        local_93 = vec3(0.035f);
                                    }
                                    let _e2156 = local_93;
                                    base = _e2156;
                                    let _e2159 = kIsInstPass;
                                    let _e2161 = flags;
                                    if (!(_e2159) && ((_e2161 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e2166 = frame;
                                            tyre_dirt_amt = _e2166.damage_dirt.y;
                                        }
                                    } else {
                                        let _e2169 = kIsInstPass;
                                        let _e2170 = flags;
                                        if (_e2169 || ((_e2170 & kFlagInstanced) != 0u)) {
                                            {
                                                let _e2175 = v_instance_1;
                                                let _e2177 = global.car_instances[_e2175];
                                                td_bits = u32(round(max(_e2177.pad.w, 0f)));
                                                let _e2185 = td_bits;
                                                tyre_dirt_amt = (f32(((_e2185 >> 8u) & 255u)) * 0.003921569f);
                                            }
                                        }
                                    }
                                    let _e2195 = tyre_dirt_amt;
                                    if (_e2195 > 0.01f) {
                                        {
                                            let _e2198 = kIsPlayerDrive;
                                            let _e2199 = kIsInstPass;
                                            if (_e2198 || _e2199) {
                                                let _e2203 = v_local_pos_1;
                                                let _e2207 = v_local_pos_1;
                                                let _e2214 = v_local_pos_1;
                                                local_94 = (0.5f + ((0.5f * sin(((_e2203.y * 34f) + (_e2207.z * 29f)))) * cos((_e2214.x * 23f))));
                                            } else {
                                                let _e2221 = v_local_pos_1;
                                                let _e2225 = v_local_pos_1;
                                                let _e2229 = v_local_pos_1;
                                                let _e2236 = fbm(((_e2221.yz * 18f) + vec2<f32>((_e2225.x * 14f), (-(_e2229.x) * 11f))));
                                                local_94 = _e2236;
                                            }
                                            let _e2238 = local_94;
                                            mud_n = _e2238;
                                            let _e2240 = tyre_dirt_amt;
                                            let _e2243 = mud_n;
                                            mud = clamp((_e2240 * (0.55f + (0.65f * _e2243))), 0f, 0.88f);
                                            let _e2251 = base;
                                            let _e2256 = mud;
                                            base = mix(_e2251, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2256));
                                        }
                                    }
                                    reflectivity = 0.035f;
                                    gloss = 0.18f;
                                }
                            } else {
                                let _e2261 = kAllowOpaqueMats;
                                let _e2262 = kIsGlassBlend;
                                let _e2264 = klass;
                                if ((_e2261 || _e2262) && (_e2264 == kRim)) {
                                    {
                                        let _e2267 = submat;
                                        if (_e2267 == 1u) {
                                            local_99 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                        } else {
                                            let _e2274 = submat;
                                            if (_e2274 == 2u) {
                                                local_98 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                            } else {
                                                let _e2281 = submat;
                                                let _e2284 = submat;
                                                if ((_e2281 == 3u) || (_e2284 == 13u)) {
                                                    local_97 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                } else {
                                                    let _e2292 = submat;
                                                    if (_e2292 == 14u) {
                                                        local_96 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                    } else {
                                                        let _e2299 = submat;
                                                        if (_e2299 == 4u) {
                                                            local_95 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                        } else {
                                                            local_95 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                        }
                                                        let _e2311 = local_95;
                                                        local_96 = _e2311;
                                                    }
                                                    let _e2313 = local_96;
                                                    local_97 = _e2313;
                                                }
                                                let _e2315 = local_97;
                                                local_98 = _e2315;
                                            }
                                            let _e2317 = local_98;
                                            local_99 = _e2317;
                                        }
                                        let _e2319 = local_99;
                                        rim_default = _e2319;
                                        let _e2321 = kIsInstPass;
                                        let _e2323 = frame;
                                        let _e2329 = flags;
                                        if ((!(_e2321) && (_e2323.rim_shader.w > 0.5f)) && ((_e2329 & kFlagInstanced) == 0u)) {
                                            let _e2334 = frame;
                                            local_100 = _e2334.rim_tint_dirt.xyz;
                                        } else {
                                            local_100 = vec3(1f);
                                        }
                                        let _e2340 = local_100;
                                        rim_xml_tint = _e2340;
                                        let _e2342 = submat;
                                        let _e2345 = submat;
                                        let _e2349 = submat;
                                        let _e2353 = submat;
                                        let _e2357 = submat;
                                        if (((((_e2342 == 2u) || (_e2345 == 3u)) || (_e2349 == 4u)) || (_e2353 == 13u)) || (_e2357 == 14u)) {
                                            let _e2361 = rim_default;
                                            local_101 = _e2361;
                                        } else {
                                            let _e2362 = rim_default;
                                            let _e2363 = draw_tint;
                                            let _e2366 = rim_xml_tint;
                                            local_101 = ((_e2362 * _e2363.xyz) * _e2366);
                                        }
                                        let _e2369 = local_101;
                                        rim_paint = _e2369;
                                        let _e2371 = draw;
                                        wblur = clamp(_e2371.params.w, 0f, 1f);
                                        let _e2378 = kAllowOpaqueMats;
                                        let _e2379 = kIsGlassBlend;
                                        if (_e2378 || _e2379) {
                                            {
                                                let _e2381 = flags;
                                                if ((_e2381 & kFlagNoSlot0_) == 0u) {
                                                    {
                                                        let _e2385 = rim_paint;
                                                        let _e2386 = t0_;
                                                        let _e2388 = t0_;
                                                        base = mix(_e2385, _e2386.xyz, vec3(_e2388.w));
                                                    }
                                                } else {
                                                    {
                                                        let _e2392 = rim_paint;
                                                        base = _e2392;
                                                    }
                                                }
                                                let _e2393 = kIsGlassBlend;
                                                let _e2394 = flags;
                                                let _e2399 = wblur;
                                                if ((_e2393 && ((_e2394 & kFlagHasBlurMesh) != 0u)) && (_e2399 > 0.35f)) {
                                                    {
                                                        let _e2406 = wblur;
                                                        alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2406)), 0f, 1f);
                                                        is_fading_spoke = true;
                                                    }
                                                }
                                                let _e2413 = kAllowOpaqueMats;
                                                let _e2416 = kIsInstPass;
                                                let _e2419 = flags;
                                                let _e2424 = wblur;
                                                let _e2428 = flags;
                                                if (((((_e2413 && !(kMobileFast)) && !(_e2416)) && ((_e2419 & kFlagHasBlurMesh) == 0u)) && (_e2424 > 0.01f)) && ((_e2428 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e2433 = v_uv0_1;
                                                        duv_1 = (_e2433 - vec2(0.5f));
                                                        let _e2438 = base;
                                                        acc = _e2438;
                                                        let _e2440 = wblur;
                                                        span = (_e2440 * 0.52f);
                                                        loop {
                                                            let _e2447 = k_1;
                                                            if !((_e2447 <= 3i)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e2454 = k_1;
                                                                if (_e2454 == 0i) {
                                                                    continue;
                                                                }
                                                                let _e2457 = k_1;
                                                                let _e2459 = span;
                                                                a_3 = (f32(_e2457) * (_e2459 / 3f));
                                                                let _e2464 = a_3;
                                                                ca = cos(_e2464);
                                                                let _e2467 = a_3;
                                                                sa = sin(_e2467);
                                                                let _e2472 = ca;
                                                                let _e2473 = duv_1;
                                                                let _e2476 = sa;
                                                                let _e2477 = duv_1;
                                                                let _e2481 = sa;
                                                                let _e2482 = duv_1;
                                                                let _e2485 = ca;
                                                                let _e2486 = duv_1;
                                                                ruv = (vec2(0.5f) + vec2<f32>(((_e2472 * _e2473.x) - (_e2476 * _e2477.y)), ((_e2481 * _e2482.x) + (_e2485 * _e2486.y))));
                                                                let _e2493 = ruv;
                                                                let _e2494 = textureSample(slot0_tex, slot0_smp, _e2493);
                                                                s0_1 = _e2494;
                                                                let _e2496 = acc;
                                                                let _e2497 = rim_paint;
                                                                let _e2498 = s0_1;
                                                                let _e2500 = s0_1;
                                                                acc = (_e2496 + mix(_e2497, _e2498.xyz, vec3(_e2500.w)));
                                                            }
                                                            continuing {
                                                                let _e2451 = k_1;
                                                                k_1 = (_e2451 + 1i);
                                                            }
                                                        }
                                                        let _e2505 = base;
                                                        let _e2506 = acc;
                                                        let _e2510 = wblur;
                                                        base = mix(_e2505, (_e2506 / vec3(7f)), vec3((_e2510 * 0.92f)));
                                                        let _e2515 = base;
                                                        let _e2516 = base;
                                                        let _e2525 = wblur;
                                                        base = mix(_e2515, (vec3(dot(_e2516, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2525 * 0.22f)));
                                                    }
                                                }
                                            }
                                        }
                                        let _e2530 = submat;
                                        if (_e2530 == 1u) {
                                            {
                                                metal = 0.94f;
                                                gloss = 0.96f;
                                                reflectivity = 0.72f;
                                            }
                                        } else {
                                            let _e2536 = submat;
                                            if (_e2536 == 2u) {
                                                {
                                                    metal = 0.12f;
                                                    gloss = 0.22f;
                                                    reflectivity = 0.03f;
                                                }
                                            } else {
                                                let _e2542 = submat;
                                                let _e2545 = submat;
                                                if ((_e2542 == 3u) || (_e2545 == 13u)) {
                                                    {
                                                        metal = 0.65f;
                                                        gloss = 0.52f;
                                                        reflectivity = 0.24f;
                                                    }
                                                } else {
                                                    let _e2552 = submat;
                                                    if (_e2552 == 14u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.24f;
                                                            reflectivity = 0.06f;
                                                        }
                                                    } else {
                                                        let _e2558 = submat;
                                                        if (_e2558 == 4u) {
                                                            {
                                                                metal = 0.72f;
                                                                gloss = 0.7f;
                                                                reflectivity = 0.35f;
                                                            }
                                                        } else {
                                                            {
                                                                let _e2566 = wblur;
                                                                gloss = mix(0.8f, 0.9f, _e2566);
                                                                metal = 0.66f;
                                                                let _e2569 = kIsInstPass;
                                                                let _e2571 = frame;
                                                                let _e2577 = flags;
                                                                if ((!(_e2569) && (_e2571.rim_shader.w > 0.5f)) && ((_e2577 & kFlagInstanced) == 0u)) {
                                                                    let _e2583 = frame;
                                                                    let _e2587 = frame;
                                                                    local_102 = clamp(((0.42f * _e2583.rim_shader.y) * _e2587.rim_shader.z), 0.08f, 0.9f);
                                                                } else {
                                                                    local_102 = 0.42f;
                                                                }
                                                                let _e2596 = local_102;
                                                                reflectivity = _e2596;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e2597 = kAllowOpaqueMats;
                                    let _e2598 = kIsGlassBlend;
                                    let _e2600 = klass;
                                    if ((_e2597 || _e2598) && (_e2600 == kChrome)) {
                                        {
                                            let _e2603 = draw;
                                            wblur_1 = clamp(_e2603.params.w, 0f, 1f);
                                            let _e2610 = kAllowOpaqueMats;
                                            let _e2611 = kIsGlassBlend;
                                            if (_e2610 || _e2611) {
                                                {
                                                    let _e2613 = kIsGlassBlend;
                                                    let _e2614 = flags;
                                                    let _e2619 = wblur_1;
                                                    if ((_e2613 && ((_e2614 & kFlagHasBlurMesh) != 0u)) && (_e2619 > 0.35f)) {
                                                        {
                                                            let _e2626 = wblur_1;
                                                            alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2626)), 0f, 1f);
                                                            is_fading_spoke = true;
                                                        }
                                                    }
                                                    let _e2633 = kAllowOpaqueMats;
                                                    let _e2636 = kIsInstPass;
                                                    let _e2639 = flags;
                                                    let _e2644 = wblur_1;
                                                    let _e2648 = flags;
                                                    if (((((_e2633 && !(kMobileFast)) && !(_e2636)) && ((_e2639 & kFlagHasBlurMesh) == 0u)) && (_e2644 > 0.01f)) && ((_e2648 & kFlagNoSlot0_) == 0u)) {
                                                        {
                                                            let _e2653 = v_uv0_1;
                                                            duv_2 = (_e2653 - vec2(0.5f));
                                                            let _e2658 = t0_;
                                                            acc_1 = _e2658.xyz;
                                                            let _e2661 = wblur_1;
                                                            span_1 = (_e2661 * 0.52f);
                                                            loop {
                                                                let _e2668 = k_2;
                                                                if !((_e2668 <= 3i)) {
                                                                    break;
                                                                }
                                                                {
                                                                    let _e2675 = k_2;
                                                                    if (_e2675 == 0i) {
                                                                        continue;
                                                                    }
                                                                    let _e2678 = k_2;
                                                                    let _e2680 = span_1;
                                                                    a_4 = (f32(_e2678) * (_e2680 / 3f));
                                                                    let _e2685 = a_4;
                                                                    ca_1 = cos(_e2685);
                                                                    let _e2688 = a_4;
                                                                    sa_1 = sin(_e2688);
                                                                    let _e2693 = ca_1;
                                                                    let _e2694 = duv_2;
                                                                    let _e2697 = sa_1;
                                                                    let _e2698 = duv_2;
                                                                    let _e2702 = sa_1;
                                                                    let _e2703 = duv_2;
                                                                    let _e2706 = ca_1;
                                                                    let _e2707 = duv_2;
                                                                    ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2693 * _e2694.x) - (_e2697 * _e2698.y)), ((_e2702 * _e2703.x) + (_e2706 * _e2707.y))));
                                                                    let _e2714 = acc_1;
                                                                    let _e2715 = ruv_1;
                                                                    let _e2716 = textureSample(slot0_tex, slot0_smp, _e2715);
                                                                    acc_1 = (_e2714 + _e2716.xyz);
                                                                }
                                                                continuing {
                                                                    let _e2672 = k_2;
                                                                    k_2 = (_e2672 + 1i);
                                                                }
                                                            }
                                                            let _e2719 = base;
                                                            let _e2720 = acc_1;
                                                            let _e2724 = wblur_1;
                                                            base = mix(_e2719, (_e2720 / vec3(7f)), vec3((_e2724 * 0.88f)));
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2729 = submat;
                                            if (_e2729 == 24u) {
                                                {
                                                    let _e2732 = flags;
                                                    if ((_e2732 & kFlagSlot1_) != 0u) {
                                                        let _e2736 = t1_;
                                                        local_103 = (_e2736.xyz * 0.55f);
                                                    } else {
                                                        local_103 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                    }
                                                    let _e2745 = local_103;
                                                    base = _e2745;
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
                                        let _e2752 = kAllowOpaqueMats;
                                        let _e2753 = klass;
                                        if (_e2752 && (_e2753 == kWorld)) {
                                            {
                                                let _e2756 = draw_tint;
                                                base = _e2756.xyz;
                                                reflectivity = 0.02f;
                                                gloss = 0.05f;
                                            }
                                        } else {
                                            let _e2760 = kAllowOpaqueMats;
                                            let _e2761 = klass;
                                            if (_e2760 && (_e2761 == kCarbon)) {
                                                {
                                                    let _e2764 = t0_;
                                                    let _e2766 = flags;
                                                    if ((_e2766 & kFlagSlot1_) != 0u) {
                                                        let _e2770 = t1_;
                                                        local_104 = _e2770.xyz;
                                                    } else {
                                                        local_104 = vec3(1f);
                                                    }
                                                    let _e2775 = local_104;
                                                    base = (_e2764.xyz * _e2775);
                                                    is_clearcoat = true;
                                                    coat_uses_smooth_normal = true;
                                                    paint_metallic = 0.12f;
                                                    paint_scale = 0.85f;
                                                    reflectivity = 0.06f;
                                                    gloss = 0.88f;
                                                }
                                            } else {
                                                let _e2783 = kAllowOpaqueMats;
                                                let _e2784 = klass;
                                                if (_e2783 && (_e2784 == kOpaque)) {
                                                    {
                                                        let _e2787 = flags;
                                                        if ((_e2787 & kFlagGrille) != 0u) {
                                                            {
                                                                gloss = 0.25f;
                                                                reflectivity = 0.04f;
                                                            }
                                                        } else {
                                                            let _e2793 = flags;
                                                            if ((_e2793 & kFlagFlat) != 0u) {
                                                                {
                                                                    gloss = 0.15f;
                                                                    reflectivity = 0.03f;
                                                                }
                                                            } else {
                                                                let _e2799 = submat;
                                                                if (_e2799 == 18u) {
                                                                    {
                                                                        let _e2802 = flags;
                                                                        if ((_e2802 & kFlagNoSlot0_) == 0u) {
                                                                            let _e2808 = t0_;
                                                                            local_105 = mix(vec3(0.35f), clamp(_e2808.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                        } else {
                                                                            local_105 = vec3(1f);
                                                                        }
                                                                        let _e2821 = local_105;
                                                                        ao = _e2821;
                                                                        let _e2823 = flags;
                                                                        if ((_e2823 & kFlagSlot1_) != 0u) {
                                                                            let _e2831 = t1_;
                                                                            local_106 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e2831.xyz * 0.35f), vec3(0.7f));
                                                                        } else {
                                                                            local_106 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                        }
                                                                        let _e2843 = local_106;
                                                                        uc = _e2843;
                                                                        let _e2845 = uc;
                                                                        let _e2846 = ao;
                                                                        base = (_e2845 * _e2846);
                                                                        gloss = 0.1f;
                                                                        reflectivity = 0.02f;
                                                                    }
                                                                } else {
                                                                    let _e2850 = flags;
                                                                    if ((_e2850 & kFlagNoSlot0_) != 0u) {
                                                                        {
                                                                            base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                            gloss = 0.15f;
                                                                            reflectivity = 0.025f;
                                                                        }
                                                                    } else {
                                                                        let _e2860 = t0_;
                                                                        let _e2864 = n_geom;
                                                                        if ((_e2860.w < 0.1f) && (_e2864.y < -0.45f)) {
                                                                            {
                                                                                let _e2876 = t0_;
                                                                                base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e2876.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e2889 = kAllowOpaqueMats;
            let _e2890 = klass;
            let _e2892 = klass;
            let _e2895 = klass;
            let _e2898 = klass;
            let _e2901 = klass;
            let _e2903 = flags;
            if (_e2889 && (((((_e2890 == kPaint) || (_e2892 == kOpaque)) || (_e2895 == kCarbon)) || (_e2898 == kRim)) || ((_e2901 == kLamp) && ((_e2903 & kFlagDamageMap) != 0u)))) {
                {
                    let _e2910 = kIsInstPass;
                    let _e2911 = flags;
                    inst_dd = (_e2910 || ((_e2911 & kFlagInstanced) != 0u));
                    let _e2917 = frame;
                    dmg_zones_v = _e2917.damage_zones;
                    let _e2920 = frame;
                    dmg_scratch_v = _e2920.damage_dirt.w;
                    let _e2924 = frame;
                    body_dirt_v = _e2924.damage_dirt.x;
                    let _e2928 = inst_dd;
                    if _e2928 {
                        {
                            let _e2929 = v_instance_1;
                            let _e2931 = global.car_instances[_e2929];
                            zbits = u32(round(max(_e2931.pad.y, 0f)));
                            let _e2939 = zbits;
                            let _e2943 = zbits;
                            let _e2949 = zbits;
                            let _e2955 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e2939 & 63u)), f32(((_e2943 >> 6u) & 63u)), f32(((_e2949 >> 12u) & 63u)), f32(((_e2955 >> 18u) & 63u))) * 0.015873017f);
                            let _e2966 = v_instance_1;
                            let _e2968 = global.car_instances[_e2966];
                            dmg_scratch_v = clamp(_e2968.pad.z, 0f, 1f);
                            let _e2974 = v_instance_1;
                            let _e2976 = global.car_instances[_e2974];
                            dbits = u32(round(max(_e2976.pad.w, 0f)));
                            let _e2984 = dbits;
                            body_dirt_v = (f32((_e2984 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e2994 = v_local_pos_1;
                    let _e2998 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e2994.z)) * _e2998.x);
                    let _e3004 = v_local_pos_1;
                    let _e3007 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3004.z) * _e3007.y);
                    let _e3013 = v_local_pos_1;
                    let _e3017 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3013.x)) * _e3017.z);
                    let _e3023 = v_local_pos_1;
                    let _e3026 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3023.x) * _e3026.w);
                    let _e3030 = z_front;
                    let _e3031 = z_rear;
                    let _e3033 = x_left;
                    let _e3034 = x_right;
                    local_dmg = clamp(max(max(_e3030, _e3031), max(_e3033, _e3034)), 0f, 1f);
                    let _e3041 = local_dmg;
                    let _e3044 = dmg_scratch_v;
                    if ((_e3041 > 0.02f) && (_e3044 > 0.01f)) {
                        {
                            let _e3048 = local_dmg;
                            let _e3049 = dmg_scratch_v;
                            dmg_amt = clamp((_e3048 * _e3049), 0f, 1f);
                            let _e3055 = kIsPlayerDrive;
                            let _e3057 = inst_dd;
                            if ((kMobileFast || _e3055) || _e3057) {
                                local_107 = 0.55f;
                            } else {
                                let _e3062 = v_local_pos_1;
                                let _e3066 = v_local_pos_1;
                                let _e3071 = v_local_pos_1;
                                let _e3076 = fbm(vec2<f32>(((_e3062.z * 7.5f) + (_e3066.x * 3f)), (_e3071.y * 22f)));
                                local_107 = smoothstep(0.48f, 0.84f, _e3076);
                            }
                            let _e3079 = local_107;
                            streak = _e3079;
                            let _e3088 = flags;
                            if ((_e3088 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3092 = v_uv0_1;
                                    let _e3093 = textureSample(damage_map_tex, damage_map_smp, _e3092);
                                    dm = _e3093;
                                    let _e3095 = dm;
                                    let _e3097 = t0_;
                                    alpha_delta = clamp((_e3095.w - _e3097.w), 0f, 1f);
                                    let _e3106 = dm;
                                    let _e3108 = t0_;
                                    let _e3114 = t0_;
                                    let _e3116 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3106.xyz - _e3108.xyz))) * step(0.95f, min(_e3114.w, _e3116.w)));
                                    let _e3122 = alpha_delta;
                                    let _e3123 = opaque_delta;
                                    tex_dmg = max(_e3122, _e3123);
                                    let _e3126 = tex_dmg;
                                    let _e3129 = dmg_amt;
                                    let _e3134 = dmg_amt;
                                    scratch_mask = clamp(((_e3126 * smoothstep(0.02f, 0.55f, _e3129)) * (0.45f + (0.55f * _e3134))), 0f, 0.92f);
                                    let _e3141 = dm;
                                    dm_safe = min(_e3141.xyz, vec3(0.36f));
                                    let _e3157 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3157)));
                                    let _e3162 = dm_safe;
                                    let _e3163 = bare_metal;
                                    let _e3166 = tex_dmg;
                                    dmg_col = mix(_e3162, _e3163, vec3((smoothstep(0.5f, 0.9f, _e3166) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3172 = v_uv0_1;
                                    let _e3175 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3172 * 4f));
                                    dp_4 = _e3175.xyz;
                                    let _e3178 = streak;
                                    let _e3179 = dmg_amt;
                                    scratch_mask = clamp(((_e3178 * _e3179) * 0.65f), 0f, 0.65f);
                                    let _e3190 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3190, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3197 = base;
                            let _e3198 = dmg_col;
                            let _e3199 = scratch_mask;
                            base = mix(_e3197, _e3198, vec3(_e3199));
                            let _e3202 = gloss;
                            let _e3204 = scratch_mask;
                            gloss = mix(_e3202, 0.14f, (_e3204 * 0.85f));
                            let _e3208 = metal;
                            let _e3212 = scratch_mask;
                            metal = mix(_e3208, 0.45f, smoothstep(0.5f, 0.88f, _e3212));
                            let _e3215 = coat_mask;
                            let _e3217 = scratch_mask;
                            coat_mask = (_e3215 * (1f - (_e3217 * 0.92f)));
                        }
                    }
                    let _e3222 = body_dirt_v;
                    if (_e3222 > 0.01f) {
                        {
                            let _e3228 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3228.y));
                            let _e3233 = v_local_pos_1;
                            let _e3237 = v_local_pos_1;
                            let _e3241 = v_local_pos_1;
                            dirt_uv = ((_e3233.xz * 0.75f) + vec2<f32>((_e3237.y * 0.9f), (_e3241.y * 0.6f)));
                            let _e3248 = dirt_uv;
                            let _e3251 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3248 * 2.5f));
                            dpat = _e3251;
                            let _e3253 = inst_dd;
                            let _e3255 = frame;
                            has_car_dirt = (!(_e3253) && ((u32((max(_e3255.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3273 = has_car_dirt;
                            let _e3274 = flags;
                            let _e3279 = klass;
                            if ((_e3273 && ((_e3274 & kFlagNoSlot0_) == 0u)) && (_e3279 != kRim)) {
                                {
                                    let _e3282 = v_uv0_1;
                                    let _e3283 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3282);
                                    dmsk = _e3283;
                                    let _e3285 = dmsk;
                                    let _e3287 = dmsk;
                                    let _e3289 = dmsk;
                                    m_1 = clamp(max(_e3285.x, max(_e3287.y, _e3289.w)), 0.05f, 1f);
                                    let _e3296 = body_dirt_v;
                                    let _e3299 = low_mask;
                                    let _e3302 = m_1;
                                    dirt = clamp(((_e3296 * mix(0.45f, 1.05f, _e3299)) * _e3302), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3307 = dirt_uv;
                                    let _e3310 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3307 * 1.2f));
                                    dmsk_1 = _e3310;
                                    let _e3312 = dmsk_1;
                                    let _e3314 = dmsk_1;
                                    m_1 = clamp(max(_e3312.x, _e3314.w), 0.15f, 1f);
                                    let _e3320 = body_dirt_v;
                                    let _e3321 = low_mask;
                                    let _e3327 = m_1;
                                    dirt = clamp(((_e3320 * ((_e3321 * 0.85f) + 0.2f)) * _e3327), 0f, 0.88f);
                                }
                            }
                            let _e3336 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3336.xyz * 0.45f), vec3(0.65f));
                            let _e3344 = base;
                            let _e3345 = mud_col;
                            let _e3346 = dirt;
                            base = mix(_e3344, _e3345, vec3(_e3346));
                            let _e3349 = gloss;
                            let _e3351 = dirt;
                            gloss = mix(_e3349, 0.08f, (_e3351 * 0.92f));
                            let _e3355 = metal;
                            let _e3357 = dirt;
                            metal = mix(_e3355, 0f, (_e3357 * 0.95f));
                            let _e3361 = coat_mask;
                            let _e3363 = dirt;
                            coat_mask = (_e3361 * (1f - (_e3363 * 0.95f)));
                        }
                    }
                }
            }
            let _e3370 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3370);
            let _e3373 = klass;
            let _e3375 = klass;
            let _e3378 = klass;
            let _e3380 = submat;
            if (((_e3373 == kInterior) || (_e3375 == kGauge)) || ((_e3378 == kChrome) && (_e3380 == 24u))) {
                let _e3385 = occlusion;
                occlusion = (_e3385 * 0.72f);
            }
            let _e3388 = frame;
            let _e3395 = safe_unit(_e3388.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e3395;
            let _e3397 = view;
            let _e3398 = key;
            let _e3399 = safe_half_vec(_e3397, _e3398);
            h_6 = _e3399;
            let _e3401 = n_6;
            let _e3402 = h_6;
            nh_3 = clamp(dot(_e3401, _e3402), 0f, 1f);
            let _e3408 = n_6;
            let _e3409 = key;
            ndl = clamp(dot(_e3408, _e3409), 0f, 1f);
            let _e3429 = occlusion;
            occ_refl = _e3429;
            let _e3436 = frame;
            if (kDriveMode || (_e3436.drive.w > 0.5f)) {
                {
                    let _e3442 = frame;
                    let _e3445 = frame;
                    if (dot(_e3442.drive.xyz, _e3445.drive.xyz) > 0.000001f) {
                        let _e3451 = frame;
                        local_108 = normalize(_e3451.drive.xyz);
                    } else {
                        local_108 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e3460 = local_108;
                    up_3 = _e3460;
                    let _e3461 = frame;
                    if (_e3461.car_sun_color.w >= 0f) {
                        let _e3466 = frame;
                        local_110 = _e3466.car_sun_color.xyz;
                    } else {
                        let _e3469 = frame;
                        if (_e3469.sun_color.w >= 0f) {
                            let _e3474 = frame;
                            local_109 = (_e3474.sun_color.xyz * 0.48f);
                        } else {
                            local_109 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3490 = local_109;
                        local_110 = _e3490;
                    }
                    let _e3492 = local_110;
                    sun_col_1 = _e3492;
                    let _e3494 = frame;
                    if (_e3494.sun_color.w >= 0f) {
                        let _e3499 = frame;
                        local_111 = _e3499.car_light_top.xyz;
                    } else {
                        local_111 = kSkyColour;
                    }
                    let _e3503 = local_111;
                    sky_col = _e3503;
                    let _e3505 = frame;
                    if (_e3505.sun_color.w >= 0f) {
                        let _e3510 = frame;
                        local_112 = _e3510.car_light_bot.xyz;
                    } else {
                        local_112 = kGroundColour;
                    }
                    let _e3514 = local_112;
                    gnd_col_1 = _e3514;
                    let _e3516 = gnd_col_1;
                    if (dot(_e3516, vec3(1f)) < 0.02f) {
                        {
                            let _e3522 = frame;
                            if (_e3522.sun_color.w >= 0f) {
                                let _e3527 = frame;
                                local_113 = _e3527.ground_color.xyz;
                            } else {
                                local_113 = kGroundColour;
                            }
                            let _e3531 = local_113;
                            world_gnd = _e3531;
                            let _e3533 = world_gnd;
                            let _e3536 = sky_col;
                            gnd_col_1 = max((_e3533 * 0.45f), (_e3536 * 0.16f));
                        }
                    }
                    let _e3540 = frame;
                    if (_e3540.sun_color.w >= 0f) {
                        let _e3545 = frame;
                        local_114 = clamp(_e3545.sun_color.w, 0f, 1f);
                    } else {
                        let _e3551 = frame;
                        local_114 = clamp(_e3551.shadow.z, 0f, 1f);
                    }
                    let _e3558 = local_114;
                    shadow_scale = _e3558;
                    let _e3560 = shadow_scale;
                    let _e3563 = ndl;
                    if ((_e3560 > 0.001f) && (_e3563 > 0f)) {
                        let _e3567 = v_position_1;
                        let _e3568 = n_geom;
                        let _e3569 = drive_shadow(_e3567, _e3568);
                        local_115 = _e3569;
                    } else {
                        local_115 = 1f;
                    }
                    let _e3572 = local_115;
                    raw_lit = _e3572;
                    let _e3576 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3576);
                    let _e3581 = raw_lit;
                    let _e3582 = term_w;
                    let _e3584 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3581, _e3582), _e3584);
                    let _e3586 = frame;
                    if (_e3586.sun_color.w >= 0f) {
                        let _e3591 = frame;
                        local_116 = max(_e3591.car_light_top.w, 0.01f);
                    } else {
                        local_116 = 1f;
                    }
                    let _e3598 = local_116;
                    ibl_amb = _e3598;
                    let _e3601 = lit_2;
                    let _e3603 = shadow_scale;
                    let _e3605 = shadow_ambient_tint(((1f - _e3601) * _e3603));
                    sh_amb_tint = _e3605;
                    let _e3607 = sun_col_1;
                    let _e3608 = ndl;
                    let _e3610 = lit_2;
                    let _e3614 = occlusion;
                    let _e3617 = gnd_col_1;
                    let _e3618 = sky_col;
                    let _e3621 = n_6;
                    let _e3622 = up_3;
                    let _e3628 = ibl_amb;
                    let _e3630 = occlusion;
                    let _e3632 = sh_amb_tint;
                    diffuse_light = ((((_e3607 * _e3608) * _e3610) * mix(0.6f, 1f, _e3614)) + (((mix(_e3617, _e3618, vec3((0.5f + (0.5f * dot(_e3621, _e3622))))) * _e3628) * _e3630) * _e3632));
                    if kMobileFast {
                        local_117 = 4i;
                    } else {
                        local_117 = 24i;
                    }
                    let _e3638 = local_117;
                    hl_cap = _e3638;
                    let _e3640 = headlights;
                    let _e3646 = hl_cap;
                    hl_count = min(i32((_e3640.count_night.x + 0.5f)), _e3646);
                    let _e3649 = headlights;
                    hl_night = _e3649.count_night.y;
                    let _e3653 = hl_count;
                    let _e3656 = hl_night;
                    if kMobileFast {
                        local_118 = 0.02f;
                    } else {
                        local_118 = 0.004f;
                    }
                    let _e3660 = local_118;
                    if ((_e3653 > 0i) && (_e3656 > _e3660)) {
                        {
                            loop {
                                let _e3668 = i_3;
                                let _e3669 = hl_count;
                                if !((_e3668 < _e3669)) {
                                    break;
                                }
                                {
                                    let _e3675 = i_3;
                                    let _e3678 = headlights.beams[_e3675];
                                    origin = _e3678.origin_range.xyz;
                                    let _e3682 = i_3;
                                    let _e3685 = headlights.beams[_e3682];
                                    range = _e3685.origin_range.w;
                                    let _e3689 = v_position_1;
                                    let _e3690 = origin;
                                    to_p = (_e3689 - _e3690);
                                    let _e3693 = to_p;
                                    let _e3694 = to_p;
                                    d2_1 = dot(_e3693, _e3694);
                                    let _e3697 = d2_1;
                                    let _e3698 = range;
                                    let _e3699 = range;
                                    let _e3702 = d2_1;
                                    if ((_e3697 >= (_e3698 * _e3699)) || (_e3702 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3706 = i_3;
                                    let _e3709 = headlights.beams[_e3706];
                                    bdir = _e3709.dir_power.xyz;
                                    let _e3713 = to_p;
                                    let _e3714 = bdir;
                                    if (dot(_e3713, _e3714) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3718 = i_3;
                                    let _e3721 = headlights.beams[_e3718];
                                    let _e3723 = v_position_1;
                                    c_10 = (_e3721.proj * vec4<f32>(_e3723.x, _e3723.y, _e3723.z, 1f));
                                    let _e3731 = c_10;
                                    if (_e3731.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3735 = c_10;
                                    let _e3737 = c_10;
                                    buv = (((_e3735.xy / vec2(_e3737.w)) * 0.5f) + vec2(0.5f));
                                    let _e3747 = buv;
                                    let _e3751 = buv;
                                    let _e3756 = buv;
                                    let _e3761 = buv;
                                    if ((((_e3747.x <= 0f) || (_e3751.x >= 1f)) || (_e3756.y <= 0f)) || (_e3761.y >= 1f)) {
                                        continue;
                                    }
                                    let _e3766 = buv;
                                    let _e3767 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3766);
                                    ck = _e3767;
                                    let _e3769 = ck;
                                    let _e3771 = ck;
                                    let _e3774 = ck;
                                    let _e3777 = ck;
                                    pattern = (max(max(_e3769.x, _e3771.y), _e3774.z) * max(_e3777.w, 0.25f));
                                    let _e3783 = d2_1;
                                    dist = sqrt(_e3783);
                                    let _e3787 = dist;
                                    let _e3788 = range;
                                    att = pow(clamp(f32((1f - (_e3787 / _e3788))), 0f, 1f), 1.45f);
                                    let _e3800 = buv;
                                    let _e3807 = buv;
                                    let _e3815 = buv;
                                    let _e3823 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e3800.x)) * (1f - smoothstep(0.92f, 1f, f32(_e3807.x)))) * smoothstep(0f, 0.08f, f32(_e3815.y))) * (1f - smoothstep(0.92f, 1f, f32(_e3823.y))));
                                    let _e3830 = n_6;
                                    let _e3831 = to_p;
                                    let _e3833 = dist;
                                    facing = max(dot(_e3830, vec3<f32>((-(_e3831) / vec3(_e3833)))), 0f);
                                    let _e3841 = hl_sum;
                                    let _e3842 = i_3;
                                    let _e3845 = headlights.beams[_e3842];
                                    let _e3848 = pattern;
                                    let _e3850 = att;
                                    let _e3852 = edge_1;
                                    let _e3854 = facing;
                                    let _e3856 = i_3;
                                    let _e3859 = headlights.beams[_e3856];
                                    hl_sum = (_e3841 + (((((_e3845.color.xyz * _e3848) * _e3850) * _e3852) * _e3854) * _e3859.dir_power.w));
                                }
                                continuing {
                                    let _e3672 = i_3;
                                    i_3 = (_e3672 + 1i);
                                }
                            }
                            let _e3864 = diffuse_light;
                            let _e3865 = hl_sum;
                            let _e3866 = hl_night;
                            diffuse_light = (_e3864 + ((_e3865 * _e3866) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_119 = 2i;
                    } else {
                        local_119 = 6i;
                    }
                    let _e3874 = local_119;
                    dyn_cap = _e3874;
                    let _e3876 = frame;
                    let _e3883 = dyn_cap;
                    dyn_count = clamp(i32((_e3876.dyn_light_meta.x + 0.5f)), 0i, _e3883);
                    let _e3886 = dyn_count;
                    if (_e3886 > 0i) {
                        {
                            let _e3894 = gloss;
                            std_pow = mix(12f, 220f, _e3894);
                            loop {
                                let _e3899 = i_4;
                                let _e3900 = dyn_count;
                                if !((_e3899 < _e3900)) {
                                    break;
                                }
                                {
                                    let _e3906 = i_4;
                                    let _e3909 = frame.dyn_light_pos[_e3906];
                                    lpos = _e3909.xyz;
                                    let _e3912 = i_4;
                                    let _e3915 = frame.dyn_light_pos[_e3912];
                                    radius_1 = max(_e3915.w, 0.5f);
                                    let _e3920 = lpos;
                                    let _e3921 = v_position_1;
                                    to_l = (_e3920 - _e3921);
                                    let _e3924 = to_l;
                                    let _e3925 = to_l;
                                    d2_2 = dot(_e3924, _e3925);
                                    let _e3928 = radius_1;
                                    let _e3929 = radius_1;
                                    r2_ = (_e3928 * _e3929);
                                    let _e3932 = d2_2;
                                    let _e3933 = r2_;
                                    let _e3935 = d2_2;
                                    if ((_e3932 >= _e3933) || (_e3935 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e3939 = d2_2;
                                    dist_1 = sqrt(_e3939);
                                    let _e3942 = to_l;
                                    let _e3943 = dist_1;
                                    L = vec3<f32>((_e3942 / vec3(_e3943)));
                                    let _e3948 = n_6;
                                    let _e3949 = L;
                                    ndl_l = max(dot(_e3948, _e3949), 0f);
                                    let _e3954 = ndl_l;
                                    if (_e3954 <= 0.001f) {
                                        continue;
                                    }
                                    let _e3957 = d2_2;
                                    let _e3958 = r2_;
                                    ratio = f32((_e3957 / _e3958));
                                    let _e3963 = ratio;
                                    let _e3964 = ratio;
                                    win = clamp((1f - (_e3963 * _e3964)), 0f, 1f);
                                    let _e3971 = win;
                                    let _e3972 = win;
                                    let _e3976 = d2_2;
                                    att_1 = ((_e3971 * _e3972) / f32((1f + (0.28f * _e3976))));
                                    let _e3982 = i_4;
                                    let _e3985 = frame.dyn_light_col[_e3982];
                                    let _e3987 = att_1;
                                    lcol = (_e3985.xyz * _e3987);
                                    let _e3990 = i_4;
                                    let _e3993 = frame.dyn_light_col[_e3990];
                                    spec_s = max(_e3993.w, 0f);
                                    let _e3998 = dyn_diff;
                                    let _e3999 = lcol;
                                    let _e4000 = ndl_l;
                                    dyn_diff = (_e3998 + (_e3999 * _e4000));
                                    if !(kMobileFast) {
                                        {
                                            let _e4004 = L;
                                            let _e4005 = view;
                                            let _e4006 = safe_half_vec(_e4004, _e4005);
                                            H_l = _e4006;
                                            let _e4008 = n_6;
                                            let _e4009 = H_l;
                                            nh_l = clamp(dot(_e4008, _e4009), 0f, 1f);
                                            let _e4015 = dyn_spec_coat;
                                            let _e4016 = lcol;
                                            let _e4017 = nh_l;
                                            let _e4019 = ggx_d(_e4017, 0.09f);
                                            let _e4023 = ndl_l;
                                            let _e4025 = spec_s;
                                            dyn_spec_coat = (_e4015 + (((_e4016 * (_e4019 * 0.045f)) * _e4023) * _e4025));
                                            let _e4028 = dyn_spec_std;
                                            let _e4029 = lcol;
                                            let _e4030 = nh_l;
                                            let _e4031 = std_pow;
                                            let _e4032 = safe_spec_pow(_e4030, _e4031);
                                            let _e4035 = std_pow;
                                            let _e4041 = ndl_l;
                                            let _e4043 = gloss;
                                            let _e4045 = spec_s;
                                            dyn_spec_std = (_e4028 + (((((_e4029 * f32(_e4032)) * ((_e4035 + 8f) * 0.035f)) * _e4041) * _e4043) * _e4045));
                                        }
                                    }
                                }
                                continuing {
                                    let _e3903 = i_4;
                                    i_4 = (_e3903 + 1i);
                                }
                            }
                            let _e4048 = diffuse_light;
                            let _e4049 = dyn_diff;
                            diffuse_light = (_e4048 + _e4049);
                        }
                    }
                    let _e4051 = sun_col_1;
                    direct_col = _e4051;
                    let _e4052 = klass;
                    let _e4054 = submat;
                    if ((_e4052 == kChrome) && (_e4054 != 24u)) {
                        local_120 = 0.5f;
                    } else {
                        local_120 = 0.3f;
                    }
                    let _e4061 = local_120;
                    damp = _e4061;
                    let _e4063 = occlusion;
                    let _e4064 = damp;
                    let _e4066 = lit_2;
                    occ_refl = (_e4063 * mix(_e4064, 1f, _e4066));
                }
            } else {
                {
                    let _e4069 = frame;
                    fill = normalize(_e4069.fill_light.xyz);
                    let _e4074 = n_6;
                    let _e4076 = env(_e4074, 6f);
                    let _e4077 = frame;
                    let _e4081 = occlusion;
                    let _e4083 = frame;
                    let _e4086 = ndl;
                    let _e4090 = occlusion;
                    let _e4093 = frame;
                    let _e4096 = n_6;
                    let _e4097 = fill;
                    let _e4102 = occlusion;
                    let _e4105 = frame;
                    diffuse_light = (((_e4076 * _e4077.tint_light.xyz) * _e4081) + ((((_e4083.key_light.w * _e4086) * mix(0.5f, 1f, _e4090)) + ((_e4093.fill_light.w * max(dot(_e4096, _e4097), 0f)) * _e4102)) * _e4105.tint_light.xyz));
                    let _e4110 = frame;
                    let _e4113 = frame;
                    direct_col = (_e4110.key_light.w * _e4113.tint_light.xyz);
                }
            }
            let _e4120 = flags;
            if ((kCarPassMode == 0i) && ((_e4120 & kFlagMirror) != 0u)) {
                {
                    let _e4125 = frame;
                    let _e4130 = draw;
                    let _e4136 = draw;
                    if (((_e4125.shadow_far_bias.w > 0.5f) && (_e4130.uv1_.y > 0f)) && (_e4136.uv1_.w > 0f)) {
                        {
                            let _e4146 = submat;
                            if (_e4146 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e4151 = submat;
                                if (_e4151 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e4156 = draw;
                            mir_mode = u32((max(_e4156.params.w, 0f) + 0.5f));
                            let _e4169 = mir_mode;
                            if ((_e4169 & 1u) != 0u) {
                                {
                                    let _e4174 = v_uv0_1;
                                    let _e4176 = draw;
                                    let _e4180 = draw;
                                    u_loc = clamp(((_e4174.x - _e4176.uv1_.x) * _e4180.uv1_.y), 0f, 1f);
                                    let _e4187 = mir_mode;
                                    if ((_e4187 & 2u) != 0u) {
                                        let _e4193 = u_loc;
                                        u_loc = (1f - _e4193);
                                    }
                                    let _e4195 = v_uv0_1;
                                    let _e4197 = draw;
                                    let _e4201 = draw;
                                    v_loc = clamp(((_e4195.y - _e4197.uv1_.z) * _e4201.uv1_.w), 0f, 1f);
                                    let _e4208 = mir_mode;
                                    if ((_e4208 & 4u) != 0u) {
                                        let _e4214 = v_loc;
                                        v_loc = (1f - _e4214);
                                    }
                                }
                            } else {
                                {
                                    let _e4216 = v_position_1;
                                    let _e4218 = draw;
                                    let _e4222 = draw;
                                    u_loc = clamp(((_e4216.x - _e4218.uv1_.x) * _e4222.uv1_.y), 0f, 1f);
                                    let _e4230 = v_position_1;
                                    let _e4232 = draw;
                                    let _e4236 = draw;
                                    v_loc = clamp((1f - ((_e4230.y - _e4232.uv1_.z) * _e4236.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4244 = u_lo_3;
                            let _e4245 = u_hi_3;
                            let _e4247 = u_loc;
                            let _e4250 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4244, _e4245, (1f - _e4247)), clamp(_e4250, 0.01f, 0.99f));
                            let _e4256 = muv_3;
                            let _e4257 = textureSample(mirror_map_tex, mirror_map_smp, _e4256);
                            colour_2 = (_e4257.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4261 = r;
                            let _e4263 = env(_e4261, 0.25f);
                            colour_2 = (_e4263 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4267 = kAllowOpaqueMats;
                let _e4268 = is_clearcoat;
                if (_e4267 && _e4268) {
                    {
                        let _e4270 = coat_uses_smooth_normal;
                        if _e4270 {
                            let _e4271 = n_smooth;
                            local_121 = _e4271;
                        } else {
                            let _e4272 = n_6;
                            local_121 = _e4272;
                        }
                        let _e4274 = local_121;
                        n_coat = _e4274;
                        let _e4278 = kIsInstPass;
                        let _e4281 = coat_uses_smooth_normal;
                        let _e4284 = frame;
                        let _e4290 = eye_dist;
                        let _e4294 = coat_mask;
                        if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e4278)) && !(_e4281)) && (_e4284.phase_b_params.x > 0.5f)) && (_e4290 < 4f)) && (_e4294 > 0.05f)) {
                            {
                                let _e4301 = eye_dist;
                                let _e4304 = coat_mask;
                                peel_fade = ((1f - smoothstep(1.8f, 4f, _e4301)) * _e4304);
                                let _e4307 = n_6;
                                an_p = abs(_e4307);
                                let _e4310 = an_p;
                                let _e4312 = an_p;
                                let _e4315 = an_p;
                                let _e4317 = an_p;
                                if ((_e4310.y >= _e4312.x) && (_e4315.y >= _e4317.z)) {
                                    let _e4321 = v_local_pos_1;
                                    local_123 = _e4321.xz;
                                } else {
                                    let _e4323 = an_p;
                                    let _e4325 = an_p;
                                    if (_e4323.x >= _e4325.z) {
                                        let _e4328 = v_local_pos_1;
                                        local_122 = _e4328.zy;
                                    } else {
                                        let _e4330 = v_local_pos_1;
                                        local_122 = _e4330.xy;
                                    }
                                    let _e4333 = local_122;
                                    local_123 = _e4333;
                                }
                                let _e4335 = local_123;
                                puv = _e4335;
                                let _e4337 = puv;
                                gp_1 = (_e4337 * 115f);
                                let _e4341 = gp_1;
                                let _e4342 = vnoise(_e4341);
                                p0_ = _e4342;
                                let _e4344 = gp_1;
                                let _e4349 = vnoise((_e4344 + vec2<f32>(0.35f, 0f)));
                                let _e4350 = p0_;
                                let _e4352 = gp_1;
                                let _e4357 = vnoise((_e4352 + vec2<f32>(0f, 0.35f)));
                                let _e4358 = p0_;
                                g_peel = vec2<f32>((_e4349 - _e4350), (_e4357 - _e4358));
                                let _e4362 = n_6;
                                let _e4363 = T_frame;
                                let _e4364 = g_peel;
                                let _e4367 = B_frame;
                                let _e4368 = g_peel;
                                let _e4373 = peel_fade;
                                n_coat = normalize((_e4362 + (((_e4363 * _e4364.x) + (_e4367 * _e4368.y)) * (0.045f * _e4373))));
                            }
                        }
                        let _e4378 = view;
                        let _e4380 = n_coat;
                        r_coat = reflect(-(_e4378), _e4380);
                        let _e4383 = n_coat;
                        let _e4384 = view;
                        nv_c = clamp(dot(_e4383, _e4384), 0f, 1f);
                        let _e4390 = n_coat;
                        let _e4391 = key;
                        nl_c = clamp(dot(_e4390, _e4391), 0f, 1f);
                        let _e4397 = n_coat;
                        let _e4398 = h_6;
                        nh_c = clamp(dot(_e4397, _e4398), 0f, 1f);
                        let _e4404 = kIsInstPass;
                        let _e4405 = flags;
                        is_inst = (_e4404 || ((_e4405 & kFlagInstanced) != 0u));
                        let _e4411 = is_inst;
                        if _e4411 {
                            local_124 = 1.55f;
                        } else {
                            let _e4413 = frame;
                            local_124 = clamp(_e4413.paint_shader_a.x, 1f, 5f);
                        }
                        let _e4420 = local_124;
                        p_fidx = _e4420;
                        let _e4422 = is_inst;
                        if _e4422 {
                            local_125 = 0.9f;
                        } else {
                            let _e4424 = frame;
                            local_125 = clamp(_e4424.paint_shader_a.y, 0f, 1.5f);
                        }
                        let _e4431 = local_125;
                        p_fscl = _e4431;
                        let _e4433 = is_inst;
                        if _e4433 {
                            local_126 = 1f;
                        } else {
                            let _e4435 = frame;
                            local_126 = clamp(_e4435.paint_shader_a.z, 0.05f, 2f);
                        }
                        let _e4442 = local_126;
                        p_cube = _e4442;
                        let _e4444 = p_fidx;
                        let _e4447 = p_fidx;
                        f0_ratio = ((_e4444 - 1f) / (_e4447 + 1f));
                        let _e4452 = f0_ratio;
                        let _e4453 = f0_ratio;
                        F0_coat = clamp((_e4452 * _e4453), 0.02f, 0.35f);
                        let _e4460 = nv_c;
                        omv_c = (1f - _e4460);
                        let _e4463 = omv_c;
                        let _e4464 = omv_c;
                        omv_c2_ = (_e4463 * _e4464);
                        let _e4468 = nl_c;
                        oml_c = (1f - _e4468);
                        let _e4471 = oml_c;
                        let _e4472 = oml_c;
                        oml_c2_ = (_e4471 * _e4472);
                        let _e4475 = F0_coat;
                        let _e4477 = F0_coat;
                        let _e4479 = p_fscl;
                        let _e4481 = omv_c2_;
                        let _e4482 = omv_c2_;
                        let _e4484 = omv_c;
                        let _e4488 = F0_coat;
                        let _e4491 = coat_mask;
                        F_coat_v = (clamp((_e4475 + (((1f - _e4477) * _e4479) * ((_e4481 * _e4482) * _e4484))), _e4488, 0.9f) * _e4491);
                        let _e4494 = F0_coat;
                        let _e4496 = F0_coat;
                        let _e4498 = p_fscl;
                        let _e4500 = oml_c2_;
                        let _e4501 = oml_c2_;
                        let _e4503 = oml_c;
                        let _e4507 = F0_coat;
                        let _e4510 = coat_mask;
                        F_coat_l = (clamp((_e4494 + (((1f - _e4496) * _e4498) * ((_e4500 * _e4501) * _e4503))), _e4507, 0.9f) * _e4510);
                        let _e4513 = frame;
                        if (kDriveMode || (_e4513.drive.w > 0.5f)) {
                            local_127 = 0.58f;
                        } else {
                            local_127 = 0.72f;
                        }
                        let _e4522 = local_127;
                        let _e4523 = p_cube;
                        coat_env_scale = (_e4522 * _e4523);
                        let _e4526 = r_coat;
                        let _e4528 = env(_e4526, 0.65f);
                        let _e4529 = frame;
                        let _e4533 = occ_refl;
                        let _e4535 = coat_env_scale;
                        coat_refl = (((_e4528 * _e4529.reflect_tint.xyz) * _e4533) * _e4535);
                        let _e4538 = nh_c;
                        let _e4540 = ggx_d(_e4538, 0.065f);
                        coat_ggx = (f32(_e4540) * 0.022f);
                        let _e4545 = is_inst;
                        let _e4547 = frame;
                        if (!(_e4545) && (_e4547.paint_shader_a.w > 0.001f)) {
                            let _e4553 = nh_c;
                            let _e4554 = frame;
                            let _e4560 = safe_spec_pow(_e4553, clamp(_e4554.paint_shader_d.z, 8f, 256f));
                            let _e4562 = frame;
                            local_128 = ((f32(_e4560) * _e4562.paint_shader_a.w) * 0.35f);
                        } else {
                            local_128 = 0f;
                        }
                        let _e4570 = local_128;
                        xml_spec1_ = _e4570;
                        let _e4572 = direct_col;
                        let _e4573 = coat_ggx;
                        let _e4574 = xml_spec1_;
                        let _e4577 = nl_c;
                        let _e4579 = lit_2;
                        let _e4581 = dyn_spec_coat;
                        let _e4583 = coat_mask;
                        coat_spec = (((((_e4572 * (_e4573 + _e4574)) * _e4577) * _e4579) + _e4581) * _e4583);
                        let _e4587 = F_coat_v;
                        let _e4590 = F_coat_l;
                        base_atten_direct = ((1f - _e4587) * (1f - _e4590));
                        let _e4595 = F_coat_v;
                        base_atten_ibl = (1f - _e4595);
                        let _e4598 = base;
                        let _e4599 = paint_scale;
                        let _e4601 = diffuse_light;
                        let _e4603 = base_atten_ibl;
                        basecoat = (((_e4598 * _e4599) * _e4601) * _e4603);
                        let _e4606 = paint_metallic;
                        if (_e4606 > 0.01f) {
                            {
                                let _e4609 = r;
                                let _e4611 = env(_e4609, 3.4f);
                                let _e4612 = frame;
                                let _e4616 = occ_refl;
                                let _e4618 = p_cube;
                                met_cube = (((_e4611 * _e4612.reflect_tint.xyz) * _e4616) * _e4618);
                                let _e4621 = is_inst;
                                if _e4621 {
                                    local_129 = vec4<f32>(3f, 12f, 2f, 4f);
                                } else {
                                    let _e4627 = frame;
                                    local_129 = _e4627.paint_shader_b;
                                }
                                let _e4630 = local_129;
                                ps_b = _e4630;
                                let _e4632 = ps_b;
                                s2_gain = clamp((_e4632.x / 7f), 0.25f, 2.2f);
                                let _e4641 = ps_b;
                                s2_alpha = clamp((sqrt((2f / max((_e4641.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                let _e4655 = nh_3;
                                let _e4656 = s2_alpha;
                                let _e4657 = ggx_d(_e4655, _e4656);
                                let _e4661 = s2_gain;
                                lobe_mid = ((f32(_e4657) * 0.15f) * _e4661);
                                let _e4666 = is_inst;
                                if !((kMobileFast && _e4666)) {
                                    {
                                        let _e4669 = ps_b;
                                        s3_gain = clamp((_e4669.z / 6f), 0.25f, 2.2f);
                                        let _e4678 = ps_b;
                                        s3_alpha = clamp((sqrt((2f / max((_e4678.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                        let _e4692 = nh_3;
                                        let _e4693 = s3_alpha;
                                        let _e4694 = ggx_d(_e4692, _e4693);
                                        let _e4698 = s3_gain;
                                        lobe_broad = ((f32(_e4694) * 0.24f) * _e4698);
                                    }
                                }
                                let _e4700 = base;
                                flake_tint = mix(_e4700, vec3(0.95f), vec3(0.35f));
                                let _e4707 = basecoat;
                                let _e4708 = base;
                                let _e4709 = met_cube;
                                let _e4713 = paint_metallic;
                                let _e4715 = base_atten_ibl;
                                basecoat = (_e4707 + ((((_e4708 * _e4709) * 0.36f) * _e4713) * _e4715));
                                let _e4718 = basecoat;
                                let _e4719 = base;
                                let _e4720 = direct_col;
                                let _e4722 = lobe_mid;
                                let _e4723 = lobe_broad;
                                let _e4726 = ndl;
                                let _e4728 = lit_2;
                                let _e4730 = paint_metallic;
                                let _e4732 = base_atten_direct;
                                basecoat = (_e4718 + ((((((_e4719 * _e4720) * (_e4722 + _e4723)) * _e4726) * _e4728) * _e4730) * _e4732));
                                let _e4739 = is_inst;
                                let _e4742 = flake_boost;
                                if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e4739)) && (_e4742 > 0.01f)) {
                                    {
                                        let _e4746 = v_local_pos_1;
                                        let _e4747 = n_6;
                                        let _e4748 = h_6;
                                        let _e4749 = T_frame;
                                        let _e4750 = B_frame;
                                        let _e4752 = frame;
                                        let _e4755 = eval_multiscale_flake(_e4746, _e4747, _e4748, _e4749, _e4750, 220f, _e4752.phase_b_params.x);
                                        glint = _e4755;
                                        let _e4757 = basecoat;
                                        let _e4758 = flake_tint;
                                        let _e4759 = direct_col;
                                        let _e4761 = glint;
                                        let _e4763 = flake_boost;
                                        let _e4765 = ndl;
                                        let _e4767 = lit_2;
                                        let _e4769 = paint_metallic;
                                        let _e4771 = base_atten_direct;
                                        basecoat = (_e4757 + (((((((_e4758 * _e4759) * _e4761) * _e4763) * _e4765) * _e4767) * _e4769) * _e4771));
                                    }
                                }
                            }
                        }
                        let _e4774 = basecoat;
                        let _e4775 = F_coat_v;
                        let _e4776 = coat_refl;
                        let _e4779 = coat_spec;
                        let _e4781 = emissive;
                        colour_2 = (((_e4774 + (_e4775 * _e4776)) + _e4779) + _e4781);
                    }
                } else {
                    let _e4783 = kAllowOpaqueMats;
                    let _e4784 = klass;
                    let _e4787 = submat;
                    let _e4790 = submat;
                    if ((_e4783 && (_e4784 == kRim)) && ((_e4787 == 3u) || (_e4790 == 13u))) {
                        {
                            let _e4795 = v_hub_radial_1;
                            let _e4796 = n_6;
                            let _e4797 = v_hub_radial_1;
                            let _e4798 = n_6;
                            rad_v = (_e4795 - (_e4796 * dot(_e4797, _e4798)));
                            let _e4803 = rad_v;
                            rlen = length(_e4803);
                            let _e4806 = rlen;
                            if (_e4806 > 0.0001f) {
                                let _e4809 = rad_v;
                                let _e4810 = rlen;
                                local_130 = (_e4809 / vec3(_e4810));
                            } else {
                                let _e4813 = T_frame;
                                local_130 = _e4813;
                            }
                            let _e4815 = local_130;
                            R_axis = _e4815;
                            let _e4817 = n_6;
                            let _e4818 = R_axis;
                            T_axis = normalize(cross(_e4817, _e4818));
                            let _e4822 = n_6;
                            let _e4823 = h_6;
                            let _e4824 = T_axis;
                            let _e4825 = R_axis;
                            let _e4828 = aniso_ggx_d(_e4822, _e4823, _e4824, _e4825, 0.09f, 0.45f);
                            d_aniso = _e4828;
                            let _e4832 = base;
                            let _e4835 = metal;
                            rotor_f0_ = mix(vec3(0.04f), (_e4832 * 1.15f), vec3(_e4835));
                            let _e4840 = nv;
                            omv_rot = (1f - _e4840);
                            let _e4843 = omv_rot;
                            let _e4844 = omv_rot;
                            omv_rot2_ = (_e4843 * _e4844);
                            let _e4847 = rotor_f0_;
                            let _e4850 = rotor_f0_;
                            let _e4852 = omv_rot2_;
                            let _e4853 = omv_rot2_;
                            let _e4855 = omv_rot;
                            rotor_f = (_e4847 + ((vec3(1f) - _e4850) * ((_e4852 * _e4853) * _e4855)));
                            let _e4860 = direct_col;
                            let _e4861 = rotor_f;
                            let _e4863 = d_aniso;
                            let _e4867 = ndl;
                            let _e4869 = lit_2;
                            let _e4871 = dyn_spec_std;
                            aniso_spec = (((((_e4860 * _e4861) * (_e4863 * 0.18f)) * _e4867) * _e4869) + (_e4871 * 0.45f));
                            let _e4879 = kIsInstPass;
                            if !(_e4879) {
                                {
                                    let _e4883 = flags;
                                    if ((_e4883 & kFlagInstanced) == 0u) {
                                        {
                                            let _e4887 = v_local_pos_1;
                                            disc_r = length(_e4887.yz);
                                            let _e4891 = draw;
                                            let _e4896 = draw;
                                            if ((_e4891.params.w >= 0.08f) && (_e4896.params.w <= 0.3f)) {
                                                let _e4902 = draw;
                                                local_131 = _e4902.params.w;
                                            } else {
                                                local_131 = 0.175f;
                                            }
                                            let _e4907 = local_131;
                                            rotor_r = _e4907;
                                            let _e4909 = rotor_r;
                                            let _e4912 = rotor_r;
                                            let _e4915 = disc_r;
                                            let _e4918 = rotor_r;
                                            let _e4921 = rotor_r;
                                            let _e4924 = disc_r;
                                            pad_ring = (smoothstep((_e4909 * 0.42f), (_e4912 * 0.64f), _e4915) * (1f - smoothstep((_e4918 * 0.94f), (_e4921 * 1.18f), _e4924)));
                                            let _e4929 = submat;
                                            let _e4932 = v_position_1;
                                            is_rear_rotor = ((_e4929 == 13u) || (_e4932.z > 0.15f));
                                            let _e4938 = frame;
                                            let _e4941 = frame;
                                            front_h = max(_e4938.dyn_light_meta.y, _e4941.phase_b_params.y);
                                            let _e4946 = frame;
                                            let _e4951 = frame;
                                            if ((_e4946.dyn_light_meta.y > 0.0001f) || (_e4951.dyn_light_meta.z > 0.0001f)) {
                                                let _e4957 = frame;
                                                local_132 = _e4957.dyn_light_meta.z;
                                            } else {
                                                let _e4960 = frame;
                                                local_132 = (_e4960.phase_b_params.y * 0.4286f);
                                            }
                                            let _e4966 = local_132;
                                            rear_h = _e4966;
                                            let _e4968 = is_rear_rotor;
                                            if _e4968 {
                                                let _e4969 = rear_h;
                                                local_133 = _e4969;
                                            } else {
                                                let _e4970 = front_h;
                                                local_133 = _e4970;
                                            }
                                            let _e4972 = local_133;
                                            rotor_heat = _e4972;
                                            let _e4973 = rotor_heat;
                                            let _e4974 = blackbody_rotor_rgb(_e4973);
                                            let _e4975 = pad_ring;
                                            thermal_glow = (_e4974 * _e4975);
                                        }
                                    }
                                }
                            }
                            let _e4977 = r;
                            let _e4979 = gloss;
                            let _e4983 = env(_e4977, ((1f - _e4979) * 6f));
                            let _e4984 = frame;
                            let _e4988 = occ_refl;
                            reflection = ((_e4983 * _e4984.reflect_tint.xyz) * _e4988);
                            let _e4991 = base;
                            let _e4993 = metal;
                            let _e4996 = diffuse_light;
                            let _e4998 = rotor_f;
                            let _e4999 = reflection;
                            let _e5004 = aniso_spec;
                            let _e5006 = thermal_glow;
                            let _e5008 = emissive;
                            colour_2 = ((((((_e4991 * (1f - _e4993)) * _e4996) + ((_e4998 * _e4999) * 0.85f)) + _e5004) + _e5006) + _e5008);
                        }
                    } else {
                        {
                            let _e5011 = nv;
                            omv_std = (1f - _e5011);
                            let _e5014 = omv_std;
                            let _e5015 = omv_std;
                            omv_std2_ = (_e5014 * _e5015);
                            let _e5018 = reflectivity;
                            let _e5019 = gloss;
                            let _e5020 = reflectivity;
                            let _e5022 = reflectivity;
                            let _e5024 = omv_std2_;
                            let _e5025 = omv_std2_;
                            let _e5027 = omv_std;
                            fresnel = (_e5018 + ((max(_e5019, _e5020) - _e5022) * ((_e5024 * _e5025) * _e5027)));
                            let _e5032 = fresnel;
                            let _e5034 = base;
                            let _e5037 = fresnel;
                            let _e5040 = metal;
                            specular_colour = mix(vec3(_e5032), (_e5034 * mix(0.5f, 1f, _e5037)), vec3(_e5040));
                            let _e5046 = gloss;
                            let _e5047 = gloss;
                            env_gain = mix(0.12f, 1f, (_e5046 * _e5047));
                            let _e5051 = klass;
                            if (_e5051 == kInterior) {
                                {
                                    let _e5053 = submat;
                                    if (_e5053 == 23u) {
                                        local_136 = 0f;
                                    } else {
                                        let _e5057 = submat;
                                        if (_e5057 == 19u) {
                                            local_135 = 0.18f;
                                        } else {
                                            let _e5061 = submat;
                                            if (_e5061 == 5u) {
                                                local_134 = 0.1f;
                                            } else {
                                                local_134 = 0.02f;
                                            }
                                            let _e5067 = local_134;
                                            local_135 = _e5067;
                                        }
                                        let _e5069 = local_135;
                                        local_136 = _e5069;
                                    }
                                    let _e5071 = local_136;
                                    env_gain = _e5071;
                                }
                            } else {
                                let _e5072 = klass;
                                let _e5074 = submat;
                                if ((_e5072 == kChrome) && (_e5074 == 24u)) {
                                    {
                                        env_gain = 0.3f;
                                    }
                                } else {
                                    let _e5079 = is_matte_paint;
                                    let _e5080 = kIsInstPass;
                                    let _e5083 = flags;
                                    if ((_e5079 && !(_e5080)) && ((_e5083 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e5088 = frame;
                                            env_gain = clamp((_e5088.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                        }
                                    }
                                }
                            }
                            let _e5096 = r;
                            let _e5098 = gloss;
                            let _e5102 = env(_e5096, ((1f - _e5098) * 6f));
                            let _e5103 = frame;
                            let _e5107 = occ_refl;
                            let _e5109 = env_gain;
                            reflection_1 = (((_e5102 * _e5103.reflect_tint.xyz) * _e5107) * _e5109);
                            let _e5114 = gloss;
                            spec_exp = mix(8f, 400f, _e5114);
                            let _e5117 = gloss;
                            spec_gain = _e5117;
                            let _e5119 = klass;
                            if (_e5119 == kInterior) {
                                {
                                    let _e5121 = submat;
                                    if (_e5121 == 23u) {
                                        {
                                            spec_gain = 0f;
                                        }
                                    } else {
                                        let _e5125 = submat;
                                        let _e5128 = submat;
                                        if ((_e5125 == 5u) || (_e5128 == 19u)) {
                                            {
                                                let _e5134 = gloss;
                                                spec_exp = mix(16f, 120f, _e5134);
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
                                let _e5138 = is_matte_paint;
                                let _e5139 = kIsInstPass;
                                let _e5142 = flags;
                                if ((_e5138 && !(_e5139)) && ((_e5142 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e5147 = frame;
                                        spec_exp = clamp(_e5147.paint_shader_b.y, 4f, 64f);
                                        let _e5153 = frame;
                                        spec_gain = clamp((_e5153.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                    }
                                }
                            }
                            let _e5161 = nh_3;
                            let _e5162 = spec_exp;
                            let _e5163 = safe_spec_pow(_e5161, _e5162);
                            spec_pow_v = f32(_e5163);
                            let _e5166 = frame;
                            if (kDriveMode || (_e5166.drive.w > 0.5f)) {
                                let _e5172 = direct_col;
                                let _e5173 = spec_pow_v;
                                let _e5175 = spec_exp;
                                let _e5183 = ndl;
                                let _e5185 = lit_2;
                                let _e5187 = spec_gain;
                                let _e5189 = dyn_spec_std;
                                let _e5190 = klass;
                                if (_e5190 == kInterior) {
                                    let _e5192 = spec_gain;
                                    local_137 = _e5192;
                                } else {
                                    local_137 = 1f;
                                }
                                let _e5195 = local_137;
                                local_138 = ((((((_e5172 * _e5173) * min(((_e5175 + 8f) * 0.04f), 12f)) * _e5183) * _e5185) * _e5187) + (_e5189 * _e5195));
                            } else {
                                let _e5198 = spec_pow_v;
                                let _e5199 = direct_col;
                                let _e5201 = spec_gain;
                                local_138 = ((_e5198 * _e5199) * _e5201);
                            }
                            let _e5204 = local_138;
                            highlight = _e5204;
                            let _e5206 = base;
                            let _e5208 = metal;
                            let _e5211 = diffuse_light;
                            let _e5213 = specular_colour;
                            let _e5214 = reflection_1;
                            let _e5215 = highlight;
                            let _e5219 = emissive;
                            colour_2 = ((((_e5206 * (1f - _e5208)) * _e5211) + (_e5213 * (_e5214 + _e5215))) + _e5219);
                            let _e5221 = kAllowOpaqueMats;
                            let _e5222 = klass;
                            if (_e5221 && (_e5222 == kTyre)) {
                                {
                                    let _e5225 = nh_3;
                                    let _e5226 = nh_3;
                                    nh2_ = (_e5225 * _e5226);
                                    let _e5229 = nh2_;
                                    let _e5230 = nh2_;
                                    let _e5232 = nh_3;
                                    let _e5236 = ndl;
                                    let _e5238 = lit_2;
                                    rubber_spec = (((((_e5229 * _e5230) * _e5232) * 0.16f) * _e5236) * _e5238);
                                    let _e5241 = omv_std2_;
                                    let _e5242 = omv_std;
                                    rubber_rim = ((_e5241 * _e5242) * 0.06f);
                                    let _e5247 = colour_2;
                                    let _e5248 = direct_col;
                                    let _e5249 = rubber_spec;
                                    let _e5251 = n_6;
                                    let _e5253 = env(_e5251, 5f);
                                    let _e5254 = rubber_rim;
                                    let _e5256 = occlusion;
                                    colour_2 = (_e5247 + ((_e5248 * _e5249) + ((_e5253 * _e5254) * _e5256)));
                                }
                            }
                        }
                    }
                }
            }
            let _e5260 = frame;
            let _e5268 = flags;
            if ((kDriveMode || (_e5260.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e5268 & kFlagMirror) == 0u))) {
                {
                    let _e5274 = colour_2;
                    let _e5275 = eye_dist;
                    let _e5276 = view;
                    let _e5278 = up_3;
                    let _e5279 = key;
                    let _e5282 = apply_car_haze_dir(_e5274, _e5275, -(_e5276), _e5278, _e5279, 1f, false);
                    colour_2 = _e5282;
                }
            }
            let _e5283 = colour_2;
            let _e5284 = frame;
            colour_2 = (_e5283 * _e5284.options.x);
            let _e5288 = alpha_2;
            out_a = _e5288;
            let _e5293 = kAllowOpaqueMats;
            let _e5295 = klass;
            let _e5298 = flags;
            let _e5305 = flags;
            if (((((kLinearOut && kEnableSsr) && _e5293) && (_e5295 != kGlass)) && ((_e5298 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e5305 & kFlagMirror) == 0u))) {
                {
                    let _e5311 = is_clearcoat;
                    if _e5311 {
                        {
                            let _e5313 = coat_mask;
                            out_a = clamp((0.52f * _e5313), 0f, 0.58f);
                        }
                    } else {
                        let _e5318 = klass;
                        let _e5320 = submat;
                        if ((_e5318 == kChrome) && (_e5320 != 24u)) {
                            {
                                out_a = 0.95f;
                            }
                        } else {
                            let _e5325 = klass;
                            if (_e5325 == kRim) {
                                {
                                    let _e5327 = submat;
                                    if (_e5327 == 1u) {
                                        local_140 = 0.85f;
                                    } else {
                                        let _e5331 = submat;
                                        let _e5334 = submat;
                                        if ((_e5331 == 2u) || (_e5334 == 14u)) {
                                            local_139 = 0f;
                                        } else {
                                            local_139 = 0.45f;
                                        }
                                        let _e5341 = local_139;
                                        local_140 = _e5341;
                                    }
                                    let _e5343 = local_140;
                                    out_a = _e5343;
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
            let _e5345 = colour_2;
            let _e5346 = out_rgb(_e5345);
            encoded_rgb = _e5346;
            let _e5348 = post_premul;
            if _e5348 {
                let _e5349 = encoded_rgb;
                let _e5350 = out_a;
                encoded_rgb = (_e5349 * _e5350);
            }
            let _e5352 = encoded_rgb;
            let _e5353 = out_a;
            out_color = vec4<f32>(_e5352.x, _e5352.y, _e5352.z, _e5353);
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
