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
    var fast_car_sh: bool;
    var local_115: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_116: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var skip_inst_glass_lights: bool;
    var local_117: i32;
    var local_118: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var local_119: f32;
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
    var local_120: i32;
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
    var local_121: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo: f32 = 0.338f;
    var u_hi: f32 = 0.662f;
    var mir_mode: u32;
    var u_loc: f32 = 0.5f;
    var v_loc: f32 = 0.5f;
    var muv_3: vec2<f32>;
    var local_122: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_123: vec2<f32>;
    var local_124: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_125: f32;
    var p_fidx: f32;
    var local_126: f32;
    var p_fscl: f32;
    var local_127: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_128: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_129: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var local_130: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_131: vec4<f32>;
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
    var local_132: vec3<f32>;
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
    var local_133: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_134: f32;
    var rear_h: f32;
    var local_135: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_136: f32;
    var local_137: f32;
    var local_138: f32;
    var local_139: vec3<f32>;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var spec_pow_v: f32;
    var local_140: f32;
    var local_141: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var local_142: vec3<f32>;
    var tyre_env: vec3<f32>;
    var out_a: f32;
    var post_premul: bool = false;
    var local_143: f32;
    var local_144: f32;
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
                    let _e722 = t1_;
                    base = _e722.xyz;
                }
            }
            let _e724 = kAllowOpaqueMats;
            let _e725 = klass;
            if (_e724 && (_e725 == kPaint)) {
                {
                    let _e728 = draw_tint;
                    paint_col = _e728.xyz;
                    let _e731 = kIsInstPass;
                    let _e732 = flags;
                    is_inst_paint = (_e731 || ((_e732 & kFlagInstanced) != 0u));
                    let _e738 = is_inst_paint;
                    let _e740 = v_instance_1;
                    let _e744 = global.car_instances[_e740].lamp_rgb[0];
                    if (_e738 && (_e744.w > 0.5f)) {
                        {
                            let _e750 = v_instance_1;
                            let _e754 = global.car_instances[_e750].lamp_rgb[0];
                            paint_col = _e754.xyz;
                        }
                    }
                    let _e756 = is_inst_paint;
                    if _e756 {
                        let _e757 = v_instance_1;
                        let _e759 = global.car_instances[_e757];
                        local_57 = _e759.stripe.w;
                    } else {
                        local_57 = 0f;
                    }
                    let _e764 = local_57;
                    inst_fin_enc = _e764;
                    let _e766 = kIsInstPass;
                    let _e768 = flags;
                    let _e773 = frame;
                    let _e781 = submat;
                    let _e785 = submat;
                    let _e789 = submat;
                    let _e794 = frame.region_finish[(_e789 - 1u)];
                    use_reg = ((((!(_e766) && (((_e768 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e773.drive.w < 0.5f)))) && (_e781 >= 1u)) && (_e785 <= 3u)) && (_e794.w > 0.5f));
                    let _e800 = use_reg;
                    if _e800 {
                        let _e801 = submat;
                        let _e806 = frame.region_finish[(_e801 - 1u)];
                        local_58 = _e806;
                    } else {
                        let _e807 = frame;
                        local_58 = _e807.paint_finish;
                    }
                    let _e810 = local_58;
                    reg_fin = _e810;
                    let _e812 = use_reg;
                    if _e812 {
                        let _e813 = submat;
                        let _e818 = frame.region_two_tone[(_e813 - 1u)];
                        local_59 = _e818;
                    } else {
                        let _e819 = frame;
                        local_59 = _e819.paint_two_tone;
                    }
                    let _e822 = local_59;
                    reg_tt = _e822;
                    let _e824 = kIsInstPass;
                    if _e824 {
                        let _e825 = inst_fin_enc;
                        if (_e825 > 0.5f) {
                            let _e828 = inst_fin_enc;
                            local_62 = (i32((_e828 + 0.5f)) - 1i);
                        } else {
                            let _e834 = draw;
                            if (_e834.params.w > 0.5f) {
                                let _e839 = draw;
                                local_61 = (i32((_e839.params.w + 0.5f)) - 1i);
                            } else {
                                let _e847 = flags;
                                if ((_e847 & kFlagMetallic) != 0u) {
                                    local_60 = 1i;
                                } else {
                                    local_60 = 0i;
                                }
                                let _e854 = local_60;
                                local_61 = _e854;
                            }
                            let _e856 = local_61;
                            local_62 = _e856;
                        }
                        let _e858 = local_62;
                        local_68 = _e858;
                    } else {
                        let _e859 = use_reg;
                        if _e859 {
                            let _e860 = reg_fin;
                            local_67 = i32((_e860.x + 0.5f));
                        } else {
                            let _e865 = draw;
                            if (_e865.params.w > 0.5f) {
                                let _e870 = draw;
                                local_66 = (i32((_e870.params.w + 0.5f)) - 1i);
                            } else {
                                let _e878 = flags;
                                let _e883 = frame;
                                if (((_e878 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e883.drive.w < 0.5f))) {
                                    let _e890 = frame;
                                    local_65 = i32((_e890.paint_finish.x + 0.5f));
                                } else {
                                    let _e896 = inst_fin_enc;
                                    if (_e896 > 0.5f) {
                                        let _e899 = inst_fin_enc;
                                        local_64 = (i32((_e899 + 0.5f)) - 1i);
                                    } else {
                                        let _e905 = flags;
                                        if ((_e905 & kFlagMetallic) != 0u) {
                                            local_63 = 1i;
                                        } else {
                                            local_63 = 0i;
                                        }
                                        let _e912 = local_63;
                                        local_64 = _e912;
                                    }
                                    let _e914 = local_64;
                                    local_65 = _e914;
                                }
                                let _e916 = local_65;
                                local_66 = _e916;
                            }
                            let _e918 = local_66;
                            local_67 = _e918;
                        }
                        let _e920 = local_67;
                        local_68 = _e920;
                    }
                    let _e922 = local_68;
                    finish = _e922;
                    let _e924 = draw_tint;
                    xml_paint_scale = clamp(_e924.w, 0.15f, 1.85f);
                    let _e930 = finish;
                    if (_e930 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e939 = finish;
                        if (_e939 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e943 = is_inst_paint;
                                let _e945 = use_reg;
                                use_matte_ubo = (!(_e943) && !(_e945));
                                let _e949 = use_matte_ubo;
                                if _e949 {
                                    let _e950 = frame;
                                    local_69 = clamp(_e950.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_69 = 1.32f;
                                }
                                let _e958 = local_69;
                                m_fidx = _e958;
                                let _e960 = use_matte_ubo;
                                if _e960 {
                                    let _e961 = frame;
                                    local_70 = clamp(_e961.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_70 = 0.3f;
                                }
                                let _e969 = local_70;
                                m_fscl = _e969;
                                let _e971 = use_matte_ubo;
                                if _e971 {
                                    let _e972 = frame;
                                    local_71 = clamp(_e972.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_71 = 0.25f;
                                }
                                let _e980 = local_71;
                                m_cube = _e980;
                                let _e982 = m_fidx;
                                let _e985 = m_fidx;
                                m_f0_ = ((_e982 - 1f) / (_e985 + 1f));
                                let _e990 = use_matte_ubo;
                                if _e990 {
                                    let _e991 = frame;
                                    local_72 = clamp(_e991.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_72 = 12f;
                                }
                                let _e999 = local_72;
                                m_p2_ = _e999;
                                metal = 0.04f;
                                let _e1003 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e1003) * 0.032f)), 0.14f, 0.42f);
                                let _e1011 = m_f0_;
                                let _e1012 = m_f0_;
                                let _e1014 = m_fscl;
                                let _e1018 = m_cube;
                                reflectivity = clamp(((((_e1011 * _e1012) * max(_e1014, 0.18f)) * max(_e1018, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1027 = kIsInstPass;
                            let _e1029 = finish;
                            if (!(_e1027) && (_e1029 == 3i)) {
                                {
                                    let _e1034 = nv;
                                    let _e1035 = nv;
                                    sin2_t = (max((1f - (_e1034 * _e1035)), 0f) / 2.4025f);
                                    let _e1046 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1046), 0f));
                                    let _e1052 = reg_fin;
                                    tt_scale = max(_e1052.y, 0.15f);
                                    let _e1057 = reg_fin;
                                    tt_bias = _e1057.z;
                                    let _e1060 = reg_tt;
                                    tt_pow = max(_e1060.w, 1f);
                                    let _e1066 = cos_t;
                                    let _e1068 = tt_pow;
                                    let _e1076 = tt_scale;
                                    let _e1081 = tt_bias;
                                    fres = clamp(((pow((1f - _e1066), clamp((_e1068 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1076 * 2.2f))) + _e1081), 0f, 1f);
                                    let _e1087 = paint_col;
                                    let _e1088 = reg_tt;
                                    let _e1090 = fres;
                                    paint_col = mix(_e1087, _e1088.xyz, vec3(_e1090));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1099 = finish;
                                if (_e1099 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1105 = kIsInstPass;
                                    let _e1107 = finish;
                                    if (!(_e1105) && (_e1107 == 5i)) {
                                        {
                                            let _e1111 = n_6;
                                            an_c = abs(_e1111);
                                            let _e1114 = an_c;
                                            let _e1116 = an_c;
                                            let _e1119 = an_c;
                                            let _e1121 = an_c;
                                            if ((_e1114.y >= _e1116.x) && (_e1119.y >= _e1121.z)) {
                                                let _e1125 = v_local_pos_1;
                                                local_74 = _e1125.xz;
                                            } else {
                                                let _e1127 = an_c;
                                                let _e1129 = an_c;
                                                if (_e1127.x >= _e1129.z) {
                                                    let _e1132 = v_local_pos_1;
                                                    local_73 = _e1132.zy;
                                                } else {
                                                    let _e1134 = v_local_pos_1;
                                                    local_73 = _e1134.xy;
                                                }
                                                let _e1137 = local_73;
                                                local_74 = _e1137;
                                            }
                                            let _e1139 = local_74;
                                            cuv = _e1139;
                                            let _e1141 = flags;
                                            if ((_e1141 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1145 = cuv;
                                                    cf_uv = (_e1145 * 12f);
                                                    let _e1149 = cf_uv;
                                                    let _e1150 = textureSample(slot1_tex, slot1_smp, _e1149);
                                                    cf_diff = _e1150.xyz;
                                                    let _e1153 = cf_uv;
                                                    let _e1154 = textureSample(normal_map_tex, normal_map_smp, _e1153);
                                                    cf_nm = (((_e1154.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1165 = cf_nm;
                                                    let _e1166 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1165, _e1166)), 0.04f));
                                                    let _e1173 = T_frame;
                                                    let _e1174 = cf_nm;
                                                    let _e1177 = B_frame;
                                                    let _e1178 = cf_nm;
                                                    let _e1182 = n_6;
                                                    let _e1183 = cf_nz;
                                                    n_6 = normalize((((_e1173 * _e1174.x) + (_e1177 * _e1178.y)) + (_e1182 * _e1183)));
                                                    let _e1187 = view;
                                                    let _e1189 = n_6;
                                                    r = reflect(-(_e1187), _e1189);
                                                    let _e1191 = n_6;
                                                    let _e1192 = view;
                                                    nv = clamp(dot(_e1191, _e1192), 0f, 1f);
                                                    let _e1197 = cf_diff;
                                                    let _e1200 = paint_col;
                                                    let _e1201 = cf_diff;
                                                    paint_col = mix((_e1197 * 0.65f), ((_e1200 * _e1201) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1208 = v_local_pos_1;
                                                    let _e1212 = v_local_pos_1;
                                                    wuv = ((_e1208.xz * 55f) + (_e1212.yy * 55f));
                                                    let _e1218 = wuv;
                                                    let _e1221 = wuv;
                                                    weave = (sin(_e1218.x) * cos(_e1221.y));
                                                    let _e1226 = paint_col;
                                                    let _e1229 = paint_col;
                                                    let _e1234 = weave;
                                                    paint_col = mix((_e1226 * 0.22f), (_e1229 * 0.52f), vec3((0.5f + (0.5f * _e1234))));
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
                                        let _e1245 = kAllowFullSpecial;
                                        let _e1246 = finish;
                                        if (_e1245 && (_e1246 == 6i)) {
                                            {
                                                let _e1250 = v_local_pos_1;
                                                let _e1254 = v_local_pos_1;
                                                let _e1258 = fbm((_e1254.xz * 6f));
                                                ring = sin((((_e1250.z * 16f) + (_e1258 * 4f)) * 3.14159f));
                                                let _e1266 = paint_col;
                                                let _e1269 = paint_col;
                                                let _e1274 = ring;
                                                paint_col = mix((_e1266 * 0.45f), (_e1269 * 1.05f), vec3((0.5f + (0.5f * _e1274))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1284 = kAllowFullSpecial;
                                            let _e1285 = finish;
                                            if (_e1284 && (_e1285 == 7i)) {
                                                {
                                                    let _e1289 = v_local_pos_1;
                                                    let _e1293 = v_local_pos_1;
                                                    let _e1299 = fbm(((_e1289.xz * 3.2f) + vec2((_e1293.y * 2.4f))));
                                                    c1_ = _e1299;
                                                    let _e1301 = v_local_pos_1;
                                                    let _e1305 = v_local_pos_1;
                                                    let _e1314 = fbm((((_e1301.xz * 5.8f) - vec2((_e1305.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1314;
                                                    let _e1316 = paint_col;
                                                    dark_c = (_e1316 * 0.3f);
                                                    let _e1320 = paint_col;
                                                    let _e1321 = reg_tt;
                                                    mid_c = mix(_e1320, _e1321.xyz, vec3(0.6f));
                                                    let _e1327 = c1_;
                                                    if (_e1327 < 0.42f) {
                                                        let _e1330 = dark_c;
                                                        local_76 = _e1330;
                                                    } else {
                                                        let _e1331 = c2_;
                                                        if (_e1331 > 0.56f) {
                                                            let _e1334 = mid_c;
                                                            local_75 = _e1334;
                                                        } else {
                                                            let _e1335 = paint_col;
                                                            local_75 = _e1335;
                                                        }
                                                        let _e1337 = local_75;
                                                        local_76 = _e1337;
                                                    }
                                                    let _e1339 = local_76;
                                                    paint_col = _e1339;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1346 = flags;
                                                    if ((_e1346 & kFlagMetallic) != 0u) {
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
                    let _e1353 = use_reg;
                    let _e1355 = finish;
                    let _e1358 = finish;
                    let _e1362 = finish;
                    if (!(_e1353) && (((_e1355 == 0i) || (_e1358 == 1i)) || (_e1362 == 2i))) {
                        {
                            let _e1367 = kIsInstPass;
                            let _e1369 = flags;
                            if (!(_e1367) && ((_e1369 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1374 = frame;
                                    m_scale = _e1374.paint_shader_d.y;
                                    let _e1378 = m_scale;
                                    if (_e1378 > 0.001f) {
                                        {
                                            let _e1381 = frame;
                                            m_pow = clamp(_e1381.paint_shader_c.w, 0.25f, 16f);
                                            let _e1388 = frame;
                                            m_bias = _e1388.paint_shader_d.x;
                                            let _e1393 = nv;
                                            let _e1395 = m_pow;
                                            let _e1397 = m_scale;
                                            let _e1399 = m_bias;
                                            m_t = clamp(((pow((1f - _e1393), _e1395) * _e1397) + _e1399), 0f, 1f);
                                            let _e1405 = paint_col;
                                            let _e1406 = frame;
                                            let _e1409 = m_t;
                                            let _e1411 = t0_;
                                            paint_col = mix(_e1405, _e1406.paint_shader_c.xyz, vec3((_e1409 * (1f - _e1411.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1417 = finish;
                                if (_e1417 == 1i) {
                                    {
                                        let _e1420 = paint_col;
                                        inst_flop = (_e1420 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1428 = nv;
                                        m_t_1 = clamp((pow((1f - _e1428), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1438 = paint_col;
                                        let _e1439 = inst_flop;
                                        let _e1440 = m_t_1;
                                        let _e1442 = t0_;
                                        paint_col = mix(_e1438, _e1439, vec3((_e1440 * (1f - _e1442.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1448 = flags;
                    if ((_e1448 & kFlagStripe) != 0u) {
                        let _e1452 = t0_;
                        let _e1454 = stripe_rgb;
                        local_77 = (_e1452.xyz * _e1454);
                    } else {
                        let _e1456 = t0_;
                        local_77 = _e1456.xyz;
                    }
                    let _e1459 = local_77;
                    texel = _e1459;
                    let _e1461 = paint_col;
                    let _e1462 = texel;
                    let _e1463 = t0_;
                    base = mix(_e1461, _e1462, vec3(_e1463.w));
                    let _e1467 = use_reg;
                    let _e1469 = draw;
                    let _e1475 = finish;
                    let _e1478 = finish;
                    let _e1482 = finish;
                    let _e1487 = xml_paint_scale;
                    if (((!(_e1467) && (_e1469.params.w <= 0.5f)) && (((_e1475 == 0i) || (_e1478 == 1i)) || (_e1482 == 2i))) && (abs((_e1487 - 1f)) > 0.01f)) {
                        {
                            let _e1494 = xml_paint_scale;
                            paint_scale = _e1494;
                        }
                    }
                    let _e1495 = paint_metallic;
                    let _e1497 = t0_;
                    paint_metallic = (_e1495 * (1f - _e1497.w));
                    let _e1501 = paint_scale;
                    let _e1503 = t0_;
                    paint_scale = mix(_e1501, 1f, _e1503.w);
                    let _e1506 = flags;
                    if ((_e1506 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1510 = t0_;
                            base = _e1510.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1514 = kIsInstPass;
                    if !(_e1514) {
                        {
                            let _e1516 = flags;
                            let _e1520 = frame;
                            if (((_e1516 & kFlagLivery) != 0u) && (_e1520.options.z > 1.5f)) {
                                {
                                    let _e1526 = v_uv0_1;
                                    let _e1527 = textureSample(livery_tex, livery_smp, _e1526);
                                    liv = _e1527;
                                    let _e1529 = liv;
                                    let _e1532 = t0_;
                                    mask_a = (_e1529.w * (1f - _e1532.w));
                                    let _e1537 = base;
                                    let _e1538 = liv;
                                    let _e1540 = mask_a;
                                    base = mix(_e1537, _e1538.xyz, vec3(_e1540));
                                    let _e1543 = paint_metallic;
                                    let _e1545 = mask_a;
                                    paint_metallic = (_e1543 * (1f - (_e1545 * 0.85f)));
                                    let _e1550 = paint_scale;
                                    let _e1552 = mask_a;
                                    paint_scale = mix(_e1550, 1f, _e1552);
                                    let _e1554 = metal;
                                    let _e1556 = mask_a;
                                    metal = mix(_e1554, 0.04f, (_e1556 * 0.85f));
                                    let _e1560 = gloss;
                                    let _e1562 = mask_a;
                                    gloss = mix(_e1560, 0.9f, (_e1562 * 0.75f));
                                }
                            } else {
                                let _e1566 = flags;
                                let _e1570 = frame;
                                if (((_e1566 & kFlagLivery) != 0u) && (_e1570.options.z > 0.5f)) {
                                    {
                                        let _e1576 = base;
                                        let _e1582 = v_uv0_1;
                                        let _e1583 = textureSample(livery_tex, livery_smp, _e1582);
                                        let _e1587 = t0_;
                                        base = mix(_e1576, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1583.x) * (1f - _e1587.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1593 = kAllowOpaqueMats;
                let _e1594 = klass;
                if (_e1593 && (_e1594 == kCaliper)) {
                    {
                        let _e1597 = draw_tint;
                        let _e1599 = t0_;
                        let _e1601 = t0_;
                        base = mix(_e1597.xyz, _e1599.xyz, vec3(_e1601.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1606 = kAllowOpaqueMats;
                    let _e1607 = klass;
                    if (_e1606 && (_e1607 == kLamp)) {
                        {
                            let _e1610 = flags;
                            if ((_e1610 & kFlagSlot1_) != 0u) {
                                let _e1614 = t1_;
                                local_78 = _e1614.xyz;
                            } else {
                                let _e1616 = t0_;
                                local_78 = _e1616.xyz;
                            }
                            let _e1619 = local_78;
                            base = _e1619;
                            reflectivity = 0.3f;
                            gloss = 0.85f;
                            metal = 0.5f;
                            let _e1625 = kIsInstPass;
                            let _e1627 = flags;
                            if (!(_e1625) && ((_e1627 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1632 = v_local_pos_1;
                                    is_front = (_e1632.z < 0f);
                                    let _e1637 = v_local_pos_1;
                                    is_left = (_e1637.x < 0f);
                                    let _e1642 = is_front;
                                    if _e1642 {
                                        let _e1643 = is_left;
                                        if _e1643 {
                                            let _e1644 = frame;
                                            local_79 = _e1644.damage_corners.x;
                                        } else {
                                            let _e1647 = frame;
                                            local_79 = _e1647.damage_corners.y;
                                        }
                                        let _e1651 = local_79;
                                        local_81 = _e1651;
                                    } else {
                                        let _e1652 = is_left;
                                        if _e1652 {
                                            let _e1653 = frame;
                                            local_80 = _e1653.damage_corners.z;
                                        } else {
                                            let _e1656 = frame;
                                            local_80 = _e1656.damage_corners.w;
                                        }
                                        let _e1660 = local_80;
                                        local_81 = _e1660;
                                    }
                                    let _e1662 = local_81;
                                    corner_dmg = _e1662;
                                    let _e1664 = corner_dmg;
                                    let _e1667 = frame;
                                    if ((_e1664 <= 0.001f) && (_e1667.damage_dirt.w > 0.01f)) {
                                        {
                                            let _e1675 = v_local_pos_1;
                                            let _e1679 = frame;
                                            lf = (smoothstep(0.55f, 1.75f, -(_e1675.z)) * _e1679.damage_zones.x);
                                            let _e1686 = v_local_pos_1;
                                            let _e1689 = frame;
                                            lr = (smoothstep(0.55f, 1.75f, _e1686.z) * _e1689.damage_zones.y);
                                            let _e1696 = v_local_pos_1;
                                            let _e1700 = frame;
                                            ll = (smoothstep(0.35f, 0.88f, -(_e1696.x)) * _e1700.damage_zones.z);
                                            let _e1707 = v_local_pos_1;
                                            let _e1710 = frame;
                                            lri = (smoothstep(0.35f, 0.88f, _e1707.x) * _e1710.damage_zones.w);
                                            let _e1715 = lf;
                                            let _e1716 = lr;
                                            let _e1720 = ll;
                                            let _e1721 = lri;
                                            let _e1729 = frame;
                                            corner_dmg = (clamp(((max(_e1715, _e1716) * 0.72f) + (max(_e1720, _e1721) * 0.35f)), 0f, 1f) * _e1729.damage_dirt.w);
                                        }
                                    }
                                    let _e1733 = corner_dmg;
                                    if (_e1733 >= 0.45f) {
                                        {
                                            let _e1738 = corner_dmg;
                                            shatter = smoothstep(0.45f, 0.78f, _e1738);
                                            lamp_alive = 0f;
                                            let _e1742 = base;
                                            let _e1745 = shatter;
                                            base = (_e1742 * mix(0.55f, 0.25f, _e1745));
                                            let _e1748 = gloss;
                                            let _e1751 = shatter;
                                            gloss = (_e1748 * mix(0.45f, 0.18f, _e1751));
                                        }
                                    } else {
                                        let _e1754 = corner_dmg;
                                        if (_e1754 > 0.22f) {
                                            {
                                                let _e1761 = corner_dmg;
                                                lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e1761));
                                            }
                                        }
                                    }
                                }
                            }
                            let _e1764 = flags;
                            if ((_e1764 & kFlagLampEmissive) != 0u) {
                                {
                                    let _e1768 = base;
                                    let _e1770 = base;
                                    let _e1772 = base;
                                    peak = max(_e1768.x, max(_e1770.y, _e1772.z));
                                    let _e1781 = peak;
                                    lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e1781));
                                    let _e1787 = nv;
                                    ang = (0.65f + (0.35f * pow(_e1787, 0.85f)));
                                    let _e1793 = draw_tint;
                                    let _e1795 = lens_detail;
                                    let _e1797 = ang;
                                    if kLinearOut {
                                        local_82 = 1.85f;
                                    } else {
                                        local_82 = 0.95f;
                                    }
                                    let _e1802 = local_82;
                                    let _e1804 = lamp_alive;
                                    emissive = ((((_e1793.xyz * _e1795) * _e1797) * _e1802) * _e1804);
                                }
                            }
                        }
                    } else {
                        let _e1806 = kAllowOpaqueMats;
                        let _e1807 = klass;
                        let _e1809 = kAllowFullSpecial;
                        let _e1810 = klass;
                        if (_e1806 && ((_e1807 == kInterior) || (_e1809 && (_e1810 == kGauge)))) {
                            {
                                let _e1815 = flags;
                                if ((_e1815 & kFlagSlot1_) != 0u) {
                                    let _e1819 = t1_;
                                    local_83 = _e1819.xyz;
                                } else {
                                    let _e1821 = t0_;
                                    local_83 = _e1821.xyz;
                                }
                                let _e1824 = local_83;
                                base = _e1824;
                                let _e1825 = frame;
                                head_amt = clamp(_e1825.cockpit_mfd_ext.w, 0f, 1f);
                                let _e1832 = frame;
                                gauge_scale = clamp((_e1832.paint_shader_d.w / 3f), 0f, 3f);
                                let _e1843 = frame;
                                let _e1846 = frame;
                                gauge_night_atten = mix(1f, 0.12f, clamp(max(_e1843.sky_color.w, _e1846.ground_color.w), 0f, 1f));
                                let _e1855 = kAllowFullSpecial;
                                let _e1856 = submat;
                                if (_e1855 && (_e1856 == 15u)) {
                                    {
                                        let _e1864 = base;
                                        base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e1864, vec3(0.25f));
                                        let _e1868 = flags;
                                        if ((_e1868 & kFlagLampEmissive) != 0u) {
                                            let _e1872 = draw_tint;
                                            let _e1874 = draw_tint;
                                            let _e1876 = draw_tint;
                                            local_84 = (max(_e1872.x, max(_e1874.y, _e1876.z)) * 0.35f);
                                        } else {
                                            let _e1882 = head_amt;
                                            let _e1883 = gauge_scale;
                                            local_84 = (_e1882 * _e1883);
                                        }
                                        let _e1886 = local_84;
                                        needle_emit = _e1886;
                                        let _e1892 = needle_emit;
                                        if kLinearOut {
                                            local_85 = 0.85f;
                                        } else {
                                            local_85 = 0.65f;
                                        }
                                        let _e1897 = local_85;
                                        let _e1899 = gauge_night_atten;
                                        emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e1892) * _e1897) * _e1899);
                                        gloss = 0.35f;
                                    }
                                } else {
                                    let _e1902 = kAllowFullSpecial;
                                    let _e1903 = submat;
                                    if (_e1902 && (_e1903 == 16u)) {
                                        {
                                            let _e1907 = draw;
                                            let _e1912 = draw;
                                            if ((_e1907.uv1_.y > 0.01f) && (_e1912.uv1_.w > 0.01f)) {
                                                let _e1918 = v_local_pos_1;
                                                let _e1920 = draw;
                                                let _e1924 = draw;
                                                local_86 = clamp(((_e1918.xy - _e1920.uv1_.xz) * _e1924.uv1_.yw), vec2(0f), vec2(1f));
                                            } else {
                                                let _e1933 = v_uv0_1;
                                                local_86 = clamp(_e1933, vec2(0f), vec2(1f));
                                            }
                                            let _e1940 = local_86;
                                            muv_2 = _e1940;
                                            let _e1942 = muv_2;
                                            let _e1943 = eval_cockpit_mfd(_e1942);
                                            mfd_lit = _e1943;
                                            let _e1949 = mfd_lit;
                                            base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e1949 * 0.15f));
                                            if kLinearOut {
                                                local_87 = 0.72f;
                                            } else {
                                                local_87 = 0.65f;
                                            }
                                            let _e1956 = local_87;
                                            let _e1957 = gauge_night_atten;
                                            mfd_gain = (_e1956 * _e1957);
                                            let _e1960 = mfd_lit;
                                            let _e1961 = mfd_gain;
                                            emissive = (_e1960 * _e1961);
                                            gloss = 0.88f;
                                            reflectivity = 0.06f;
                                        }
                                    } else {
                                        let _e1965 = kAllowFullSpecial;
                                        let _e1966 = submat;
                                        if (_e1965 && (_e1966 == 17u)) {
                                            {
                                                let _e1970 = flags;
                                                if ((_e1970 & kFlagNoSlot0_) == 0u) {
                                                    let _e1974 = t0_;
                                                    local_88 = (_e1974.xyz * 0.35f);
                                                } else {
                                                    local_88 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                }
                                                let _e1983 = local_88;
                                                dial_bg = _e1983;
                                                let _e1985 = flags;
                                                if ((_e1985 & kFlagSlot1_) != 0u) {
                                                    let _e1989 = t1_;
                                                    local_89 = _e1989.xyz;
                                                } else {
                                                    local_89 = vec3(0f);
                                                }
                                                let _e1994 = local_89;
                                                mark = _e1994;
                                                let _e1996 = dial_bg;
                                                let _e1997 = mark;
                                                base = max(_e1996, (_e1997 * 0.58f));
                                                let _e2001 = flags;
                                                if ((_e2001 & kFlagLampEmissive) != 0u) {
                                                    let _e2005 = draw_tint;
                                                    let _e2007 = draw_tint;
                                                    let _e2009 = draw_tint;
                                                    local_90 = (max(_e2005.x, max(_e2007.y, _e2009.z)) * 0.38f);
                                                } else {
                                                    let _e2015 = head_amt;
                                                    let _e2016 = gauge_scale;
                                                    local_90 = (_e2015 * _e2016);
                                                }
                                                let _e2019 = local_90;
                                                dial_emit = _e2019;
                                                let _e2021 = mark;
                                                let _e2022 = dial_emit;
                                                if kLinearOut {
                                                    local_91 = 1.15f;
                                                } else {
                                                    local_91 = 0.9f;
                                                }
                                                let _e2027 = local_91;
                                                let _e2029 = gauge_night_atten;
                                                emissive = (((_e2021 * _e2022) * _e2027) * _e2029);
                                                gloss = 0.32f;
                                            }
                                        } else {
                                            let _e2032 = kAllowFullSpecial;
                                            let _e2034 = klass;
                                            if (!(_e2032) || (_e2034 == kInterior)) {
                                                {
                                                    let _e2037 = flags;
                                                    if ((_e2037 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2041 = t1_;
                                                            let _e2043 = draw_tint;
                                                            base = (_e2041.xyz * _e2043.xyz);
                                                        }
                                                    } else {
                                                        {
                                                            let _e2046 = submat;
                                                            if (_e2046 == 5u) {
                                                                local_92 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                            } else {
                                                                local_92 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                            }
                                                            let _e2058 = local_92;
                                                            fallback_col = _e2058;
                                                            let _e2060 = fallback_col;
                                                            let _e2061 = draw_tint;
                                                            base = (_e2060 * _e2061.xyz);
                                                        }
                                                    }
                                                    let _e2064 = submat;
                                                    if (_e2064 == 5u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.4f;
                                                            reflectivity = 0.08f;
                                                        }
                                                    } else {
                                                        let _e2070 = submat;
                                                        if (_e2070 == 19u) {
                                                            {
                                                                gloss = 0.62f;
                                                                reflectivity = 0.05f;
                                                            }
                                                        } else {
                                                            let _e2075 = submat;
                                                            if (_e2075 == 23u) {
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
                                                    let _e2082 = flags;
                                                    if ((_e2082 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2088 = t1_;
                                                            surround_a = smoothstep(0.15f, 0.55f, _e2088.w);
                                                            let _e2094 = t1_;
                                                            let _e2096 = t1_;
                                                            let _e2104 = t1_;
                                                            let _e2110 = t1_;
                                                            mint_excess = ((smoothstep(0.04f, 0.16f, (_e2094.y - (_e2096.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2104.y)) * smoothstep(0.08f, 0.22f, _e2110.z));
                                                            let _e2115 = surround_a;
                                                            let _e2117 = mint_excess;
                                                            keep_dial = (_e2115 * (1f - (_e2117 * 0.94f)));
                                                            let _e2127 = base;
                                                            let _e2128 = keep_dial;
                                                            base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2127, vec3(_e2128));
                                                            let _e2131 = flags;
                                                            if ((_e2131 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2135 = base;
                                                                    let _e2136 = draw_tint;
                                                                    let _e2139 = keep_dial;
                                                                    let _e2141 = gauge_night_atten;
                                                                    emissive = (((_e2135 * _e2136.xyz) * _e2139) * _e2141);
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        let _e2143 = flags;
                                                        if ((_e2143 & kFlagLampEmissive) != 0u) {
                                                            {
                                                                let _e2147 = base;
                                                                let _e2148 = draw_tint;
                                                                let _e2151 = gauge_night_atten;
                                                                emissive = ((_e2147 * _e2148.xyz) * _e2151);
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
                            let _e2154 = kAllowOpaqueMats;
                            let _e2155 = klass;
                            if (_e2154 && (_e2155 == kTyre)) {
                                {
                                    let _e2158 = flags;
                                    if ((_e2158 & kFlagSlot1_) != 0u) {
                                        let _e2162 = t1_;
                                        local_93 = _e2162.xyz;
                                    } else {
                                        local_93 = vec3(0.035f);
                                    }
                                    let _e2167 = local_93;
                                    base = _e2167;
                                    let _e2170 = kIsInstPass;
                                    let _e2172 = flags;
                                    if (!(_e2170) && ((_e2172 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e2177 = frame;
                                            tyre_dirt_amt = _e2177.damage_dirt.y;
                                        }
                                    } else {
                                        let _e2180 = kIsInstPass;
                                        let _e2181 = flags;
                                        if (_e2180 || ((_e2181 & kFlagInstanced) != 0u)) {
                                            {
                                                let _e2186 = v_instance_1;
                                                let _e2188 = global.car_instances[_e2186];
                                                td_bits = u32(round(max(_e2188.pad.w, 0f)));
                                                let _e2196 = td_bits;
                                                tyre_dirt_amt = (f32(((_e2196 >> 8u) & 255u)) * 0.003921569f);
                                            }
                                        }
                                    }
                                    let _e2206 = tyre_dirt_amt;
                                    if (_e2206 > 0.01f) {
                                        {
                                            let _e2209 = kIsPlayerDrive;
                                            let _e2210 = kIsInstPass;
                                            if (_e2209 || _e2210) {
                                                let _e2214 = v_local_pos_1;
                                                let _e2218 = v_local_pos_1;
                                                let _e2225 = v_local_pos_1;
                                                local_94 = (0.5f + ((0.5f * sin(((_e2214.y * 34f) + (_e2218.z * 29f)))) * cos((_e2225.x * 23f))));
                                            } else {
                                                let _e2232 = v_local_pos_1;
                                                let _e2236 = v_local_pos_1;
                                                let _e2240 = v_local_pos_1;
                                                let _e2247 = fbm(((_e2232.yz * 18f) + vec2<f32>((_e2236.x * 14f), (-(_e2240.x) * 11f))));
                                                local_94 = _e2247;
                                            }
                                            let _e2249 = local_94;
                                            mud_n = _e2249;
                                            let _e2251 = tyre_dirt_amt;
                                            let _e2254 = mud_n;
                                            mud = clamp((_e2251 * (0.55f + (0.65f * _e2254))), 0f, 0.88f);
                                            let _e2262 = base;
                                            let _e2267 = mud;
                                            base = mix(_e2262, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2267));
                                        }
                                    }
                                    reflectivity = 0.035f;
                                    gloss = 0.18f;
                                }
                            } else {
                                let _e2272 = kAllowOpaqueMats;
                                let _e2273 = kIsGlassBlend;
                                let _e2275 = klass;
                                if ((_e2272 || _e2273) && (_e2275 == kRim)) {
                                    {
                                        let _e2278 = submat;
                                        if (_e2278 == 1u) {
                                            local_99 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                        } else {
                                            let _e2285 = submat;
                                            if (_e2285 == 2u) {
                                                local_98 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                            } else {
                                                let _e2292 = submat;
                                                let _e2295 = submat;
                                                if ((_e2292 == 3u) || (_e2295 == 13u)) {
                                                    local_97 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                } else {
                                                    let _e2303 = submat;
                                                    if (_e2303 == 14u) {
                                                        local_96 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                    } else {
                                                        let _e2310 = submat;
                                                        if (_e2310 == 4u) {
                                                            local_95 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                        } else {
                                                            local_95 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                        }
                                                        let _e2322 = local_95;
                                                        local_96 = _e2322;
                                                    }
                                                    let _e2324 = local_96;
                                                    local_97 = _e2324;
                                                }
                                                let _e2326 = local_97;
                                                local_98 = _e2326;
                                            }
                                            let _e2328 = local_98;
                                            local_99 = _e2328;
                                        }
                                        let _e2330 = local_99;
                                        rim_default = _e2330;
                                        let _e2332 = kIsInstPass;
                                        let _e2334 = frame;
                                        let _e2340 = flags;
                                        if ((!(_e2332) && (_e2334.rim_shader.w > 0.5f)) && ((_e2340 & kFlagInstanced) == 0u)) {
                                            let _e2345 = frame;
                                            local_100 = _e2345.rim_tint_dirt.xyz;
                                        } else {
                                            local_100 = vec3(1f);
                                        }
                                        let _e2351 = local_100;
                                        rim_xml_tint = _e2351;
                                        let _e2353 = submat;
                                        let _e2356 = submat;
                                        let _e2360 = submat;
                                        let _e2364 = submat;
                                        let _e2368 = submat;
                                        if (((((_e2353 == 2u) || (_e2356 == 3u)) || (_e2360 == 4u)) || (_e2364 == 13u)) || (_e2368 == 14u)) {
                                            let _e2372 = rim_default;
                                            local_101 = _e2372;
                                        } else {
                                            let _e2373 = rim_default;
                                            let _e2374 = draw_tint;
                                            let _e2377 = rim_xml_tint;
                                            local_101 = ((_e2373 * _e2374.xyz) * _e2377);
                                        }
                                        let _e2380 = local_101;
                                        rim_paint = _e2380;
                                        let _e2382 = draw;
                                        wblur = clamp(_e2382.params.w, 0f, 1f);
                                        let _e2389 = kAllowOpaqueMats;
                                        let _e2390 = kIsGlassBlend;
                                        if (_e2389 || _e2390) {
                                            {
                                                let _e2392 = flags;
                                                if ((_e2392 & kFlagNoSlot0_) == 0u) {
                                                    {
                                                        let _e2396 = rim_paint;
                                                        let _e2397 = t0_;
                                                        let _e2399 = t0_;
                                                        base = mix(_e2396, _e2397.xyz, vec3(_e2399.w));
                                                    }
                                                } else {
                                                    {
                                                        let _e2403 = rim_paint;
                                                        base = _e2403;
                                                    }
                                                }
                                                let _e2404 = kIsGlassBlend;
                                                let _e2405 = flags;
                                                let _e2410 = wblur;
                                                if ((_e2404 && ((_e2405 & kFlagHasBlurMesh) != 0u)) && (_e2410 > 0.35f)) {
                                                    {
                                                        let _e2417 = wblur;
                                                        alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2417)), 0f, 1f);
                                                        is_fading_spoke = true;
                                                    }
                                                }
                                                let _e2424 = kAllowOpaqueMats;
                                                let _e2427 = kIsInstPass;
                                                let _e2430 = flags;
                                                let _e2435 = wblur;
                                                let _e2439 = flags;
                                                if (((((_e2424 && !(kMobileFast)) && !(_e2427)) && ((_e2430 & kFlagHasBlurMesh) == 0u)) && (_e2435 > 0.01f)) && ((_e2439 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e2444 = v_uv0_1;
                                                        duv_1 = (_e2444 - vec2(0.5f));
                                                        let _e2449 = base;
                                                        acc = _e2449;
                                                        let _e2451 = wblur;
                                                        span = (_e2451 * 0.52f);
                                                        loop {
                                                            let _e2458 = k_1;
                                                            if !((_e2458 <= 3i)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e2465 = k_1;
                                                                if (_e2465 == 0i) {
                                                                    continue;
                                                                }
                                                                let _e2468 = k_1;
                                                                let _e2470 = span;
                                                                a_3 = (f32(_e2468) * (_e2470 / 3f));
                                                                let _e2475 = a_3;
                                                                ca = cos(_e2475);
                                                                let _e2478 = a_3;
                                                                sa = sin(_e2478);
                                                                let _e2483 = ca;
                                                                let _e2484 = duv_1;
                                                                let _e2487 = sa;
                                                                let _e2488 = duv_1;
                                                                let _e2492 = sa;
                                                                let _e2493 = duv_1;
                                                                let _e2496 = ca;
                                                                let _e2497 = duv_1;
                                                                ruv = (vec2(0.5f) + vec2<f32>(((_e2483 * _e2484.x) - (_e2487 * _e2488.y)), ((_e2492 * _e2493.x) + (_e2496 * _e2497.y))));
                                                                let _e2504 = ruv;
                                                                let _e2505 = textureSample(slot0_tex, slot0_smp, _e2504);
                                                                s0_1 = _e2505;
                                                                let _e2507 = acc;
                                                                let _e2508 = rim_paint;
                                                                let _e2509 = s0_1;
                                                                let _e2511 = s0_1;
                                                                acc = (_e2507 + mix(_e2508, _e2509.xyz, vec3(_e2511.w)));
                                                            }
                                                            continuing {
                                                                let _e2462 = k_1;
                                                                k_1 = (_e2462 + 1i);
                                                            }
                                                        }
                                                        let _e2516 = base;
                                                        let _e2517 = acc;
                                                        let _e2521 = wblur;
                                                        base = mix(_e2516, (_e2517 / vec3(7f)), vec3((_e2521 * 0.92f)));
                                                        let _e2526 = base;
                                                        let _e2527 = base;
                                                        let _e2536 = wblur;
                                                        base = mix(_e2526, (vec3(dot(_e2527, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2536 * 0.22f)));
                                                    }
                                                }
                                            }
                                        }
                                        let _e2541 = submat;
                                        if (_e2541 == 1u) {
                                            {
                                                metal = 0.94f;
                                                gloss = 0.96f;
                                                reflectivity = 0.72f;
                                            }
                                        } else {
                                            let _e2547 = submat;
                                            if (_e2547 == 2u) {
                                                {
                                                    metal = 0.12f;
                                                    gloss = 0.22f;
                                                    reflectivity = 0.03f;
                                                }
                                            } else {
                                                let _e2553 = submat;
                                                let _e2556 = submat;
                                                if ((_e2553 == 3u) || (_e2556 == 13u)) {
                                                    {
                                                        metal = 0.65f;
                                                        gloss = 0.52f;
                                                        reflectivity = 0.24f;
                                                    }
                                                } else {
                                                    let _e2563 = submat;
                                                    if (_e2563 == 14u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.24f;
                                                            reflectivity = 0.06f;
                                                        }
                                                    } else {
                                                        let _e2569 = submat;
                                                        if (_e2569 == 4u) {
                                                            {
                                                                metal = 0.72f;
                                                                gloss = 0.7f;
                                                                reflectivity = 0.35f;
                                                            }
                                                        } else {
                                                            {
                                                                let _e2577 = wblur;
                                                                gloss = mix(0.8f, 0.9f, _e2577);
                                                                metal = 0.66f;
                                                                let _e2580 = kIsInstPass;
                                                                let _e2582 = frame;
                                                                let _e2588 = flags;
                                                                if ((!(_e2580) && (_e2582.rim_shader.w > 0.5f)) && ((_e2588 & kFlagInstanced) == 0u)) {
                                                                    let _e2594 = frame;
                                                                    let _e2598 = frame;
                                                                    local_102 = clamp(((0.42f * _e2594.rim_shader.y) * _e2598.rim_shader.z), 0.08f, 0.9f);
                                                                } else {
                                                                    local_102 = 0.42f;
                                                                }
                                                                let _e2607 = local_102;
                                                                reflectivity = _e2607;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e2608 = kAllowOpaqueMats;
                                    let _e2609 = kIsGlassBlend;
                                    let _e2611 = klass;
                                    if ((_e2608 || _e2609) && (_e2611 == kChrome)) {
                                        {
                                            let _e2614 = draw;
                                            wblur_1 = clamp(_e2614.params.w, 0f, 1f);
                                            let _e2621 = kAllowOpaqueMats;
                                            let _e2622 = kIsGlassBlend;
                                            if (_e2621 || _e2622) {
                                                {
                                                    let _e2624 = kIsGlassBlend;
                                                    let _e2625 = flags;
                                                    let _e2630 = wblur_1;
                                                    if ((_e2624 && ((_e2625 & kFlagHasBlurMesh) != 0u)) && (_e2630 > 0.35f)) {
                                                        {
                                                            let _e2637 = wblur_1;
                                                            alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2637)), 0f, 1f);
                                                            is_fading_spoke = true;
                                                        }
                                                    }
                                                    let _e2644 = kAllowOpaqueMats;
                                                    let _e2647 = kIsInstPass;
                                                    let _e2650 = flags;
                                                    let _e2655 = wblur_1;
                                                    let _e2659 = flags;
                                                    if (((((_e2644 && !(kMobileFast)) && !(_e2647)) && ((_e2650 & kFlagHasBlurMesh) == 0u)) && (_e2655 > 0.01f)) && ((_e2659 & kFlagNoSlot0_) == 0u)) {
                                                        {
                                                            let _e2664 = v_uv0_1;
                                                            duv_2 = (_e2664 - vec2(0.5f));
                                                            let _e2669 = t0_;
                                                            acc_1 = _e2669.xyz;
                                                            let _e2672 = wblur_1;
                                                            span_1 = (_e2672 * 0.52f);
                                                            loop {
                                                                let _e2679 = k_2;
                                                                if !((_e2679 <= 3i)) {
                                                                    break;
                                                                }
                                                                {
                                                                    let _e2686 = k_2;
                                                                    if (_e2686 == 0i) {
                                                                        continue;
                                                                    }
                                                                    let _e2689 = k_2;
                                                                    let _e2691 = span_1;
                                                                    a_4 = (f32(_e2689) * (_e2691 / 3f));
                                                                    let _e2696 = a_4;
                                                                    ca_1 = cos(_e2696);
                                                                    let _e2699 = a_4;
                                                                    sa_1 = sin(_e2699);
                                                                    let _e2704 = ca_1;
                                                                    let _e2705 = duv_2;
                                                                    let _e2708 = sa_1;
                                                                    let _e2709 = duv_2;
                                                                    let _e2713 = sa_1;
                                                                    let _e2714 = duv_2;
                                                                    let _e2717 = ca_1;
                                                                    let _e2718 = duv_2;
                                                                    ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2704 * _e2705.x) - (_e2708 * _e2709.y)), ((_e2713 * _e2714.x) + (_e2717 * _e2718.y))));
                                                                    let _e2725 = acc_1;
                                                                    let _e2726 = ruv_1;
                                                                    let _e2727 = textureSample(slot0_tex, slot0_smp, _e2726);
                                                                    acc_1 = (_e2725 + _e2727.xyz);
                                                                }
                                                                continuing {
                                                                    let _e2683 = k_2;
                                                                    k_2 = (_e2683 + 1i);
                                                                }
                                                            }
                                                            let _e2730 = base;
                                                            let _e2731 = acc_1;
                                                            let _e2735 = wblur_1;
                                                            base = mix(_e2730, (_e2731 / vec3(7f)), vec3((_e2735 * 0.88f)));
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2740 = submat;
                                            if (_e2740 == 24u) {
                                                {
                                                    let _e2743 = flags;
                                                    if ((_e2743 & kFlagSlot1_) != 0u) {
                                                        let _e2747 = t1_;
                                                        local_103 = (_e2747.xyz * 0.55f);
                                                    } else {
                                                        local_103 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                    }
                                                    let _e2756 = local_103;
                                                    base = _e2756;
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
                                        let _e2763 = kAllowOpaqueMats;
                                        let _e2764 = klass;
                                        if (_e2763 && (_e2764 == kWorld)) {
                                            {
                                                let _e2767 = draw_tint;
                                                base = _e2767.xyz;
                                                reflectivity = 0.02f;
                                                gloss = 0.05f;
                                            }
                                        } else {
                                            let _e2771 = kAllowOpaqueMats;
                                            let _e2772 = klass;
                                            if (_e2771 && (_e2772 == kCarbon)) {
                                                {
                                                    let _e2775 = t0_;
                                                    let _e2777 = flags;
                                                    if ((_e2777 & kFlagSlot1_) != 0u) {
                                                        let _e2781 = t1_;
                                                        local_104 = _e2781.xyz;
                                                    } else {
                                                        local_104 = vec3(1f);
                                                    }
                                                    let _e2786 = local_104;
                                                    base = (_e2775.xyz * _e2786);
                                                    is_clearcoat = true;
                                                    coat_uses_smooth_normal = true;
                                                    paint_metallic = 0.12f;
                                                    paint_scale = 0.85f;
                                                    reflectivity = 0.06f;
                                                    gloss = 0.88f;
                                                }
                                            } else {
                                                let _e2794 = kAllowOpaqueMats;
                                                let _e2795 = klass;
                                                if (_e2794 && (_e2795 == kOpaque)) {
                                                    {
                                                        let _e2798 = flags;
                                                        if ((_e2798 & kFlagGrille) != 0u) {
                                                            {
                                                                gloss = 0.25f;
                                                                reflectivity = 0.04f;
                                                            }
                                                        } else {
                                                            let _e2804 = flags;
                                                            if ((_e2804 & kFlagFlat) != 0u) {
                                                                {
                                                                    gloss = 0.15f;
                                                                    reflectivity = 0.03f;
                                                                }
                                                            } else {
                                                                let _e2810 = submat;
                                                                if (_e2810 == 18u) {
                                                                    {
                                                                        let _e2813 = flags;
                                                                        if ((_e2813 & kFlagNoSlot0_) == 0u) {
                                                                            let _e2819 = t0_;
                                                                            local_105 = mix(vec3(0.35f), clamp(_e2819.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                        } else {
                                                                            local_105 = vec3(1f);
                                                                        }
                                                                        let _e2832 = local_105;
                                                                        ao = _e2832;
                                                                        let _e2834 = flags;
                                                                        if ((_e2834 & kFlagSlot1_) != 0u) {
                                                                            let _e2842 = t1_;
                                                                            local_106 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e2842.xyz * 0.35f), vec3(0.7f));
                                                                        } else {
                                                                            local_106 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                        }
                                                                        let _e2854 = local_106;
                                                                        uc = _e2854;
                                                                        let _e2856 = uc;
                                                                        let _e2857 = ao;
                                                                        base = (_e2856 * _e2857);
                                                                        gloss = 0.1f;
                                                                        reflectivity = 0.02f;
                                                                    }
                                                                } else {
                                                                    let _e2861 = flags;
                                                                    if ((_e2861 & kFlagNoSlot0_) != 0u) {
                                                                        {
                                                                            base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                            gloss = 0.15f;
                                                                            reflectivity = 0.025f;
                                                                        }
                                                                    } else {
                                                                        let _e2871 = t0_;
                                                                        let _e2875 = n_geom;
                                                                        if ((_e2871.w < 0.1f) && (_e2875.y < -0.45f)) {
                                                                            {
                                                                                let _e2887 = t0_;
                                                                                base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e2887.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e2900 = kAllowOpaqueMats;
            let _e2903 = kIsInstPass;
            let _e2907 = klass;
            let _e2909 = klass;
            let _e2912 = klass;
            let _e2915 = klass;
            let _e2918 = klass;
            let _e2920 = flags;
            if (((_e2900 && !(kCarClean)) && !((kMobileFast && _e2903))) && (((((_e2907 == kPaint) || (_e2909 == kOpaque)) || (_e2912 == kCarbon)) || (_e2915 == kRim)) || ((_e2918 == kLamp) && ((_e2920 & kFlagDamageMap) != 0u)))) {
                {
                    let _e2927 = kIsInstPass;
                    let _e2928 = flags;
                    inst_dd = (_e2927 || ((_e2928 & kFlagInstanced) != 0u));
                    let _e2934 = frame;
                    dmg_zones_v = _e2934.damage_zones;
                    let _e2937 = frame;
                    dmg_scratch_v = _e2937.damage_dirt.w;
                    let _e2941 = frame;
                    body_dirt_v = _e2941.damage_dirt.x;
                    let _e2945 = inst_dd;
                    if _e2945 {
                        {
                            let _e2946 = v_instance_1;
                            let _e2948 = global.car_instances[_e2946];
                            zbits = u32(round(max(_e2948.pad.y, 0f)));
                            let _e2956 = zbits;
                            let _e2960 = zbits;
                            let _e2966 = zbits;
                            let _e2972 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e2956 & 63u)), f32(((_e2960 >> 6u) & 63u)), f32(((_e2966 >> 12u) & 63u)), f32(((_e2972 >> 18u) & 63u))) * 0.015873017f);
                            let _e2983 = v_instance_1;
                            let _e2985 = global.car_instances[_e2983];
                            dmg_scratch_v = clamp(_e2985.pad.z, 0f, 1f);
                            let _e2991 = v_instance_1;
                            let _e2993 = global.car_instances[_e2991];
                            dbits = u32(round(max(_e2993.pad.w, 0f)));
                            let _e3001 = dbits;
                            body_dirt_v = (f32((_e3001 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3011 = v_local_pos_1;
                    let _e3015 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3011.z)) * _e3015.x);
                    let _e3021 = v_local_pos_1;
                    let _e3024 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3021.z) * _e3024.y);
                    let _e3030 = v_local_pos_1;
                    let _e3034 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3030.x)) * _e3034.z);
                    let _e3040 = v_local_pos_1;
                    let _e3043 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3040.x) * _e3043.w);
                    let _e3047 = z_front;
                    let _e3048 = z_rear;
                    let _e3050 = x_left;
                    let _e3051 = x_right;
                    local_dmg = clamp(max(max(_e3047, _e3048), max(_e3050, _e3051)), 0f, 1f);
                    let _e3058 = local_dmg;
                    let _e3061 = dmg_scratch_v;
                    if ((_e3058 > 0.02f) && (_e3061 > 0.01f)) {
                        {
                            let _e3065 = local_dmg;
                            let _e3066 = dmg_scratch_v;
                            dmg_amt = clamp((_e3065 * _e3066), 0f, 1f);
                            let _e3072 = kIsPlayerDrive;
                            let _e3074 = inst_dd;
                            if ((kMobileFast || _e3072) || _e3074) {
                                local_107 = 0.55f;
                            } else {
                                let _e3079 = v_local_pos_1;
                                let _e3083 = v_local_pos_1;
                                let _e3088 = v_local_pos_1;
                                let _e3093 = fbm(vec2<f32>(((_e3079.z * 7.5f) + (_e3083.x * 3f)), (_e3088.y * 22f)));
                                local_107 = smoothstep(0.48f, 0.84f, _e3093);
                            }
                            let _e3096 = local_107;
                            streak = _e3096;
                            let _e3105 = flags;
                            if ((_e3105 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3109 = v_uv0_1;
                                    let _e3110 = textureSample(damage_map_tex, damage_map_smp, _e3109);
                                    dm = _e3110;
                                    let _e3112 = dm;
                                    let _e3114 = t0_;
                                    alpha_delta = clamp((_e3112.w - _e3114.w), 0f, 1f);
                                    let _e3123 = dm;
                                    let _e3125 = t0_;
                                    let _e3131 = t0_;
                                    let _e3133 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3123.xyz - _e3125.xyz))) * step(0.95f, min(_e3131.w, _e3133.w)));
                                    let _e3139 = alpha_delta;
                                    let _e3140 = opaque_delta;
                                    tex_dmg = max(_e3139, _e3140);
                                    let _e3143 = tex_dmg;
                                    let _e3146 = dmg_amt;
                                    let _e3151 = dmg_amt;
                                    scratch_mask = clamp(((_e3143 * smoothstep(0.02f, 0.55f, _e3146)) * (0.45f + (0.55f * _e3151))), 0f, 0.92f);
                                    let _e3158 = dm;
                                    dm_safe = min(_e3158.xyz, vec3(0.36f));
                                    let _e3174 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3174)));
                                    let _e3179 = dm_safe;
                                    let _e3180 = bare_metal;
                                    let _e3183 = tex_dmg;
                                    dmg_col = mix(_e3179, _e3180, vec3((smoothstep(0.5f, 0.9f, _e3183) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3189 = v_uv0_1;
                                    let _e3192 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3189 * 4f));
                                    dp_4 = _e3192.xyz;
                                    let _e3195 = streak;
                                    let _e3196 = dmg_amt;
                                    scratch_mask = clamp(((_e3195 * _e3196) * 0.65f), 0f, 0.65f);
                                    let _e3207 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3207, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3214 = base;
                            let _e3215 = dmg_col;
                            let _e3216 = scratch_mask;
                            base = mix(_e3214, _e3215, vec3(_e3216));
                            let _e3219 = gloss;
                            let _e3221 = scratch_mask;
                            gloss = mix(_e3219, 0.14f, (_e3221 * 0.85f));
                            let _e3225 = metal;
                            let _e3229 = scratch_mask;
                            metal = mix(_e3225, 0.45f, smoothstep(0.5f, 0.88f, _e3229));
                            let _e3232 = coat_mask;
                            let _e3234 = scratch_mask;
                            coat_mask = (_e3232 * (1f - (_e3234 * 0.92f)));
                        }
                    }
                    let _e3239 = body_dirt_v;
                    if (_e3239 > 0.01f) {
                        {
                            let _e3245 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3245.y));
                            let _e3250 = v_local_pos_1;
                            let _e3254 = v_local_pos_1;
                            let _e3258 = v_local_pos_1;
                            dirt_uv = ((_e3250.xz * 0.75f) + vec2<f32>((_e3254.y * 0.9f), (_e3258.y * 0.6f)));
                            let _e3265 = dirt_uv;
                            let _e3268 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3265 * 2.5f));
                            dpat = _e3268;
                            let _e3270 = inst_dd;
                            let _e3272 = frame;
                            has_car_dirt = (!(_e3270) && ((u32((max(_e3272.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3290 = has_car_dirt;
                            let _e3291 = flags;
                            let _e3296 = klass;
                            if ((_e3290 && ((_e3291 & kFlagNoSlot0_) == 0u)) && (_e3296 != kRim)) {
                                {
                                    let _e3299 = v_uv0_1;
                                    let _e3300 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3299);
                                    dmsk = _e3300;
                                    let _e3302 = dmsk;
                                    let _e3304 = dmsk;
                                    let _e3306 = dmsk;
                                    m_1 = clamp(max(_e3302.x, max(_e3304.y, _e3306.w)), 0.05f, 1f);
                                    let _e3313 = body_dirt_v;
                                    let _e3316 = low_mask;
                                    let _e3319 = m_1;
                                    dirt = clamp(((_e3313 * mix(0.45f, 1.05f, _e3316)) * _e3319), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3324 = dirt_uv;
                                    let _e3327 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3324 * 1.2f));
                                    dmsk_1 = _e3327;
                                    let _e3329 = dmsk_1;
                                    let _e3331 = dmsk_1;
                                    m_1 = clamp(max(_e3329.x, _e3331.w), 0.15f, 1f);
                                    let _e3337 = body_dirt_v;
                                    let _e3338 = low_mask;
                                    let _e3344 = m_1;
                                    dirt = clamp(((_e3337 * ((_e3338 * 0.85f) + 0.2f)) * _e3344), 0f, 0.88f);
                                }
                            }
                            let _e3353 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3353.xyz * 0.45f), vec3(0.65f));
                            let _e3361 = base;
                            let _e3362 = mud_col;
                            let _e3363 = dirt;
                            base = mix(_e3361, _e3362, vec3(_e3363));
                            let _e3366 = gloss;
                            let _e3368 = dirt;
                            gloss = mix(_e3366, 0.08f, (_e3368 * 0.92f));
                            let _e3372 = metal;
                            let _e3374 = dirt;
                            metal = mix(_e3372, 0f, (_e3374 * 0.95f));
                            let _e3378 = coat_mask;
                            let _e3380 = dirt;
                            coat_mask = (_e3378 * (1f - (_e3380 * 0.95f)));
                        }
                    }
                }
            }
            let _e3387 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3387);
            let _e3390 = klass;
            let _e3392 = klass;
            let _e3395 = klass;
            let _e3397 = submat;
            if (((_e3390 == kInterior) || (_e3392 == kGauge)) || ((_e3395 == kChrome) && (_e3397 == 24u))) {
                let _e3402 = occlusion;
                occlusion = (_e3402 * 0.72f);
            }
            let _e3405 = frame;
            let _e3412 = safe_unit(_e3405.key_light.xyz, vec3<f32>(0f, 1f, 0f));
            key = _e3412;
            let _e3414 = view;
            let _e3415 = key;
            let _e3416 = safe_half_vec(_e3414, _e3415);
            h_6 = _e3416;
            let _e3418 = n_6;
            let _e3419 = h_6;
            nh_3 = clamp(dot(_e3418, _e3419), 0f, 1f);
            let _e3425 = n_6;
            let _e3426 = key;
            ndl = clamp(dot(_e3425, _e3426), 0f, 1f);
            let _e3446 = occlusion;
            occ_refl = _e3446;
            let _e3453 = frame;
            if (kDriveMode || (_e3453.drive.w > 0.5f)) {
                {
                    let _e3459 = frame;
                    let _e3462 = frame;
                    if (dot(_e3459.drive.xyz, _e3462.drive.xyz) > 0.000001f) {
                        let _e3468 = frame;
                        local_108 = normalize(_e3468.drive.xyz);
                    } else {
                        local_108 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e3477 = local_108;
                    up_3 = _e3477;
                    let _e3478 = frame;
                    if (_e3478.car_sun_color.w >= 0f) {
                        let _e3483 = frame;
                        local_110 = _e3483.car_sun_color.xyz;
                    } else {
                        let _e3486 = frame;
                        if (_e3486.sun_color.w >= 0f) {
                            let _e3491 = frame;
                            local_109 = (_e3491.sun_color.xyz * 0.48f);
                        } else {
                            local_109 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3507 = local_109;
                        local_110 = _e3507;
                    }
                    let _e3509 = local_110;
                    sun_col_1 = _e3509;
                    let _e3511 = frame;
                    if (_e3511.sun_color.w >= 0f) {
                        let _e3516 = frame;
                        local_111 = _e3516.car_light_top.xyz;
                    } else {
                        local_111 = kSkyColour;
                    }
                    let _e3520 = local_111;
                    sky_col = _e3520;
                    let _e3522 = frame;
                    if (_e3522.sun_color.w >= 0f) {
                        let _e3527 = frame;
                        local_112 = _e3527.car_light_bot.xyz;
                    } else {
                        local_112 = kGroundColour;
                    }
                    let _e3531 = local_112;
                    gnd_col_1 = _e3531;
                    let _e3533 = gnd_col_1;
                    if (dot(_e3533, vec3(1f)) < 0.02f) {
                        {
                            let _e3539 = frame;
                            if (_e3539.sun_color.w >= 0f) {
                                let _e3544 = frame;
                                local_113 = _e3544.ground_color.xyz;
                            } else {
                                local_113 = kGroundColour;
                            }
                            let _e3548 = local_113;
                            world_gnd = _e3548;
                            let _e3550 = world_gnd;
                            let _e3553 = sky_col;
                            gnd_col_1 = max((_e3550 * 0.45f), (_e3553 * 0.16f));
                        }
                    }
                    let _e3557 = frame;
                    if (_e3557.sun_color.w >= 0f) {
                        let _e3562 = frame;
                        local_114 = clamp(_e3562.sun_color.w, 0f, 1f);
                    } else {
                        let _e3568 = frame;
                        local_114 = clamp(_e3568.shadow.z, 0f, 1f);
                    }
                    let _e3575 = local_114;
                    shadow_scale = _e3575;
                    let _e3577 = kIsInstPass;
                    let _e3578 = kIsGlassBlend;
                    let _e3580 = flags;
                    fast_car_sh = (_e3577 || ((kMobileFast && _e3578) && ((_e3580 & kFlagInstanced) != 0u)));
                    let _e3587 = shadow_scale;
                    let _e3590 = ndl;
                    if ((_e3587 > 0.001f) && (_e3590 > 0f)) {
                        let _e3594 = v_position_1;
                        let _e3595 = n_geom;
                        let _e3596 = fast_car_sh;
                        let _e3597 = drive_shadow(_e3594, _e3595, _e3596);
                        local_115 = _e3597;
                    } else {
                        local_115 = 1f;
                    }
                    let _e3600 = local_115;
                    raw_lit = _e3600;
                    let _e3604 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3604);
                    let _e3609 = raw_lit;
                    let _e3610 = term_w;
                    let _e3612 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3609, _e3610), _e3612);
                    let _e3614 = frame;
                    if (_e3614.sun_color.w >= 0f) {
                        let _e3619 = frame;
                        local_116 = max(_e3619.car_light_top.w, 0.01f);
                    } else {
                        local_116 = 1f;
                    }
                    let _e3626 = local_116;
                    ibl_amb = _e3626;
                    let _e3629 = lit_2;
                    let _e3631 = shadow_scale;
                    let _e3633 = shadow_ambient_tint(((1f - _e3629) * _e3631));
                    sh_amb_tint = _e3633;
                    let _e3635 = sun_col_1;
                    let _e3636 = ndl;
                    let _e3638 = lit_2;
                    let _e3642 = occlusion;
                    let _e3645 = gnd_col_1;
                    let _e3646 = sky_col;
                    let _e3649 = n_6;
                    let _e3650 = up_3;
                    let _e3656 = ibl_amb;
                    let _e3658 = occlusion;
                    let _e3660 = sh_amb_tint;
                    diffuse_light = ((((_e3635 * _e3636) * _e3638) * mix(0.6f, 1f, _e3642)) + (((mix(_e3645, _e3646, vec3((0.5f + (0.5f * dot(_e3649, _e3650))))) * _e3656) * _e3658) * _e3660));
                    let _e3663 = kIsGlassBlend;
                    let _e3665 = flags;
                    skip_inst_glass_lights = ((kMobileFast && _e3663) && ((_e3665 & kFlagInstanced) != 0u));
                    if kMobileFast {
                        let _e3671 = kIsInstPass;
                        if _e3671 {
                            local_117 = 2i;
                        } else {
                            local_117 = 4i;
                        }
                        let _e3675 = local_117;
                        local_118 = _e3675;
                    } else {
                        local_118 = 24i;
                    }
                    let _e3678 = local_118;
                    hl_cap = _e3678;
                    let _e3680 = headlights;
                    let _e3686 = hl_cap;
                    hl_count = min(i32((_e3680.count_night.x + 0.5f)), _e3686);
                    let _e3689 = headlights;
                    hl_night = _e3689.count_night.y;
                    let _e3694 = skip_inst_glass_lights;
                    let _e3697 = hl_count;
                    let _e3701 = hl_night;
                    if kMobileFast {
                        local_119 = 0.02f;
                    } else {
                        local_119 = 0.004f;
                    }
                    let _e3705 = local_119;
                    let _e3709 = kIsInstPass;
                    let _e3712 = eye_dist;
                    if ((((!(kCarDayOnly) && !(_e3694)) && (_e3697 > 0i)) && (_e3701 > _e3705)) && ((!(kMobileFast) || !(_e3709)) || (_e3712 < 36f))) {
                        {
                            loop {
                                let _e3722 = i_3;
                                let _e3723 = hl_count;
                                if !((_e3722 < _e3723)) {
                                    break;
                                }
                                {
                                    let _e3729 = i_3;
                                    let _e3732 = headlights.beams[_e3729];
                                    origin = _e3732.origin_range.xyz;
                                    let _e3736 = i_3;
                                    let _e3739 = headlights.beams[_e3736];
                                    range = _e3739.origin_range.w;
                                    let _e3743 = v_position_1;
                                    let _e3744 = origin;
                                    to_p = (_e3743 - _e3744);
                                    let _e3747 = to_p;
                                    let _e3748 = to_p;
                                    d2_1 = dot(_e3747, _e3748);
                                    let _e3751 = d2_1;
                                    let _e3752 = range;
                                    let _e3753 = range;
                                    let _e3756 = d2_1;
                                    if ((_e3751 >= (_e3752 * _e3753)) || (_e3756 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3760 = i_3;
                                    let _e3763 = headlights.beams[_e3760];
                                    bdir = _e3763.dir_power.xyz;
                                    let _e3767 = to_p;
                                    let _e3768 = bdir;
                                    if (dot(_e3767, _e3768) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3772 = i_3;
                                    let _e3775 = headlights.beams[_e3772];
                                    let _e3777 = v_position_1;
                                    c_10 = (_e3775.proj * vec4<f32>(_e3777.x, _e3777.y, _e3777.z, 1f));
                                    let _e3785 = c_10;
                                    if (_e3785.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3789 = c_10;
                                    let _e3791 = c_10;
                                    buv = (((_e3789.xy / vec2(_e3791.w)) * 0.5f) + vec2(0.5f));
                                    let _e3801 = buv;
                                    let _e3805 = buv;
                                    let _e3810 = buv;
                                    let _e3815 = buv;
                                    if ((((_e3801.x <= 0f) || (_e3805.x >= 1f)) || (_e3810.y <= 0f)) || (_e3815.y >= 1f)) {
                                        continue;
                                    }
                                    let _e3820 = buv;
                                    let _e3821 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3820);
                                    ck = _e3821;
                                    let _e3823 = ck;
                                    let _e3825 = ck;
                                    let _e3828 = ck;
                                    let _e3831 = ck;
                                    pattern = (max(max(_e3823.x, _e3825.y), _e3828.z) * max(_e3831.w, 0.25f));
                                    let _e3837 = d2_1;
                                    dist = sqrt(_e3837);
                                    let _e3841 = dist;
                                    let _e3842 = range;
                                    att = pow(clamp(f32((1f - (_e3841 / _e3842))), 0f, 1f), 1.45f);
                                    let _e3854 = buv;
                                    let _e3861 = buv;
                                    let _e3869 = buv;
                                    let _e3877 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e3854.x)) * (1f - smoothstep(0.92f, 1f, f32(_e3861.x)))) * smoothstep(0f, 0.08f, f32(_e3869.y))) * (1f - smoothstep(0.92f, 1f, f32(_e3877.y))));
                                    let _e3884 = n_6;
                                    let _e3885 = to_p;
                                    let _e3887 = dist;
                                    facing = max(dot(_e3884, vec3<f32>((-(_e3885) / vec3(_e3887)))), 0f);
                                    let _e3895 = hl_sum;
                                    let _e3896 = i_3;
                                    let _e3899 = headlights.beams[_e3896];
                                    let _e3902 = pattern;
                                    let _e3904 = att;
                                    let _e3906 = edge_1;
                                    let _e3908 = facing;
                                    let _e3910 = i_3;
                                    let _e3913 = headlights.beams[_e3910];
                                    hl_sum = (_e3895 + (((((_e3899.color.xyz * _e3902) * _e3904) * _e3906) * _e3908) * _e3913.dir_power.w));
                                }
                                continuing {
                                    let _e3726 = i_3;
                                    i_3 = (_e3726 + 1i);
                                }
                            }
                            let _e3918 = diffuse_light;
                            let _e3919 = hl_sum;
                            let _e3920 = hl_night;
                            diffuse_light = (_e3918 + ((_e3919 * _e3920) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_120 = 2i;
                    } else {
                        local_120 = 6i;
                    }
                    let _e3928 = local_120;
                    dyn_cap = _e3928;
                    let _e3930 = frame;
                    let _e3937 = dyn_cap;
                    dyn_count = clamp(i32((_e3930.dyn_light_meta.x + 0.5f)), 0i, _e3937);
                    let _e3941 = skip_inst_glass_lights;
                    let _e3944 = dyn_count;
                    if ((!(kCarDayOnly) && !(_e3941)) && (_e3944 > 0i)) {
                        {
                            let _e3953 = gloss;
                            std_pow = mix(12f, 220f, _e3953);
                            loop {
                                let _e3958 = i_4;
                                let _e3959 = dyn_count;
                                if !((_e3958 < _e3959)) {
                                    break;
                                }
                                {
                                    let _e3965 = i_4;
                                    let _e3968 = frame.dyn_light_pos[_e3965];
                                    lpos = _e3968.xyz;
                                    let _e3971 = i_4;
                                    let _e3974 = frame.dyn_light_pos[_e3971];
                                    radius_1 = max(_e3974.w, 0.5f);
                                    let _e3979 = lpos;
                                    let _e3980 = v_position_1;
                                    to_l = (_e3979 - _e3980);
                                    let _e3983 = to_l;
                                    let _e3984 = to_l;
                                    d2_2 = dot(_e3983, _e3984);
                                    let _e3987 = radius_1;
                                    let _e3988 = radius_1;
                                    r2_ = (_e3987 * _e3988);
                                    let _e3991 = d2_2;
                                    let _e3992 = r2_;
                                    let _e3994 = d2_2;
                                    if ((_e3991 >= _e3992) || (_e3994 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e3998 = d2_2;
                                    dist_1 = sqrt(_e3998);
                                    let _e4001 = to_l;
                                    let _e4002 = dist_1;
                                    L = vec3<f32>((_e4001 / vec3(_e4002)));
                                    let _e4007 = n_6;
                                    let _e4008 = L;
                                    ndl_l = max(dot(_e4007, _e4008), 0f);
                                    let _e4013 = ndl_l;
                                    if (_e4013 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4016 = d2_2;
                                    let _e4017 = r2_;
                                    ratio = f32((_e4016 / _e4017));
                                    let _e4022 = ratio;
                                    let _e4023 = ratio;
                                    win = clamp((1f - (_e4022 * _e4023)), 0f, 1f);
                                    let _e4030 = win;
                                    let _e4031 = win;
                                    let _e4035 = d2_2;
                                    att_1 = ((_e4030 * _e4031) / f32((1f + (0.28f * _e4035))));
                                    let _e4041 = i_4;
                                    let _e4044 = frame.dyn_light_col[_e4041];
                                    let _e4046 = att_1;
                                    lcol = (_e4044.xyz * _e4046);
                                    let _e4049 = i_4;
                                    let _e4052 = frame.dyn_light_col[_e4049];
                                    spec_s = max(_e4052.w, 0f);
                                    let _e4057 = dyn_diff;
                                    let _e4058 = lcol;
                                    let _e4059 = ndl_l;
                                    dyn_diff = (_e4057 + (_e4058 * _e4059));
                                    if !(kMobileFast) {
                                        {
                                            let _e4063 = L;
                                            let _e4064 = view;
                                            let _e4065 = safe_half_vec(_e4063, _e4064);
                                            H_l = _e4065;
                                            let _e4067 = n_6;
                                            let _e4068 = H_l;
                                            nh_l = clamp(dot(_e4067, _e4068), 0f, 1f);
                                            let _e4074 = dyn_spec_coat;
                                            let _e4075 = lcol;
                                            let _e4076 = nh_l;
                                            let _e4078 = ggx_d(_e4076, 0.09f);
                                            let _e4082 = ndl_l;
                                            let _e4084 = spec_s;
                                            dyn_spec_coat = (_e4074 + (((_e4075 * (_e4078 * 0.045f)) * _e4082) * _e4084));
                                            let _e4087 = dyn_spec_std;
                                            let _e4088 = lcol;
                                            let _e4089 = nh_l;
                                            let _e4090 = std_pow;
                                            let _e4091 = safe_spec_pow(_e4089, _e4090);
                                            let _e4094 = std_pow;
                                            let _e4100 = ndl_l;
                                            let _e4102 = gloss;
                                            let _e4104 = spec_s;
                                            dyn_spec_std = (_e4087 + (((((_e4088 * f32(_e4091)) * ((_e4094 + 8f) * 0.035f)) * _e4100) * _e4102) * _e4104));
                                        }
                                    }
                                }
                                continuing {
                                    let _e3962 = i_4;
                                    i_4 = (_e3962 + 1i);
                                }
                            }
                            let _e4107 = diffuse_light;
                            let _e4108 = dyn_diff;
                            diffuse_light = (_e4107 + _e4108);
                        }
                    }
                    let _e4110 = sun_col_1;
                    direct_col = _e4110;
                    let _e4111 = klass;
                    let _e4113 = submat;
                    if ((_e4111 == kChrome) && (_e4113 != 24u)) {
                        local_121 = 0.5f;
                    } else {
                        local_121 = 0.3f;
                    }
                    let _e4120 = local_121;
                    damp = _e4120;
                    let _e4122 = occlusion;
                    let _e4123 = damp;
                    let _e4125 = lit_2;
                    occ_refl = (_e4122 * mix(_e4123, 1f, _e4125));
                }
            } else {
                {
                    let _e4128 = frame;
                    fill = normalize(_e4128.fill_light.xyz);
                    let _e4133 = n_6;
                    let _e4135 = env(_e4133, 6f);
                    let _e4136 = frame;
                    let _e4140 = occlusion;
                    let _e4142 = frame;
                    let _e4145 = ndl;
                    let _e4149 = occlusion;
                    let _e4152 = frame;
                    let _e4155 = n_6;
                    let _e4156 = fill;
                    let _e4161 = occlusion;
                    let _e4164 = frame;
                    diffuse_light = (((_e4135 * _e4136.tint_light.xyz) * _e4140) + ((((_e4142.key_light.w * _e4145) * mix(0.5f, 1f, _e4149)) + ((_e4152.fill_light.w * max(dot(_e4155, _e4156), 0f)) * _e4161)) * _e4164.tint_light.xyz));
                    let _e4169 = frame;
                    let _e4172 = frame;
                    direct_col = (_e4169.key_light.w * _e4172.tint_light.xyz);
                }
            }
            let _e4179 = flags;
            if ((kCarPassMode == 0i) && ((_e4179 & kFlagMirror) != 0u)) {
                {
                    let _e4184 = frame;
                    let _e4189 = draw;
                    let _e4195 = draw;
                    if (((_e4184.shadow_far_bias.w > 0.5f) && (_e4189.uv1_.y > 0f)) && (_e4195.uv1_.w > 0f)) {
                        {
                            let _e4205 = submat;
                            if (_e4205 == 10u) {
                                {
                                    u_lo = 0.004f;
                                    u_hi = 0.329f;
                                }
                            } else {
                                let _e4210 = submat;
                                if (_e4210 == 12u) {
                                    {
                                        u_lo = 0.671f;
                                        u_hi = 0.996f;
                                    }
                                }
                            }
                            let _e4215 = draw;
                            mir_mode = u32((max(_e4215.params.w, 0f) + 0.5f));
                            let _e4228 = mir_mode;
                            if ((_e4228 & 1u) != 0u) {
                                {
                                    let _e4233 = v_uv0_1;
                                    let _e4235 = draw;
                                    let _e4239 = draw;
                                    u_loc = clamp(((_e4233.x - _e4235.uv1_.x) * _e4239.uv1_.y), 0f, 1f);
                                    let _e4246 = mir_mode;
                                    if ((_e4246 & 2u) != 0u) {
                                        let _e4252 = u_loc;
                                        u_loc = (1f - _e4252);
                                    }
                                    let _e4254 = v_uv0_1;
                                    let _e4256 = draw;
                                    let _e4260 = draw;
                                    v_loc = clamp(((_e4254.y - _e4256.uv1_.z) * _e4260.uv1_.w), 0f, 1f);
                                    let _e4267 = mir_mode;
                                    if ((_e4267 & 4u) != 0u) {
                                        let _e4273 = v_loc;
                                        v_loc = (1f - _e4273);
                                    }
                                }
                            } else {
                                {
                                    let _e4275 = v_position_1;
                                    let _e4277 = draw;
                                    let _e4281 = draw;
                                    u_loc = clamp(((_e4275.x - _e4277.uv1_.x) * _e4281.uv1_.y), 0f, 1f);
                                    let _e4289 = v_position_1;
                                    let _e4291 = draw;
                                    let _e4295 = draw;
                                    v_loc = clamp((1f - ((_e4289.y - _e4291.uv1_.z) * _e4295.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4303 = u_lo;
                            let _e4304 = u_hi;
                            let _e4306 = u_loc;
                            let _e4309 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4303, _e4304, (1f - _e4306)), clamp(_e4309, 0.01f, 0.99f));
                            let _e4315 = muv_3;
                            let _e4316 = textureSample(mirror_map_tex, mirror_map_smp, _e4315);
                            colour_2 = (_e4316.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4320 = r;
                            let _e4322 = env(_e4320, 0.25f);
                            colour_2 = (_e4322 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4326 = kAllowOpaqueMats;
                let _e4327 = is_clearcoat;
                if (_e4326 && _e4327) {
                    {
                        let _e4329 = coat_uses_smooth_normal;
                        if _e4329 {
                            let _e4330 = n_smooth;
                            local_122 = _e4330;
                        } else {
                            let _e4331 = n_6;
                            local_122 = _e4331;
                        }
                        let _e4333 = local_122;
                        n_coat = _e4333;
                        let _e4337 = kIsInstPass;
                        let _e4340 = coat_uses_smooth_normal;
                        let _e4343 = frame;
                        let _e4349 = eye_dist;
                        let _e4353 = coat_mask;
                        if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e4337)) && !(_e4340)) && (_e4343.phase_b_params.x > 0.5f)) && (_e4349 < 4f)) && (_e4353 > 0.05f)) {
                            {
                                let _e4360 = eye_dist;
                                let _e4363 = coat_mask;
                                peel_fade = ((1f - smoothstep(1.8f, 4f, _e4360)) * _e4363);
                                let _e4366 = n_6;
                                an_p = abs(_e4366);
                                let _e4369 = an_p;
                                let _e4371 = an_p;
                                let _e4374 = an_p;
                                let _e4376 = an_p;
                                if ((_e4369.y >= _e4371.x) && (_e4374.y >= _e4376.z)) {
                                    let _e4380 = v_local_pos_1;
                                    local_124 = _e4380.xz;
                                } else {
                                    let _e4382 = an_p;
                                    let _e4384 = an_p;
                                    if (_e4382.x >= _e4384.z) {
                                        let _e4387 = v_local_pos_1;
                                        local_123 = _e4387.zy;
                                    } else {
                                        let _e4389 = v_local_pos_1;
                                        local_123 = _e4389.xy;
                                    }
                                    let _e4392 = local_123;
                                    local_124 = _e4392;
                                }
                                let _e4394 = local_124;
                                puv = _e4394;
                                let _e4396 = puv;
                                gp_1 = (_e4396 * 115f);
                                let _e4400 = gp_1;
                                let _e4401 = vnoise(_e4400);
                                p0_ = _e4401;
                                let _e4403 = gp_1;
                                let _e4408 = vnoise((_e4403 + vec2<f32>(0.35f, 0f)));
                                let _e4409 = p0_;
                                let _e4411 = gp_1;
                                let _e4416 = vnoise((_e4411 + vec2<f32>(0f, 0.35f)));
                                let _e4417 = p0_;
                                g_peel = vec2<f32>((_e4408 - _e4409), (_e4416 - _e4417));
                                let _e4421 = n_6;
                                let _e4422 = T_frame;
                                let _e4423 = g_peel;
                                let _e4426 = B_frame;
                                let _e4427 = g_peel;
                                let _e4432 = peel_fade;
                                n_coat = normalize((_e4421 + (((_e4422 * _e4423.x) + (_e4426 * _e4427.y)) * (0.045f * _e4432))));
                            }
                        }
                        let _e4437 = view;
                        let _e4439 = n_coat;
                        r_coat = reflect(-(_e4437), _e4439);
                        let _e4442 = n_coat;
                        let _e4443 = view;
                        nv_c = clamp(dot(_e4442, _e4443), 0f, 1f);
                        let _e4449 = n_coat;
                        let _e4450 = key;
                        nl_c = clamp(dot(_e4449, _e4450), 0f, 1f);
                        let _e4456 = n_coat;
                        let _e4457 = h_6;
                        nh_c = clamp(dot(_e4456, _e4457), 0f, 1f);
                        let _e4463 = kIsInstPass;
                        let _e4464 = flags;
                        is_inst = (_e4463 || ((_e4464 & kFlagInstanced) != 0u));
                        let _e4470 = is_inst;
                        if _e4470 {
                            local_125 = 1.55f;
                        } else {
                            let _e4472 = frame;
                            local_125 = clamp(_e4472.paint_shader_a.x, 1f, 5f);
                        }
                        let _e4479 = local_125;
                        p_fidx = _e4479;
                        let _e4481 = is_inst;
                        if _e4481 {
                            local_126 = 0.9f;
                        } else {
                            let _e4483 = frame;
                            local_126 = clamp(_e4483.paint_shader_a.y, 0f, 1.5f);
                        }
                        let _e4490 = local_126;
                        p_fscl = _e4490;
                        let _e4492 = is_inst;
                        if _e4492 {
                            local_127 = 1f;
                        } else {
                            let _e4494 = frame;
                            local_127 = clamp(_e4494.paint_shader_a.z, 0.05f, 2f);
                        }
                        let _e4501 = local_127;
                        p_cube = _e4501;
                        let _e4503 = p_fidx;
                        let _e4506 = p_fidx;
                        f0_ratio = ((_e4503 - 1f) / (_e4506 + 1f));
                        let _e4511 = f0_ratio;
                        let _e4512 = f0_ratio;
                        F0_coat = clamp((_e4511 * _e4512), 0.02f, 0.35f);
                        let _e4519 = nv_c;
                        omv_c = (1f - _e4519);
                        let _e4522 = omv_c;
                        let _e4523 = omv_c;
                        omv_c2_ = (_e4522 * _e4523);
                        let _e4527 = nl_c;
                        oml_c = (1f - _e4527);
                        let _e4530 = oml_c;
                        let _e4531 = oml_c;
                        oml_c2_ = (_e4530 * _e4531);
                        let _e4534 = F0_coat;
                        let _e4536 = F0_coat;
                        let _e4538 = p_fscl;
                        let _e4540 = omv_c2_;
                        let _e4541 = omv_c2_;
                        let _e4543 = omv_c;
                        let _e4547 = F0_coat;
                        let _e4550 = coat_mask;
                        F_coat_v = (clamp((_e4534 + (((1f - _e4536) * _e4538) * ((_e4540 * _e4541) * _e4543))), _e4547, 0.9f) * _e4550);
                        let _e4553 = F0_coat;
                        let _e4555 = F0_coat;
                        let _e4557 = p_fscl;
                        let _e4559 = oml_c2_;
                        let _e4560 = oml_c2_;
                        let _e4562 = oml_c;
                        let _e4566 = F0_coat;
                        let _e4569 = coat_mask;
                        F_coat_l = (clamp((_e4553 + (((1f - _e4555) * _e4557) * ((_e4559 * _e4560) * _e4562))), _e4566, 0.9f) * _e4569);
                        let _e4572 = frame;
                        if (kDriveMode || (_e4572.drive.w > 0.5f)) {
                            local_128 = 0.58f;
                        } else {
                            local_128 = 0.72f;
                        }
                        let _e4581 = local_128;
                        let _e4582 = p_cube;
                        coat_env_scale = (_e4581 * _e4582);
                        let _e4585 = r_coat;
                        let _e4587 = env(_e4585, 0.65f);
                        let _e4588 = frame;
                        let _e4592 = occ_refl;
                        let _e4594 = coat_env_scale;
                        coat_refl = (((_e4587 * _e4588.reflect_tint.xyz) * _e4592) * _e4594);
                        let _e4597 = nh_c;
                        let _e4599 = ggx_d(_e4597, 0.065f);
                        coat_ggx = (f32(_e4599) * 0.022f);
                        let _e4604 = is_inst;
                        let _e4606 = frame;
                        if (!(_e4604) && (_e4606.paint_shader_a.w > 0.001f)) {
                            let _e4612 = nh_c;
                            let _e4613 = frame;
                            let _e4619 = safe_spec_pow(_e4612, clamp(_e4613.paint_shader_d.z, 8f, 256f));
                            let _e4621 = frame;
                            local_129 = ((f32(_e4619) * _e4621.paint_shader_a.w) * 0.35f);
                        } else {
                            local_129 = 0f;
                        }
                        let _e4629 = local_129;
                        xml_spec1_ = _e4629;
                        let _e4631 = direct_col;
                        let _e4632 = coat_ggx;
                        let _e4633 = xml_spec1_;
                        let _e4636 = nl_c;
                        let _e4638 = lit_2;
                        let _e4640 = dyn_spec_coat;
                        let _e4642 = coat_mask;
                        coat_spec = (((((_e4631 * (_e4632 + _e4633)) * _e4636) * _e4638) + _e4640) * _e4642);
                        let _e4646 = F_coat_v;
                        let _e4649 = F_coat_l;
                        base_atten_direct = ((1f - _e4646) * (1f - _e4649));
                        let _e4654 = F_coat_v;
                        base_atten_ibl = (1f - _e4654);
                        let _e4657 = base;
                        let _e4658 = paint_scale;
                        let _e4660 = diffuse_light;
                        let _e4662 = base_atten_ibl;
                        basecoat = (((_e4657 * _e4658) * _e4660) * _e4662);
                        let _e4665 = paint_metallic;
                        if (_e4665 > 0.01f) {
                            {
                                let _e4668 = coat_uses_smooth_normal;
                                if (kMobileFast && !(_e4668)) {
                                    let _e4671 = coat_refl;
                                    let _e4672 = p_cube;
                                    let _e4673 = coat_env_scale;
                                    local_130 = (_e4671 * (_e4672 / max(_e4673, 0.05f)));
                                } else {
                                    let _e4678 = r;
                                    let _e4680 = env(_e4678, 3.4f);
                                    let _e4681 = frame;
                                    let _e4685 = occ_refl;
                                    let _e4687 = p_cube;
                                    local_130 = (((_e4680 * _e4681.reflect_tint.xyz) * _e4685) * _e4687);
                                }
                                let _e4690 = local_130;
                                met_cube = _e4690;
                                let _e4692 = is_inst;
                                if _e4692 {
                                    local_131 = vec4<f32>(3f, 12f, 2f, 4f);
                                } else {
                                    let _e4698 = frame;
                                    local_131 = _e4698.paint_shader_b;
                                }
                                let _e4701 = local_131;
                                ps_b = _e4701;
                                let _e4703 = ps_b;
                                s2_gain = clamp((_e4703.x / 7f), 0.25f, 2.2f);
                                let _e4712 = ps_b;
                                s2_alpha = clamp((sqrt((2f / max((_e4712.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                let _e4726 = nh_3;
                                let _e4727 = s2_alpha;
                                let _e4728 = ggx_d(_e4726, _e4727);
                                let _e4732 = s2_gain;
                                lobe_mid = ((f32(_e4728) * 0.15f) * _e4732);
                                let _e4737 = is_inst;
                                if !((kMobileFast && _e4737)) {
                                    {
                                        let _e4740 = ps_b;
                                        s3_gain = clamp((_e4740.z / 6f), 0.25f, 2.2f);
                                        let _e4749 = ps_b;
                                        s3_alpha = clamp((sqrt((2f / max((_e4749.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                        let _e4763 = nh_3;
                                        let _e4764 = s3_alpha;
                                        let _e4765 = ggx_d(_e4763, _e4764);
                                        let _e4769 = s3_gain;
                                        lobe_broad = ((f32(_e4765) * 0.24f) * _e4769);
                                    }
                                }
                                let _e4771 = base;
                                flake_tint = mix(_e4771, vec3(0.95f), vec3(0.35f));
                                let _e4778 = basecoat;
                                let _e4779 = base;
                                let _e4780 = met_cube;
                                let _e4784 = paint_metallic;
                                let _e4786 = base_atten_ibl;
                                basecoat = (_e4778 + ((((_e4779 * _e4780) * 0.36f) * _e4784) * _e4786));
                                let _e4789 = basecoat;
                                let _e4790 = base;
                                let _e4791 = direct_col;
                                let _e4793 = lobe_mid;
                                let _e4794 = lobe_broad;
                                let _e4797 = ndl;
                                let _e4799 = lit_2;
                                let _e4801 = paint_metallic;
                                let _e4803 = base_atten_direct;
                                basecoat = (_e4789 + ((((((_e4790 * _e4791) * (_e4793 + _e4794)) * _e4797) * _e4799) * _e4801) * _e4803));
                                let _e4810 = is_inst;
                                let _e4813 = flake_boost;
                                if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e4810)) && (_e4813 > 0.01f)) {
                                    {
                                        let _e4817 = v_local_pos_1;
                                        let _e4818 = n_6;
                                        let _e4819 = h_6;
                                        let _e4820 = T_frame;
                                        let _e4821 = B_frame;
                                        let _e4823 = frame;
                                        let _e4826 = eval_multiscale_flake(_e4817, _e4818, _e4819, _e4820, _e4821, 220f, _e4823.phase_b_params.x);
                                        glint = _e4826;
                                        let _e4828 = basecoat;
                                        let _e4829 = flake_tint;
                                        let _e4830 = direct_col;
                                        let _e4832 = glint;
                                        let _e4834 = flake_boost;
                                        let _e4836 = ndl;
                                        let _e4838 = lit_2;
                                        let _e4840 = paint_metallic;
                                        let _e4842 = base_atten_direct;
                                        basecoat = (_e4828 + (((((((_e4829 * _e4830) * _e4832) * _e4834) * _e4836) * _e4838) * _e4840) * _e4842));
                                    }
                                }
                            }
                        }
                        let _e4845 = basecoat;
                        let _e4846 = F_coat_v;
                        let _e4847 = coat_refl;
                        let _e4850 = coat_spec;
                        let _e4852 = emissive;
                        colour_2 = (((_e4845 + (_e4846 * _e4847)) + _e4850) + _e4852);
                    }
                } else {
                    let _e4854 = kAllowOpaqueMats;
                    let _e4855 = kIsInstPass;
                    let _e4859 = klass;
                    let _e4862 = submat;
                    let _e4865 = submat;
                    if (((_e4854 && !((kMobileFast && _e4855))) && (_e4859 == kRim)) && ((_e4862 == 3u) || (_e4865 == 13u))) {
                        {
                            let _e4870 = v_hub_radial_1;
                            let _e4871 = n_6;
                            let _e4872 = v_hub_radial_1;
                            let _e4873 = n_6;
                            rad_v = (_e4870 - (_e4871 * dot(_e4872, _e4873)));
                            let _e4878 = rad_v;
                            rlen = length(_e4878);
                            let _e4881 = rlen;
                            if (_e4881 > 0.0001f) {
                                let _e4884 = rad_v;
                                let _e4885 = rlen;
                                local_132 = (_e4884 / vec3(_e4885));
                            } else {
                                let _e4888 = T_frame;
                                local_132 = _e4888;
                            }
                            let _e4890 = local_132;
                            R_axis = _e4890;
                            let _e4892 = n_6;
                            let _e4893 = R_axis;
                            T_axis = normalize(cross(_e4892, _e4893));
                            let _e4897 = n_6;
                            let _e4898 = h_6;
                            let _e4899 = T_axis;
                            let _e4900 = R_axis;
                            let _e4903 = aniso_ggx_d(_e4897, _e4898, _e4899, _e4900, 0.09f, 0.45f);
                            d_aniso = _e4903;
                            let _e4907 = base;
                            let _e4910 = metal;
                            rotor_f0_ = mix(vec3(0.04f), (_e4907 * 1.15f), vec3(_e4910));
                            let _e4915 = nv;
                            omv_rot = (1f - _e4915);
                            let _e4918 = omv_rot;
                            let _e4919 = omv_rot;
                            omv_rot2_ = (_e4918 * _e4919);
                            let _e4922 = rotor_f0_;
                            let _e4925 = rotor_f0_;
                            let _e4927 = omv_rot2_;
                            let _e4928 = omv_rot2_;
                            let _e4930 = omv_rot;
                            rotor_f = (_e4922 + ((vec3(1f) - _e4925) * ((_e4927 * _e4928) * _e4930)));
                            let _e4935 = direct_col;
                            let _e4936 = rotor_f;
                            let _e4938 = d_aniso;
                            let _e4942 = ndl;
                            let _e4944 = lit_2;
                            let _e4946 = dyn_spec_std;
                            aniso_spec = (((((_e4935 * _e4936) * (_e4938 * 0.18f)) * _e4942) * _e4944) + (_e4946 * 0.45f));
                            let _e4954 = kIsInstPass;
                            if !(_e4954) {
                                {
                                    let _e4958 = flags;
                                    if ((_e4958 & kFlagInstanced) == 0u) {
                                        {
                                            let _e4962 = v_local_pos_1;
                                            disc_r = length(_e4962.yz);
                                            let _e4966 = draw;
                                            let _e4971 = draw;
                                            if ((_e4966.params.w >= 0.08f) && (_e4971.params.w <= 0.3f)) {
                                                let _e4977 = draw;
                                                local_133 = _e4977.params.w;
                                            } else {
                                                local_133 = 0.175f;
                                            }
                                            let _e4982 = local_133;
                                            rotor_r = _e4982;
                                            let _e4984 = rotor_r;
                                            let _e4987 = rotor_r;
                                            let _e4990 = disc_r;
                                            let _e4993 = rotor_r;
                                            let _e4996 = rotor_r;
                                            let _e4999 = disc_r;
                                            pad_ring = (smoothstep((_e4984 * 0.42f), (_e4987 * 0.64f), _e4990) * (1f - smoothstep((_e4993 * 0.94f), (_e4996 * 1.18f), _e4999)));
                                            let _e5004 = submat;
                                            let _e5007 = v_position_1;
                                            is_rear_rotor = ((_e5004 == 13u) || (_e5007.z > 0.15f));
                                            let _e5013 = frame;
                                            let _e5016 = frame;
                                            front_h = max(_e5013.dyn_light_meta.y, _e5016.phase_b_params.y);
                                            let _e5021 = frame;
                                            let _e5026 = frame;
                                            if ((_e5021.dyn_light_meta.y > 0.0001f) || (_e5026.dyn_light_meta.z > 0.0001f)) {
                                                let _e5032 = frame;
                                                local_134 = _e5032.dyn_light_meta.z;
                                            } else {
                                                let _e5035 = frame;
                                                local_134 = (_e5035.phase_b_params.y * 0.4286f);
                                            }
                                            let _e5041 = local_134;
                                            rear_h = _e5041;
                                            let _e5043 = is_rear_rotor;
                                            if _e5043 {
                                                let _e5044 = rear_h;
                                                local_135 = _e5044;
                                            } else {
                                                let _e5045 = front_h;
                                                local_135 = _e5045;
                                            }
                                            let _e5047 = local_135;
                                            rotor_heat = _e5047;
                                            let _e5048 = rotor_heat;
                                            let _e5049 = blackbody_rotor_rgb(_e5048);
                                            let _e5050 = pad_ring;
                                            thermal_glow = (_e5049 * _e5050);
                                        }
                                    }
                                }
                            }
                            let _e5052 = r;
                            let _e5054 = gloss;
                            let _e5058 = env(_e5052, ((1f - _e5054) * 6f));
                            let _e5059 = frame;
                            let _e5063 = occ_refl;
                            reflection = ((_e5058 * _e5059.reflect_tint.xyz) * _e5063);
                            let _e5066 = base;
                            let _e5068 = metal;
                            let _e5071 = diffuse_light;
                            let _e5073 = rotor_f;
                            let _e5074 = reflection;
                            let _e5079 = aniso_spec;
                            let _e5081 = thermal_glow;
                            let _e5083 = emissive;
                            colour_2 = ((((((_e5066 * (1f - _e5068)) * _e5071) + ((_e5073 * _e5074) * 0.85f)) + _e5079) + _e5081) + _e5083);
                        }
                    } else {
                        {
                            let _e5086 = nv;
                            omv_std = (1f - _e5086);
                            let _e5089 = omv_std;
                            let _e5090 = omv_std;
                            omv_std2_ = (_e5089 * _e5090);
                            let _e5093 = reflectivity;
                            let _e5094 = gloss;
                            let _e5095 = reflectivity;
                            let _e5097 = reflectivity;
                            let _e5099 = omv_std2_;
                            let _e5100 = omv_std2_;
                            let _e5102 = omv_std;
                            fresnel = (_e5093 + ((max(_e5094, _e5095) - _e5097) * ((_e5099 * _e5100) * _e5102)));
                            let _e5107 = fresnel;
                            let _e5109 = base;
                            let _e5112 = fresnel;
                            let _e5115 = metal;
                            specular_colour = mix(vec3(_e5107), (_e5109 * mix(0.5f, 1f, _e5112)), vec3(_e5115));
                            let _e5121 = gloss;
                            let _e5122 = gloss;
                            env_gain = mix(0.12f, 1f, (_e5121 * _e5122));
                            let _e5126 = klass;
                            if (_e5126 == kInterior) {
                                {
                                    let _e5128 = submat;
                                    if (_e5128 == 23u) {
                                        local_138 = 0f;
                                    } else {
                                        let _e5132 = submat;
                                        if (_e5132 == 19u) {
                                            local_137 = 0.18f;
                                        } else {
                                            let _e5136 = submat;
                                            if (_e5136 == 5u) {
                                                local_136 = 0.1f;
                                            } else {
                                                local_136 = 0.02f;
                                            }
                                            let _e5142 = local_136;
                                            local_137 = _e5142;
                                        }
                                        let _e5144 = local_137;
                                        local_138 = _e5144;
                                    }
                                    let _e5146 = local_138;
                                    env_gain = _e5146;
                                }
                            } else {
                                let _e5147 = klass;
                                let _e5149 = submat;
                                if ((_e5147 == kChrome) && (_e5149 == 24u)) {
                                    {
                                        env_gain = 0.3f;
                                    }
                                } else {
                                    let _e5154 = is_matte_paint;
                                    let _e5155 = kIsInstPass;
                                    let _e5158 = flags;
                                    if ((_e5154 && !(_e5155)) && ((_e5158 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e5163 = frame;
                                            env_gain = clamp((_e5163.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                        }
                                    }
                                }
                            }
                            let _e5171 = env_gain;
                            if (_e5171 > 0.01f) {
                                let _e5174 = r;
                                let _e5176 = gloss;
                                let _e5180 = env(_e5174, ((1f - _e5176) * 6f));
                                let _e5181 = frame;
                                let _e5185 = occ_refl;
                                let _e5187 = env_gain;
                                local_139 = (((_e5180 * _e5181.reflect_tint.xyz) * _e5185) * _e5187);
                            } else {
                                local_139 = vec3(0f);
                            }
                            let _e5192 = local_139;
                            reflection_1 = _e5192;
                            let _e5196 = gloss;
                            spec_exp = mix(8f, 400f, _e5196);
                            let _e5199 = gloss;
                            spec_gain = _e5199;
                            let _e5201 = klass;
                            if (_e5201 == kInterior) {
                                {
                                    let _e5203 = submat;
                                    if (_e5203 == 23u) {
                                        {
                                            spec_gain = 0f;
                                        }
                                    } else {
                                        let _e5207 = submat;
                                        let _e5210 = submat;
                                        if ((_e5207 == 5u) || (_e5210 == 19u)) {
                                            {
                                                let _e5216 = gloss;
                                                spec_exp = mix(16f, 120f, _e5216);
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
                                let _e5220 = is_matte_paint;
                                let _e5221 = kIsInstPass;
                                let _e5224 = flags;
                                if ((_e5220 && !(_e5221)) && ((_e5224 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e5229 = frame;
                                        spec_exp = clamp(_e5229.paint_shader_b.y, 4f, 64f);
                                        let _e5235 = frame;
                                        spec_gain = clamp((_e5235.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                    }
                                }
                            }
                            let _e5243 = nh_3;
                            let _e5244 = spec_exp;
                            let _e5245 = safe_spec_pow(_e5243, _e5244);
                            spec_pow_v = f32(_e5245);
                            let _e5248 = frame;
                            if (kDriveMode || (_e5248.drive.w > 0.5f)) {
                                let _e5254 = direct_col;
                                let _e5255 = spec_pow_v;
                                let _e5257 = spec_exp;
                                let _e5265 = ndl;
                                let _e5267 = lit_2;
                                let _e5269 = spec_gain;
                                let _e5271 = dyn_spec_std;
                                let _e5272 = klass;
                                if (_e5272 == kInterior) {
                                    let _e5274 = spec_gain;
                                    local_140 = _e5274;
                                } else {
                                    local_140 = 1f;
                                }
                                let _e5277 = local_140;
                                local_141 = ((((((_e5254 * _e5255) * min(((_e5257 + 8f) * 0.04f), 12f)) * _e5265) * _e5267) * _e5269) + (_e5271 * _e5277));
                            } else {
                                let _e5280 = spec_pow_v;
                                let _e5281 = direct_col;
                                let _e5283 = spec_gain;
                                local_141 = ((_e5280 * _e5281) * _e5283);
                            }
                            let _e5286 = local_141;
                            highlight = _e5286;
                            let _e5288 = base;
                            let _e5290 = metal;
                            let _e5293 = diffuse_light;
                            let _e5295 = specular_colour;
                            let _e5296 = reflection_1;
                            let _e5297 = highlight;
                            let _e5301 = emissive;
                            colour_2 = ((((_e5288 * (1f - _e5290)) * _e5293) + (_e5295 * (_e5296 + _e5297))) + _e5301);
                            let _e5303 = kAllowOpaqueMats;
                            let _e5304 = kIsInstPass;
                            let _e5308 = klass;
                            if ((_e5303 && !((kMobileFast && _e5304))) && (_e5308 == kTyre)) {
                                {
                                    let _e5311 = nh_3;
                                    let _e5312 = nh_3;
                                    nh2_ = (_e5311 * _e5312);
                                    let _e5315 = nh2_;
                                    let _e5316 = nh2_;
                                    let _e5318 = nh_3;
                                    let _e5322 = ndl;
                                    let _e5324 = lit_2;
                                    rubber_spec = (((((_e5315 * _e5316) * _e5318) * 0.16f) * _e5322) * _e5324);
                                    let _e5327 = omv_std2_;
                                    let _e5328 = omv_std;
                                    rubber_rim = ((_e5327 * _e5328) * 0.06f);
                                    if kMobileFast {
                                        let _e5333 = diffuse_light;
                                        local_142 = _e5333;
                                    } else {
                                        let _e5334 = n_6;
                                        let _e5336 = env(_e5334, 5f);
                                        local_142 = _e5336;
                                    }
                                    let _e5338 = local_142;
                                    tyre_env = _e5338;
                                    let _e5340 = colour_2;
                                    let _e5341 = direct_col;
                                    let _e5342 = rubber_spec;
                                    let _e5344 = tyre_env;
                                    let _e5345 = rubber_rim;
                                    let _e5347 = occlusion;
                                    colour_2 = (_e5340 + ((_e5341 * _e5342) + ((_e5344 * _e5345) * _e5347)));
                                }
                            }
                        }
                    }
                }
            }
            let _e5351 = frame;
            let _e5359 = flags;
            if ((kDriveMode || (_e5351.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e5359 & kFlagMirror) == 0u))) {
                {
                    let _e5365 = colour_2;
                    let _e5366 = eye_dist;
                    let _e5367 = view;
                    let _e5369 = up_3;
                    let _e5370 = key;
                    let _e5373 = apply_car_haze_dir(_e5365, _e5366, -(_e5367), _e5369, _e5370, 1f, false);
                    colour_2 = _e5373;
                }
            }
            let _e5374 = colour_2;
            let _e5375 = frame;
            colour_2 = (_e5374 * _e5375.options.x);
            let _e5379 = alpha_2;
            out_a = _e5379;
            let _e5384 = kAllowOpaqueMats;
            let _e5386 = klass;
            let _e5389 = flags;
            let _e5396 = flags;
            if (((((kLinearOut && kEnableSsr) && _e5384) && (_e5386 != kGlass)) && ((_e5389 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e5396 & kFlagMirror) == 0u))) {
                {
                    let _e5402 = is_clearcoat;
                    if _e5402 {
                        {
                            let _e5404 = coat_mask;
                            out_a = clamp((0.52f * _e5404), 0f, 0.58f);
                        }
                    } else {
                        let _e5409 = klass;
                        let _e5411 = submat;
                        if ((_e5409 == kChrome) && (_e5411 != 24u)) {
                            {
                                out_a = 0.95f;
                            }
                        } else {
                            let _e5416 = klass;
                            if (_e5416 == kRim) {
                                {
                                    let _e5418 = submat;
                                    if (_e5418 == 1u) {
                                        local_144 = 0.85f;
                                    } else {
                                        let _e5422 = submat;
                                        let _e5425 = submat;
                                        if ((_e5422 == 2u) || (_e5425 == 14u)) {
                                            local_143 = 0f;
                                        } else {
                                            local_143 = 0.45f;
                                        }
                                        let _e5432 = local_143;
                                        local_144 = _e5432;
                                    }
                                    let _e5434 = local_144;
                                    out_a = _e5434;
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
            let _e5436 = colour_2;
            let _e5437 = out_rgb(_e5436);
            encoded_rgb = _e5437;
            let _e5439 = post_premul;
            if _e5439 {
                let _e5440 = encoded_rgb;
                let _e5441 = out_a;
                encoded_rgb = (_e5440 * _e5441);
            }
            let _e5443 = encoded_rgb;
            let _e5444 = out_a;
            out_color = vec4<f32>(_e5443.x, _e5443.y, _e5443.z, _e5444);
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
