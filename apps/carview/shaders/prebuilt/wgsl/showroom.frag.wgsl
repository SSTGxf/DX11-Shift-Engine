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

fn out_rgb(c_2: vec3<f32>) -> vec3<f32> {
    var c_3: vec3<f32>;

    c_3 = c_2;
    if kLinearOut {
        let _e199 = c_3;
        return min(max(_e199, vec3(0f)), vec3(64f));
    }
    let _e207 = frame;
    if (!(kDriveMode) && (_e207.drive.w < 0.5f)) {
        let _e213 = c_3;
        let _e219 = filmic_showroom((max(_e213, vec3(0f)) * 1.65f));
        let _e220 = encode_srgb(_e219);
        return _e220;
    }
    let _e221 = c_3;
    let _e222 = encode_srgb(_e221);
    return _e222;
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
    var v: f32 = 0f;
    var a: f32 = 0.5f;
    var i_1: i32 = 0i;

    p_5 = p_4;
    loop {
        let _e211 = i_1;
        if !((_e211 < 4i)) {
            break;
        }
        {
            let _e218 = v;
            let _e219 = a;
            let _e220 = p_5;
            let _e221 = vnoise(_e220);
            v = (_e218 + (_e219 * _e221));
            let _e224 = p_5;
            p_5 = (_e224 * 2.07f);
            let _e227 = a;
            a = (_e227 * 0.5f);
        }
        continuing {
            let _e215 = i_1;
            i_1 = (_e215 + 1i);
        }
    }
    let _e230 = v;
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
    var a2_: f32;
    var denom: f32;

    nh_1 = nh;
    alpha_1 = alpha;
    let _e207 = alpha_1;
    let _e208 = alpha_1;
    a2_ = (_e207 * _e208);
    let _e211 = nh_1;
    let _e212 = nh_1;
    let _e214 = a2_;
    denom = (((_e211 * _e212) * (_e214 - 1f)) + 1f);
    let _e221 = a2_;
    let _e223 = denom;
    let _e225 = denom;
    return (_e221 / max(((3.1415927f * _e223) * _e225), 0.00001f));
}

fn aniso_ggx_d(n: vec3<f32>, h: vec3<f32>, t: vec3<f32>, b: vec3<f32>, at: f32, ab: f32) -> f32 {
    var n_1: vec3<f32>;
    var h_1: vec3<f32>;
    var t_1: vec3<f32>;
    var b_1: vec3<f32>;
    var at_1: f32;
    var ab_1: f32;
    var th: f32;
    var bh: f32;
    var nh_2: f32;
    var a2_1: f32;
    var d: vec3<f32>;
    var d2_: f32;
    var s: f32;

    n_1 = n;
    h_1 = h;
    t_1 = t;
    b_1 = b;
    at_1 = at;
    ab_1 = ab;
    let _e215 = t_1;
    let _e216 = h_1;
    th = dot(_e215, _e216);
    let _e219 = b_1;
    let _e220 = h_1;
    bh = dot(_e219, _e220);
    let _e223 = n_1;
    let _e224 = h_1;
    nh_2 = max(dot(_e223, _e224), 0f);
    let _e229 = at_1;
    let _e230 = ab_1;
    a2_1 = (_e229 * _e230);
    let _e233 = ab_1;
    let _e234 = th;
    let _e236 = at_1;
    let _e237 = bh;
    let _e239 = a2_1;
    let _e240 = nh_2;
    d = vec3<f32>((_e233 * _e234), (_e236 * _e237), (_e239 * _e240));
    let _e244 = d;
    let _e245 = d;
    d2_ = dot(_e244, _e245);
    let _e248 = a2_1;
    let _e249 = d2_;
    s = (_e248 / max(_e249, 0.000001f));
    let _e254 = a2_1;
    let _e255 = s;
    let _e257 = s;
    return (((_e254 * _e255) * _e257) / 3.1415927f);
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
    var local: vec2<f32>;
    var local_1: vec2<f32>;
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
        local_1 = _e231.xz;
    } else {
        let _e233 = an;
        let _e235 = an;
        if (_e233.x >= _e235.z) {
            let _e238 = local_pos_1;
            local = _e238.zy;
        } else {
            let _e240 = local_pos_1;
            local = _e240.xy;
        }
        let _e243 = local;
        local_1 = _e243;
    }
    let _e245 = local_1;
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
    var local_2: f32;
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
        local_2 = 11.5f;
    } else {
        local_2 = 3.2f;
    }
    let _e227 = local_2;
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
    var local_3: vec3<f32>;
    var up: vec3<f32>;
    var local_4: vec3<f32>;
    var sun: vec3<f32>;
    var rough: f32;
    var h_5: f32;
    var local_5: f32;
    var sun_vis: f32;
    var local_6: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_7: vec3<f32>;
    var hor_col: vec3<f32>;
    var local_8: vec3<f32>;
    var zen_col: vec3<f32>;
    var local_9: vec3<f32>;
    var gnd_col: vec3<f32>;
    var sky: vec3<f32>;
    var toward: f32;
    var local_10: vec3<f32>;
    var haze_c: vec3<f32>;
    var edge: f32;

    dir_1 = dir;
    lod_2 = lod_1;
    let _e207 = frame;
    let _e210 = frame;
    if (dot(_e207.drive.xyz, _e210.drive.xyz) > 0.000001f) {
        let _e216 = frame;
        local_3 = normalize(_e216.drive.xyz);
    } else {
        local_3 = vec3<f32>(0f, 1f, 0f);
    }
    let _e225 = local_3;
    up = _e225;
    let _e227 = frame;
    let _e230 = frame;
    if (dot(_e227.key_light.xyz, _e230.key_light.xyz) > 0.000001f) {
        let _e236 = frame;
        local_4 = normalize(_e236.key_light.xyz);
    } else {
        local_4 = vec3<f32>(0f, 1f, 0f);
    }
    let _e245 = local_4;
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
        local_5 = smoothstep(-0.08f, 0.14f, dot(_e263, _e264));
    } else {
        local_5 = 1f;
    }
    let _e269 = local_5;
    sun_vis = _e269;
    let _e271 = frame;
    if (_e271.sun_color.w >= 0f) {
        let _e276 = frame;
        local_6 = _e276.sun_color.xyz;
    } else {
        local_6 = kSunColour;
    }
    let _e280 = local_6;
    sun_col = _e280;
    let _e282 = frame;
    if (_e282.sun_color.w >= 0f) {
        let _e287 = frame;
        let _e292 = frame;
        local_7 = max((_e287.fog_color.xyz * 2f), (_e292.sky_color.xyz * 1.2f));
    } else {
        local_7 = kSkyHorizon;
    }
    let _e299 = local_7;
    hor_col = _e299;
    let _e301 = frame;
    if (_e301.sun_color.w >= 0f) {
        let _e306 = frame;
        local_8 = (_e306.sky_color.xyz * 0.75f);
    } else {
        local_8 = kSkyZenith;
    }
    let _e312 = local_8;
    zen_col = _e312;
    let _e314 = frame;
    if (_e314.sun_color.w >= 0f) {
        let _e319 = frame;
        local_9 = (_e319.ground_color.xyz * 1.6f);
    } else {
        local_9 = kDirtReflect;
    }
    let _e325 = local_9;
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
        local_10 = _e349.fog_scatter.xyz;
    } else {
        local_10 = vec3<f32>(0.8f, 0.7f, 0.55f);
    }
    let _e357 = local_10;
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

fn sample_cascade_pcf(s_1: vec4<f32>, x_off: f32, inv_cascades: f32) -> f32 {
    var s_2: vec4<f32>;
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

    s_2 = s_1;
    x_off_1 = x_off;
    inv_cascades_1 = inv_cascades;
    let _e211 = s_2;
    let _e217 = inv_cascades_1;
    let _e219 = x_off_1;
    let _e221 = s_2;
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
            let _e332 = s_2;
            let _e336 = vec3<f32>(_e331.x, _e331.y, _e332.z);
            let _e339 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e336.xy, _e336.z);
            let _e340 = uv1_;
            let _e341 = s_2;
            let _e345 = vec3<f32>(_e340.x, _e340.y, _e341.z);
            let _e348 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e345.xy, _e345.z);
            let _e350 = uv2_;
            let _e351 = s_2;
            let _e355 = vec3<f32>(_e350.x, _e350.y, _e351.z);
            let _e358 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e355.xy, _e355.z);
            let _e360 = uv3_;
            let _e361 = s_2;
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
    let _e384 = s_2;
    let _e388 = vec3<f32>(_e383.x, _e383.y, _e384.z);
    let _e391 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e388.xy, _e388.z);
    return _e391;
}

fn sample_cascade_car(s_3: vec4<f32>, x_off_2: f32, inv_cascades_2: f32, pcss_mode: f32, cascade_scale: f32) -> f32 {
    var s_4: vec4<f32>;
    var x_off_3: f32;
    var inv_cascades_3: f32;
    var pcss_mode_1: f32;
    var cascade_scale_1: f32;
    var uv_1: vec2<f32>;
    var texel_x: f32;
    var texel_y: f32;
    var u_lo_1: f32;
    var u_hi_1: f32;
    var local_11: f32;
    var radius: f32;
    var filter_uv: vec2<f32>;
    var local_12: i32;
    var taps: i32;
    var lit: f32 = 0f;
    var wsum: f32 = 0f;
    var i_2: i32 = 0i;
    var local_13: f32;
    var local_14: f32;
    var w_1: f32;
    var local_15: array<vec2<f32>, 16> = kCarShadowDisk;
    var o: vec2<f32>;
    var suv: vec2<f32>;

    s_4 = s_3;
    x_off_3 = x_off_2;
    inv_cascades_3 = inv_cascades_2;
    pcss_mode_1 = pcss_mode;
    cascade_scale_1 = cascade_scale;
    let _e215 = pcss_mode_1;
    if (kMobileFast || (_e215 < 0.5f)) {
        let _e219 = s_4;
        let _e220 = x_off_3;
        let _e221 = inv_cascades_3;
        let _e222 = sample_cascade_pcf(_e219, _e220, _e221);
        return _e222;
    }
    let _e223 = s_4;
    let _e229 = inv_cascades_3;
    let _e231 = x_off_3;
    let _e233 = s_4;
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
        local_11 = 1.85f;
    } else {
        local_11 = 1.5f;
    }
    let _e267 = local_11;
    let _e268 = cascade_scale_1;
    radius = (_e267 * _e268);
    let _e271 = texel_x;
    let _e272 = texel_y;
    let _e274 = radius;
    filter_uv = (vec2<f32>(_e271, _e272) * _e274);
    let _e277 = pcss_mode_1;
    if (_e277 > 1.5f) {
        local_12 = 16i;
    } else {
        local_12 = 12i;
    }
    let _e283 = local_12;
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
                local_14 = 1.35f;
            } else {
                let _e302 = i_2;
                if (_e302 < 12i) {
                    local_13 = 0.85f;
                } else {
                    local_13 = 1.05f;
                }
                let _e308 = local_13;
                local_14 = _e308;
            }
            let _e310 = local_14;
            w_1 = _e310;
            let _e312 = i_2;
            let _e316 = local_15[_e312];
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
            let _e341 = s_4;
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
    var local_16: vec3<f32>;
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
        local_16 = clamp((_e224 / vec3(_e225)), vec3(0.65f), vec3(1.35f));
    } else {
        local_16 = vec3(1f);
    }
    let _e236 = local_16;
    chroma = _e236;
    let _e240 = luma;
    depth = mix(0.76f, 1f, clamp(_e240, 0f, 1f));
    let _e248 = chroma;
    let _e249 = depth;
    let _e251 = occluded_1;
    return mix(vec3(1f), (_e248 * _e249), vec3(clamp(_e251, 0f, 1f)));
}

fn sample_cascade_pcf_fast(s_5: vec4<f32>, x_off_4: f32, inv_cascades_4: f32) -> f32 {
    var s_6: vec4<f32>;
    var x_off_5: f32;
    var inv_cascades_5: f32;
    var uv_2: vec2<f32>;
    var u_lo_2: f32;
    var u_hi_2: f32;
    var uvc_1: vec2<f32>;

    s_6 = s_5;
    x_off_5 = x_off_4;
    inv_cascades_5 = inv_cascades_4;
    let _e211 = s_6;
    let _e217 = inv_cascades_5;
    let _e219 = x_off_5;
    let _e221 = s_6;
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
    let _e260 = s_6;
    let _e264 = vec3<f32>(_e259.x, _e259.y, _e260.z);
    let _e267 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e264.xy, _e264.z);
    return _e267;
}

fn drive_shadow(p_8: vec3<f32>, n_4: vec3<f32>) -> f32 {
    var p_9: vec3<f32>;
    var n_5: vec3<f32>;
    var three_c: bool;
    var local_17: f32;
    var inv_c: f32;
    var local_18: f32;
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
    var local_19: f32;
    var local_20: f32;
    var lit_n: f32;
    var sm: vec4<f32>;
    var edge_m: f32;
    var mid_ok: bool;
    var local_21: f32;
    var lit_m: f32;
    var bn: f32;
    var sf: vec4<f32>;
    var edge_f: f32;
    var lit_f: f32 = 1f;
    var local_22: f32;
    var bm: f32;
    var sf_1: vec4<f32>;
    var edge_f_1: f32;
    var lit_f_1: f32 = 1f;
    var local_23: f32;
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
        local_17 = 0.33333334f;
    } else {
        local_17 = 0.5f;
    }
    let _e228 = local_17;
    inv_c = _e228;
    if kMobileFast {
        local_18 = 0f;
    } else {
        let _e231 = frame;
        local_18 = _e231.shadow_mid_bias.z;
    }
    let _e235 = local_18;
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
            local_19 = _e353;
        } else {
            let _e354 = sn;
            let _e356 = inv_c;
            let _e357 = pcss_mode_2;
            let _e359 = sample_cascade_car(_e354, 0f, _e356, _e357, 1f);
            local_19 = _e359;
        }
        let _e361 = local_19;
        local_20 = _e361;
    } else {
        local_20 = 1f;
    }
    let _e364 = local_20;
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
                local_21 = _e419;
            } else {
                local_21 = 1f;
            }
            let _e422 = local_21;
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
                local_22 = smoothstep(0.8f, 0.98f, _e498);
            } else {
                local_22 = 1f;
            }
            let _e502 = local_22;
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
                local_23 = smoothstep(0.78f, 0.98f, _e575);
            } else {
                local_23 = 1f;
            }
            let _e579 = local_23;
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
                    return _e239.xyz;
                }
            }
            let _e241 = dir_3;
            let _e242 = lod_4;
            let _e243 = drive_env(_e241, _e242);
            return _e243;
        }
    }
    let _e244 = dir_3;
    let _e245 = lod_4;
    let _e246 = textureSampleLevel(static_environment_tex, static_environment_smp, _e244, _e245);
    let _e248 = frame;
    return (_e246.xyz * _e248.options.y);
}

fn mfd_seg_h(p_10: vec2<f32>, c_4: vec2<f32>, hw: f32, hh: f32) -> f32 {
    var p_11: vec2<f32>;
    var c_5: vec2<f32>;
    var hw_1: f32;
    var hh_1: f32;
    var d_1: vec2<f32>;

    p_11 = p_10;
    c_5 = c_4;
    hw_1 = hw;
    hh_1 = hh;
    let _e213 = p_11;
    let _e214 = c_5;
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

fn mfd_seg_v(p_12: vec2<f32>, c_6: vec2<f32>, hw_2: f32, hh_2: f32) -> f32 {
    var p_13: vec2<f32>;
    var c_7: vec2<f32>;
    var hw_3: f32;
    var hh_3: f32;
    var d_2: vec2<f32>;

    p_13 = p_12;
    c_7 = c_6;
    hw_3 = hw_2;
    hh_3 = hh_2;
    let _e213 = p_13;
    let _e214 = c_7;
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
    var v_1: f32 = 0f;

    p_15 = p_14;
    digit_1 = digit;
    let _e223 = digit_1;
    let _e228 = kMask[clamp(_e223, 0i, 11i)];
    m = _e228;
    let _e232 = m;
    if ((_e232 & 1i) != 0i) {
        let _e237 = v_1;
        let _e238 = p_15;
        let _e244 = mfd_seg_h(_e238, vec2<f32>(0.5f, 0.88f), 0.34f, 0.075f);
        v_1 = max(_e237, _e244);
    }
    let _e246 = m;
    if ((_e246 & 2i) != 0i) {
        let _e251 = v_1;
        let _e252 = p_15;
        let _e258 = mfd_seg_v(_e252, vec2<f32>(0.84f, 0.69f), 0.09f, 0.21f);
        v_1 = max(_e251, _e258);
    }
    let _e260 = m;
    if ((_e260 & 4i) != 0i) {
        let _e265 = v_1;
        let _e266 = p_15;
        let _e272 = mfd_seg_v(_e266, vec2<f32>(0.84f, 0.31f), 0.09f, 0.21f);
        v_1 = max(_e265, _e272);
    }
    let _e274 = m;
    if ((_e274 & 8i) != 0i) {
        let _e279 = v_1;
        let _e280 = p_15;
        let _e286 = mfd_seg_h(_e280, vec2<f32>(0.5f, 0.12f), 0.34f, 0.075f);
        v_1 = max(_e279, _e286);
    }
    let _e288 = m;
    if ((_e288 & 16i) != 0i) {
        let _e293 = v_1;
        let _e294 = p_15;
        let _e300 = mfd_seg_v(_e294, vec2<f32>(0.16f, 0.31f), 0.09f, 0.21f);
        v_1 = max(_e293, _e300);
    }
    let _e302 = m;
    if ((_e302 & 32i) != 0i) {
        let _e307 = v_1;
        let _e308 = p_15;
        let _e314 = mfd_seg_v(_e308, vec2<f32>(0.16f, 0.69f), 0.09f, 0.21f);
        v_1 = max(_e307, _e314);
    }
    let _e316 = m;
    if ((_e316 & 64i) != 0i) {
        let _e321 = v_1;
        let _e322 = p_15;
        let _e328 = mfd_seg_h(_e322, vec2<f32>(0.5f, 0.5f), 0.34f, 0.075f);
        v_1 = max(_e321, _e328);
    }
    let _e330 = v_1;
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
    var local_24: vec3<f32>;
    var ap_1: vec2<f32>;
    var tri_1: f32;
    var local_25: vec3<f32>;
    var tx_1: f32;
    var seg_f: f32;
    var seg_idx: f32;
    var seg_loc: f32;
    var in_seg: f32;
    var seg_t: f32;
    var seg_h: f32;
    var ty_1: f32;
    var lit_1: bool;
    var local_26: vec3<f32>;
    var local_27: vec3<f32>;
    var seg_col: vec3<f32>;
    var pulse: f32;
    var local_28: vec3<f32>;
    var local_29: i32;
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
    var local_30: vec3<f32>;
    var gp: vec2<f32>;
    var g_box: f32;
    var local_31: vec3<f32>;
    var box_col: vec3<f32>;
    var local_32: i32;
    var raw_gear: i32;
    var local_33: i32;
    var local_34: i32;
    var gear_glyph: i32;
    var dp_3: vec2<f32>;
    var gd: f32;
    var local_35: vec3<f32>;
    var gcol: vec3<f32>;
    var fx: f32;
    var local_36: vec3<f32>;
    var px: f32;
    var bar: f32;
    var local_37: vec3<f32>;
    var local_38: vec3<f32>;
    var local_39: vec3<f32>;
    var local_40: vec3<f32>;
    var local_41: vec3<f32>;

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
                        local_24 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e490) * 1.1f);
                    } else {
                        let _e498 = tri;
                        local_24 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e498);
                    }
                    let _e501 = local_24;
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
                            local_25 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e545) * 1.1f);
                        } else {
                            let _e553 = tri_1;
                            local_25 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e553);
                        }
                        let _e556 = local_25;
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
                                        local_27 = vec3<f32>(1.15f, 0.14f, 0.08f);
                                    } else {
                                        let _e634 = seg_t;
                                        if (_e634 > 0.68f) {
                                            local_26 = vec3<f32>(1.05f, 0.58f, 0.06f);
                                        } else {
                                            local_26 = vec3<f32>(0.24f, 0.86f, 1.08f);
                                        }
                                        let _e646 = local_26;
                                        local_27 = _e646;
                                    }
                                    let _e648 = local_27;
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
                                        local_28 = (_e675 * 0.95f);
                                    } else {
                                        local_28 = vec3<f32>(0.04f, 0.08f, 0.11f);
                                    }
                                    let _e683 = local_28;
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
        local_29 = i32(clamp(floor((_e686.cockpit_mfd_ext.y + 0.5f)), 0f, 499f));
    } else {
        let _e696 = spd_n;
        local_29 = i32(clamp(floor(((_e696 * 260f) + 0.5f)), 0f, 499f));
    }
    let _e707 = local_29;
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
                            local_30 = vec3<f32>(0.16499999f, 0.54f, 0.7125f);
                        } else {
                            local_30 = vec3<f32>(0.7125f, 0.555f, 0.27f);
                        }
                        let _e904 = local_30;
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
                local_31 = vec3<f32>(1.15f, 0.12f, 0.08f);
            } else {
                local_31 = vec3<f32>(0.85f, 0.2f, 0.08f);
            }
            let _e970 = local_31;
            box_col = _e970;
            let _e972 = col;
            let _e973 = box_col;
            let _e974 = g_box;
            col = (_e972 + ((_e973 * _e974) * 0.55f));
            let _e979 = has_live;
            if _e979 {
                let _e980 = frame;
                local_32 = i32(round(_e980.cockpit_mfd_ext.x));
            } else {
                local_32 = 0i;
            }
            let _e987 = local_32;
            raw_gear = _e987;
            let _e989 = raw_gear;
            if (_e989 < 0i) {
                local_34 = 11i;
            } else {
                let _e993 = raw_gear;
                if (_e993 == 0i) {
                    local_33 = 10i;
                } else {
                    let _e997 = raw_gear;
                    local_33 = clamp(_e997, 1i, 9i);
                }
                let _e1002 = local_33;
                local_34 = _e1002;
            }
            let _e1004 = local_34;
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
                        local_35 = vec3<f32>(1.1f, 0.82f, 0.18f);
                    } else {
                        local_35 = vec3<f32>(1.15f, 0.34f, 0.1f);
                    }
                    let _e1056 = local_35;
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
                        local_36 = vec3<f32>(0.135f, 0.585f, 0.315f);
                    } else {
                        local_36 = vec3<f32>(0.03f, 0.06f, 0.08f);
                    }
                    let _e1109 = local_36;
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
                            local_37 = vec3<f32>(0.78400004f, 0.49600002f, 0.112f);
                        } else {
                            local_37 = vec3<f32>(0.03f, 0.06f, 0.08f);
                        }
                        let _e1152 = local_37;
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
                            local_38 = vec3<f32>(1.0925f, 0.684f, 0.076f);
                        } else {
                            local_38 = vec3<f32>(0.03f, 0.04f, 0.05f);
                        }
                        let _e1189 = local_38;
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
                                local_39 = vec3<f32>(1.0925f, 0.62700003f, 0.056999996f);
                            } else {
                                local_39 = vec3<f32>(0.03f, 0.04f, 0.05f);
                            }
                            let _e1217 = local_39;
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
                                    local_40 = vec3<f32>(1.26f, 0.12599999f, 0.105f);
                                } else {
                                    local_40 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                }
                                let _e1245 = local_40;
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
                                        local_41 = vec3<f32>(0.189f, 0.60899997f, 1.4175f);
                                    } else {
                                        local_41 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                    }
                                    let _e1273 = local_41;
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
    var local_42: vec3<f32>;
    var lens_tex: vec3<f32>;
    var is_red: bool;
    var is_amber: bool;
    var local_43: vec3<f32>;
    var local_44: vec3<f32>;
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
    var local_45: vec4<f32>;
    var t0_: vec4<f32>;
    var t1_: vec4<f32> = vec4(1f);
    var local_46: vec2<f32>;
    var uv1_s: vec2<f32>;
    var to_eye_car: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var local_47: f32;
    var flip_n: f32;
    var n_smooth: vec3<f32>;
    var n_6: vec3<f32>;
    var T_frame: vec3<f32> = vec3<f32>(1f, 0f, 0f);
    var B_frame: vec3<f32> = vec3<f32>(0f, 0f, 1f);
    var local_48: vec3<f32>;
    var up_ref: vec3<f32>;
    var local_49: vec2<f32>;
    var local_50: vec2<f32>;
    var nm_uv: vec2<f32>;
    var nm_xy: vec2<f32>;
    var local_51: f32;
    var local_52: f32;
    var nm_strength: f32;
    var nz: f32;
    var r: vec3<f32>;
    var nv: f32;
    var local_53: vec3<f32>;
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
    var local_54: f32;
    var inst_fin_enc: f32;
    var use_reg: bool;
    var local_55: vec4<f32>;
    var reg_fin: vec4<f32>;
    var local_56: vec4<f32>;
    var reg_tt: vec4<f32>;
    var local_57: i32;
    var local_58: i32;
    var local_59: i32;
    var local_60: i32;
    var local_61: i32;
    var local_62: i32;
    var local_63: i32;
    var local_64: i32;
    var local_65: i32;
    var finish: i32;
    var xml_paint_scale: f32;
    var use_matte_ubo: bool;
    var local_66: f32;
    var m_fidx: f32;
    var local_67: f32;
    var m_fscl: f32;
    var local_68: f32;
    var m_cube: f32;
    var m_f0_: f32;
    var local_69: f32;
    var m_p2_: f32;
    var sin2_t: f32;
    var cos_t: f32;
    var tt_scale: f32;
    var tt_bias: f32;
    var tt_pow: f32;
    var fres: f32;
    var an_c: vec3<f32>;
    var local_70: vec2<f32>;
    var local_71: vec2<f32>;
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
    var local_72: vec3<f32>;
    var local_73: vec3<f32>;
    var m_scale: f32;
    var m_pow: f32;
    var m_bias: f32;
    var m_t: f32;
    var inst_flop: vec3<f32>;
    var m_t_1: f32;
    var local_74: vec3<f32>;
    var texel: vec3<f32>;
    var liv: vec4<f32>;
    var mask_a: f32;
    var is_red_1: bool;
    var is_amber_1: bool;
    var local_75: vec3<f32>;
    var lens_tex_1: vec3<f32>;
    var local_76: vec3<f32>;
    var local_77: vec3<f32>;
    var trans_1: vec3<f32>;
    var local_78: f32;
    var local_79: f32;
    var local_80: f32;
    var local_81: f32;
    var is_windshield: bool;
    var cockpit_interior_glass: bool;
    var local_82: f32;
    var raw_wtint: f32;
    var local_83: f32;
    var wtint: f32;
    var local_84: f32;
    var local_85: f32;
    var local_86: f32;
    var win_dmg: f32 = 0f;
    var guv: vec2<f32>;
    var gt: vec4<f32>;
    var tempered: bool;
    var crack_rgb: f32;
    var spider_uv: vec2<f32>;
    var sp: vec3<f32>;
    var dmg_vis: f32;
    var vein: f32;
    var local_87: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_88: f32;
    var local_89: f32;
    var local_90: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_91: f32;
    var local_92: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var gauge_night_atten: f32;
    var local_93: f32;
    var needle_emit: f32;
    var local_94: f32;
    var local_95: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_96: f32;
    var mfd_gain: f32;
    var local_97: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_98: vec3<f32>;
    var mark: vec3<f32>;
    var local_99: f32;
    var dial_emit: f32;
    var local_100: f32;
    var local_101: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_102: vec3<f32>;
    var tyre_dirt_amt: f32 = 0f;
    var td_bits: u32;
    var local_103: f32;
    var mud_n: f32;
    var mud: f32;
    var local_104: vec3<f32>;
    var local_105: vec3<f32>;
    var local_106: vec3<f32>;
    var local_107: vec3<f32>;
    var local_108: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_109: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var local_110: vec3<f32>;
    var rim_paint: vec3<f32>;
    var wblur: f32;
    var blur_vis: f32;
    var local_111: vec4<f32>;
    var btex: vec4<f32>;
    var duv_1: vec2<f32>;
    var acc: vec3<f32>;
    var span: f32;
    var k_1: i32 = -3i;
    var a_1: f32;
    var ca: f32;
    var sa: f32;
    var ruv: vec2<f32>;
    var s0_1: vec4<f32>;
    var local_112: f32;
    var wblur_1: f32;
    var blur_vis_1: f32;
    var local_113: vec4<f32>;
    var btex_1: vec4<f32>;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_2: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_114: vec3<f32>;
    var local_115: vec3<f32>;
    var local_116: vec3<f32>;
    var ao: vec3<f32>;
    var local_117: vec3<f32>;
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
    var local_118: f32;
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
    var local_119: vec3<f32>;
    var local_120: vec3<f32>;
    var local_121: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_122: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_123: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_124: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_125: f32;
    var shadow_scale: f32;
    var local_126: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_127: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var local_128: i32;
    var hl_cap: i32;
    var hl_count: i32;
    var hl_night: f32;
    var hl_sum: vec3<f32> = vec3(0f);
    var i_3: i32 = 0i;
    var origin: vec3<f32>;
    var range: f32;
    var to_p: vec3<f32>;
    var d2_1: f32;
    var bdir: vec3<f32>;
    var c_8: vec4<f32>;
    var buv: vec2<f32>;
    var ck: vec4<f32>;
    var pattern: f32;
    var dist: f32;
    var att: f32;
    var edge_1: f32;
    var facing: f32;
    var local_129: i32;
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
    var local_130: f32;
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
    var local_131: vec3<f32>;
    var local_132: vec3<f32>;
    var lens_diff: vec3<f32>;
    var cockpit_interior_glass_1: bool;
    var F_glass: f32;
    var local_133: f32;
    var cockpit_refl_damp: f32;
    var glass_refl: vec3<f32>;
    var local_134: f32;
    var sun_glass_spec: vec3<f32>;
    var glass_spec: vec3<f32>;
    var crack_scatter: vec3<f32>;
    var local_135: f32;
    var glass_premul: f32;
    var local_136: f32;
    var local_137: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_138: vec2<f32>;
    var local_139: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_140: f32;
    var p_fidx: f32;
    var local_141: f32;
    var p_fscl: f32;
    var local_142: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_143: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_144: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_145: vec4<f32>;
    var ps_b: vec4<f32>;
    var s2_gain: f32;
    var s2_alpha: f32;
    var s3_gain: f32;
    var s3_alpha: f32;
    var lobe_mid: f32;
    var lobe_broad: f32;
    var flake_tint: vec3<f32>;
    var glint: f32;
    var rad_v: vec3<f32>;
    var rlen: f32;
    var local_146: vec3<f32>;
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
    var local_147: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_148: f32;
    var rear_h: f32;
    var local_149: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_150: f32;
    var local_151: f32;
    var local_152: f32;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var local_153: f32;
    var local_154: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var is_add_pass: bool;
    var local_155: f32;
    var haze_alpha: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_156: f32;
    var local_157: f32;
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
                local_42 = mix(vec3(1f), _e229.xyz, vec3(0.25f));
            } else {
                local_42 = vec3(1f);
            }
            let _e237 = local_42;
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
                local_44 = vec3<f32>(0.92f, 0.1f, 0.07f);
            } else {
                let _e269 = is_amber;
                if _e269 {
                    local_43 = vec3<f32>(0.95f, 0.54f, 0.09f);
                } else {
                    local_43 = vec3<f32>(0.88f, 0.9f, 0.93f);
                }
                let _e279 = local_43;
                local_44 = _e279;
            }
            let _e281 = local_44;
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
                local_45 = vec4<f32>(1f, 1f, 1f, 0f);
            } else {
                let _e411 = v_uv0_1;
                let _e412 = textureSample(slot0_tex, slot0_smp, _e411);
                local_45 = _e412;
            }
            let _e414 = local_45;
            t0_ = _e414;
            let _e419 = kIsGlassAdd;
            let _e421 = flags;
            if (!(_e419) && ((_e421 & kFlagSlot1_) != 0u)) {
                {
                    let _e426 = kAllowOpaqueMats;
                    let _e427 = klass;
                    if (_e426 && (_e427 == kCarbon)) {
                        let _e430 = v_uv1_1;
                        local_46 = (_e430 * 1.5f);
                    } else {
                        let _e433 = v_uv0_1;
                        local_46 = _e433;
                    }
                    let _e435 = local_46;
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
            n_geom = normalize(_e456);
            let _e459 = n_geom;
            let _e460 = view;
            if (dot(_e459, _e460) < 0f) {
                local_47 = -1f;
            } else {
                local_47 = 1f;
            }
            let _e468 = local_47;
            flip_n = _e468;
            let _e470 = n_geom;
            let _e471 = flip_n;
            n_smooth = (_e470 * _e471);
            let _e474 = n_smooth;
            n_6 = _e474;
            let _e486 = kAllowOpaqueMats;
            let _e487 = flags;
            let _e491 = klass;
            let _e493 = kIsInstPass;
            let _e495 = flags;
            let _e503 = klass;
            let _e506 = klass;
            let _e508 = submat;
            let _e511 = submat;
            if (_e486 && (((((_e487 & kFlagNormalMap) != 0u) || ((_e491 == kPaint) && (kEnableCarDetail || (!(_e493) && ((_e495 & kFlagCarbonTex) != 0u))))) || (_e503 == kCarbon)) || ((_e506 == kRim) && ((_e508 == 3u) || (_e511 == 13u))))) {
                {
                    let _e518 = v_tangent_1;
                    T_frame = _e518;
                    let _e519 = v_bitangent_1;
                    B_frame = _e519;
                    let _e520 = T_frame;
                    let _e524 = B_frame;
                    if ((length(_e520) > 0.0001f) && (length(_e524) > 0.0001f)) {
                        {
                            let _e529 = T_frame;
                            let _e530 = n_6;
                            let _e531 = T_frame;
                            let _e532 = n_6;
                            T_frame = normalize((_e529 - (_e530 * dot(_e531, _e532))));
                            let _e537 = B_frame;
                            let _e538 = n_6;
                            let _e539 = B_frame;
                            let _e540 = n_6;
                            B_frame = normalize((_e537 - (_e538 * dot(_e539, _e540))));
                        }
                    } else {
                        {
                            let _e545 = n_6;
                            if (abs(_e545.y) < 0.95f) {
                                local_48 = vec3<f32>(0f, 1f, 0f);
                            } else {
                                local_48 = vec3<f32>(1f, 0f, 0f);
                            }
                            let _e559 = local_48;
                            up_ref = _e559;
                            let _e561 = up_ref;
                            let _e562 = n_6;
                            T_frame = normalize(cross(_e561, _e562));
                            let _e565 = n_6;
                            let _e566 = T_frame;
                            B_frame = cross(_e565, _e566);
                        }
                    }
                }
            }
            let _e568 = kAllowOpaqueMats;
            let _e571 = flags;
            if ((_e568 && !(kEnvProbe)) && ((_e571 & kFlagNormalMap) != 0u)) {
                {
                    let _e576 = klass;
                    if (_e576 == kCarbon) {
                        let _e578 = v_uv1_1;
                        local_50 = (_e578 * 1.5f);
                    } else {
                        let _e581 = flags;
                        if ((_e581 & kFlagNormalUv1_) != 0u) {
                            let _e585 = v_uv1_1;
                            local_49 = _e585;
                        } else {
                            let _e586 = v_uv0_1;
                            local_49 = _e586;
                        }
                        let _e588 = local_49;
                        local_50 = _e588;
                    }
                    let _e590 = local_50;
                    nm_uv = _e590;
                    let _e592 = nm_uv;
                    let _e593 = textureSample(normal_map_tex, normal_map_smp, _e592);
                    nm_xy = ((_e593.xy * 2f) - vec2(1f));
                    let _e601 = klass;
                    if (_e601 == kInterior) {
                        local_52 = 0.5f;
                    } else {
                        let _e604 = klass;
                        if (_e604 == kTyre) {
                            local_51 = 1.15f;
                        } else {
                            local_51 = 1f;
                        }
                        let _e609 = local_51;
                        local_52 = _e609;
                    }
                    let _e611 = local_52;
                    nm_strength = _e611;
                    let _e613 = nm_xy;
                    let _e614 = nm_strength;
                    nm_xy = (_e613 * _e614);
                    let _e617 = nm_xy;
                    let _e618 = nm_xy;
                    nz = sqrt(max((1f - dot(_e617, _e618)), 0.04f));
                    let _e625 = T_frame;
                    let _e626 = nm_xy;
                    let _e629 = B_frame;
                    let _e630 = nm_xy;
                    let _e634 = n_6;
                    let _e635 = nz;
                    n_6 = normalize((((_e625 * _e626.x) + (_e629 * _e630.y)) + (_e634 * _e635)));
                }
            }
            let _e639 = view;
            let _e641 = n_6;
            r = reflect(-(_e639), _e641);
            let _e644 = n_6;
            let _e645 = view;
            nv = clamp(dot(_e644, _e645), 0f, 1f);
            let _e651 = flags;
            if ((_e651 & kFlagFlat) != 0u) {
                let _e655 = draw_tint;
                local_53 = _e655.xyz;
            } else {
                let _e657 = t0_;
                local_53 = _e657.xyz;
            }
            let _e660 = local_53;
            base = _e660;
            let _e691 = kAllowOpaqueMats;
            let _e692 = flags;
            if (_e691 && ((_e692 & kFlagGrille) != 0u)) {
                {
                    let _e697 = flags;
                    if ((_e697 & kFlagCutout) != 0u) {
                        {
                            let _e701 = t1_;
                            if (_e701.w < 0.35f) {
                                discard;
                            }
                            let _e705 = t1_;
                            alpha_2 = _e705.w;
                        }
                    }
                    let _e707 = t1_;
                    base = _e707.xyz;
                }
            }
            let _e709 = kAllowOpaqueMats;
            let _e710 = klass;
            if (_e709 && (_e710 == kPaint)) {
                {
                    let _e713 = draw_tint;
                    paint_col = _e713.xyz;
                    let _e716 = kIsInstPass;
                    let _e717 = flags;
                    is_inst_paint = (_e716 || ((_e717 & kFlagInstanced) != 0u));
                    let _e723 = is_inst_paint;
                    let _e725 = v_instance_1;
                    let _e729 = global.car_instances[_e725].lamp_rgb[0];
                    if (_e723 && (_e729.w > 0.5f)) {
                        {
                            let _e735 = v_instance_1;
                            let _e739 = global.car_instances[_e735].lamp_rgb[0];
                            paint_col = _e739.xyz;
                        }
                    }
                    let _e741 = is_inst_paint;
                    if _e741 {
                        let _e742 = v_instance_1;
                        let _e744 = global.car_instances[_e742];
                        local_54 = _e744.stripe.w;
                    } else {
                        local_54 = 0f;
                    }
                    let _e749 = local_54;
                    inst_fin_enc = _e749;
                    let _e751 = kIsInstPass;
                    let _e753 = flags;
                    let _e758 = frame;
                    let _e766 = submat;
                    let _e770 = submat;
                    let _e774 = submat;
                    let _e779 = frame.region_finish[(_e774 - 1u)];
                    use_reg = ((((!(_e751) && (((_e753 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e758.drive.w < 0.5f)))) && (_e766 >= 1u)) && (_e770 <= 3u)) && (_e779.w > 0.5f));
                    let _e785 = use_reg;
                    if _e785 {
                        let _e786 = submat;
                        let _e791 = frame.region_finish[(_e786 - 1u)];
                        local_55 = _e791;
                    } else {
                        let _e792 = frame;
                        local_55 = _e792.paint_finish;
                    }
                    let _e795 = local_55;
                    reg_fin = _e795;
                    let _e797 = use_reg;
                    if _e797 {
                        let _e798 = submat;
                        let _e803 = frame.region_two_tone[(_e798 - 1u)];
                        local_56 = _e803;
                    } else {
                        let _e804 = frame;
                        local_56 = _e804.paint_two_tone;
                    }
                    let _e807 = local_56;
                    reg_tt = _e807;
                    let _e809 = kIsInstPass;
                    if _e809 {
                        let _e810 = inst_fin_enc;
                        if (_e810 > 0.5f) {
                            let _e813 = inst_fin_enc;
                            local_59 = (i32((_e813 + 0.5f)) - 1i);
                        } else {
                            let _e819 = draw;
                            if (_e819.params.w > 0.5f) {
                                let _e824 = draw;
                                local_58 = (i32((_e824.params.w + 0.5f)) - 1i);
                            } else {
                                let _e832 = flags;
                                if ((_e832 & kFlagMetallic) != 0u) {
                                    local_57 = 1i;
                                } else {
                                    local_57 = 0i;
                                }
                                let _e839 = local_57;
                                local_58 = _e839;
                            }
                            let _e841 = local_58;
                            local_59 = _e841;
                        }
                        let _e843 = local_59;
                        local_65 = _e843;
                    } else {
                        let _e844 = use_reg;
                        if _e844 {
                            let _e845 = reg_fin;
                            local_64 = i32((_e845.x + 0.5f));
                        } else {
                            let _e850 = draw;
                            if (_e850.params.w > 0.5f) {
                                let _e855 = draw;
                                local_63 = (i32((_e855.params.w + 0.5f)) - 1i);
                            } else {
                                let _e863 = flags;
                                let _e868 = frame;
                                if (((_e863 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e868.drive.w < 0.5f))) {
                                    let _e875 = frame;
                                    local_62 = i32((_e875.paint_finish.x + 0.5f));
                                } else {
                                    let _e881 = inst_fin_enc;
                                    if (_e881 > 0.5f) {
                                        let _e884 = inst_fin_enc;
                                        local_61 = (i32((_e884 + 0.5f)) - 1i);
                                    } else {
                                        let _e890 = flags;
                                        if ((_e890 & kFlagMetallic) != 0u) {
                                            local_60 = 1i;
                                        } else {
                                            local_60 = 0i;
                                        }
                                        let _e897 = local_60;
                                        local_61 = _e897;
                                    }
                                    let _e899 = local_61;
                                    local_62 = _e899;
                                }
                                let _e901 = local_62;
                                local_63 = _e901;
                            }
                            let _e903 = local_63;
                            local_64 = _e903;
                        }
                        let _e905 = local_64;
                        local_65 = _e905;
                    }
                    let _e907 = local_65;
                    finish = _e907;
                    let _e909 = draw_tint;
                    xml_paint_scale = clamp(_e909.w, 0.15f, 1.85f);
                    let _e915 = finish;
                    if (_e915 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e924 = finish;
                        if (_e924 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e928 = is_inst_paint;
                                let _e930 = use_reg;
                                use_matte_ubo = (!(_e928) && !(_e930));
                                let _e934 = use_matte_ubo;
                                if _e934 {
                                    let _e935 = frame;
                                    local_66 = clamp(_e935.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_66 = 1.32f;
                                }
                                let _e943 = local_66;
                                m_fidx = _e943;
                                let _e945 = use_matte_ubo;
                                if _e945 {
                                    let _e946 = frame;
                                    local_67 = clamp(_e946.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_67 = 0.3f;
                                }
                                let _e954 = local_67;
                                m_fscl = _e954;
                                let _e956 = use_matte_ubo;
                                if _e956 {
                                    let _e957 = frame;
                                    local_68 = clamp(_e957.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_68 = 0.25f;
                                }
                                let _e965 = local_68;
                                m_cube = _e965;
                                let _e967 = m_fidx;
                                let _e970 = m_fidx;
                                m_f0_ = ((_e967 - 1f) / (_e970 + 1f));
                                let _e975 = use_matte_ubo;
                                if _e975 {
                                    let _e976 = frame;
                                    local_69 = clamp(_e976.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_69 = 12f;
                                }
                                let _e984 = local_69;
                                m_p2_ = _e984;
                                metal = 0.04f;
                                let _e988 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e988) * 0.032f)), 0.14f, 0.42f);
                                let _e996 = m_f0_;
                                let _e997 = m_f0_;
                                let _e999 = m_fscl;
                                let _e1003 = m_cube;
                                reflectivity = clamp(((((_e996 * _e997) * max(_e999, 0.18f)) * max(_e1003, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1012 = kIsInstPass;
                            let _e1014 = finish;
                            if (!(_e1012) && (_e1014 == 3i)) {
                                {
                                    let _e1019 = nv;
                                    let _e1020 = nv;
                                    sin2_t = (max((1f - (_e1019 * _e1020)), 0f) / 2.4025f);
                                    let _e1031 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1031), 0f));
                                    let _e1037 = reg_fin;
                                    tt_scale = max(_e1037.y, 0.15f);
                                    let _e1042 = reg_fin;
                                    tt_bias = _e1042.z;
                                    let _e1045 = reg_tt;
                                    tt_pow = max(_e1045.w, 1f);
                                    let _e1051 = cos_t;
                                    let _e1053 = tt_pow;
                                    let _e1061 = tt_scale;
                                    let _e1066 = tt_bias;
                                    fres = clamp(((pow((1f - _e1051), clamp((_e1053 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1061 * 2.2f))) + _e1066), 0f, 1f);
                                    let _e1072 = paint_col;
                                    let _e1073 = reg_tt;
                                    let _e1075 = fres;
                                    paint_col = mix(_e1072, _e1073.xyz, vec3(_e1075));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1084 = finish;
                                if (_e1084 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1090 = kIsInstPass;
                                    let _e1092 = finish;
                                    if (!(_e1090) && (_e1092 == 5i)) {
                                        {
                                            let _e1096 = n_6;
                                            an_c = abs(_e1096);
                                            let _e1099 = an_c;
                                            let _e1101 = an_c;
                                            let _e1104 = an_c;
                                            let _e1106 = an_c;
                                            if ((_e1099.y >= _e1101.x) && (_e1104.y >= _e1106.z)) {
                                                let _e1110 = v_local_pos_1;
                                                local_71 = _e1110.xz;
                                            } else {
                                                let _e1112 = an_c;
                                                let _e1114 = an_c;
                                                if (_e1112.x >= _e1114.z) {
                                                    let _e1117 = v_local_pos_1;
                                                    local_70 = _e1117.zy;
                                                } else {
                                                    let _e1119 = v_local_pos_1;
                                                    local_70 = _e1119.xy;
                                                }
                                                let _e1122 = local_70;
                                                local_71 = _e1122;
                                            }
                                            let _e1124 = local_71;
                                            cuv = _e1124;
                                            let _e1126 = flags;
                                            if ((_e1126 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1130 = cuv;
                                                    cf_uv = (_e1130 * 12f);
                                                    let _e1134 = cf_uv;
                                                    let _e1135 = textureSample(slot1_tex, slot1_smp, _e1134);
                                                    cf_diff = _e1135.xyz;
                                                    let _e1138 = cf_uv;
                                                    let _e1139 = textureSample(normal_map_tex, normal_map_smp, _e1138);
                                                    cf_nm = (((_e1139.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1150 = cf_nm;
                                                    let _e1151 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1150, _e1151)), 0.04f));
                                                    let _e1158 = T_frame;
                                                    let _e1159 = cf_nm;
                                                    let _e1162 = B_frame;
                                                    let _e1163 = cf_nm;
                                                    let _e1167 = n_6;
                                                    let _e1168 = cf_nz;
                                                    n_6 = normalize((((_e1158 * _e1159.x) + (_e1162 * _e1163.y)) + (_e1167 * _e1168)));
                                                    let _e1172 = view;
                                                    let _e1174 = n_6;
                                                    r = reflect(-(_e1172), _e1174);
                                                    let _e1176 = n_6;
                                                    let _e1177 = view;
                                                    nv = clamp(dot(_e1176, _e1177), 0f, 1f);
                                                    let _e1182 = cf_diff;
                                                    let _e1185 = paint_col;
                                                    let _e1186 = cf_diff;
                                                    paint_col = mix((_e1182 * 0.65f), ((_e1185 * _e1186) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1193 = v_local_pos_1;
                                                    let _e1197 = v_local_pos_1;
                                                    wuv = ((_e1193.xz * 55f) + (_e1197.yy * 55f));
                                                    let _e1203 = wuv;
                                                    let _e1206 = wuv;
                                                    weave = (sin(_e1203.x) * cos(_e1206.y));
                                                    let _e1211 = paint_col;
                                                    let _e1214 = paint_col;
                                                    let _e1219 = weave;
                                                    paint_col = mix((_e1211 * 0.22f), (_e1214 * 0.52f), vec3((0.5f + (0.5f * _e1219))));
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
                                        let _e1230 = kAllowFullSpecial;
                                        let _e1231 = finish;
                                        if (_e1230 && (_e1231 == 6i)) {
                                            {
                                                let _e1235 = v_local_pos_1;
                                                let _e1239 = v_local_pos_1;
                                                let _e1243 = fbm((_e1239.xz * 6f));
                                                ring = sin((((_e1235.z * 16f) + (_e1243 * 4f)) * 3.14159f));
                                                let _e1251 = paint_col;
                                                let _e1254 = paint_col;
                                                let _e1259 = ring;
                                                paint_col = mix((_e1251 * 0.45f), (_e1254 * 1.05f), vec3((0.5f + (0.5f * _e1259))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1269 = kAllowFullSpecial;
                                            let _e1270 = finish;
                                            if (_e1269 && (_e1270 == 7i)) {
                                                {
                                                    let _e1274 = v_local_pos_1;
                                                    let _e1278 = v_local_pos_1;
                                                    let _e1284 = fbm(((_e1274.xz * 3.2f) + vec2((_e1278.y * 2.4f))));
                                                    c1_ = _e1284;
                                                    let _e1286 = v_local_pos_1;
                                                    let _e1290 = v_local_pos_1;
                                                    let _e1299 = fbm((((_e1286.xz * 5.8f) - vec2((_e1290.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1299;
                                                    let _e1301 = paint_col;
                                                    dark_c = (_e1301 * 0.3f);
                                                    let _e1305 = paint_col;
                                                    let _e1306 = reg_tt;
                                                    mid_c = mix(_e1305, _e1306.xyz, vec3(0.6f));
                                                    let _e1312 = c1_;
                                                    if (_e1312 < 0.42f) {
                                                        let _e1315 = dark_c;
                                                        local_73 = _e1315;
                                                    } else {
                                                        let _e1316 = c2_;
                                                        if (_e1316 > 0.56f) {
                                                            let _e1319 = mid_c;
                                                            local_72 = _e1319;
                                                        } else {
                                                            let _e1320 = paint_col;
                                                            local_72 = _e1320;
                                                        }
                                                        let _e1322 = local_72;
                                                        local_73 = _e1322;
                                                    }
                                                    let _e1324 = local_73;
                                                    paint_col = _e1324;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1331 = flags;
                                                    if ((_e1331 & kFlagMetallic) != 0u) {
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
                    let _e1338 = use_reg;
                    let _e1340 = finish;
                    let _e1343 = finish;
                    let _e1347 = finish;
                    if (!(_e1338) && (((_e1340 == 0i) || (_e1343 == 1i)) || (_e1347 == 2i))) {
                        {
                            let _e1352 = kIsInstPass;
                            let _e1354 = flags;
                            if (!(_e1352) && ((_e1354 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1359 = frame;
                                    m_scale = _e1359.paint_shader_d.y;
                                    let _e1363 = m_scale;
                                    if (_e1363 > 0.001f) {
                                        {
                                            let _e1366 = frame;
                                            m_pow = clamp(_e1366.paint_shader_c.w, 0.25f, 16f);
                                            let _e1373 = frame;
                                            m_bias = _e1373.paint_shader_d.x;
                                            let _e1378 = nv;
                                            let _e1380 = m_pow;
                                            let _e1382 = m_scale;
                                            let _e1384 = m_bias;
                                            m_t = clamp(((pow((1f - _e1378), _e1380) * _e1382) + _e1384), 0f, 1f);
                                            let _e1390 = paint_col;
                                            let _e1391 = frame;
                                            let _e1394 = m_t;
                                            let _e1396 = t0_;
                                            paint_col = mix(_e1390, _e1391.paint_shader_c.xyz, vec3((_e1394 * (1f - _e1396.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1402 = finish;
                                if (_e1402 == 1i) {
                                    {
                                        let _e1405 = paint_col;
                                        inst_flop = (_e1405 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1413 = nv;
                                        m_t_1 = clamp((pow((1f - _e1413), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1423 = paint_col;
                                        let _e1424 = inst_flop;
                                        let _e1425 = m_t_1;
                                        let _e1427 = t0_;
                                        paint_col = mix(_e1423, _e1424, vec3((_e1425 * (1f - _e1427.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1433 = flags;
                    if ((_e1433 & kFlagStripe) != 0u) {
                        let _e1437 = t0_;
                        let _e1439 = stripe_rgb;
                        local_74 = (_e1437.xyz * _e1439);
                    } else {
                        let _e1441 = t0_;
                        local_74 = _e1441.xyz;
                    }
                    let _e1444 = local_74;
                    texel = _e1444;
                    let _e1446 = paint_col;
                    let _e1447 = texel;
                    let _e1448 = t0_;
                    base = mix(_e1446, _e1447, vec3(_e1448.w));
                    let _e1452 = use_reg;
                    let _e1454 = draw;
                    let _e1460 = finish;
                    let _e1463 = finish;
                    let _e1467 = finish;
                    let _e1472 = xml_paint_scale;
                    if (((!(_e1452) && (_e1454.params.w <= 0.5f)) && (((_e1460 == 0i) || (_e1463 == 1i)) || (_e1467 == 2i))) && (abs((_e1472 - 1f)) > 0.01f)) {
                        {
                            let _e1479 = xml_paint_scale;
                            paint_scale = _e1479;
                        }
                    }
                    let _e1480 = paint_metallic;
                    let _e1482 = t0_;
                    paint_metallic = (_e1480 * (1f - _e1482.w));
                    let _e1486 = paint_scale;
                    let _e1488 = t0_;
                    paint_scale = mix(_e1486, 1f, _e1488.w);
                    let _e1491 = flags;
                    if ((_e1491 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1495 = t0_;
                            base = _e1495.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1499 = kIsInstPass;
                    if !(_e1499) {
                        {
                            let _e1501 = flags;
                            let _e1505 = frame;
                            if (((_e1501 & kFlagLivery) != 0u) && (_e1505.options.z > 1.5f)) {
                                {
                                    let _e1511 = v_uv0_1;
                                    let _e1512 = textureSample(livery_tex, livery_smp, _e1511);
                                    liv = _e1512;
                                    let _e1514 = liv;
                                    let _e1517 = t0_;
                                    mask_a = (_e1514.w * (1f - _e1517.w));
                                    let _e1522 = base;
                                    let _e1523 = liv;
                                    let _e1525 = mask_a;
                                    base = mix(_e1522, _e1523.xyz, vec3(_e1525));
                                    let _e1528 = paint_metallic;
                                    let _e1530 = mask_a;
                                    paint_metallic = (_e1528 * (1f - (_e1530 * 0.85f)));
                                    let _e1535 = paint_scale;
                                    let _e1537 = mask_a;
                                    paint_scale = mix(_e1535, 1f, _e1537);
                                    let _e1539 = metal;
                                    let _e1541 = mask_a;
                                    metal = mix(_e1539, 0.04f, (_e1541 * 0.85f));
                                    let _e1545 = gloss;
                                    let _e1547 = mask_a;
                                    gloss = mix(_e1545, 0.9f, (_e1547 * 0.75f));
                                }
                            } else {
                                let _e1551 = flags;
                                let _e1555 = frame;
                                if (((_e1551 & kFlagLivery) != 0u) && (_e1555.options.z > 0.5f)) {
                                    {
                                        let _e1561 = base;
                                        let _e1567 = v_uv0_1;
                                        let _e1568 = textureSample(livery_tex, livery_smp, _e1567);
                                        let _e1572 = t0_;
                                        base = mix(_e1561, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1568.x) * (1f - _e1572.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1578 = kAllowOpaqueMats;
                let _e1579 = klass;
                if (_e1578 && (_e1579 == kCaliper)) {
                    {
                        let _e1582 = draw_tint;
                        let _e1584 = t0_;
                        let _e1586 = t0_;
                        base = mix(_e1582.xyz, _e1584.xyz, vec3(_e1586.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1591 = kIsGlassAdd;
                    let _e1592 = kIsGlassBlend;
                    let _e1597 = klass;
                    if (((_e1591 || _e1592) || (kCarPassMode == 0i)) && (_e1597 == kGlass)) {
                        {
                            let _e1600 = kIsGlassAdd;
                            if _e1600 {
                                {
                                    let _e1601 = draw_tint;
                                    base = _e1601.xyz;
                                    gloss = 0.98f;
                                    alpha_2 = 1f;
                                }
                            } else {
                                let _e1605 = submat;
                                if (_e1605 == 6u) {
                                    {
                                        base = vec3<f32>(0.24f, 0.08f, 0.02f);
                                        reflectivity = 0.02f;
                                        gloss = 0.35f;
                                        alpha_2 = 0.24f;
                                    }
                                } else {
                                    let _e1615 = flags;
                                    if ((_e1615 & kFlagCover) != 0u) {
                                        {
                                            let _e1619 = draw_tint;
                                            let _e1623 = draw_tint;
                                            is_red_1 = ((_e1619.x > 0.15f) && (_e1623.y < 0.05f));
                                            let _e1629 = draw_tint;
                                            let _e1633 = draw_tint;
                                            let _e1638 = draw_tint;
                                            is_amber_1 = (((_e1629.x > 0.35f) && (_e1633.y > 0.1f)) && (_e1638.z < 0.05f));
                                            let _e1644 = submat;
                                            if (_e1644 == 7u) {
                                                {
                                                    let _e1647 = flags;
                                                    if ((_e1647 & kFlagSlot1_) != 0u) {
                                                        let _e1653 = t1_;
                                                        local_75 = mix(vec3(1f), _e1653.xyz, vec3(0.25f));
                                                    } else {
                                                        local_75 = vec3(1f);
                                                    }
                                                    let _e1661 = local_75;
                                                    lens_tex_1 = _e1661;
                                                    let _e1663 = is_red_1;
                                                    if _e1663 {
                                                        local_77 = vec3<f32>(0.92f, 0.1f, 0.07f);
                                                    } else {
                                                        let _e1668 = is_amber_1;
                                                        if _e1668 {
                                                            local_76 = vec3<f32>(0.95f, 0.54f, 0.09f);
                                                        } else {
                                                            local_76 = vec3<f32>(0.88f, 0.9f, 0.93f);
                                                        }
                                                        let _e1678 = local_76;
                                                        local_77 = _e1678;
                                                    }
                                                    let _e1680 = local_77;
                                                    trans_1 = _e1680;
                                                    let _e1682 = trans_1;
                                                    let _e1683 = lens_tex_1;
                                                    trans_1 = clamp((_e1682 * _e1683), vec3(0.03f), vec3(1f));
                                                    let _e1690 = trans_1;
                                                    out_color = vec4<f32>(_e1690.x, _e1690.y, _e1690.z, 1f);
                                                    return;
                                                }
                                            }
                                            let _e1696 = draw_tint;
                                            base = _e1696.xyz;
                                            let _e1698 = is_red_1;
                                            if _e1698 {
                                                local_79 = 0.06f;
                                            } else {
                                                let _e1700 = is_amber_1;
                                                if _e1700 {
                                                    local_78 = 0.05f;
                                                } else {
                                                    local_78 = 0.08f;
                                                }
                                                let _e1704 = local_78;
                                                local_79 = _e1704;
                                            }
                                            let _e1706 = local_79;
                                            reflectivity = _e1706;
                                            gloss = 0.98f;
                                            let _e1708 = is_red_1;
                                            if _e1708 {
                                                local_81 = 0.65f;
                                            } else {
                                                let _e1710 = is_amber_1;
                                                if _e1710 {
                                                    local_80 = 0.45f;
                                                } else {
                                                    local_80 = 0.16f;
                                                }
                                                let _e1714 = local_80;
                                                local_81 = _e1714;
                                            }
                                            let _e1716 = local_81;
                                            alpha_2 = _e1716;
                                        }
                                    } else {
                                        {
                                            let _e1717 = submat;
                                            is_windshield = (_e1717 == 20u);
                                            let _e1721 = frame;
                                            let _e1726 = flags;
                                            cockpit_interior_glass = ((_e1721.shadow_bias.y > 0.5f) && ((_e1726 & kFlagInstanced) == 0u));
                                            let _e1732 = flags;
                                            if ((_e1732 & kFlagInstanced) == 0u) {
                                                let _e1736 = frame;
                                                local_82 = clamp(_e1736.paint_finish.w, 0f, 1f);
                                            } else {
                                                local_82 = 0f;
                                            }
                                            let _e1744 = local_82;
                                            raw_wtint = _e1744;
                                            let _e1746 = is_windshield;
                                            if _e1746 {
                                                let _e1747 = raw_wtint;
                                                local_83 = (_e1747 * 0.15f);
                                            } else {
                                                let _e1750 = raw_wtint;
                                                local_83 = _e1750;
                                            }
                                            let _e1752 = local_83;
                                            wtint = _e1752;
                                            let _e1754 = cockpit_interior_glass;
                                            if _e1754 {
                                                {
                                                    let _e1755 = wtint;
                                                    wtint = (_e1755 * 0.25f);
                                                }
                                            }
                                            let _e1766 = wtint;
                                            base = mix(vec3<f32>(0f, 0.01f, 0.0072f), vec3<f32>(0.001f, 0.003f, 0.0025f), vec3(_e1766));
                                            let _e1769 = cockpit_interior_glass;
                                            if _e1769 {
                                                local_84 = 0.018f;
                                            } else {
                                                local_84 = 0.047f;
                                            }
                                            let _e1773 = local_84;
                                            reflectivity = _e1773;
                                            gloss = 0.97f;
                                            let _e1775 = is_windshield;
                                            if _e1775 {
                                                let _e1778 = raw_wtint;
                                                local_85 = mix(0.14f, 0.22f, _e1778);
                                            } else {
                                                let _e1782 = wtint;
                                                local_85 = mix(0.29f, 0.88f, _e1782);
                                            }
                                            let _e1785 = local_85;
                                            alpha_2 = _e1785;
                                            let _e1786 = cockpit_interior_glass;
                                            if _e1786 {
                                                {
                                                    let _e1787 = alpha_2;
                                                    let _e1788 = is_windshield;
                                                    if _e1788 {
                                                        local_86 = 0.35f;
                                                    } else {
                                                        local_86 = 0.45f;
                                                    }
                                                    let _e1792 = local_86;
                                                    alpha_2 = (_e1787 * _e1792);
                                                }
                                            }
                                            let _e1794 = flags;
                                            if ((_e1794 & kFlagLampEmissive) != 0u) {
                                                {
                                                    let _e1798 = draw_tint;
                                                    emissive = _e1798.xyz;
                                                }
                                            }
                                            let _e1800 = flags;
                                            let _e1804 = submat;
                                            if (((_e1800 & kFlagInstanced) == 0u) && (_e1804 != 9u)) {
                                                {
                                                    let _e1810 = submat;
                                                    if (_e1810 == 20u) {
                                                        {
                                                            let _e1813 = frame;
                                                            let _e1818 = frame;
                                                            win_dmg = max(_e1813.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1818.damage_zones.x));
                                                        }
                                                    } else {
                                                        let _e1823 = submat;
                                                        if (_e1823 == 21u) {
                                                            {
                                                                let _e1828 = frame;
                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1828.damage_zones.y);
                                                            }
                                                        } else {
                                                            let _e1832 = submat;
                                                            if (_e1832 == 22u) {
                                                                {
                                                                    let _e1837 = frame;
                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1837.damage_zones.z);
                                                                }
                                                            } else {
                                                                let _e1841 = submat;
                                                                if (_e1841 == 23u) {
                                                                    {
                                                                        let _e1846 = frame;
                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1846.damage_zones.w);
                                                                    }
                                                                } else {
                                                                    let _e1850 = v_uv0_1;
                                                                    if (_e1850.x < 0.5f) {
                                                                        {
                                                                            let _e1854 = frame;
                                                                            let _e1859 = frame;
                                                                            win_dmg = max(_e1854.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1859.damage_zones.x));
                                                                        }
                                                                    } else {
                                                                        let _e1864 = v_local_pos_1;
                                                                        let _e1868 = v_local_pos_1;
                                                                        if ((_e1864.z > 0.55f) && (abs(_e1868.x) < 0.65f)) {
                                                                            {
                                                                                let _e1876 = frame;
                                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1876.damage_zones.y);
                                                                            }
                                                                        } else {
                                                                            let _e1880 = v_local_pos_1;
                                                                            if (_e1880.x < -0.4f) {
                                                                                {
                                                                                    let _e1887 = frame;
                                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1887.damage_zones.z);
                                                                                }
                                                                            } else {
                                                                                let _e1891 = v_local_pos_1;
                                                                                if (_e1891.x > 0.4f) {
                                                                                    {
                                                                                        let _e1897 = frame;
                                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1897.damage_zones.w);
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e1901 = win_dmg;
                                                    if (_e1901 > 0.04f) {
                                                        {
                                                            let _e1904 = v_uv0_1;
                                                            guv = clamp(_e1904, vec2(0.002f), vec2(0.998f));
                                                            let _e1911 = guv;
                                                            let _e1912 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1911);
                                                            gt = _e1912;
                                                            let _e1914 = submat;
                                                            let _e1917 = submat;
                                                            let _e1921 = submat;
                                                            let _e1925 = guv;
                                                            tempered = ((((_e1914 == 21u) || (_e1917 == 22u)) || (_e1921 == 23u)) || (_e1925.x >= 0.5f));
                                                            let _e1931 = tempered;
                                                            let _e1932 = win_dmg;
                                                            let _e1936 = gt;
                                                            if ((_e1931 && (_e1932 > 0.72f)) && (_e1936.w < 0.5f)) {
                                                                {
                                                                    discard;
                                                                }
                                                            }
                                                            let _e1941 = gt;
                                                            let _e1943 = gt;
                                                            let _e1945 = gt;
                                                            crack_rgb = max(_e1941.x, max(_e1943.y, _e1945.z));
                                                            let _e1950 = tempered;
                                                            let _e1951 = win_dmg;
                                                            if (_e1950 && (_e1951 <= 0.72f)) {
                                                                {
                                                                    let _e1955 = guv;
                                                                    let _e1966 = guv;
                                                                    spider_uv = vec2<f32>(clamp((((_e1955.x - 0.5f) * 0.96f) + 0.02f), 0.004f, 0.496f), _e1966.y);
                                                                    let _e1970 = spider_uv;
                                                                    let _e1971 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1970);
                                                                    sp = _e1971.xyz;
                                                                    let _e1974 = crack_rgb;
                                                                    let _e1975 = sp;
                                                                    let _e1977 = sp;
                                                                    let _e1979 = sp;
                                                                    crack_rgb = max(_e1974, max(_e1975.x, max(_e1977.y, _e1979.z)));
                                                                }
                                                            }
                                                            let _e1986 = win_dmg;
                                                            dmg_vis = smoothstep(0.04f, 0.85f, _e1986);
                                                            let _e1991 = dmg_vis;
                                                            let _e1994 = crack_rgb;
                                                            let _e1996 = dmg_vis;
                                                            vein = (smoothstep(mix(0.3f, 0.08f, _e1991), 0.6f, _e1994) * _e1996);
                                                            let _e1999 = vein;
                                                            glass_crack_vein = _e1999;
                                                            let _e2000 = base;
                                                            let _e2005 = vein;
                                                            base = mix(_e2000, vec3<f32>(0.46f, 0.54f, 0.52f), vec3((_e2005 * 0.7f)));
                                                            let _e2010 = alpha_2;
                                                            let _e2011 = vein;
                                                            alpha_2 = clamp((_e2010 + (_e2011 * 0.36f)), 0f, 0.88f);
                                                            let _e2018 = gloss;
                                                            let _e2020 = vein;
                                                            gloss = mix(_e2018, 0.3f, _e2020);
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
                        let _e2022 = kAllowOpaqueMats;
                        let _e2023 = klass;
                        if (_e2022 && (_e2023 == kLamp)) {
                            {
                                let _e2026 = flags;
                                if ((_e2026 & kFlagSlot1_) != 0u) {
                                    let _e2030 = t1_;
                                    local_87 = _e2030.xyz;
                                } else {
                                    let _e2032 = t0_;
                                    local_87 = _e2032.xyz;
                                }
                                let _e2035 = local_87;
                                base = _e2035;
                                reflectivity = 0.3f;
                                gloss = 0.85f;
                                metal = 0.5f;
                                let _e2041 = kIsInstPass;
                                let _e2043 = flags;
                                if (!(_e2041) && ((_e2043 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e2048 = v_local_pos_1;
                                        is_front = (_e2048.z < 0f);
                                        let _e2053 = v_local_pos_1;
                                        is_left = (_e2053.x < 0f);
                                        let _e2058 = is_front;
                                        if _e2058 {
                                            let _e2059 = is_left;
                                            if _e2059 {
                                                let _e2060 = frame;
                                                local_88 = _e2060.damage_corners.x;
                                            } else {
                                                let _e2063 = frame;
                                                local_88 = _e2063.damage_corners.y;
                                            }
                                            let _e2067 = local_88;
                                            local_90 = _e2067;
                                        } else {
                                            let _e2068 = is_left;
                                            if _e2068 {
                                                let _e2069 = frame;
                                                local_89 = _e2069.damage_corners.z;
                                            } else {
                                                let _e2072 = frame;
                                                local_89 = _e2072.damage_corners.w;
                                            }
                                            let _e2076 = local_89;
                                            local_90 = _e2076;
                                        }
                                        let _e2078 = local_90;
                                        corner_dmg = _e2078;
                                        let _e2080 = corner_dmg;
                                        let _e2083 = frame;
                                        if ((_e2080 <= 0.001f) && (_e2083.damage_dirt.w > 0.01f)) {
                                            {
                                                let _e2091 = v_local_pos_1;
                                                let _e2095 = frame;
                                                lf = (smoothstep(0.55f, 1.75f, -(_e2091.z)) * _e2095.damage_zones.x);
                                                let _e2102 = v_local_pos_1;
                                                let _e2105 = frame;
                                                lr = (smoothstep(0.55f, 1.75f, _e2102.z) * _e2105.damage_zones.y);
                                                let _e2112 = v_local_pos_1;
                                                let _e2116 = frame;
                                                ll = (smoothstep(0.35f, 0.88f, -(_e2112.x)) * _e2116.damage_zones.z);
                                                let _e2123 = v_local_pos_1;
                                                let _e2126 = frame;
                                                lri = (smoothstep(0.35f, 0.88f, _e2123.x) * _e2126.damage_zones.w);
                                                let _e2131 = lf;
                                                let _e2132 = lr;
                                                let _e2136 = ll;
                                                let _e2137 = lri;
                                                let _e2145 = frame;
                                                corner_dmg = (clamp(((max(_e2131, _e2132) * 0.72f) + (max(_e2136, _e2137) * 0.35f)), 0f, 1f) * _e2145.damage_dirt.w);
                                            }
                                        }
                                        let _e2149 = corner_dmg;
                                        if (_e2149 >= 0.45f) {
                                            {
                                                let _e2154 = corner_dmg;
                                                shatter = smoothstep(0.45f, 0.78f, _e2154);
                                                lamp_alive = 0f;
                                                let _e2158 = base;
                                                let _e2161 = shatter;
                                                base = (_e2158 * mix(0.55f, 0.25f, _e2161));
                                                let _e2164 = gloss;
                                                let _e2167 = shatter;
                                                gloss = (_e2164 * mix(0.45f, 0.18f, _e2167));
                                            }
                                        } else {
                                            let _e2170 = corner_dmg;
                                            if (_e2170 > 0.22f) {
                                                {
                                                    let _e2177 = corner_dmg;
                                                    lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e2177));
                                                }
                                            }
                                        }
                                    }
                                }
                                let _e2180 = flags;
                                if ((_e2180 & kFlagLampEmissive) != 0u) {
                                    {
                                        let _e2184 = base;
                                        let _e2186 = base;
                                        let _e2188 = base;
                                        peak = max(_e2184.x, max(_e2186.y, _e2188.z));
                                        let _e2197 = peak;
                                        lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e2197));
                                        let _e2203 = nv;
                                        ang = (0.65f + (0.35f * pow(_e2203, 0.85f)));
                                        let _e2209 = draw_tint;
                                        let _e2211 = lens_detail;
                                        let _e2213 = ang;
                                        if kLinearOut {
                                            local_91 = 1.85f;
                                        } else {
                                            local_91 = 0.95f;
                                        }
                                        let _e2218 = local_91;
                                        let _e2220 = lamp_alive;
                                        emissive = ((((_e2209.xyz * _e2211) * _e2213) * _e2218) * _e2220);
                                    }
                                }
                            }
                        } else {
                            let _e2222 = kAllowOpaqueMats;
                            let _e2223 = klass;
                            let _e2225 = kAllowFullSpecial;
                            let _e2226 = klass;
                            if (_e2222 && ((_e2223 == kInterior) || (_e2225 && (_e2226 == kGauge)))) {
                                {
                                    let _e2231 = flags;
                                    let _e2235 = flags;
                                    let _e2240 = t1_;
                                    if ((((_e2231 & kFlagCutout) != 0u) && ((_e2235 & kFlagSlot1_) != 0u)) && (_e2240.w < 0.5f)) {
                                        discard;
                                    }
                                    let _e2245 = flags;
                                    if ((_e2245 & kFlagSlot1_) != 0u) {
                                        let _e2249 = t1_;
                                        local_92 = _e2249.xyz;
                                    } else {
                                        let _e2251 = t0_;
                                        local_92 = _e2251.xyz;
                                    }
                                    let _e2254 = local_92;
                                    base = _e2254;
                                    let _e2255 = frame;
                                    head_amt = clamp(_e2255.cockpit_mfd_ext.w, 0f, 1f);
                                    let _e2262 = frame;
                                    gauge_scale = clamp((_e2262.paint_shader_d.w / 3f), 0f, 3f);
                                    let _e2273 = frame;
                                    let _e2276 = frame;
                                    gauge_night_atten = mix(1f, 0.12f, clamp(max(_e2273.sky_color.w, _e2276.ground_color.w), 0f, 1f));
                                    let _e2285 = kAllowFullSpecial;
                                    let _e2286 = submat;
                                    if (_e2285 && (_e2286 == 15u)) {
                                        {
                                            let _e2294 = base;
                                            base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e2294, vec3(0.25f));
                                            let _e2298 = flags;
                                            if ((_e2298 & kFlagLampEmissive) != 0u) {
                                                let _e2302 = draw_tint;
                                                let _e2304 = draw_tint;
                                                let _e2306 = draw_tint;
                                                local_93 = (max(_e2302.x, max(_e2304.y, _e2306.z)) * 0.35f);
                                            } else {
                                                let _e2312 = head_amt;
                                                let _e2313 = gauge_scale;
                                                local_93 = (_e2312 * _e2313);
                                            }
                                            let _e2316 = local_93;
                                            needle_emit = _e2316;
                                            let _e2322 = needle_emit;
                                            if kLinearOut {
                                                local_94 = 0.85f;
                                            } else {
                                                local_94 = 0.65f;
                                            }
                                            let _e2327 = local_94;
                                            let _e2329 = gauge_night_atten;
                                            emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e2322) * _e2327) * _e2329);
                                            gloss = 0.35f;
                                        }
                                    } else {
                                        let _e2332 = kAllowFullSpecial;
                                        let _e2333 = submat;
                                        if (_e2332 && (_e2333 == 16u)) {
                                            {
                                                let _e2337 = draw;
                                                let _e2342 = draw;
                                                if ((_e2337.uv1_.y > 0.01f) && (_e2342.uv1_.w > 0.01f)) {
                                                    let _e2348 = v_local_pos_1;
                                                    let _e2350 = draw;
                                                    let _e2354 = draw;
                                                    local_95 = clamp(((_e2348.xy - _e2350.uv1_.xz) * _e2354.uv1_.yw), vec2(0f), vec2(1f));
                                                } else {
                                                    let _e2363 = v_uv0_1;
                                                    local_95 = clamp(_e2363, vec2(0f), vec2(1f));
                                                }
                                                let _e2370 = local_95;
                                                muv_2 = _e2370;
                                                let _e2372 = muv_2;
                                                let _e2373 = eval_cockpit_mfd(_e2372);
                                                mfd_lit = _e2373;
                                                let _e2379 = mfd_lit;
                                                base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2379 * 0.15f));
                                                if kLinearOut {
                                                    local_96 = 0.72f;
                                                } else {
                                                    local_96 = 0.65f;
                                                }
                                                let _e2386 = local_96;
                                                let _e2387 = gauge_night_atten;
                                                mfd_gain = (_e2386 * _e2387);
                                                let _e2390 = mfd_lit;
                                                let _e2391 = mfd_gain;
                                                emissive = (_e2390 * _e2391);
                                                gloss = 0.88f;
                                                reflectivity = 0.06f;
                                            }
                                        } else {
                                            let _e2395 = kAllowFullSpecial;
                                            let _e2396 = submat;
                                            if (_e2395 && (_e2396 == 17u)) {
                                                {
                                                    let _e2400 = flags;
                                                    if ((_e2400 & kFlagNoSlot0_) == 0u) {
                                                        let _e2404 = t0_;
                                                        local_97 = (_e2404.xyz * 0.35f);
                                                    } else {
                                                        local_97 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                    }
                                                    let _e2413 = local_97;
                                                    dial_bg = _e2413;
                                                    let _e2415 = flags;
                                                    if ((_e2415 & kFlagSlot1_) != 0u) {
                                                        let _e2419 = t1_;
                                                        local_98 = _e2419.xyz;
                                                    } else {
                                                        local_98 = vec3(0f);
                                                    }
                                                    let _e2424 = local_98;
                                                    mark = _e2424;
                                                    let _e2426 = dial_bg;
                                                    let _e2427 = mark;
                                                    base = max(_e2426, (_e2427 * 0.58f));
                                                    let _e2431 = flags;
                                                    if ((_e2431 & kFlagLampEmissive) != 0u) {
                                                        let _e2435 = draw_tint;
                                                        let _e2437 = draw_tint;
                                                        let _e2439 = draw_tint;
                                                        local_99 = (max(_e2435.x, max(_e2437.y, _e2439.z)) * 0.38f);
                                                    } else {
                                                        let _e2445 = head_amt;
                                                        let _e2446 = gauge_scale;
                                                        local_99 = (_e2445 * _e2446);
                                                    }
                                                    let _e2449 = local_99;
                                                    dial_emit = _e2449;
                                                    let _e2451 = mark;
                                                    let _e2452 = dial_emit;
                                                    if kLinearOut {
                                                        local_100 = 1.15f;
                                                    } else {
                                                        local_100 = 0.9f;
                                                    }
                                                    let _e2457 = local_100;
                                                    let _e2459 = gauge_night_atten;
                                                    emissive = (((_e2451 * _e2452) * _e2457) * _e2459);
                                                    gloss = 0.32f;
                                                }
                                            } else {
                                                let _e2462 = kAllowFullSpecial;
                                                let _e2464 = klass;
                                                if (!(_e2462) || (_e2464 == kInterior)) {
                                                    {
                                                        let _e2467 = flags;
                                                        if ((_e2467 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2471 = t1_;
                                                                let _e2473 = draw_tint;
                                                                base = (_e2471.xyz * _e2473.xyz);
                                                            }
                                                        } else {
                                                            {
                                                                let _e2476 = submat;
                                                                if (_e2476 == 5u) {
                                                                    local_101 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                                } else {
                                                                    local_101 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                                }
                                                                let _e2488 = local_101;
                                                                fallback_col = _e2488;
                                                                let _e2490 = fallback_col;
                                                                let _e2491 = draw_tint;
                                                                base = (_e2490 * _e2491.xyz);
                                                            }
                                                        }
                                                        let _e2494 = submat;
                                                        if (_e2494 == 5u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.4f;
                                                                reflectivity = 0.08f;
                                                            }
                                                        } else {
                                                            let _e2500 = submat;
                                                            if (_e2500 == 19u) {
                                                                {
                                                                    gloss = 0.62f;
                                                                    reflectivity = 0.05f;
                                                                }
                                                            } else {
                                                                let _e2505 = submat;
                                                                if (_e2505 == 23u) {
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
                                                        let _e2512 = flags;
                                                        if ((_e2512 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2518 = t1_;
                                                                surround_a = smoothstep(0.15f, 0.55f, _e2518.w);
                                                                let _e2524 = t1_;
                                                                let _e2526 = t1_;
                                                                let _e2534 = t1_;
                                                                let _e2540 = t1_;
                                                                mint_excess = ((smoothstep(0.04f, 0.16f, (_e2524.y - (_e2526.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2534.y)) * smoothstep(0.08f, 0.22f, _e2540.z));
                                                                let _e2545 = surround_a;
                                                                let _e2547 = mint_excess;
                                                                keep_dial = (_e2545 * (1f - (_e2547 * 0.94f)));
                                                                let _e2557 = base;
                                                                let _e2558 = keep_dial;
                                                                base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2557, vec3(_e2558));
                                                                let _e2561 = flags;
                                                                if ((_e2561 & kFlagLampEmissive) != 0u) {
                                                                    {
                                                                        let _e2565 = base;
                                                                        let _e2566 = draw_tint;
                                                                        let _e2569 = keep_dial;
                                                                        let _e2571 = gauge_night_atten;
                                                                        emissive = (((_e2565 * _e2566.xyz) * _e2569) * _e2571);
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            let _e2573 = flags;
                                                            if ((_e2573 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2577 = base;
                                                                    let _e2578 = draw_tint;
                                                                    let _e2581 = gauge_night_atten;
                                                                    emissive = ((_e2577 * _e2578.xyz) * _e2581);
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
                                let _e2584 = kAllowOpaqueMats;
                                let _e2585 = klass;
                                if (_e2584 && (_e2585 == kTyre)) {
                                    {
                                        let _e2588 = flags;
                                        if ((_e2588 & kFlagSlot1_) != 0u) {
                                            let _e2592 = t1_;
                                            local_102 = _e2592.xyz;
                                        } else {
                                            local_102 = vec3(0.035f);
                                        }
                                        let _e2597 = local_102;
                                        base = _e2597;
                                        let _e2600 = kIsInstPass;
                                        let _e2602 = flags;
                                        if (!(_e2600) && ((_e2602 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e2607 = frame;
                                                tyre_dirt_amt = _e2607.damage_dirt.y;
                                            }
                                        } else {
                                            let _e2610 = kIsInstPass;
                                            let _e2611 = flags;
                                            if (_e2610 || ((_e2611 & kFlagInstanced) != 0u)) {
                                                {
                                                    let _e2616 = v_instance_1;
                                                    let _e2618 = global.car_instances[_e2616];
                                                    td_bits = u32(round(max(_e2618.pad.w, 0f)));
                                                    let _e2626 = td_bits;
                                                    tyre_dirt_amt = (f32(((_e2626 >> 8u) & 255u)) * 0.003921569f);
                                                }
                                            }
                                        }
                                        let _e2636 = tyre_dirt_amt;
                                        if (_e2636 > 0.01f) {
                                            {
                                                let _e2639 = kIsPlayerDrive;
                                                let _e2640 = kIsInstPass;
                                                if (_e2639 || _e2640) {
                                                    let _e2644 = v_local_pos_1;
                                                    let _e2648 = v_local_pos_1;
                                                    let _e2655 = v_local_pos_1;
                                                    local_103 = (0.5f + ((0.5f * sin(((_e2644.y * 34f) + (_e2648.z * 29f)))) * cos((_e2655.x * 23f))));
                                                } else {
                                                    let _e2662 = v_local_pos_1;
                                                    let _e2666 = v_local_pos_1;
                                                    let _e2670 = v_local_pos_1;
                                                    let _e2677 = fbm(((_e2662.yz * 18f) + vec2<f32>((_e2666.x * 14f), (-(_e2670.x) * 11f))));
                                                    local_103 = _e2677;
                                                }
                                                let _e2679 = local_103;
                                                mud_n = _e2679;
                                                let _e2681 = tyre_dirt_amt;
                                                let _e2684 = mud_n;
                                                mud = clamp((_e2681 * (0.55f + (0.65f * _e2684))), 0f, 0.88f);
                                                let _e2692 = base;
                                                let _e2697 = mud;
                                                base = mix(_e2692, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2697));
                                            }
                                        }
                                        reflectivity = 0.035f;
                                        gloss = 0.18f;
                                    }
                                } else {
                                    let _e2702 = kAllowOpaqueMats;
                                    let _e2703 = kIsGlassBlend;
                                    let _e2705 = klass;
                                    if ((_e2702 || _e2703) && (_e2705 == kRim)) {
                                        {
                                            let _e2708 = submat;
                                            if (_e2708 == 1u) {
                                                local_108 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                            } else {
                                                let _e2715 = submat;
                                                if (_e2715 == 2u) {
                                                    local_107 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                                } else {
                                                    let _e2722 = submat;
                                                    let _e2725 = submat;
                                                    if ((_e2722 == 3u) || (_e2725 == 13u)) {
                                                        local_106 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                    } else {
                                                        let _e2733 = submat;
                                                        if (_e2733 == 14u) {
                                                            local_105 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                        } else {
                                                            let _e2740 = submat;
                                                            if (_e2740 == 4u) {
                                                                local_104 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                            } else {
                                                                local_104 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                            }
                                                            let _e2752 = local_104;
                                                            local_105 = _e2752;
                                                        }
                                                        let _e2754 = local_105;
                                                        local_106 = _e2754;
                                                    }
                                                    let _e2756 = local_106;
                                                    local_107 = _e2756;
                                                }
                                                let _e2758 = local_107;
                                                local_108 = _e2758;
                                            }
                                            let _e2760 = local_108;
                                            rim_default = _e2760;
                                            let _e2762 = kIsInstPass;
                                            let _e2764 = frame;
                                            let _e2770 = flags;
                                            if ((!(_e2762) && (_e2764.rim_shader.w > 0.5f)) && ((_e2770 & kFlagInstanced) == 0u)) {
                                                let _e2775 = frame;
                                                local_109 = _e2775.rim_tint_dirt.xyz;
                                            } else {
                                                local_109 = vec3(1f);
                                            }
                                            let _e2781 = local_109;
                                            rim_xml_tint = _e2781;
                                            let _e2783 = submat;
                                            let _e2786 = submat;
                                            let _e2790 = submat;
                                            let _e2794 = submat;
                                            let _e2798 = submat;
                                            if (((((_e2783 == 2u) || (_e2786 == 3u)) || (_e2790 == 4u)) || (_e2794 == 13u)) || (_e2798 == 14u)) {
                                                let _e2802 = rim_default;
                                                local_110 = _e2802;
                                            } else {
                                                let _e2803 = rim_default;
                                                let _e2804 = draw_tint;
                                                let _e2807 = rim_xml_tint;
                                                local_110 = ((_e2803 * _e2804.xyz) * _e2807);
                                            }
                                            let _e2810 = local_110;
                                            rim_paint = _e2810;
                                            let _e2812 = draw;
                                            wblur = clamp(_e2812.params.w, 0f, 1f);
                                            let _e2819 = flags;
                                            if ((_e2819 & kFlagBlurRim) != 0u) {
                                                {
                                                    let _e2825 = wblur;
                                                    let _e2827 = draw_tint;
                                                    blur_vis = (smoothstep(0.05f, 0.55f, _e2825) * clamp(_e2827.w, 0f, 1f));
                                                    let _e2834 = blur_vis;
                                                    if (_e2834 <= 0.004f) {
                                                        discard;
                                                    }
                                                    let _e2837 = flags;
                                                    if ((_e2837 & kFlagSlot1_) != 0u) {
                                                        let _e2841 = t1_;
                                                        local_111 = _e2841;
                                                    } else {
                                                        let _e2842 = t0_;
                                                        local_111 = _e2842;
                                                    }
                                                    let _e2844 = local_111;
                                                    btex = _e2844;
                                                    let _e2846 = rim_paint;
                                                    let _e2847 = btex;
                                                    let _e2849 = draw_tint;
                                                    let _e2852 = rim_xml_tint;
                                                    base = mix(_e2846, ((_e2847.xyz * _e2849.xyz) * _e2852), vec3(0.85f));
                                                    let _e2857 = btex;
                                                    let _e2859 = blur_vis;
                                                    alpha_2 = clamp((_e2857.w * _e2859), 0f, 1f);
                                                    let _e2864 = alpha_2;
                                                    if (_e2864 <= 0.01f) {
                                                        discard;
                                                    }
                                                }
                                            } else {
                                                let _e2867 = kAllowOpaqueMats;
                                                let _e2868 = kIsGlassBlend;
                                                if (_e2867 || _e2868) {
                                                    {
                                                        let _e2870 = flags;
                                                        if ((_e2870 & kFlagNoSlot0_) == 0u) {
                                                            {
                                                                let _e2874 = rim_paint;
                                                                let _e2875 = t0_;
                                                                let _e2877 = t0_;
                                                                base = mix(_e2874, _e2875.xyz, vec3(_e2877.w));
                                                            }
                                                        } else {
                                                            {
                                                                let _e2881 = rim_paint;
                                                                base = _e2881;
                                                            }
                                                        }
                                                        let _e2882 = kIsGlassBlend;
                                                        let _e2883 = flags;
                                                        let _e2888 = wblur;
                                                        if ((_e2882 && ((_e2883 & kFlagHasBlurMesh) != 0u)) && (_e2888 > 0.35f)) {
                                                            {
                                                                let _e2895 = wblur;
                                                                alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2895)), 0f, 1f);
                                                                is_fading_spoke = true;
                                                            }
                                                        }
                                                        let _e2902 = kAllowOpaqueMats;
                                                        let _e2905 = kIsInstPass;
                                                        let _e2908 = flags;
                                                        let _e2913 = wblur;
                                                        let _e2917 = flags;
                                                        if (((((_e2902 && !(kMobileFast)) && !(_e2905)) && ((_e2908 & kFlagHasBlurMesh) == 0u)) && (_e2913 > 0.01f)) && ((_e2917 & kFlagNoSlot0_) == 0u)) {
                                                            {
                                                                let _e2922 = v_uv0_1;
                                                                duv_1 = (_e2922 - vec2(0.5f));
                                                                let _e2927 = base;
                                                                acc = _e2927;
                                                                let _e2929 = wblur;
                                                                span = (_e2929 * 0.52f);
                                                                loop {
                                                                    let _e2936 = k_1;
                                                                    if !((_e2936 <= 3i)) {
                                                                        break;
                                                                    }
                                                                    {
                                                                        let _e2943 = k_1;
                                                                        if (_e2943 == 0i) {
                                                                            continue;
                                                                        }
                                                                        let _e2946 = k_1;
                                                                        let _e2948 = span;
                                                                        a_1 = (f32(_e2946) * (_e2948 / 3f));
                                                                        let _e2953 = a_1;
                                                                        ca = cos(_e2953);
                                                                        let _e2956 = a_1;
                                                                        sa = sin(_e2956);
                                                                        let _e2961 = ca;
                                                                        let _e2962 = duv_1;
                                                                        let _e2965 = sa;
                                                                        let _e2966 = duv_1;
                                                                        let _e2970 = sa;
                                                                        let _e2971 = duv_1;
                                                                        let _e2974 = ca;
                                                                        let _e2975 = duv_1;
                                                                        ruv = (vec2(0.5f) + vec2<f32>(((_e2961 * _e2962.x) - (_e2965 * _e2966.y)), ((_e2970 * _e2971.x) + (_e2974 * _e2975.y))));
                                                                        let _e2982 = ruv;
                                                                        let _e2983 = textureSample(slot0_tex, slot0_smp, _e2982);
                                                                        s0_1 = _e2983;
                                                                        let _e2985 = acc;
                                                                        let _e2986 = rim_paint;
                                                                        let _e2987 = s0_1;
                                                                        let _e2989 = s0_1;
                                                                        acc = (_e2985 + mix(_e2986, _e2987.xyz, vec3(_e2989.w)));
                                                                    }
                                                                    continuing {
                                                                        let _e2940 = k_1;
                                                                        k_1 = (_e2940 + 1i);
                                                                    }
                                                                }
                                                                let _e2994 = base;
                                                                let _e2995 = acc;
                                                                let _e2999 = wblur;
                                                                base = mix(_e2994, (_e2995 / vec3(7f)), vec3((_e2999 * 0.92f)));
                                                                let _e3004 = base;
                                                                let _e3005 = base;
                                                                let _e3014 = wblur;
                                                                base = mix(_e3004, (vec3(dot(_e3005, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e3014 * 0.22f)));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            let _e3019 = submat;
                                            if (_e3019 == 1u) {
                                                {
                                                    metal = 0.94f;
                                                    gloss = 0.96f;
                                                    reflectivity = 0.72f;
                                                }
                                            } else {
                                                let _e3025 = submat;
                                                if (_e3025 == 2u) {
                                                    {
                                                        metal = 0.12f;
                                                        gloss = 0.22f;
                                                        reflectivity = 0.03f;
                                                    }
                                                } else {
                                                    let _e3031 = submat;
                                                    let _e3034 = submat;
                                                    if ((_e3031 == 3u) || (_e3034 == 13u)) {
                                                        {
                                                            metal = 0.65f;
                                                            gloss = 0.52f;
                                                            reflectivity = 0.24f;
                                                        }
                                                    } else {
                                                        let _e3041 = submat;
                                                        if (_e3041 == 14u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.24f;
                                                                reflectivity = 0.06f;
                                                            }
                                                        } else {
                                                            let _e3047 = submat;
                                                            if (_e3047 == 4u) {
                                                                {
                                                                    metal = 0.72f;
                                                                    gloss = 0.7f;
                                                                    reflectivity = 0.35f;
                                                                }
                                                            } else {
                                                                {
                                                                    let _e3055 = wblur;
                                                                    gloss = mix(0.8f, 0.9f, _e3055);
                                                                    metal = 0.66f;
                                                                    let _e3058 = kIsInstPass;
                                                                    let _e3060 = frame;
                                                                    let _e3066 = flags;
                                                                    if ((!(_e3058) && (_e3060.rim_shader.w > 0.5f)) && ((_e3066 & kFlagInstanced) == 0u)) {
                                                                        let _e3072 = frame;
                                                                        let _e3076 = frame;
                                                                        local_112 = clamp(((0.42f * _e3072.rim_shader.y) * _e3076.rim_shader.z), 0.08f, 0.9f);
                                                                    } else {
                                                                        local_112 = 0.42f;
                                                                    }
                                                                    let _e3085 = local_112;
                                                                    reflectivity = _e3085;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    } else {
                                        let _e3086 = kAllowOpaqueMats;
                                        let _e3087 = kIsGlassBlend;
                                        let _e3089 = klass;
                                        if ((_e3086 || _e3087) && (_e3089 == kChrome)) {
                                            {
                                                let _e3092 = draw;
                                                wblur_1 = clamp(_e3092.params.w, 0f, 1f);
                                                let _e3099 = flags;
                                                let _e3103 = flags;
                                                if (((_e3099 & kFlagCutout) != 0u) && ((_e3103 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e3108 = t0_;
                                                        if (_e3108.w < 0.35f) {
                                                            discard;
                                                        }
                                                        let _e3112 = t0_;
                                                        alpha_2 = _e3112.w;
                                                    }
                                                }
                                                let _e3114 = flags;
                                                if ((_e3114 & kFlagBlurRim) != 0u) {
                                                    {
                                                        let _e3120 = wblur_1;
                                                        let _e3122 = draw_tint;
                                                        blur_vis_1 = (smoothstep(0.05f, 0.55f, _e3120) * clamp(_e3122.w, 0f, 1f));
                                                        let _e3129 = blur_vis_1;
                                                        if (_e3129 <= 0.004f) {
                                                            discard;
                                                        }
                                                        let _e3132 = flags;
                                                        if ((_e3132 & kFlagSlot1_) != 0u) {
                                                            let _e3136 = t1_;
                                                            local_113 = _e3136;
                                                        } else {
                                                            let _e3137 = t0_;
                                                            local_113 = _e3137;
                                                        }
                                                        let _e3139 = local_113;
                                                        btex_1 = _e3139;
                                                        let _e3145 = btex_1;
                                                        base = mix(vec3<f32>(0.76f, 0.78f, 0.82f), _e3145.xyz, vec3(0.75f));
                                                        let _e3150 = btex_1;
                                                        let _e3152 = blur_vis_1;
                                                        alpha_2 = clamp((_e3150.w * _e3152), 0f, 1f);
                                                        let _e3157 = alpha_2;
                                                        if (_e3157 <= 0.01f) {
                                                            discard;
                                                        }
                                                    }
                                                } else {
                                                    let _e3160 = kAllowOpaqueMats;
                                                    let _e3161 = kIsGlassBlend;
                                                    if (_e3160 || _e3161) {
                                                        {
                                                            let _e3163 = kIsGlassBlend;
                                                            let _e3164 = flags;
                                                            let _e3169 = wblur_1;
                                                            if ((_e3163 && ((_e3164 & kFlagHasBlurMesh) != 0u)) && (_e3169 > 0.35f)) {
                                                                {
                                                                    let _e3176 = wblur_1;
                                                                    alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e3176)), 0f, 1f);
                                                                    is_fading_spoke = true;
                                                                }
                                                            }
                                                            let _e3183 = kAllowOpaqueMats;
                                                            let _e3186 = kIsInstPass;
                                                            let _e3189 = flags;
                                                            let _e3194 = wblur_1;
                                                            let _e3198 = flags;
                                                            if (((((_e3183 && !(kMobileFast)) && !(_e3186)) && ((_e3189 & kFlagHasBlurMesh) == 0u)) && (_e3194 > 0.01f)) && ((_e3198 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e3203 = v_uv0_1;
                                                                    duv_2 = (_e3203 - vec2(0.5f));
                                                                    let _e3208 = t0_;
                                                                    acc_1 = _e3208.xyz;
                                                                    let _e3211 = wblur_1;
                                                                    span_1 = (_e3211 * 0.52f);
                                                                    loop {
                                                                        let _e3218 = k_2;
                                                                        if !((_e3218 <= 3i)) {
                                                                            break;
                                                                        }
                                                                        {
                                                                            let _e3225 = k_2;
                                                                            if (_e3225 == 0i) {
                                                                                continue;
                                                                            }
                                                                            let _e3228 = k_2;
                                                                            let _e3230 = span_1;
                                                                            a_2 = (f32(_e3228) * (_e3230 / 3f));
                                                                            let _e3235 = a_2;
                                                                            ca_1 = cos(_e3235);
                                                                            let _e3238 = a_2;
                                                                            sa_1 = sin(_e3238);
                                                                            let _e3243 = ca_1;
                                                                            let _e3244 = duv_2;
                                                                            let _e3247 = sa_1;
                                                                            let _e3248 = duv_2;
                                                                            let _e3252 = sa_1;
                                                                            let _e3253 = duv_2;
                                                                            let _e3256 = ca_1;
                                                                            let _e3257 = duv_2;
                                                                            ruv_1 = (vec2(0.5f) + vec2<f32>(((_e3243 * _e3244.x) - (_e3247 * _e3248.y)), ((_e3252 * _e3253.x) + (_e3256 * _e3257.y))));
                                                                            let _e3264 = acc_1;
                                                                            let _e3265 = ruv_1;
                                                                            let _e3266 = textureSample(slot0_tex, slot0_smp, _e3265);
                                                                            acc_1 = (_e3264 + _e3266.xyz);
                                                                        }
                                                                        continuing {
                                                                            let _e3222 = k_2;
                                                                            k_2 = (_e3222 + 1i);
                                                                        }
                                                                    }
                                                                    let _e3269 = base;
                                                                    let _e3270 = acc_1;
                                                                    let _e3274 = wblur_1;
                                                                    base = mix(_e3269, (_e3270 / vec3(7f)), vec3((_e3274 * 0.88f)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3279 = submat;
                                                if (_e3279 == 24u) {
                                                    {
                                                        let _e3282 = flags;
                                                        if ((_e3282 & kFlagSlot1_) != 0u) {
                                                            let _e3286 = t1_;
                                                            local_114 = (_e3286.xyz * 0.55f);
                                                        } else {
                                                            local_114 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                        }
                                                        let _e3295 = local_114;
                                                        base = _e3295;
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
                                            let _e3302 = kAllowOpaqueMats;
                                            let _e3303 = klass;
                                            if (_e3302 && (_e3303 == kWorld)) {
                                                {
                                                    let _e3306 = draw_tint;
                                                    base = _e3306.xyz;
                                                    reflectivity = 0.02f;
                                                    gloss = 0.05f;
                                                }
                                            } else {
                                                let _e3310 = kAllowOpaqueMats;
                                                let _e3311 = klass;
                                                if (_e3310 && (_e3311 == kCarbon)) {
                                                    {
                                                        let _e3314 = t0_;
                                                        let _e3316 = flags;
                                                        if ((_e3316 & kFlagSlot1_) != 0u) {
                                                            let _e3320 = t1_;
                                                            local_115 = _e3320.xyz;
                                                        } else {
                                                            local_115 = vec3(1f);
                                                        }
                                                        let _e3325 = local_115;
                                                        base = (_e3314.xyz * _e3325);
                                                        is_clearcoat = true;
                                                        coat_uses_smooth_normal = true;
                                                        paint_metallic = 0.12f;
                                                        paint_scale = 0.85f;
                                                        reflectivity = 0.06f;
                                                        gloss = 0.88f;
                                                    }
                                                } else {
                                                    let _e3333 = kAllowOpaqueMats;
                                                    let _e3334 = klass;
                                                    if (_e3333 && (_e3334 == kOpaque)) {
                                                        {
                                                            let _e3337 = flags;
                                                            let _e3341 = flags;
                                                            let _e3346 = flags;
                                                            if ((((_e3337 & kFlagCutout) != 0u) && ((_e3341 & kFlagGrille) == 0u)) && ((_e3346 & kFlagNoSlot0_) == 0u)) {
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
                                                            if ((_e3357 & kFlagGrille) != 0u) {
                                                                {
                                                                    gloss = 0.25f;
                                                                    reflectivity = 0.04f;
                                                                }
                                                            } else {
                                                                let _e3363 = flags;
                                                                if ((_e3363 & kFlagFlat) != 0u) {
                                                                    {
                                                                        gloss = 0.15f;
                                                                        reflectivity = 0.03f;
                                                                    }
                                                                } else {
                                                                    let _e3369 = submat;
                                                                    if (_e3369 == 18u) {
                                                                        {
                                                                            let _e3372 = flags;
                                                                            if ((_e3372 & kFlagNoSlot0_) == 0u) {
                                                                                let _e3378 = t0_;
                                                                                local_116 = mix(vec3(0.35f), clamp(_e3378.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                            } else {
                                                                                local_116 = vec3(1f);
                                                                            }
                                                                            let _e3391 = local_116;
                                                                            ao = _e3391;
                                                                            let _e3393 = flags;
                                                                            if ((_e3393 & kFlagSlot1_) != 0u) {
                                                                                let _e3401 = t1_;
                                                                                local_117 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3401.xyz * 0.35f), vec3(0.7f));
                                                                            } else {
                                                                                local_117 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                            }
                                                                            let _e3413 = local_117;
                                                                            uc = _e3413;
                                                                            let _e3415 = uc;
                                                                            let _e3416 = ao;
                                                                            base = (_e3415 * _e3416);
                                                                            gloss = 0.1f;
                                                                            reflectivity = 0.02f;
                                                                        }
                                                                    } else {
                                                                        let _e3420 = flags;
                                                                        if ((_e3420 & kFlagNoSlot0_) != 0u) {
                                                                            {
                                                                                base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                gloss = 0.15f;
                                                                                reflectivity = 0.025f;
                                                                            }
                                                                        } else {
                                                                            let _e3430 = t0_;
                                                                            let _e3434 = n_geom;
                                                                            if ((_e3430.w < 0.1f) && (_e3434.y < -0.45f)) {
                                                                                {
                                                                                    let _e3446 = t0_;
                                                                                    base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3446.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e3459 = kAllowOpaqueMats;
            let _e3460 = klass;
            let _e3462 = klass;
            let _e3465 = klass;
            let _e3468 = klass;
            let _e3471 = klass;
            let _e3473 = flags;
            if (_e3459 && (((((_e3460 == kPaint) || (_e3462 == kOpaque)) || (_e3465 == kCarbon)) || (_e3468 == kRim)) || ((_e3471 == kLamp) && ((_e3473 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3480 = kIsInstPass;
                    let _e3481 = flags;
                    inst_dd = (_e3480 || ((_e3481 & kFlagInstanced) != 0u));
                    let _e3487 = frame;
                    dmg_zones_v = _e3487.damage_zones;
                    let _e3490 = frame;
                    dmg_scratch_v = _e3490.damage_dirt.w;
                    let _e3494 = frame;
                    body_dirt_v = _e3494.damage_dirt.x;
                    let _e3498 = inst_dd;
                    if _e3498 {
                        {
                            let _e3499 = v_instance_1;
                            let _e3501 = global.car_instances[_e3499];
                            zbits = u32(round(max(_e3501.pad.y, 0f)));
                            let _e3509 = zbits;
                            let _e3513 = zbits;
                            let _e3519 = zbits;
                            let _e3525 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e3509 & 63u)), f32(((_e3513 >> 6u) & 63u)), f32(((_e3519 >> 12u) & 63u)), f32(((_e3525 >> 18u) & 63u))) * 0.015873017f);
                            let _e3536 = v_instance_1;
                            let _e3538 = global.car_instances[_e3536];
                            dmg_scratch_v = clamp(_e3538.pad.z, 0f, 1f);
                            let _e3544 = v_instance_1;
                            let _e3546 = global.car_instances[_e3544];
                            dbits = u32(round(max(_e3546.pad.w, 0f)));
                            let _e3554 = dbits;
                            body_dirt_v = (f32((_e3554 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e3564 = v_local_pos_1;
                    let _e3568 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3564.z)) * _e3568.x);
                    let _e3574 = v_local_pos_1;
                    let _e3577 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3574.z) * _e3577.y);
                    let _e3583 = v_local_pos_1;
                    let _e3587 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3583.x)) * _e3587.z);
                    let _e3593 = v_local_pos_1;
                    let _e3596 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3593.x) * _e3596.w);
                    let _e3600 = z_front;
                    let _e3601 = z_rear;
                    let _e3603 = x_left;
                    let _e3604 = x_right;
                    local_dmg = clamp(max(max(_e3600, _e3601), max(_e3603, _e3604)), 0f, 1f);
                    let _e3611 = local_dmg;
                    let _e3614 = dmg_scratch_v;
                    if ((_e3611 > 0.02f) && (_e3614 > 0.01f)) {
                        {
                            let _e3618 = local_dmg;
                            let _e3619 = dmg_scratch_v;
                            dmg_amt = clamp((_e3618 * _e3619), 0f, 1f);
                            let _e3625 = kIsPlayerDrive;
                            let _e3627 = inst_dd;
                            if ((kMobileFast || _e3625) || _e3627) {
                                local_118 = 0.55f;
                            } else {
                                let _e3632 = v_local_pos_1;
                                let _e3636 = v_local_pos_1;
                                let _e3641 = v_local_pos_1;
                                let _e3646 = fbm(vec2<f32>(((_e3632.z * 7.5f) + (_e3636.x * 3f)), (_e3641.y * 22f)));
                                local_118 = smoothstep(0.48f, 0.84f, _e3646);
                            }
                            let _e3649 = local_118;
                            streak = _e3649;
                            let _e3658 = flags;
                            if ((_e3658 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3662 = v_uv0_1;
                                    let _e3663 = textureSample(damage_map_tex, damage_map_smp, _e3662);
                                    dm = _e3663;
                                    let _e3665 = dm;
                                    let _e3667 = t0_;
                                    alpha_delta = clamp((_e3665.w - _e3667.w), 0f, 1f);
                                    let _e3676 = dm;
                                    let _e3678 = t0_;
                                    let _e3684 = t0_;
                                    let _e3686 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3676.xyz - _e3678.xyz))) * step(0.95f, min(_e3684.w, _e3686.w)));
                                    let _e3692 = alpha_delta;
                                    let _e3693 = opaque_delta;
                                    tex_dmg = max(_e3692, _e3693);
                                    let _e3696 = tex_dmg;
                                    let _e3699 = dmg_amt;
                                    let _e3704 = dmg_amt;
                                    scratch_mask = clamp(((_e3696 * smoothstep(0.02f, 0.55f, _e3699)) * (0.45f + (0.55f * _e3704))), 0f, 0.92f);
                                    let _e3711 = dm;
                                    dm_safe = min(_e3711.xyz, vec3(0.36f));
                                    let _e3727 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3727)));
                                    let _e3732 = dm_safe;
                                    let _e3733 = bare_metal;
                                    let _e3736 = tex_dmg;
                                    dmg_col = mix(_e3732, _e3733, vec3((smoothstep(0.5f, 0.9f, _e3736) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3742 = v_uv0_1;
                                    let _e3745 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3742 * 4f));
                                    dp_4 = _e3745.xyz;
                                    let _e3748 = streak;
                                    let _e3749 = dmg_amt;
                                    scratch_mask = clamp(((_e3748 * _e3749) * 0.65f), 0f, 0.65f);
                                    let _e3760 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3760, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3767 = base;
                            let _e3768 = dmg_col;
                            let _e3769 = scratch_mask;
                            base = mix(_e3767, _e3768, vec3(_e3769));
                            let _e3772 = gloss;
                            let _e3774 = scratch_mask;
                            gloss = mix(_e3772, 0.14f, (_e3774 * 0.85f));
                            let _e3778 = metal;
                            let _e3782 = scratch_mask;
                            metal = mix(_e3778, 0.45f, smoothstep(0.5f, 0.88f, _e3782));
                            let _e3785 = coat_mask;
                            let _e3787 = scratch_mask;
                            coat_mask = (_e3785 * (1f - (_e3787 * 0.92f)));
                        }
                    }
                    let _e3792 = body_dirt_v;
                    if (_e3792 > 0.01f) {
                        {
                            let _e3798 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3798.y));
                            let _e3803 = v_local_pos_1;
                            let _e3807 = v_local_pos_1;
                            let _e3811 = v_local_pos_1;
                            dirt_uv = ((_e3803.xz * 0.75f) + vec2<f32>((_e3807.y * 0.9f), (_e3811.y * 0.6f)));
                            let _e3818 = dirt_uv;
                            let _e3821 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3818 * 2.5f));
                            dpat = _e3821;
                            let _e3823 = inst_dd;
                            let _e3825 = frame;
                            has_car_dirt = (!(_e3823) && ((u32((max(_e3825.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3843 = has_car_dirt;
                            let _e3844 = flags;
                            let _e3849 = klass;
                            if ((_e3843 && ((_e3844 & kFlagNoSlot0_) == 0u)) && (_e3849 != kRim)) {
                                {
                                    let _e3852 = v_uv0_1;
                                    let _e3853 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3852);
                                    dmsk = _e3853;
                                    let _e3855 = dmsk;
                                    let _e3857 = dmsk;
                                    let _e3859 = dmsk;
                                    m_1 = clamp(max(_e3855.x, max(_e3857.y, _e3859.w)), 0.05f, 1f);
                                    let _e3866 = body_dirt_v;
                                    let _e3869 = low_mask;
                                    let _e3872 = m_1;
                                    dirt = clamp(((_e3866 * mix(0.45f, 1.05f, _e3869)) * _e3872), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3877 = dirt_uv;
                                    let _e3880 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3877 * 1.2f));
                                    dmsk_1 = _e3880;
                                    let _e3882 = dmsk_1;
                                    let _e3884 = dmsk_1;
                                    m_1 = clamp(max(_e3882.x, _e3884.w), 0.15f, 1f);
                                    let _e3890 = body_dirt_v;
                                    let _e3891 = low_mask;
                                    let _e3897 = m_1;
                                    dirt = clamp(((_e3890 * ((_e3891 * 0.85f) + 0.2f)) * _e3897), 0f, 0.88f);
                                }
                            }
                            let _e3906 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3906.xyz * 0.45f), vec3(0.65f));
                            let _e3914 = base;
                            let _e3915 = mud_col;
                            let _e3916 = dirt;
                            base = mix(_e3914, _e3915, vec3(_e3916));
                            let _e3919 = gloss;
                            let _e3921 = dirt;
                            gloss = mix(_e3919, 0.08f, (_e3921 * 0.92f));
                            let _e3925 = metal;
                            let _e3927 = dirt;
                            metal = mix(_e3925, 0f, (_e3927 * 0.95f));
                            let _e3931 = coat_mask;
                            let _e3933 = dirt;
                            coat_mask = (_e3931 * (1f - (_e3933 * 0.95f)));
                        }
                    }
                }
            }
            let _e3940 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3940);
            let _e3943 = klass;
            let _e3945 = klass;
            let _e3948 = klass;
            let _e3950 = submat;
            if (((_e3943 == kInterior) || (_e3945 == kGauge)) || ((_e3948 == kChrome) && (_e3950 == 24u))) {
                let _e3955 = occlusion;
                occlusion = (_e3955 * 0.72f);
            }
            let _e3958 = frame;
            key = normalize(_e3958.key_light.xyz);
            let _e3963 = view;
            let _e3964 = key;
            h_6 = normalize((_e3963 + _e3964));
            let _e3968 = n_6;
            let _e3969 = h_6;
            nh_3 = max(dot(_e3968, _e3969), 0f);
            let _e3974 = n_6;
            let _e3975 = key;
            ndl = max(dot(_e3974, _e3975), 0f);
            let _e3994 = occlusion;
            occ_refl = _e3994;
            let _e4001 = frame;
            if (kDriveMode || (_e4001.drive.w > 0.5f)) {
                {
                    let _e4007 = frame;
                    let _e4010 = frame;
                    if (dot(_e4007.drive.xyz, _e4010.drive.xyz) > 0.000001f) {
                        let _e4016 = frame;
                        local_119 = normalize(_e4016.drive.xyz);
                    } else {
                        local_119 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e4025 = local_119;
                    up_3 = _e4025;
                    let _e4026 = frame;
                    if (_e4026.car_sun_color.w >= 0f) {
                        let _e4031 = frame;
                        local_121 = _e4031.car_sun_color.xyz;
                    } else {
                        let _e4034 = frame;
                        if (_e4034.sun_color.w >= 0f) {
                            let _e4039 = frame;
                            local_120 = (_e4039.sun_color.xyz * 0.48f);
                        } else {
                            local_120 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e4055 = local_120;
                        local_121 = _e4055;
                    }
                    let _e4057 = local_121;
                    sun_col_1 = _e4057;
                    let _e4059 = frame;
                    if (_e4059.sun_color.w >= 0f) {
                        let _e4064 = frame;
                        local_122 = _e4064.car_light_top.xyz;
                    } else {
                        local_122 = kSkyColour;
                    }
                    let _e4068 = local_122;
                    sky_col = _e4068;
                    let _e4070 = frame;
                    if (_e4070.sun_color.w >= 0f) {
                        let _e4075 = frame;
                        local_123 = _e4075.car_light_bot.xyz;
                    } else {
                        local_123 = kGroundColour;
                    }
                    let _e4079 = local_123;
                    gnd_col_1 = _e4079;
                    let _e4081 = gnd_col_1;
                    if (dot(_e4081, vec3(1f)) < 0.02f) {
                        {
                            let _e4087 = frame;
                            if (_e4087.sun_color.w >= 0f) {
                                let _e4092 = frame;
                                local_124 = _e4092.ground_color.xyz;
                            } else {
                                local_124 = kGroundColour;
                            }
                            let _e4096 = local_124;
                            world_gnd = _e4096;
                            let _e4098 = world_gnd;
                            let _e4101 = sky_col;
                            gnd_col_1 = max((_e4098 * 0.45f), (_e4101 * 0.16f));
                        }
                    }
                    let _e4105 = frame;
                    if (_e4105.sun_color.w >= 0f) {
                        let _e4110 = frame;
                        local_125 = clamp(_e4110.sun_color.w, 0f, 1f);
                    } else {
                        let _e4116 = frame;
                        local_125 = clamp(_e4116.shadow.z, 0f, 1f);
                    }
                    let _e4123 = local_125;
                    shadow_scale = _e4123;
                    let _e4125 = shadow_scale;
                    let _e4128 = ndl;
                    if ((_e4125 > 0.001f) && (_e4128 > 0f)) {
                        let _e4132 = v_position_1;
                        let _e4133 = n_geom;
                        let _e4134 = drive_shadow(_e4132, _e4133);
                        local_126 = _e4134;
                    } else {
                        local_126 = 1f;
                    }
                    let _e4137 = local_126;
                    raw_lit = _e4137;
                    let _e4141 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e4141);
                    let _e4146 = raw_lit;
                    let _e4147 = term_w;
                    let _e4149 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e4146, _e4147), _e4149);
                    let _e4151 = frame;
                    if (_e4151.sun_color.w >= 0f) {
                        let _e4156 = frame;
                        local_127 = max(_e4156.car_light_top.w, 0.01f);
                    } else {
                        local_127 = 1f;
                    }
                    let _e4163 = local_127;
                    ibl_amb = _e4163;
                    let _e4166 = lit_2;
                    let _e4168 = shadow_scale;
                    let _e4170 = shadow_ambient_tint(((1f - _e4166) * _e4168));
                    sh_amb_tint = _e4170;
                    let _e4172 = sun_col_1;
                    let _e4173 = ndl;
                    let _e4175 = lit_2;
                    let _e4179 = occlusion;
                    let _e4182 = gnd_col_1;
                    let _e4183 = sky_col;
                    let _e4186 = n_6;
                    let _e4187 = up_3;
                    let _e4193 = ibl_amb;
                    let _e4195 = occlusion;
                    let _e4197 = sh_amb_tint;
                    diffuse_light = ((((_e4172 * _e4173) * _e4175) * mix(0.6f, 1f, _e4179)) + (((mix(_e4182, _e4183, vec3((0.5f + (0.5f * dot(_e4186, _e4187))))) * _e4193) * _e4195) * _e4197));
                    if kMobileFast {
                        local_128 = 6i;
                    } else {
                        local_128 = 24i;
                    }
                    let _e4203 = local_128;
                    hl_cap = _e4203;
                    let _e4205 = headlights;
                    let _e4211 = hl_cap;
                    hl_count = min(i32((_e4205.count_night.x + 0.5f)), _e4211);
                    let _e4214 = headlights;
                    hl_night = _e4214.count_night.y;
                    let _e4218 = hl_count;
                    let _e4221 = hl_night;
                    if ((_e4218 > 0i) && (_e4221 > 0.004f)) {
                        {
                            loop {
                                let _e4230 = i_3;
                                let _e4231 = hl_count;
                                if !((_e4230 < _e4231)) {
                                    break;
                                }
                                {
                                    let _e4237 = i_3;
                                    let _e4240 = headlights.beams[_e4237];
                                    origin = _e4240.origin_range.xyz;
                                    let _e4244 = i_3;
                                    let _e4247 = headlights.beams[_e4244];
                                    range = _e4247.origin_range.w;
                                    let _e4251 = v_position_1;
                                    let _e4252 = origin;
                                    to_p = (_e4251 - _e4252);
                                    let _e4255 = to_p;
                                    let _e4256 = to_p;
                                    d2_1 = dot(_e4255, _e4256);
                                    let _e4259 = d2_1;
                                    let _e4260 = range;
                                    let _e4261 = range;
                                    let _e4264 = d2_1;
                                    if ((_e4259 >= (_e4260 * _e4261)) || (_e4264 < 1.2f)) {
                                        continue;
                                    }
                                    let _e4268 = i_3;
                                    let _e4271 = headlights.beams[_e4268];
                                    bdir = _e4271.dir_power.xyz;
                                    let _e4275 = to_p;
                                    let _e4276 = bdir;
                                    if (dot(_e4275, _e4276) <= 0.35f) {
                                        continue;
                                    }
                                    let _e4280 = i_3;
                                    let _e4283 = headlights.beams[_e4280];
                                    let _e4285 = v_position_1;
                                    c_8 = (_e4283.proj * vec4<f32>(_e4285.x, _e4285.y, _e4285.z, 1f));
                                    let _e4293 = c_8;
                                    if (_e4293.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e4297 = c_8;
                                    let _e4299 = c_8;
                                    buv = (((_e4297.xy / vec2(_e4299.w)) * 0.5f) + vec2(0.5f));
                                    let _e4309 = buv;
                                    let _e4313 = buv;
                                    let _e4318 = buv;
                                    let _e4323 = buv;
                                    if ((((_e4309.x <= 0f) || (_e4313.x >= 1f)) || (_e4318.y <= 0f)) || (_e4323.y >= 1f)) {
                                        continue;
                                    }
                                    let _e4328 = buv;
                                    let _e4329 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e4328);
                                    ck = _e4329;
                                    let _e4331 = ck;
                                    let _e4333 = ck;
                                    let _e4336 = ck;
                                    let _e4339 = ck;
                                    pattern = (max(max(_e4331.x, _e4333.y), _e4336.z) * max(_e4339.w, 0.25f));
                                    let _e4345 = d2_1;
                                    dist = sqrt(_e4345);
                                    let _e4349 = dist;
                                    let _e4350 = range;
                                    att = pow(clamp(f32((1f - (_e4349 / _e4350))), 0f, 1f), 1.45f);
                                    let _e4362 = buv;
                                    let _e4369 = buv;
                                    let _e4377 = buv;
                                    let _e4385 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4362.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4369.x)))) * smoothstep(0f, 0.08f, f32(_e4377.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4385.y))));
                                    let _e4392 = n_6;
                                    let _e4393 = to_p;
                                    let _e4395 = dist;
                                    facing = max(dot(_e4392, vec3<f32>((-(_e4393) / vec3(_e4395)))), 0f);
                                    let _e4403 = hl_sum;
                                    let _e4404 = i_3;
                                    let _e4407 = headlights.beams[_e4404];
                                    let _e4410 = pattern;
                                    let _e4412 = att;
                                    let _e4414 = edge_1;
                                    let _e4416 = facing;
                                    let _e4418 = i_3;
                                    let _e4421 = headlights.beams[_e4418];
                                    hl_sum = (_e4403 + (((((_e4407.color.xyz * _e4410) * _e4412) * _e4414) * _e4416) * _e4421.dir_power.w));
                                }
                                continuing {
                                    let _e4234 = i_3;
                                    i_3 = (_e4234 + 1i);
                                }
                            }
                            let _e4426 = diffuse_light;
                            let _e4427 = hl_sum;
                            let _e4428 = hl_night;
                            diffuse_light = (_e4426 + ((_e4427 * _e4428) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_129 = 2i;
                    } else {
                        local_129 = 6i;
                    }
                    let _e4436 = local_129;
                    dyn_cap = _e4436;
                    let _e4438 = frame;
                    let _e4445 = dyn_cap;
                    dyn_count = clamp(i32((_e4438.dyn_light_meta.x + 0.5f)), 0i, _e4445);
                    let _e4448 = dyn_count;
                    if (_e4448 > 0i) {
                        {
                            let _e4456 = gloss;
                            std_pow = mix(12f, 220f, _e4456);
                            loop {
                                let _e4461 = i_4;
                                let _e4462 = dyn_count;
                                if !((_e4461 < _e4462)) {
                                    break;
                                }
                                {
                                    let _e4468 = i_4;
                                    let _e4471 = frame.dyn_light_pos[_e4468];
                                    lpos = _e4471.xyz;
                                    let _e4474 = i_4;
                                    let _e4477 = frame.dyn_light_pos[_e4474];
                                    radius_1 = max(_e4477.w, 0.5f);
                                    let _e4482 = lpos;
                                    let _e4483 = v_position_1;
                                    to_l = (_e4482 - _e4483);
                                    let _e4486 = to_l;
                                    let _e4487 = to_l;
                                    d2_2 = dot(_e4486, _e4487);
                                    let _e4490 = radius_1;
                                    let _e4491 = radius_1;
                                    r2_ = (_e4490 * _e4491);
                                    let _e4494 = d2_2;
                                    let _e4495 = r2_;
                                    let _e4497 = d2_2;
                                    if ((_e4494 >= _e4495) || (_e4497 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4501 = d2_2;
                                    dist_1 = sqrt(_e4501);
                                    let _e4504 = to_l;
                                    let _e4505 = dist_1;
                                    L = vec3<f32>((_e4504 / vec3(_e4505)));
                                    let _e4510 = n_6;
                                    let _e4511 = L;
                                    ndl_l = max(dot(_e4510, _e4511), 0f);
                                    let _e4516 = ndl_l;
                                    if (_e4516 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4519 = d2_2;
                                    let _e4520 = r2_;
                                    ratio = f32((_e4519 / _e4520));
                                    let _e4525 = ratio;
                                    let _e4526 = ratio;
                                    win = clamp((1f - (_e4525 * _e4526)), 0f, 1f);
                                    let _e4533 = win;
                                    let _e4534 = win;
                                    let _e4538 = d2_2;
                                    att_1 = ((_e4533 * _e4534) / f32((1f + (0.28f * _e4538))));
                                    let _e4544 = i_4;
                                    let _e4547 = frame.dyn_light_col[_e4544];
                                    let _e4549 = att_1;
                                    lcol = (_e4547.xyz * _e4549);
                                    let _e4552 = i_4;
                                    let _e4555 = frame.dyn_light_col[_e4552];
                                    spec_s = max(_e4555.w, 0f);
                                    let _e4560 = dyn_diff;
                                    let _e4561 = lcol;
                                    let _e4562 = ndl_l;
                                    dyn_diff = (_e4560 + (_e4561 * _e4562));
                                    if !(kMobileFast) {
                                        {
                                            let _e4566 = L;
                                            let _e4567 = view;
                                            H_l = normalize((_e4566 + _e4567));
                                            let _e4571 = n_6;
                                            let _e4572 = H_l;
                                            nh_l = max(dot(_e4571, _e4572), 0f);
                                            let _e4577 = dyn_spec_coat;
                                            let _e4578 = lcol;
                                            let _e4579 = nh_l;
                                            let _e4581 = ggx_d(_e4579, 0.09f);
                                            let _e4585 = ndl_l;
                                            let _e4587 = spec_s;
                                            dyn_spec_coat = (_e4577 + (((_e4578 * (_e4581 * 0.045f)) * _e4585) * _e4587));
                                            let _e4590 = dyn_spec_std;
                                            let _e4591 = lcol;
                                            let _e4592 = nh_l;
                                            let _e4593 = std_pow;
                                            let _e4596 = std_pow;
                                            let _e4602 = ndl_l;
                                            let _e4604 = gloss;
                                            let _e4606 = spec_s;
                                            dyn_spec_std = (_e4590 + (((((_e4591 * pow(_e4592, _e4593)) * ((_e4596 + 8f) * 0.035f)) * _e4602) * _e4604) * _e4606));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4465 = i_4;
                                    i_4 = (_e4465 + 1i);
                                }
                            }
                            let _e4609 = diffuse_light;
                            let _e4610 = dyn_diff;
                            diffuse_light = (_e4609 + _e4610);
                        }
                    }
                    let _e4612 = sun_col_1;
                    direct_col = _e4612;
                    let _e4613 = klass;
                    let _e4615 = submat;
                    if ((_e4613 == kChrome) && (_e4615 != 24u)) {
                        local_130 = 0.5f;
                    } else {
                        local_130 = 0.3f;
                    }
                    let _e4622 = local_130;
                    damp = _e4622;
                    let _e4624 = occlusion;
                    let _e4625 = damp;
                    let _e4627 = lit_2;
                    occ_refl = (_e4624 * mix(_e4625, 1f, _e4627));
                }
            } else {
                {
                    let _e4630 = frame;
                    fill = normalize(_e4630.fill_light.xyz);
                    let _e4635 = n_6;
                    let _e4637 = env(_e4635, 6f);
                    let _e4638 = frame;
                    let _e4642 = occlusion;
                    let _e4644 = frame;
                    let _e4647 = ndl;
                    let _e4651 = occlusion;
                    let _e4654 = frame;
                    let _e4657 = n_6;
                    let _e4658 = fill;
                    let _e4663 = occlusion;
                    let _e4666 = frame;
                    diffuse_light = (((_e4637 * _e4638.tint_light.xyz) * _e4642) + ((((_e4644.key_light.w * _e4647) * mix(0.5f, 1f, _e4651)) + ((_e4654.fill_light.w * max(dot(_e4657, _e4658), 0f)) * _e4663)) * _e4666.tint_light.xyz));
                    let _e4671 = frame;
                    let _e4674 = frame;
                    direct_col = (_e4671.key_light.w * _e4674.tint_light.xyz);
                }
            }
            let _e4681 = flags;
            if ((kCarPassMode == 0i) && ((_e4681 & kFlagMirror) != 0u)) {
                {
                    let _e4686 = frame;
                    let _e4691 = draw;
                    let _e4697 = draw;
                    if (((_e4686.shadow_far_bias.w > 0.5f) && (_e4691.uv1_.y > 0f)) && (_e4697.uv1_.w > 0f)) {
                        {
                            let _e4707 = submat;
                            if (_e4707 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e4712 = submat;
                                if (_e4712 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e4717 = draw;
                            mir_mode = u32((max(_e4717.params.w, 0f) + 0.5f));
                            let _e4730 = mir_mode;
                            if ((_e4730 & 1u) != 0u) {
                                {
                                    let _e4735 = v_uv0_1;
                                    let _e4737 = draw;
                                    let _e4741 = draw;
                                    u_loc = clamp(((_e4735.x - _e4737.uv1_.x) * _e4741.uv1_.y), 0f, 1f);
                                    let _e4748 = mir_mode;
                                    if ((_e4748 & 2u) != 0u) {
                                        let _e4754 = u_loc;
                                        u_loc = (1f - _e4754);
                                    }
                                    let _e4756 = v_uv0_1;
                                    let _e4758 = draw;
                                    let _e4762 = draw;
                                    v_loc = clamp(((_e4756.y - _e4758.uv1_.z) * _e4762.uv1_.w), 0f, 1f);
                                    let _e4769 = mir_mode;
                                    if ((_e4769 & 4u) != 0u) {
                                        let _e4775 = v_loc;
                                        v_loc = (1f - _e4775);
                                    }
                                }
                            } else {
                                {
                                    let _e4777 = v_position_1;
                                    let _e4779 = draw;
                                    let _e4783 = draw;
                                    u_loc = clamp(((_e4777.x - _e4779.uv1_.x) * _e4783.uv1_.y), 0f, 1f);
                                    let _e4791 = v_position_1;
                                    let _e4793 = draw;
                                    let _e4797 = draw;
                                    v_loc = clamp((1f - ((_e4791.y - _e4793.uv1_.z) * _e4797.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4805 = u_lo_3;
                            let _e4806 = u_hi_3;
                            let _e4808 = u_loc;
                            let _e4811 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4805, _e4806, (1f - _e4808)), clamp(_e4811, 0.01f, 0.99f));
                            let _e4817 = muv_3;
                            let _e4818 = textureSample(mirror_map_tex, mirror_map_smp, _e4817);
                            colour_2 = (_e4818.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4822 = r;
                            let _e4824 = env(_e4822, 0.25f);
                            colour_2 = (_e4824 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4828 = kIsGlassAdd;
                let _e4829 = kIsGlassBlend;
                let _e4833 = klass;
                if (_e4828 || ((_e4829 || (kCarPassMode == 0i)) && (_e4833 == kGlass))) {
                    {
                        let _e4837 = kIsGlassAdd;
                        let _e4838 = flags;
                        let _e4842 = submat;
                        if (_e4837 || (((_e4838 & kFlagCover) != 0u) && (_e4842 == 8u))) {
                            {
                                let _e4847 = draw;
                                let _e4852 = draw;
                                is_red_2 = ((_e4847.tint.x > 0.15f) && (_e4852.tint.y < 0.05f));
                                let _e4859 = draw;
                                let _e4864 = draw;
                                let _e4870 = draw;
                                is_amber_2 = (((_e4859.tint.x > 0.35f) && (_e4864.tint.y > 0.1f)) && (_e4870.tint.z < 0.05f));
                                let _e4880 = nv;
                                F_cov = mix(0.1f, 0.4f, pow((1f - _e4880), 5f));
                                let _e4886 = occlusion;
                                let _e4889 = lit_2;
                                cov_occ = (_e4886 * mix(0.85f, 1f, _e4889));
                                let _e4893 = r;
                                let _e4895 = env(_e4893, 0f);
                                let _e4896 = frame;
                                let _e4900 = cov_occ;
                                cov_refl = ((_e4895 * _e4896.reflect_tint.xyz) * _e4900);
                                let _e4903 = direct_col;
                                let _e4904 = nh_3;
                                let _e4910 = ndl;
                                let _e4912 = lit_2;
                                let _e4914 = dyn_spec_coat;
                                cov_spec = (((((_e4903 * pow(_e4904, 128f)) * 1.4f) * _e4910) * _e4912) + (_e4914 * 0.65f));
                                let _e4919 = is_red_2;
                                if _e4919 {
                                    let _e4924 = diffuse_light;
                                    local_132 = (vec3<f32>(0.065f, 0.002f, 0.002f) * _e4924);
                                } else {
                                    let _e4926 = is_amber_2;
                                    if _e4926 {
                                        let _e4931 = diffuse_light;
                                        local_131 = (vec3<f32>(0.14f, 0.055f, 0.004f) * _e4931);
                                    } else {
                                        local_131 = vec3(0f);
                                    }
                                    let _e4936 = local_131;
                                    local_132 = _e4936;
                                }
                                let _e4938 = local_132;
                                lens_diff = _e4938;
                                let _e4940 = lens_diff;
                                let _e4941 = F_cov;
                                let _e4942 = cov_refl;
                                let _e4945 = cov_spec;
                                colour_2 = ((_e4940 + (_e4941 * _e4942)) + _e4945);
                                alpha_2 = 1f;
                            }
                        } else {
                            let _e4948 = submat;
                            if (_e4948 == 6u) {
                                {
                                    let _e4951 = base;
                                    let _e4952 = diffuse_light;
                                    colour_2 = (_e4951 * (_e4952 + vec3(0.02f)));
                                }
                            } else {
                                {
                                    let _e4957 = frame;
                                    let _e4962 = flags;
                                    cockpit_interior_glass_1 = ((_e4957.shadow_bias.y > 0.5f) && ((_e4962 & kFlagInstanced) == 0u));
                                    let _e4971 = nv;
                                    F_glass = clamp((0.047f + (0.7f * pow((1f - _e4971), 4.35f))), 0.047f, 0.92f);
                                    let _e4981 = cockpit_interior_glass_1;
                                    if _e4981 {
                                        local_133 = 0.18f;
                                    } else {
                                        local_133 = 1f;
                                    }
                                    let _e4985 = local_133;
                                    cockpit_refl_damp = _e4985;
                                    let _e4987 = r;
                                    let _e4989 = env(_e4987, 0f);
                                    let _e4990 = frame;
                                    let _e4994 = occ_refl;
                                    let _e4997 = glass_crack_vein;
                                    let _e5002 = cockpit_refl_damp;
                                    glass_refl = ((((_e4989 * _e4990.reflect_tint.xyz) * _e4994) * (1f - (_e4997 * 0.55f))) * _e5002);
                                    let _e5005 = direct_col;
                                    let _e5006 = nh_3;
                                    let _e5012 = ndl;
                                    let _e5014 = lit_2;
                                    let _e5017 = glass_crack_vein;
                                    let _e5022 = cockpit_interior_glass_1;
                                    if _e5022 {
                                        local_134 = 0.35f;
                                    } else {
                                        local_134 = 1f;
                                    }
                                    let _e5026 = local_134;
                                    sun_glass_spec = ((((((_e5005 * pow(_e5006, 180f)) * 1.45f) * _e5012) * _e5014) * (1f - (_e5017 * 0.6f))) * _e5026);
                                    let _e5029 = sun_glass_spec;
                                    let _e5030 = dyn_spec_coat;
                                    let _e5032 = glass_crack_vein;
                                    glass_spec = (_e5029 + (_e5030 * (1f - (_e5032 * 0.5f))));
                                    let _e5043 = diffuse_light;
                                    let _e5044 = direct_col;
                                    let _e5049 = glass_crack_vein;
                                    crack_scatter = (((vec3<f32>(0.48f, 0.56f, 0.54f) * (_e5043 + (_e5044 * 0.25f))) * _e5049) * 0.42f);
                                    if kLinearOut {
                                        let _e5054 = alpha_2;
                                        local_135 = _e5054;
                                    } else {
                                        let _e5055 = alpha_2;
                                        local_135 = pow(clamp(_e5055, 0f, 1f), 2.2f);
                                    }
                                    let _e5062 = local_135;
                                    glass_premul = _e5062;
                                    let _e5064 = base;
                                    let _e5065 = diffuse_light;
                                    let _e5067 = glass_premul;
                                    let _e5069 = F_glass;
                                    let _e5070 = glass_refl;
                                    let _e5073 = glass_spec;
                                    let _e5075 = crack_scatter;
                                    let _e5077 = emissive;
                                    colour_2 = ((((((_e5064 * _e5065) * _e5067) + (_e5069 * _e5070)) + _e5073) + _e5075) + _e5077);
                                    let _e5079 = alpha_2;
                                    let _e5080 = F_glass;
                                    let _e5081 = cockpit_interior_glass_1;
                                    if _e5081 {
                                        local_136 = 0.18f;
                                    } else {
                                        local_136 = 0.65f;
                                    }
                                    let _e5085 = local_136;
                                    alpha_2 = clamp((_e5079 + (_e5080 * _e5085)), 0f, 0.96f);
                                }
                            }
                        }
                    }
                } else {
                    let _e5091 = kAllowOpaqueMats;
                    let _e5092 = is_clearcoat;
                    if (_e5091 && _e5092) {
                        {
                            let _e5094 = coat_uses_smooth_normal;
                            if _e5094 {
                                let _e5095 = n_smooth;
                                local_137 = _e5095;
                            } else {
                                let _e5096 = n_6;
                                local_137 = _e5096;
                            }
                            let _e5098 = local_137;
                            n_coat = _e5098;
                            let _e5102 = kIsInstPass;
                            let _e5105 = coat_uses_smooth_normal;
                            let _e5108 = frame;
                            let _e5114 = eye_dist;
                            let _e5118 = coat_mask;
                            if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e5102)) && !(_e5105)) && (_e5108.phase_b_params.x > 0.5f)) && (_e5114 < 4f)) && (_e5118 > 0.05f)) {
                                {
                                    let _e5125 = eye_dist;
                                    let _e5128 = coat_mask;
                                    peel_fade = ((1f - smoothstep(1.8f, 4f, _e5125)) * _e5128);
                                    let _e5131 = n_6;
                                    an_p = abs(_e5131);
                                    let _e5134 = an_p;
                                    let _e5136 = an_p;
                                    let _e5139 = an_p;
                                    let _e5141 = an_p;
                                    if ((_e5134.y >= _e5136.x) && (_e5139.y >= _e5141.z)) {
                                        let _e5145 = v_local_pos_1;
                                        local_139 = _e5145.xz;
                                    } else {
                                        let _e5147 = an_p;
                                        let _e5149 = an_p;
                                        if (_e5147.x >= _e5149.z) {
                                            let _e5152 = v_local_pos_1;
                                            local_138 = _e5152.zy;
                                        } else {
                                            let _e5154 = v_local_pos_1;
                                            local_138 = _e5154.xy;
                                        }
                                        let _e5157 = local_138;
                                        local_139 = _e5157;
                                    }
                                    let _e5159 = local_139;
                                    puv = _e5159;
                                    let _e5161 = puv;
                                    gp_1 = (_e5161 * 115f);
                                    let _e5165 = gp_1;
                                    let _e5166 = vnoise(_e5165);
                                    p0_ = _e5166;
                                    let _e5168 = gp_1;
                                    let _e5173 = vnoise((_e5168 + vec2<f32>(0.35f, 0f)));
                                    let _e5174 = p0_;
                                    let _e5176 = gp_1;
                                    let _e5181 = vnoise((_e5176 + vec2<f32>(0f, 0.35f)));
                                    let _e5182 = p0_;
                                    g_peel = vec2<f32>((_e5173 - _e5174), (_e5181 - _e5182));
                                    let _e5186 = n_6;
                                    let _e5187 = T_frame;
                                    let _e5188 = g_peel;
                                    let _e5191 = B_frame;
                                    let _e5192 = g_peel;
                                    let _e5197 = peel_fade;
                                    n_coat = normalize((_e5186 + (((_e5187 * _e5188.x) + (_e5191 * _e5192.y)) * (0.045f * _e5197))));
                                }
                            }
                            let _e5202 = view;
                            let _e5204 = n_coat;
                            r_coat = reflect(-(_e5202), _e5204);
                            let _e5207 = n_coat;
                            let _e5208 = view;
                            nv_c = clamp(dot(_e5207, _e5208), 0f, 1f);
                            let _e5214 = n_coat;
                            let _e5215 = key;
                            nl_c = max(dot(_e5214, _e5215), 0f);
                            let _e5220 = n_coat;
                            let _e5221 = h_6;
                            nh_c = max(dot(_e5220, _e5221), 0f);
                            let _e5226 = kIsInstPass;
                            let _e5227 = flags;
                            is_inst = (_e5226 || ((_e5227 & kFlagInstanced) != 0u));
                            let _e5233 = is_inst;
                            if _e5233 {
                                local_140 = 1.55f;
                            } else {
                                let _e5235 = frame;
                                local_140 = clamp(_e5235.paint_shader_a.x, 1f, 5f);
                            }
                            let _e5242 = local_140;
                            p_fidx = _e5242;
                            let _e5244 = is_inst;
                            if _e5244 {
                                local_141 = 0.9f;
                            } else {
                                let _e5246 = frame;
                                local_141 = clamp(_e5246.paint_shader_a.y, 0f, 1.5f);
                            }
                            let _e5253 = local_141;
                            p_fscl = _e5253;
                            let _e5255 = is_inst;
                            if _e5255 {
                                local_142 = 1f;
                            } else {
                                let _e5257 = frame;
                                local_142 = clamp(_e5257.paint_shader_a.z, 0.05f, 2f);
                            }
                            let _e5264 = local_142;
                            p_cube = _e5264;
                            let _e5266 = p_fidx;
                            let _e5269 = p_fidx;
                            f0_ratio = ((_e5266 - 1f) / (_e5269 + 1f));
                            let _e5274 = f0_ratio;
                            let _e5275 = f0_ratio;
                            F0_coat = clamp((_e5274 * _e5275), 0.02f, 0.35f);
                            let _e5282 = nv_c;
                            omv_c = (1f - _e5282);
                            let _e5285 = omv_c;
                            let _e5286 = omv_c;
                            omv_c2_ = (_e5285 * _e5286);
                            let _e5290 = nl_c;
                            oml_c = (1f - _e5290);
                            let _e5293 = oml_c;
                            let _e5294 = oml_c;
                            oml_c2_ = (_e5293 * _e5294);
                            let _e5297 = F0_coat;
                            let _e5299 = F0_coat;
                            let _e5301 = p_fscl;
                            let _e5303 = omv_c2_;
                            let _e5304 = omv_c2_;
                            let _e5306 = omv_c;
                            let _e5310 = F0_coat;
                            let _e5313 = coat_mask;
                            F_coat_v = (clamp((_e5297 + (((1f - _e5299) * _e5301) * ((_e5303 * _e5304) * _e5306))), _e5310, 0.9f) * _e5313);
                            let _e5316 = F0_coat;
                            let _e5318 = F0_coat;
                            let _e5320 = p_fscl;
                            let _e5322 = oml_c2_;
                            let _e5323 = oml_c2_;
                            let _e5325 = oml_c;
                            let _e5329 = F0_coat;
                            let _e5332 = coat_mask;
                            F_coat_l = (clamp((_e5316 + (((1f - _e5318) * _e5320) * ((_e5322 * _e5323) * _e5325))), _e5329, 0.9f) * _e5332);
                            let _e5335 = frame;
                            if (kDriveMode || (_e5335.drive.w > 0.5f)) {
                                local_143 = 0.58f;
                            } else {
                                local_143 = 0.72f;
                            }
                            let _e5344 = local_143;
                            let _e5345 = p_cube;
                            coat_env_scale = (_e5344 * _e5345);
                            let _e5348 = r_coat;
                            let _e5350 = env(_e5348, 0.65f);
                            let _e5351 = frame;
                            let _e5355 = occ_refl;
                            let _e5357 = coat_env_scale;
                            coat_refl = (((_e5350 * _e5351.reflect_tint.xyz) * _e5355) * _e5357);
                            let _e5360 = nh_c;
                            let _e5362 = ggx_d(_e5360, 0.065f);
                            coat_ggx = (_e5362 * 0.022f);
                            let _e5366 = is_inst;
                            let _e5368 = frame;
                            if (!(_e5366) && (_e5368.paint_shader_a.w > 0.001f)) {
                                let _e5374 = nh_c;
                                let _e5375 = frame;
                                let _e5382 = frame;
                                local_144 = ((pow(_e5374, clamp(_e5375.paint_shader_d.z, 8f, 256f)) * _e5382.paint_shader_a.w) * 0.35f);
                            } else {
                                local_144 = 0f;
                            }
                            let _e5390 = local_144;
                            xml_spec1_ = _e5390;
                            let _e5392 = direct_col;
                            let _e5393 = coat_ggx;
                            let _e5394 = xml_spec1_;
                            let _e5397 = nl_c;
                            let _e5399 = lit_2;
                            let _e5401 = dyn_spec_coat;
                            let _e5403 = coat_mask;
                            coat_spec = (((((_e5392 * (_e5393 + _e5394)) * _e5397) * _e5399) + _e5401) * _e5403);
                            let _e5407 = F_coat_v;
                            let _e5410 = F_coat_l;
                            base_atten_direct = ((1f - _e5407) * (1f - _e5410));
                            let _e5415 = F_coat_v;
                            base_atten_ibl = (1f - _e5415);
                            let _e5418 = base;
                            let _e5419 = paint_scale;
                            let _e5421 = diffuse_light;
                            let _e5423 = base_atten_ibl;
                            basecoat = (((_e5418 * _e5419) * _e5421) * _e5423);
                            let _e5426 = paint_metallic;
                            if (_e5426 > 0.01f) {
                                {
                                    let _e5429 = r;
                                    let _e5431 = env(_e5429, 3.4f);
                                    let _e5432 = frame;
                                    let _e5436 = occ_refl;
                                    let _e5438 = p_cube;
                                    met_cube = (((_e5431 * _e5432.reflect_tint.xyz) * _e5436) * _e5438);
                                    let _e5441 = is_inst;
                                    if _e5441 {
                                        local_145 = vec4<f32>(3f, 12f, 2f, 4f);
                                    } else {
                                        let _e5447 = frame;
                                        local_145 = _e5447.paint_shader_b;
                                    }
                                    let _e5450 = local_145;
                                    ps_b = _e5450;
                                    let _e5452 = ps_b;
                                    s2_gain = clamp((_e5452.x / 7f), 0.25f, 2.2f);
                                    let _e5461 = ps_b;
                                    s2_alpha = clamp((sqrt((2f / max((_e5461.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                    let _e5475 = ps_b;
                                    s3_gain = clamp((_e5475.z / 6f), 0.25f, 2.2f);
                                    let _e5484 = ps_b;
                                    s3_alpha = clamp((sqrt((2f / max((_e5484.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                    let _e5498 = nh_3;
                                    let _e5499 = s2_alpha;
                                    let _e5500 = ggx_d(_e5498, _e5499);
                                    let _e5503 = s2_gain;
                                    lobe_mid = ((_e5500 * 0.15f) * _e5503);
                                    let _e5506 = nh_3;
                                    let _e5507 = s3_alpha;
                                    let _e5508 = ggx_d(_e5506, _e5507);
                                    let _e5511 = s3_gain;
                                    lobe_broad = ((_e5508 * 0.24f) * _e5511);
                                    let _e5514 = base;
                                    flake_tint = mix(_e5514, vec3(0.95f), vec3(0.35f));
                                    let _e5521 = basecoat;
                                    let _e5522 = base;
                                    let _e5523 = met_cube;
                                    let _e5527 = paint_metallic;
                                    let _e5529 = base_atten_ibl;
                                    basecoat = (_e5521 + ((((_e5522 * _e5523) * 0.36f) * _e5527) * _e5529));
                                    let _e5532 = basecoat;
                                    let _e5533 = base;
                                    let _e5534 = direct_col;
                                    let _e5536 = lobe_mid;
                                    let _e5537 = lobe_broad;
                                    let _e5540 = ndl;
                                    let _e5542 = lit_2;
                                    let _e5544 = paint_metallic;
                                    let _e5546 = base_atten_direct;
                                    basecoat = (_e5532 + ((((((_e5533 * _e5534) * (_e5536 + _e5537)) * _e5540) * _e5542) * _e5544) * _e5546));
                                    let _e5553 = is_inst;
                                    let _e5556 = flake_boost;
                                    if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5553)) && (_e5556 > 0.01f)) {
                                        {
                                            let _e5560 = v_local_pos_1;
                                            let _e5561 = n_6;
                                            let _e5562 = h_6;
                                            let _e5563 = T_frame;
                                            let _e5564 = B_frame;
                                            let _e5566 = frame;
                                            let _e5569 = eval_multiscale_flake(_e5560, _e5561, _e5562, _e5563, _e5564, 220f, _e5566.phase_b_params.x);
                                            glint = _e5569;
                                            let _e5571 = basecoat;
                                            let _e5572 = flake_tint;
                                            let _e5573 = direct_col;
                                            let _e5575 = glint;
                                            let _e5577 = flake_boost;
                                            let _e5579 = ndl;
                                            let _e5581 = lit_2;
                                            let _e5583 = paint_metallic;
                                            let _e5585 = base_atten_direct;
                                            basecoat = (_e5571 + (((((((_e5572 * _e5573) * _e5575) * _e5577) * _e5579) * _e5581) * _e5583) * _e5585));
                                        }
                                    }
                                }
                            }
                            let _e5588 = basecoat;
                            let _e5589 = F_coat_v;
                            let _e5590 = coat_refl;
                            let _e5593 = coat_spec;
                            let _e5595 = emissive;
                            colour_2 = (((_e5588 + (_e5589 * _e5590)) + _e5593) + _e5595);
                        }
                    } else {
                        let _e5597 = kAllowOpaqueMats;
                        let _e5598 = klass;
                        let _e5601 = submat;
                        let _e5604 = submat;
                        if ((_e5597 && (_e5598 == kRim)) && ((_e5601 == 3u) || (_e5604 == 13u))) {
                            {
                                let _e5609 = v_hub_radial_1;
                                let _e5610 = n_6;
                                let _e5611 = v_hub_radial_1;
                                let _e5612 = n_6;
                                rad_v = (_e5609 - (_e5610 * dot(_e5611, _e5612)));
                                let _e5617 = rad_v;
                                rlen = length(_e5617);
                                let _e5620 = rlen;
                                if (_e5620 > 0.0001f) {
                                    let _e5623 = rad_v;
                                    let _e5624 = rlen;
                                    local_146 = (_e5623 / vec3(_e5624));
                                } else {
                                    let _e5627 = T_frame;
                                    local_146 = _e5627;
                                }
                                let _e5629 = local_146;
                                R_axis = _e5629;
                                let _e5631 = n_6;
                                let _e5632 = R_axis;
                                T_axis = normalize(cross(_e5631, _e5632));
                                let _e5636 = n_6;
                                let _e5637 = h_6;
                                let _e5638 = T_axis;
                                let _e5639 = R_axis;
                                let _e5642 = aniso_ggx_d(_e5636, _e5637, _e5638, _e5639, 0.09f, 0.45f);
                                d_aniso = _e5642;
                                let _e5646 = base;
                                let _e5649 = metal;
                                rotor_f0_ = mix(vec3(0.04f), (_e5646 * 1.15f), vec3(_e5649));
                                let _e5654 = nv;
                                omv_rot = (1f - _e5654);
                                let _e5657 = omv_rot;
                                let _e5658 = omv_rot;
                                omv_rot2_ = (_e5657 * _e5658);
                                let _e5661 = rotor_f0_;
                                let _e5664 = rotor_f0_;
                                let _e5666 = omv_rot2_;
                                let _e5667 = omv_rot2_;
                                let _e5669 = omv_rot;
                                rotor_f = (_e5661 + ((vec3(1f) - _e5664) * ((_e5666 * _e5667) * _e5669)));
                                let _e5674 = direct_col;
                                let _e5675 = rotor_f;
                                let _e5677 = d_aniso;
                                let _e5681 = ndl;
                                let _e5683 = lit_2;
                                let _e5685 = dyn_spec_std;
                                aniso_spec = (((((_e5674 * _e5675) * (_e5677 * 0.18f)) * _e5681) * _e5683) + (_e5685 * 0.45f));
                                let _e5693 = kIsInstPass;
                                if !(_e5693) {
                                    {
                                        let _e5697 = flags;
                                        if ((_e5697 & kFlagInstanced) == 0u) {
                                            {
                                                let _e5701 = v_local_pos_1;
                                                disc_r = length(_e5701.yz);
                                                let _e5705 = draw;
                                                let _e5710 = draw;
                                                if ((_e5705.params.w >= 0.08f) && (_e5710.params.w <= 0.3f)) {
                                                    let _e5716 = draw;
                                                    local_147 = _e5716.params.w;
                                                } else {
                                                    local_147 = 0.175f;
                                                }
                                                let _e5721 = local_147;
                                                rotor_r = _e5721;
                                                let _e5723 = rotor_r;
                                                let _e5726 = rotor_r;
                                                let _e5729 = disc_r;
                                                let _e5732 = rotor_r;
                                                let _e5735 = rotor_r;
                                                let _e5738 = disc_r;
                                                pad_ring = (smoothstep((_e5723 * 0.42f), (_e5726 * 0.64f), _e5729) * (1f - smoothstep((_e5732 * 0.94f), (_e5735 * 1.18f), _e5738)));
                                                let _e5743 = submat;
                                                let _e5746 = v_position_1;
                                                is_rear_rotor = ((_e5743 == 13u) || (_e5746.z > 0.15f));
                                                let _e5752 = frame;
                                                let _e5755 = frame;
                                                front_h = max(_e5752.dyn_light_meta.y, _e5755.phase_b_params.y);
                                                let _e5760 = frame;
                                                let _e5765 = frame;
                                                if ((_e5760.dyn_light_meta.y > 0.0001f) || (_e5765.dyn_light_meta.z > 0.0001f)) {
                                                    let _e5771 = frame;
                                                    local_148 = _e5771.dyn_light_meta.z;
                                                } else {
                                                    let _e5774 = frame;
                                                    local_148 = (_e5774.phase_b_params.y * 0.4286f);
                                                }
                                                let _e5780 = local_148;
                                                rear_h = _e5780;
                                                let _e5782 = is_rear_rotor;
                                                if _e5782 {
                                                    let _e5783 = rear_h;
                                                    local_149 = _e5783;
                                                } else {
                                                    let _e5784 = front_h;
                                                    local_149 = _e5784;
                                                }
                                                let _e5786 = local_149;
                                                rotor_heat = _e5786;
                                                let _e5787 = rotor_heat;
                                                let _e5788 = blackbody_rotor_rgb(_e5787);
                                                let _e5789 = pad_ring;
                                                thermal_glow = (_e5788 * _e5789);
                                            }
                                        }
                                    }
                                }
                                let _e5791 = r;
                                let _e5793 = gloss;
                                let _e5797 = env(_e5791, ((1f - _e5793) * 6f));
                                let _e5798 = frame;
                                let _e5802 = occ_refl;
                                reflection = ((_e5797 * _e5798.reflect_tint.xyz) * _e5802);
                                let _e5805 = base;
                                let _e5807 = metal;
                                let _e5810 = diffuse_light;
                                let _e5812 = rotor_f;
                                let _e5813 = reflection;
                                let _e5818 = aniso_spec;
                                let _e5820 = thermal_glow;
                                let _e5822 = emissive;
                                colour_2 = ((((((_e5805 * (1f - _e5807)) * _e5810) + ((_e5812 * _e5813) * 0.85f)) + _e5818) + _e5820) + _e5822);
                            }
                        } else {
                            {
                                let _e5825 = nv;
                                omv_std = (1f - _e5825);
                                let _e5828 = omv_std;
                                let _e5829 = omv_std;
                                omv_std2_ = (_e5828 * _e5829);
                                let _e5832 = reflectivity;
                                let _e5833 = gloss;
                                let _e5834 = reflectivity;
                                let _e5836 = reflectivity;
                                let _e5838 = omv_std2_;
                                let _e5839 = omv_std2_;
                                let _e5841 = omv_std;
                                fresnel = (_e5832 + ((max(_e5833, _e5834) - _e5836) * ((_e5838 * _e5839) * _e5841)));
                                let _e5846 = fresnel;
                                let _e5848 = base;
                                let _e5851 = fresnel;
                                let _e5854 = metal;
                                specular_colour = mix(vec3(_e5846), (_e5848 * mix(0.5f, 1f, _e5851)), vec3(_e5854));
                                let _e5860 = gloss;
                                let _e5861 = gloss;
                                env_gain = mix(0.12f, 1f, (_e5860 * _e5861));
                                let _e5865 = klass;
                                if (_e5865 == kInterior) {
                                    {
                                        let _e5867 = submat;
                                        if (_e5867 == 23u) {
                                            local_152 = 0f;
                                        } else {
                                            let _e5871 = submat;
                                            if (_e5871 == 19u) {
                                                local_151 = 0.18f;
                                            } else {
                                                let _e5875 = submat;
                                                if (_e5875 == 5u) {
                                                    local_150 = 0.1f;
                                                } else {
                                                    local_150 = 0.02f;
                                                }
                                                let _e5881 = local_150;
                                                local_151 = _e5881;
                                            }
                                            let _e5883 = local_151;
                                            local_152 = _e5883;
                                        }
                                        let _e5885 = local_152;
                                        env_gain = _e5885;
                                    }
                                } else {
                                    let _e5886 = klass;
                                    let _e5888 = submat;
                                    if ((_e5886 == kChrome) && (_e5888 == 24u)) {
                                        {
                                            env_gain = 0.3f;
                                        }
                                    } else {
                                        let _e5893 = is_matte_paint;
                                        let _e5894 = kIsInstPass;
                                        let _e5897 = flags;
                                        if ((_e5893 && !(_e5894)) && ((_e5897 & kFlagInstanced) == 0u)) {
                                            {
                                                let _e5902 = frame;
                                                env_gain = clamp((_e5902.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                            }
                                        }
                                    }
                                }
                                let _e5910 = r;
                                let _e5912 = gloss;
                                let _e5916 = env(_e5910, ((1f - _e5912) * 6f));
                                let _e5917 = frame;
                                let _e5921 = occ_refl;
                                let _e5923 = env_gain;
                                reflection_1 = (((_e5916 * _e5917.reflect_tint.xyz) * _e5921) * _e5923);
                                let _e5928 = gloss;
                                spec_exp = mix(8f, 400f, _e5928);
                                let _e5931 = gloss;
                                spec_gain = _e5931;
                                let _e5933 = klass;
                                if (_e5933 == kInterior) {
                                    {
                                        let _e5935 = submat;
                                        if (_e5935 == 23u) {
                                            {
                                                spec_gain = 0f;
                                            }
                                        } else {
                                            let _e5939 = submat;
                                            let _e5942 = submat;
                                            if ((_e5939 == 5u) || (_e5942 == 19u)) {
                                                {
                                                    let _e5948 = gloss;
                                                    spec_exp = mix(16f, 120f, _e5948);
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
                                    let _e5952 = is_matte_paint;
                                    let _e5953 = kIsInstPass;
                                    let _e5956 = flags;
                                    if ((_e5952 && !(_e5953)) && ((_e5956 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e5961 = frame;
                                            spec_exp = clamp(_e5961.paint_shader_b.y, 4f, 64f);
                                            let _e5967 = frame;
                                            spec_gain = clamp((_e5967.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                        }
                                    }
                                }
                                let _e5975 = frame;
                                if (kDriveMode || (_e5975.drive.w > 0.5f)) {
                                    let _e5981 = direct_col;
                                    let _e5982 = nh_3;
                                    let _e5983 = spec_exp;
                                    let _e5986 = spec_exp;
                                    let _e5992 = ndl;
                                    let _e5994 = lit_2;
                                    let _e5996 = spec_gain;
                                    let _e5998 = dyn_spec_std;
                                    let _e5999 = klass;
                                    if (_e5999 == kInterior) {
                                        let _e6001 = spec_gain;
                                        local_153 = _e6001;
                                    } else {
                                        local_153 = 1f;
                                    }
                                    let _e6004 = local_153;
                                    local_154 = (((((((_e5981 * pow(_e5982, _e5983)) * (_e5986 + 8f)) * 0.04f) * _e5992) * _e5994) * _e5996) + (_e5998 * _e6004));
                                } else {
                                    let _e6007 = nh_3;
                                    let _e6008 = spec_exp;
                                    let _e6010 = direct_col;
                                    let _e6012 = spec_gain;
                                    local_154 = ((pow(_e6007, _e6008) * _e6010) * _e6012);
                                }
                                let _e6015 = local_154;
                                highlight = _e6015;
                                let _e6017 = base;
                                let _e6019 = metal;
                                let _e6022 = diffuse_light;
                                let _e6024 = specular_colour;
                                let _e6025 = reflection_1;
                                let _e6026 = highlight;
                                let _e6030 = emissive;
                                colour_2 = ((((_e6017 * (1f - _e6019)) * _e6022) + (_e6024 * (_e6025 + _e6026))) + _e6030);
                                let _e6032 = kAllowOpaqueMats;
                                let _e6033 = klass;
                                if (_e6032 && (_e6033 == kTyre)) {
                                    {
                                        let _e6036 = nh_3;
                                        let _e6037 = nh_3;
                                        nh2_ = (_e6036 * _e6037);
                                        let _e6040 = nh2_;
                                        let _e6041 = nh2_;
                                        let _e6043 = nh_3;
                                        let _e6047 = ndl;
                                        let _e6049 = lit_2;
                                        rubber_spec = (((((_e6040 * _e6041) * _e6043) * 0.16f) * _e6047) * _e6049);
                                        let _e6052 = omv_std2_;
                                        let _e6053 = omv_std;
                                        rubber_rim = ((_e6052 * _e6053) * 0.06f);
                                        let _e6058 = colour_2;
                                        let _e6059 = direct_col;
                                        let _e6060 = rubber_spec;
                                        let _e6062 = n_6;
                                        let _e6064 = env(_e6062, 5f);
                                        let _e6065 = rubber_rim;
                                        let _e6067 = occlusion;
                                        colour_2 = (_e6058 + ((_e6059 * _e6060) + ((_e6064 * _e6065) * _e6067)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e6071 = frame;
            let _e6079 = flags;
            if ((kDriveMode || (_e6071.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e6079 & kFlagMirror) == 0u))) {
                {
                    let _e6085 = kIsGlassAdd;
                    let _e6086 = klass;
                    let _e6088 = flags;
                    let _e6093 = submat;
                    is_add_pass = (_e6085 || (((_e6086 == kGlass) && ((_e6088 & kFlagCover) != 0u)) && (_e6093 == 8u)));
                    let _e6099 = is_add_pass;
                    let _e6101 = klass;
                    let _e6103 = is_fading_spoke;
                    if (!(_e6099) && ((_e6101 == kGlass) || _e6103)) {
                        let _e6106 = alpha_2;
                        local_155 = _e6106;
                    } else {
                        local_155 = 1f;
                    }
                    let _e6109 = local_155;
                    haze_alpha = _e6109;
                    let _e6111 = colour_2;
                    let _e6112 = eye_dist;
                    let _e6113 = view;
                    let _e6115 = up_3;
                    let _e6116 = key;
                    let _e6117 = haze_alpha;
                    let _e6118 = is_add_pass;
                    let _e6119 = apply_car_haze_dir(_e6111, _e6112, -(_e6113), _e6115, _e6116, _e6117, _e6118);
                    colour_2 = _e6119;
                }
            }
            let _e6120 = colour_2;
            let _e6121 = frame;
            colour_2 = (_e6120 * _e6121.options.x);
            let _e6125 = alpha_2;
            out_a = _e6125;
            let _e6129 = kIsGlassAdd;
            let _e6131 = flags;
            let _e6135 = is_fading_spoke;
            let _e6137 = klass;
            let _e6139 = submat;
            if (!(_e6129) && ((((_e6131 & kFlagBlurRim) != 0u) || _e6135) || ((_e6137 == kGlass) && (_e6139 == 6u)))) {
                {
                    post_premul = true;
                    let _e6146 = alpha_2;
                    out_a = _e6146;
                }
            } else {
                let _e6148 = kAllowOpaqueMats;
                let _e6150 = klass;
                let _e6153 = flags;
                let _e6160 = flags;
                if (((((kLinearOut && kEnableSsr) && _e6148) && (_e6150 != kGlass)) && ((_e6153 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e6160 & kFlagMirror) == 0u))) {
                    {
                        let _e6166 = is_clearcoat;
                        if _e6166 {
                            {
                                let _e6168 = coat_mask;
                                out_a = clamp((0.52f * _e6168), 0f, 0.58f);
                            }
                        } else {
                            let _e6173 = klass;
                            let _e6175 = submat;
                            if ((_e6173 == kChrome) && (_e6175 != 24u)) {
                                {
                                    out_a = 0.95f;
                                }
                            } else {
                                let _e6180 = klass;
                                if (_e6180 == kRim) {
                                    {
                                        let _e6182 = submat;
                                        if (_e6182 == 1u) {
                                            local_157 = 0.85f;
                                        } else {
                                            let _e6186 = submat;
                                            let _e6189 = submat;
                                            if ((_e6186 == 2u) || (_e6189 == 14u)) {
                                                local_156 = 0f;
                                            } else {
                                                local_156 = 0.45f;
                                            }
                                            let _e6196 = local_156;
                                            local_157 = _e6196;
                                        }
                                        let _e6198 = local_157;
                                        out_a = _e6198;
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
            let _e6200 = colour_2;
            let _e6201 = out_rgb(_e6200);
            encoded_rgb = _e6201;
            let _e6203 = post_premul;
            if _e6203 {
                let _e6204 = encoded_rgb;
                let _e6205 = out_a;
                encoded_rgb = (_e6204 * _e6205);
            }
            let _e6207 = encoded_rgb;
            let _e6208 = out_a;
            out_color = vec4<f32>(_e6207.x, _e6207.y, _e6207.z, _e6208);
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
