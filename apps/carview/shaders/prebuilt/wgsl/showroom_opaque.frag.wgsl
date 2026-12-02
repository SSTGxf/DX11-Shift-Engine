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
    var local_75: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_76: f32;
    var local_77: f32;
    var local_78: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_79: f32;
    var local_80: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var gauge_night_atten: f32;
    var local_81: f32;
    var needle_emit: f32;
    var local_82: f32;
    var local_83: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_84: f32;
    var mfd_gain: f32;
    var local_85: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_86: vec3<f32>;
    var mark: vec3<f32>;
    var local_87: f32;
    var dial_emit: f32;
    var local_88: f32;
    var local_89: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_90: vec3<f32>;
    var tyre_dirt_amt: f32 = 0f;
    var td_bits: u32;
    var local_91: f32;
    var mud_n: f32;
    var mud: f32;
    var local_92: vec3<f32>;
    var local_93: vec3<f32>;
    var local_94: vec3<f32>;
    var local_95: vec3<f32>;
    var local_96: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_97: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var local_98: vec3<f32>;
    var rim_paint: vec3<f32>;
    var wblur: f32;
    var duv_1: vec2<f32>;
    var acc: vec3<f32>;
    var span: f32;
    var k_1: i32 = -3i;
    var a_1: f32;
    var ca: f32;
    var sa: f32;
    var ruv: vec2<f32>;
    var s0_1: vec4<f32>;
    var local_99: f32;
    var wblur_1: f32;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_2: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_100: vec3<f32>;
    var local_101: vec3<f32>;
    var local_102: vec3<f32>;
    var ao: vec3<f32>;
    var local_103: vec3<f32>;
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
    var local_104: f32;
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
    var local_105: vec3<f32>;
    var local_106: vec3<f32>;
    var local_107: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_108: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_109: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_110: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_111: f32;
    var shadow_scale: f32;
    var local_112: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_113: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var local_114: i32;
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
    var local_115: i32;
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
    var local_116: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo_3: f32 = 0.338f;
    var u_hi_3: f32 = 0.662f;
    var mir_mode: u32;
    var u_loc: f32 = 0.5f;
    var v_loc: f32 = 0.5f;
    var muv_3: vec2<f32>;
    var local_117: vec3<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_118: vec2<f32>;
    var local_119: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_120: f32;
    var p_fidx: f32;
    var local_121: f32;
    var p_fscl: f32;
    var local_122: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_123: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_124: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_125: vec4<f32>;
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
    var local_126: vec3<f32>;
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
    var local_127: f32;
    var rotor_r: f32;
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_128: f32;
    var rear_h: f32;
    var local_129: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_130: f32;
    var local_131: f32;
    var local_132: f32;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var local_133: f32;
    var local_134: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_135: f32;
    var local_136: f32;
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
                    let _e697 = t1_;
                    base = _e697.xyz;
                }
            }
            let _e699 = kAllowOpaqueMats;
            let _e700 = klass;
            if (_e699 && (_e700 == kPaint)) {
                {
                    let _e703 = draw_tint;
                    paint_col = _e703.xyz;
                    let _e706 = kIsInstPass;
                    let _e707 = flags;
                    is_inst_paint = (_e706 || ((_e707 & kFlagInstanced) != 0u));
                    let _e713 = is_inst_paint;
                    let _e715 = v_instance_1;
                    let _e719 = global.car_instances[_e715].lamp_rgb[0];
                    if (_e713 && (_e719.w > 0.5f)) {
                        {
                            let _e725 = v_instance_1;
                            let _e729 = global.car_instances[_e725].lamp_rgb[0];
                            paint_col = _e729.xyz;
                        }
                    }
                    let _e731 = is_inst_paint;
                    if _e731 {
                        let _e732 = v_instance_1;
                        let _e734 = global.car_instances[_e732];
                        local_54 = _e734.stripe.w;
                    } else {
                        local_54 = 0f;
                    }
                    let _e739 = local_54;
                    inst_fin_enc = _e739;
                    let _e741 = kIsInstPass;
                    let _e743 = flags;
                    let _e748 = frame;
                    let _e756 = submat;
                    let _e760 = submat;
                    let _e764 = submat;
                    let _e769 = frame.region_finish[(_e764 - 1u)];
                    use_reg = ((((!(_e741) && (((_e743 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e748.drive.w < 0.5f)))) && (_e756 >= 1u)) && (_e760 <= 3u)) && (_e769.w > 0.5f));
                    let _e775 = use_reg;
                    if _e775 {
                        let _e776 = submat;
                        let _e781 = frame.region_finish[(_e776 - 1u)];
                        local_55 = _e781;
                    } else {
                        let _e782 = frame;
                        local_55 = _e782.paint_finish;
                    }
                    let _e785 = local_55;
                    reg_fin = _e785;
                    let _e787 = use_reg;
                    if _e787 {
                        let _e788 = submat;
                        let _e793 = frame.region_two_tone[(_e788 - 1u)];
                        local_56 = _e793;
                    } else {
                        let _e794 = frame;
                        local_56 = _e794.paint_two_tone;
                    }
                    let _e797 = local_56;
                    reg_tt = _e797;
                    let _e799 = kIsInstPass;
                    if _e799 {
                        let _e800 = inst_fin_enc;
                        if (_e800 > 0.5f) {
                            let _e803 = inst_fin_enc;
                            local_59 = (i32((_e803 + 0.5f)) - 1i);
                        } else {
                            let _e809 = draw;
                            if (_e809.params.w > 0.5f) {
                                let _e814 = draw;
                                local_58 = (i32((_e814.params.w + 0.5f)) - 1i);
                            } else {
                                let _e822 = flags;
                                if ((_e822 & kFlagMetallic) != 0u) {
                                    local_57 = 1i;
                                } else {
                                    local_57 = 0i;
                                }
                                let _e829 = local_57;
                                local_58 = _e829;
                            }
                            let _e831 = local_58;
                            local_59 = _e831;
                        }
                        let _e833 = local_59;
                        local_65 = _e833;
                    } else {
                        let _e834 = use_reg;
                        if _e834 {
                            let _e835 = reg_fin;
                            local_64 = i32((_e835.x + 0.5f));
                        } else {
                            let _e840 = draw;
                            if (_e840.params.w > 0.5f) {
                                let _e845 = draw;
                                local_63 = (i32((_e845.params.w + 0.5f)) - 1i);
                            } else {
                                let _e853 = flags;
                                let _e858 = frame;
                                if (((_e853 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e858.drive.w < 0.5f))) {
                                    let _e865 = frame;
                                    local_62 = i32((_e865.paint_finish.x + 0.5f));
                                } else {
                                    let _e871 = inst_fin_enc;
                                    if (_e871 > 0.5f) {
                                        let _e874 = inst_fin_enc;
                                        local_61 = (i32((_e874 + 0.5f)) - 1i);
                                    } else {
                                        let _e880 = flags;
                                        if ((_e880 & kFlagMetallic) != 0u) {
                                            local_60 = 1i;
                                        } else {
                                            local_60 = 0i;
                                        }
                                        let _e887 = local_60;
                                        local_61 = _e887;
                                    }
                                    let _e889 = local_61;
                                    local_62 = _e889;
                                }
                                let _e891 = local_62;
                                local_63 = _e891;
                            }
                            let _e893 = local_63;
                            local_64 = _e893;
                        }
                        let _e895 = local_64;
                        local_65 = _e895;
                    }
                    let _e897 = local_65;
                    finish = _e897;
                    let _e899 = draw_tint;
                    xml_paint_scale = clamp(_e899.w, 0.15f, 1.85f);
                    let _e905 = finish;
                    if (_e905 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e914 = finish;
                        if (_e914 == 2i) {
                            {
                                is_matte_paint = true;
                                let _e918 = is_inst_paint;
                                let _e920 = use_reg;
                                use_matte_ubo = (!(_e918) && !(_e920));
                                let _e924 = use_matte_ubo;
                                if _e924 {
                                    let _e925 = frame;
                                    local_66 = clamp(_e925.paint_shader_a.x, 1.05f, 2.6f);
                                } else {
                                    local_66 = 1.32f;
                                }
                                let _e933 = local_66;
                                m_fidx = _e933;
                                let _e935 = use_matte_ubo;
                                if _e935 {
                                    let _e936 = frame;
                                    local_67 = clamp(_e936.paint_shader_a.y, 0f, 1.2f);
                                } else {
                                    local_67 = 0.3f;
                                }
                                let _e944 = local_67;
                                m_fscl = _e944;
                                let _e946 = use_matte_ubo;
                                if _e946 {
                                    let _e947 = frame;
                                    local_68 = clamp(_e947.paint_shader_a.z, 0.05f, 1.2f);
                                } else {
                                    local_68 = 0.25f;
                                }
                                let _e955 = local_68;
                                m_cube = _e955;
                                let _e957 = m_fidx;
                                let _e960 = m_fidx;
                                m_f0_ = ((_e957 - 1f) / (_e960 + 1f));
                                let _e965 = use_matte_ubo;
                                if _e965 {
                                    let _e966 = frame;
                                    local_69 = clamp(_e966.paint_shader_b.y, 2f, 64f);
                                } else {
                                    local_69 = 12f;
                                }
                                let _e974 = local_69;
                                m_p2_ = _e974;
                                metal = 0.04f;
                                let _e978 = m_p2_;
                                gloss = clamp((0.14f + (sqrt(_e978) * 0.032f)), 0.14f, 0.42f);
                                let _e986 = m_f0_;
                                let _e987 = m_f0_;
                                let _e989 = m_fscl;
                                let _e993 = m_cube;
                                reflectivity = clamp(((((_e986 * _e987) * max(_e989, 0.18f)) * max(_e993, 0.2f)) * 1.4f), 0.012f, 0.065f);
                            }
                        } else {
                            let _e1002 = kIsInstPass;
                            let _e1004 = finish;
                            if (!(_e1002) && (_e1004 == 3i)) {
                                {
                                    let _e1009 = nv;
                                    let _e1010 = nv;
                                    sin2_t = (max((1f - (_e1009 * _e1010)), 0f) / 2.4025f);
                                    let _e1021 = sin2_t;
                                    cos_t = sqrt(max((1f - _e1021), 0f));
                                    let _e1027 = reg_fin;
                                    tt_scale = max(_e1027.y, 0.15f);
                                    let _e1032 = reg_fin;
                                    tt_bias = _e1032.z;
                                    let _e1035 = reg_tt;
                                    tt_pow = max(_e1035.w, 1f);
                                    let _e1041 = cos_t;
                                    let _e1043 = tt_pow;
                                    let _e1051 = tt_scale;
                                    let _e1056 = tt_bias;
                                    fres = clamp(((pow((1f - _e1041), clamp((_e1043 * 0.25f), 0.8f, 5f)) * (1.35f + (_e1051 * 2.2f))) + _e1056), 0f, 1f);
                                    let _e1062 = paint_col;
                                    let _e1063 = reg_tt;
                                    let _e1065 = fres;
                                    paint_col = mix(_e1062, _e1063.xyz, vec3(_e1065));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e1074 = finish;
                                if (_e1074 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e1080 = kIsInstPass;
                                    let _e1082 = finish;
                                    if (!(_e1080) && (_e1082 == 5i)) {
                                        {
                                            let _e1086 = n_6;
                                            an_c = abs(_e1086);
                                            let _e1089 = an_c;
                                            let _e1091 = an_c;
                                            let _e1094 = an_c;
                                            let _e1096 = an_c;
                                            if ((_e1089.y >= _e1091.x) && (_e1094.y >= _e1096.z)) {
                                                let _e1100 = v_local_pos_1;
                                                local_71 = _e1100.xz;
                                            } else {
                                                let _e1102 = an_c;
                                                let _e1104 = an_c;
                                                if (_e1102.x >= _e1104.z) {
                                                    let _e1107 = v_local_pos_1;
                                                    local_70 = _e1107.zy;
                                                } else {
                                                    let _e1109 = v_local_pos_1;
                                                    local_70 = _e1109.xy;
                                                }
                                                let _e1112 = local_70;
                                                local_71 = _e1112;
                                            }
                                            let _e1114 = local_71;
                                            cuv = _e1114;
                                            let _e1116 = flags;
                                            if ((_e1116 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1120 = cuv;
                                                    cf_uv = (_e1120 * 12f);
                                                    let _e1124 = cf_uv;
                                                    let _e1125 = textureSample(slot1_tex, slot1_smp, _e1124);
                                                    cf_diff = _e1125.xyz;
                                                    let _e1128 = cf_uv;
                                                    let _e1129 = textureSample(normal_map_tex, normal_map_smp, _e1128);
                                                    cf_nm = (((_e1129.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1140 = cf_nm;
                                                    let _e1141 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1140, _e1141)), 0.04f));
                                                    let _e1148 = T_frame;
                                                    let _e1149 = cf_nm;
                                                    let _e1152 = B_frame;
                                                    let _e1153 = cf_nm;
                                                    let _e1157 = n_6;
                                                    let _e1158 = cf_nz;
                                                    n_6 = normalize((((_e1148 * _e1149.x) + (_e1152 * _e1153.y)) + (_e1157 * _e1158)));
                                                    let _e1162 = view;
                                                    let _e1164 = n_6;
                                                    r = reflect(-(_e1162), _e1164);
                                                    let _e1166 = n_6;
                                                    let _e1167 = view;
                                                    nv = clamp(dot(_e1166, _e1167), 0f, 1f);
                                                    let _e1172 = cf_diff;
                                                    let _e1175 = paint_col;
                                                    let _e1176 = cf_diff;
                                                    paint_col = mix((_e1172 * 0.65f), ((_e1175 * _e1176) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1183 = v_local_pos_1;
                                                    let _e1187 = v_local_pos_1;
                                                    wuv = ((_e1183.xz * 55f) + (_e1187.yy * 55f));
                                                    let _e1193 = wuv;
                                                    let _e1196 = wuv;
                                                    weave = (sin(_e1193.x) * cos(_e1196.y));
                                                    let _e1201 = paint_col;
                                                    let _e1204 = paint_col;
                                                    let _e1209 = weave;
                                                    paint_col = mix((_e1201 * 0.22f), (_e1204 * 0.52f), vec3((0.5f + (0.5f * _e1209))));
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
                                        let _e1220 = kAllowFullSpecial;
                                        let _e1221 = finish;
                                        if (_e1220 && (_e1221 == 6i)) {
                                            {
                                                let _e1225 = v_local_pos_1;
                                                let _e1229 = v_local_pos_1;
                                                let _e1233 = fbm((_e1229.xz * 6f));
                                                ring = sin((((_e1225.z * 16f) + (_e1233 * 4f)) * 3.14159f));
                                                let _e1241 = paint_col;
                                                let _e1244 = paint_col;
                                                let _e1249 = ring;
                                                paint_col = mix((_e1241 * 0.45f), (_e1244 * 1.05f), vec3((0.5f + (0.5f * _e1249))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1259 = kAllowFullSpecial;
                                            let _e1260 = finish;
                                            if (_e1259 && (_e1260 == 7i)) {
                                                {
                                                    let _e1264 = v_local_pos_1;
                                                    let _e1268 = v_local_pos_1;
                                                    let _e1274 = fbm(((_e1264.xz * 3.2f) + vec2((_e1268.y * 2.4f))));
                                                    c1_ = _e1274;
                                                    let _e1276 = v_local_pos_1;
                                                    let _e1280 = v_local_pos_1;
                                                    let _e1289 = fbm((((_e1276.xz * 5.8f) - vec2((_e1280.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1289;
                                                    let _e1291 = paint_col;
                                                    dark_c = (_e1291 * 0.3f);
                                                    let _e1295 = paint_col;
                                                    let _e1296 = reg_tt;
                                                    mid_c = mix(_e1295, _e1296.xyz, vec3(0.6f));
                                                    let _e1302 = c1_;
                                                    if (_e1302 < 0.42f) {
                                                        let _e1305 = dark_c;
                                                        local_73 = _e1305;
                                                    } else {
                                                        let _e1306 = c2_;
                                                        if (_e1306 > 0.56f) {
                                                            let _e1309 = mid_c;
                                                            local_72 = _e1309;
                                                        } else {
                                                            let _e1310 = paint_col;
                                                            local_72 = _e1310;
                                                        }
                                                        let _e1312 = local_72;
                                                        local_73 = _e1312;
                                                    }
                                                    let _e1314 = local_73;
                                                    paint_col = _e1314;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1321 = flags;
                                                    if ((_e1321 & kFlagMetallic) != 0u) {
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
                    let _e1328 = use_reg;
                    let _e1330 = finish;
                    let _e1333 = finish;
                    let _e1337 = finish;
                    if (!(_e1328) && (((_e1330 == 0i) || (_e1333 == 1i)) || (_e1337 == 2i))) {
                        {
                            let _e1342 = kIsInstPass;
                            let _e1344 = flags;
                            if (!(_e1342) && ((_e1344 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1349 = frame;
                                    m_scale = _e1349.paint_shader_d.y;
                                    let _e1353 = m_scale;
                                    if (_e1353 > 0.001f) {
                                        {
                                            let _e1356 = frame;
                                            m_pow = clamp(_e1356.paint_shader_c.w, 0.25f, 16f);
                                            let _e1363 = frame;
                                            m_bias = _e1363.paint_shader_d.x;
                                            let _e1368 = nv;
                                            let _e1370 = m_pow;
                                            let _e1372 = m_scale;
                                            let _e1374 = m_bias;
                                            m_t = clamp(((pow((1f - _e1368), _e1370) * _e1372) + _e1374), 0f, 1f);
                                            let _e1380 = paint_col;
                                            let _e1381 = frame;
                                            let _e1384 = m_t;
                                            let _e1386 = t0_;
                                            paint_col = mix(_e1380, _e1381.paint_shader_c.xyz, vec3((_e1384 * (1f - _e1386.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1392 = finish;
                                if (_e1392 == 1i) {
                                    {
                                        let _e1395 = paint_col;
                                        inst_flop = (_e1395 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1403 = nv;
                                        m_t_1 = clamp((pow((1f - _e1403), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1413 = paint_col;
                                        let _e1414 = inst_flop;
                                        let _e1415 = m_t_1;
                                        let _e1417 = t0_;
                                        paint_col = mix(_e1413, _e1414, vec3((_e1415 * (1f - _e1417.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1423 = flags;
                    if ((_e1423 & kFlagStripe) != 0u) {
                        let _e1427 = t0_;
                        let _e1429 = stripe_rgb;
                        local_74 = (_e1427.xyz * _e1429);
                    } else {
                        let _e1431 = t0_;
                        local_74 = _e1431.xyz;
                    }
                    let _e1434 = local_74;
                    texel = _e1434;
                    let _e1436 = paint_col;
                    let _e1437 = texel;
                    let _e1438 = t0_;
                    base = mix(_e1436, _e1437, vec3(_e1438.w));
                    let _e1442 = use_reg;
                    let _e1444 = draw;
                    let _e1450 = finish;
                    let _e1453 = finish;
                    let _e1457 = finish;
                    let _e1462 = xml_paint_scale;
                    if (((!(_e1442) && (_e1444.params.w <= 0.5f)) && (((_e1450 == 0i) || (_e1453 == 1i)) || (_e1457 == 2i))) && (abs((_e1462 - 1f)) > 0.01f)) {
                        {
                            let _e1469 = xml_paint_scale;
                            paint_scale = _e1469;
                        }
                    }
                    let _e1470 = paint_metallic;
                    let _e1472 = t0_;
                    paint_metallic = (_e1470 * (1f - _e1472.w));
                    let _e1476 = paint_scale;
                    let _e1478 = t0_;
                    paint_scale = mix(_e1476, 1f, _e1478.w);
                    let _e1481 = flags;
                    if ((_e1481 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1485 = t0_;
                            base = _e1485.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1489 = kIsInstPass;
                    if !(_e1489) {
                        {
                            let _e1491 = flags;
                            let _e1495 = frame;
                            if (((_e1491 & kFlagLivery) != 0u) && (_e1495.options.z > 1.5f)) {
                                {
                                    let _e1501 = v_uv0_1;
                                    let _e1502 = textureSample(livery_tex, livery_smp, _e1501);
                                    liv = _e1502;
                                    let _e1504 = liv;
                                    let _e1507 = t0_;
                                    mask_a = (_e1504.w * (1f - _e1507.w));
                                    let _e1512 = base;
                                    let _e1513 = liv;
                                    let _e1515 = mask_a;
                                    base = mix(_e1512, _e1513.xyz, vec3(_e1515));
                                    let _e1518 = paint_metallic;
                                    let _e1520 = mask_a;
                                    paint_metallic = (_e1518 * (1f - (_e1520 * 0.85f)));
                                    let _e1525 = paint_scale;
                                    let _e1527 = mask_a;
                                    paint_scale = mix(_e1525, 1f, _e1527);
                                    let _e1529 = metal;
                                    let _e1531 = mask_a;
                                    metal = mix(_e1529, 0.04f, (_e1531 * 0.85f));
                                    let _e1535 = gloss;
                                    let _e1537 = mask_a;
                                    gloss = mix(_e1535, 0.9f, (_e1537 * 0.75f));
                                }
                            } else {
                                let _e1541 = flags;
                                let _e1545 = frame;
                                if (((_e1541 & kFlagLivery) != 0u) && (_e1545.options.z > 0.5f)) {
                                    {
                                        let _e1551 = base;
                                        let _e1557 = v_uv0_1;
                                        let _e1558 = textureSample(livery_tex, livery_smp, _e1557);
                                        let _e1562 = t0_;
                                        base = mix(_e1551, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1558.x) * (1f - _e1562.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1568 = kAllowOpaqueMats;
                let _e1569 = klass;
                if (_e1568 && (_e1569 == kCaliper)) {
                    {
                        let _e1572 = draw_tint;
                        let _e1574 = t0_;
                        let _e1576 = t0_;
                        base = mix(_e1572.xyz, _e1574.xyz, vec3(_e1576.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1581 = kAllowOpaqueMats;
                    let _e1582 = klass;
                    if (_e1581 && (_e1582 == kLamp)) {
                        {
                            let _e1585 = flags;
                            if ((_e1585 & kFlagSlot1_) != 0u) {
                                let _e1589 = t1_;
                                local_75 = _e1589.xyz;
                            } else {
                                let _e1591 = t0_;
                                local_75 = _e1591.xyz;
                            }
                            let _e1594 = local_75;
                            base = _e1594;
                            reflectivity = 0.3f;
                            gloss = 0.85f;
                            metal = 0.5f;
                            let _e1600 = kIsInstPass;
                            let _e1602 = flags;
                            if (!(_e1600) && ((_e1602 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1607 = v_local_pos_1;
                                    is_front = (_e1607.z < 0f);
                                    let _e1612 = v_local_pos_1;
                                    is_left = (_e1612.x < 0f);
                                    let _e1617 = is_front;
                                    if _e1617 {
                                        let _e1618 = is_left;
                                        if _e1618 {
                                            let _e1619 = frame;
                                            local_76 = _e1619.damage_corners.x;
                                        } else {
                                            let _e1622 = frame;
                                            local_76 = _e1622.damage_corners.y;
                                        }
                                        let _e1626 = local_76;
                                        local_78 = _e1626;
                                    } else {
                                        let _e1627 = is_left;
                                        if _e1627 {
                                            let _e1628 = frame;
                                            local_77 = _e1628.damage_corners.z;
                                        } else {
                                            let _e1631 = frame;
                                            local_77 = _e1631.damage_corners.w;
                                        }
                                        let _e1635 = local_77;
                                        local_78 = _e1635;
                                    }
                                    let _e1637 = local_78;
                                    corner_dmg = _e1637;
                                    let _e1639 = corner_dmg;
                                    let _e1642 = frame;
                                    if ((_e1639 <= 0.001f) && (_e1642.damage_dirt.w > 0.01f)) {
                                        {
                                            let _e1650 = v_local_pos_1;
                                            let _e1654 = frame;
                                            lf = (smoothstep(0.55f, 1.75f, -(_e1650.z)) * _e1654.damage_zones.x);
                                            let _e1661 = v_local_pos_1;
                                            let _e1664 = frame;
                                            lr = (smoothstep(0.55f, 1.75f, _e1661.z) * _e1664.damage_zones.y);
                                            let _e1671 = v_local_pos_1;
                                            let _e1675 = frame;
                                            ll = (smoothstep(0.35f, 0.88f, -(_e1671.x)) * _e1675.damage_zones.z);
                                            let _e1682 = v_local_pos_1;
                                            let _e1685 = frame;
                                            lri = (smoothstep(0.35f, 0.88f, _e1682.x) * _e1685.damage_zones.w);
                                            let _e1690 = lf;
                                            let _e1691 = lr;
                                            let _e1695 = ll;
                                            let _e1696 = lri;
                                            let _e1704 = frame;
                                            corner_dmg = (clamp(((max(_e1690, _e1691) * 0.72f) + (max(_e1695, _e1696) * 0.35f)), 0f, 1f) * _e1704.damage_dirt.w);
                                        }
                                    }
                                    let _e1708 = corner_dmg;
                                    if (_e1708 >= 0.45f) {
                                        {
                                            let _e1713 = corner_dmg;
                                            shatter = smoothstep(0.45f, 0.78f, _e1713);
                                            lamp_alive = 0f;
                                            let _e1717 = base;
                                            let _e1720 = shatter;
                                            base = (_e1717 * mix(0.55f, 0.25f, _e1720));
                                            let _e1723 = gloss;
                                            let _e1726 = shatter;
                                            gloss = (_e1723 * mix(0.45f, 0.18f, _e1726));
                                        }
                                    } else {
                                        let _e1729 = corner_dmg;
                                        if (_e1729 > 0.22f) {
                                            {
                                                let _e1736 = corner_dmg;
                                                lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e1736));
                                            }
                                        }
                                    }
                                }
                            }
                            let _e1739 = flags;
                            if ((_e1739 & kFlagLampEmissive) != 0u) {
                                {
                                    let _e1743 = base;
                                    let _e1745 = base;
                                    let _e1747 = base;
                                    peak = max(_e1743.x, max(_e1745.y, _e1747.z));
                                    let _e1756 = peak;
                                    lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e1756));
                                    let _e1762 = nv;
                                    ang = (0.65f + (0.35f * pow(_e1762, 0.85f)));
                                    let _e1768 = draw_tint;
                                    let _e1770 = lens_detail;
                                    let _e1772 = ang;
                                    if kLinearOut {
                                        local_79 = 1.85f;
                                    } else {
                                        local_79 = 0.95f;
                                    }
                                    let _e1777 = local_79;
                                    let _e1779 = lamp_alive;
                                    emissive = ((((_e1768.xyz * _e1770) * _e1772) * _e1777) * _e1779);
                                }
                            }
                        }
                    } else {
                        let _e1781 = kAllowOpaqueMats;
                        let _e1782 = klass;
                        let _e1784 = kAllowFullSpecial;
                        let _e1785 = klass;
                        if (_e1781 && ((_e1782 == kInterior) || (_e1784 && (_e1785 == kGauge)))) {
                            {
                                let _e1790 = flags;
                                if ((_e1790 & kFlagSlot1_) != 0u) {
                                    let _e1794 = t1_;
                                    local_80 = _e1794.xyz;
                                } else {
                                    let _e1796 = t0_;
                                    local_80 = _e1796.xyz;
                                }
                                let _e1799 = local_80;
                                base = _e1799;
                                let _e1800 = frame;
                                head_amt = clamp(_e1800.cockpit_mfd_ext.w, 0f, 1f);
                                let _e1807 = frame;
                                gauge_scale = clamp((_e1807.paint_shader_d.w / 3f), 0f, 3f);
                                let _e1818 = frame;
                                let _e1821 = frame;
                                gauge_night_atten = mix(1f, 0.12f, clamp(max(_e1818.sky_color.w, _e1821.ground_color.w), 0f, 1f));
                                let _e1830 = kAllowFullSpecial;
                                let _e1831 = submat;
                                if (_e1830 && (_e1831 == 15u)) {
                                    {
                                        let _e1839 = base;
                                        base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e1839, vec3(0.25f));
                                        let _e1843 = flags;
                                        if ((_e1843 & kFlagLampEmissive) != 0u) {
                                            let _e1847 = draw_tint;
                                            let _e1849 = draw_tint;
                                            let _e1851 = draw_tint;
                                            local_81 = (max(_e1847.x, max(_e1849.y, _e1851.z)) * 0.35f);
                                        } else {
                                            let _e1857 = head_amt;
                                            let _e1858 = gauge_scale;
                                            local_81 = (_e1857 * _e1858);
                                        }
                                        let _e1861 = local_81;
                                        needle_emit = _e1861;
                                        let _e1867 = needle_emit;
                                        if kLinearOut {
                                            local_82 = 0.85f;
                                        } else {
                                            local_82 = 0.65f;
                                        }
                                        let _e1872 = local_82;
                                        let _e1874 = gauge_night_atten;
                                        emissive = (((vec3<f32>(0.95f, 0.18f, 0.04f) * _e1867) * _e1872) * _e1874);
                                        gloss = 0.35f;
                                    }
                                } else {
                                    let _e1877 = kAllowFullSpecial;
                                    let _e1878 = submat;
                                    if (_e1877 && (_e1878 == 16u)) {
                                        {
                                            let _e1882 = draw;
                                            let _e1887 = draw;
                                            if ((_e1882.uv1_.y > 0.01f) && (_e1887.uv1_.w > 0.01f)) {
                                                let _e1893 = v_local_pos_1;
                                                let _e1895 = draw;
                                                let _e1899 = draw;
                                                local_83 = clamp(((_e1893.xy - _e1895.uv1_.xz) * _e1899.uv1_.yw), vec2(0f), vec2(1f));
                                            } else {
                                                let _e1908 = v_uv0_1;
                                                local_83 = clamp(_e1908, vec2(0f), vec2(1f));
                                            }
                                            let _e1915 = local_83;
                                            muv_2 = _e1915;
                                            let _e1917 = muv_2;
                                            let _e1918 = eval_cockpit_mfd(_e1917);
                                            mfd_lit = _e1918;
                                            let _e1924 = mfd_lit;
                                            base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e1924 * 0.15f));
                                            if kLinearOut {
                                                local_84 = 0.72f;
                                            } else {
                                                local_84 = 0.65f;
                                            }
                                            let _e1931 = local_84;
                                            let _e1932 = gauge_night_atten;
                                            mfd_gain = (_e1931 * _e1932);
                                            let _e1935 = mfd_lit;
                                            let _e1936 = mfd_gain;
                                            emissive = (_e1935 * _e1936);
                                            gloss = 0.88f;
                                            reflectivity = 0.06f;
                                        }
                                    } else {
                                        let _e1940 = kAllowFullSpecial;
                                        let _e1941 = submat;
                                        if (_e1940 && (_e1941 == 17u)) {
                                            {
                                                let _e1945 = flags;
                                                if ((_e1945 & kFlagNoSlot0_) == 0u) {
                                                    let _e1949 = t0_;
                                                    local_85 = (_e1949.xyz * 0.35f);
                                                } else {
                                                    local_85 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                }
                                                let _e1958 = local_85;
                                                dial_bg = _e1958;
                                                let _e1960 = flags;
                                                if ((_e1960 & kFlagSlot1_) != 0u) {
                                                    let _e1964 = t1_;
                                                    local_86 = _e1964.xyz;
                                                } else {
                                                    local_86 = vec3(0f);
                                                }
                                                let _e1969 = local_86;
                                                mark = _e1969;
                                                let _e1971 = dial_bg;
                                                let _e1972 = mark;
                                                base = max(_e1971, (_e1972 * 0.58f));
                                                let _e1976 = flags;
                                                if ((_e1976 & kFlagLampEmissive) != 0u) {
                                                    let _e1980 = draw_tint;
                                                    let _e1982 = draw_tint;
                                                    let _e1984 = draw_tint;
                                                    local_87 = (max(_e1980.x, max(_e1982.y, _e1984.z)) * 0.38f);
                                                } else {
                                                    let _e1990 = head_amt;
                                                    let _e1991 = gauge_scale;
                                                    local_87 = (_e1990 * _e1991);
                                                }
                                                let _e1994 = local_87;
                                                dial_emit = _e1994;
                                                let _e1996 = mark;
                                                let _e1997 = dial_emit;
                                                if kLinearOut {
                                                    local_88 = 1.15f;
                                                } else {
                                                    local_88 = 0.9f;
                                                }
                                                let _e2002 = local_88;
                                                let _e2004 = gauge_night_atten;
                                                emissive = (((_e1996 * _e1997) * _e2002) * _e2004);
                                                gloss = 0.32f;
                                            }
                                        } else {
                                            let _e2007 = kAllowFullSpecial;
                                            let _e2009 = klass;
                                            if (!(_e2007) || (_e2009 == kInterior)) {
                                                {
                                                    let _e2012 = flags;
                                                    if ((_e2012 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2016 = t1_;
                                                            let _e2018 = draw_tint;
                                                            base = (_e2016.xyz * _e2018.xyz);
                                                        }
                                                    } else {
                                                        {
                                                            let _e2021 = submat;
                                                            if (_e2021 == 5u) {
                                                                local_89 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                            } else {
                                                                local_89 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                            }
                                                            let _e2033 = local_89;
                                                            fallback_col = _e2033;
                                                            let _e2035 = fallback_col;
                                                            let _e2036 = draw_tint;
                                                            base = (_e2035 * _e2036.xyz);
                                                        }
                                                    }
                                                    let _e2039 = submat;
                                                    if (_e2039 == 5u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.4f;
                                                            reflectivity = 0.08f;
                                                        }
                                                    } else {
                                                        let _e2045 = submat;
                                                        if (_e2045 == 19u) {
                                                            {
                                                                gloss = 0.62f;
                                                                reflectivity = 0.05f;
                                                            }
                                                        } else {
                                                            let _e2050 = submat;
                                                            if (_e2050 == 23u) {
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
                                                    let _e2057 = flags;
                                                    if ((_e2057 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e2063 = t1_;
                                                            surround_a = smoothstep(0.15f, 0.55f, _e2063.w);
                                                            let _e2069 = t1_;
                                                            let _e2071 = t1_;
                                                            let _e2079 = t1_;
                                                            let _e2085 = t1_;
                                                            mint_excess = ((smoothstep(0.04f, 0.16f, (_e2069.y - (_e2071.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2079.y)) * smoothstep(0.08f, 0.22f, _e2085.z));
                                                            let _e2090 = surround_a;
                                                            let _e2092 = mint_excess;
                                                            keep_dial = (_e2090 * (1f - (_e2092 * 0.94f)));
                                                            let _e2102 = base;
                                                            let _e2103 = keep_dial;
                                                            base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2102, vec3(_e2103));
                                                            let _e2106 = flags;
                                                            if ((_e2106 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2110 = base;
                                                                    let _e2111 = draw_tint;
                                                                    let _e2114 = keep_dial;
                                                                    let _e2116 = gauge_night_atten;
                                                                    emissive = (((_e2110 * _e2111.xyz) * _e2114) * _e2116);
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        let _e2118 = flags;
                                                        if ((_e2118 & kFlagLampEmissive) != 0u) {
                                                            {
                                                                let _e2122 = base;
                                                                let _e2123 = draw_tint;
                                                                let _e2126 = gauge_night_atten;
                                                                emissive = ((_e2122 * _e2123.xyz) * _e2126);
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
                            let _e2129 = kAllowOpaqueMats;
                            let _e2130 = klass;
                            if (_e2129 && (_e2130 == kTyre)) {
                                {
                                    let _e2133 = flags;
                                    if ((_e2133 & kFlagSlot1_) != 0u) {
                                        let _e2137 = t1_;
                                        local_90 = _e2137.xyz;
                                    } else {
                                        local_90 = vec3(0.035f);
                                    }
                                    let _e2142 = local_90;
                                    base = _e2142;
                                    let _e2145 = kIsInstPass;
                                    let _e2147 = flags;
                                    if (!(_e2145) && ((_e2147 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e2152 = frame;
                                            tyre_dirt_amt = _e2152.damage_dirt.y;
                                        }
                                    } else {
                                        let _e2155 = kIsInstPass;
                                        let _e2156 = flags;
                                        if (_e2155 || ((_e2156 & kFlagInstanced) != 0u)) {
                                            {
                                                let _e2161 = v_instance_1;
                                                let _e2163 = global.car_instances[_e2161];
                                                td_bits = u32(round(max(_e2163.pad.w, 0f)));
                                                let _e2171 = td_bits;
                                                tyre_dirt_amt = (f32(((_e2171 >> 8u) & 255u)) * 0.003921569f);
                                            }
                                        }
                                    }
                                    let _e2181 = tyre_dirt_amt;
                                    if (_e2181 > 0.01f) {
                                        {
                                            let _e2184 = kIsPlayerDrive;
                                            let _e2185 = kIsInstPass;
                                            if (_e2184 || _e2185) {
                                                let _e2189 = v_local_pos_1;
                                                let _e2193 = v_local_pos_1;
                                                let _e2200 = v_local_pos_1;
                                                local_91 = (0.5f + ((0.5f * sin(((_e2189.y * 34f) + (_e2193.z * 29f)))) * cos((_e2200.x * 23f))));
                                            } else {
                                                let _e2207 = v_local_pos_1;
                                                let _e2211 = v_local_pos_1;
                                                let _e2215 = v_local_pos_1;
                                                let _e2222 = fbm(((_e2207.yz * 18f) + vec2<f32>((_e2211.x * 14f), (-(_e2215.x) * 11f))));
                                                local_91 = _e2222;
                                            }
                                            let _e2224 = local_91;
                                            mud_n = _e2224;
                                            let _e2226 = tyre_dirt_amt;
                                            let _e2229 = mud_n;
                                            mud = clamp((_e2226 * (0.55f + (0.65f * _e2229))), 0f, 0.88f);
                                            let _e2237 = base;
                                            let _e2242 = mud;
                                            base = mix(_e2237, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2242));
                                        }
                                    }
                                    reflectivity = 0.035f;
                                    gloss = 0.18f;
                                }
                            } else {
                                let _e2247 = kAllowOpaqueMats;
                                let _e2248 = kIsGlassBlend;
                                let _e2250 = klass;
                                if ((_e2247 || _e2248) && (_e2250 == kRim)) {
                                    {
                                        let _e2253 = submat;
                                        if (_e2253 == 1u) {
                                            local_96 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                        } else {
                                            let _e2260 = submat;
                                            if (_e2260 == 2u) {
                                                local_95 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                            } else {
                                                let _e2267 = submat;
                                                let _e2270 = submat;
                                                if ((_e2267 == 3u) || (_e2270 == 13u)) {
                                                    local_94 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                } else {
                                                    let _e2278 = submat;
                                                    if (_e2278 == 14u) {
                                                        local_93 = vec3<f32>(0.14f, 0.145f, 0.155f);
                                                    } else {
                                                        let _e2285 = submat;
                                                        if (_e2285 == 4u) {
                                                            local_92 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                        } else {
                                                            local_92 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                        }
                                                        let _e2297 = local_92;
                                                        local_93 = _e2297;
                                                    }
                                                    let _e2299 = local_93;
                                                    local_94 = _e2299;
                                                }
                                                let _e2301 = local_94;
                                                local_95 = _e2301;
                                            }
                                            let _e2303 = local_95;
                                            local_96 = _e2303;
                                        }
                                        let _e2305 = local_96;
                                        rim_default = _e2305;
                                        let _e2307 = kIsInstPass;
                                        let _e2309 = frame;
                                        let _e2315 = flags;
                                        if ((!(_e2307) && (_e2309.rim_shader.w > 0.5f)) && ((_e2315 & kFlagInstanced) == 0u)) {
                                            let _e2320 = frame;
                                            local_97 = _e2320.rim_tint_dirt.xyz;
                                        } else {
                                            local_97 = vec3(1f);
                                        }
                                        let _e2326 = local_97;
                                        rim_xml_tint = _e2326;
                                        let _e2328 = submat;
                                        let _e2331 = submat;
                                        let _e2335 = submat;
                                        let _e2339 = submat;
                                        let _e2343 = submat;
                                        if (((((_e2328 == 2u) || (_e2331 == 3u)) || (_e2335 == 4u)) || (_e2339 == 13u)) || (_e2343 == 14u)) {
                                            let _e2347 = rim_default;
                                            local_98 = _e2347;
                                        } else {
                                            let _e2348 = rim_default;
                                            let _e2349 = draw_tint;
                                            let _e2352 = rim_xml_tint;
                                            local_98 = ((_e2348 * _e2349.xyz) * _e2352);
                                        }
                                        let _e2355 = local_98;
                                        rim_paint = _e2355;
                                        let _e2357 = draw;
                                        wblur = clamp(_e2357.params.w, 0f, 1f);
                                        let _e2364 = kAllowOpaqueMats;
                                        let _e2365 = kIsGlassBlend;
                                        if (_e2364 || _e2365) {
                                            {
                                                let _e2367 = flags;
                                                if ((_e2367 & kFlagNoSlot0_) == 0u) {
                                                    {
                                                        let _e2371 = rim_paint;
                                                        let _e2372 = t0_;
                                                        let _e2374 = t0_;
                                                        base = mix(_e2371, _e2372.xyz, vec3(_e2374.w));
                                                    }
                                                } else {
                                                    {
                                                        let _e2378 = rim_paint;
                                                        base = _e2378;
                                                    }
                                                }
                                                let _e2379 = kIsGlassBlend;
                                                let _e2380 = flags;
                                                let _e2385 = wblur;
                                                if ((_e2379 && ((_e2380 & kFlagHasBlurMesh) != 0u)) && (_e2385 > 0.35f)) {
                                                    {
                                                        let _e2392 = wblur;
                                                        alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2392)), 0f, 1f);
                                                        is_fading_spoke = true;
                                                    }
                                                }
                                                let _e2399 = kAllowOpaqueMats;
                                                let _e2402 = kIsInstPass;
                                                let _e2405 = flags;
                                                let _e2410 = wblur;
                                                let _e2414 = flags;
                                                if (((((_e2399 && !(kMobileFast)) && !(_e2402)) && ((_e2405 & kFlagHasBlurMesh) == 0u)) && (_e2410 > 0.01f)) && ((_e2414 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e2419 = v_uv0_1;
                                                        duv_1 = (_e2419 - vec2(0.5f));
                                                        let _e2424 = base;
                                                        acc = _e2424;
                                                        let _e2426 = wblur;
                                                        span = (_e2426 * 0.52f);
                                                        loop {
                                                            let _e2433 = k_1;
                                                            if !((_e2433 <= 3i)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e2440 = k_1;
                                                                if (_e2440 == 0i) {
                                                                    continue;
                                                                }
                                                                let _e2443 = k_1;
                                                                let _e2445 = span;
                                                                a_1 = (f32(_e2443) * (_e2445 / 3f));
                                                                let _e2450 = a_1;
                                                                ca = cos(_e2450);
                                                                let _e2453 = a_1;
                                                                sa = sin(_e2453);
                                                                let _e2458 = ca;
                                                                let _e2459 = duv_1;
                                                                let _e2462 = sa;
                                                                let _e2463 = duv_1;
                                                                let _e2467 = sa;
                                                                let _e2468 = duv_1;
                                                                let _e2471 = ca;
                                                                let _e2472 = duv_1;
                                                                ruv = (vec2(0.5f) + vec2<f32>(((_e2458 * _e2459.x) - (_e2462 * _e2463.y)), ((_e2467 * _e2468.x) + (_e2471 * _e2472.y))));
                                                                let _e2479 = ruv;
                                                                let _e2480 = textureSample(slot0_tex, slot0_smp, _e2479);
                                                                s0_1 = _e2480;
                                                                let _e2482 = acc;
                                                                let _e2483 = rim_paint;
                                                                let _e2484 = s0_1;
                                                                let _e2486 = s0_1;
                                                                acc = (_e2482 + mix(_e2483, _e2484.xyz, vec3(_e2486.w)));
                                                            }
                                                            continuing {
                                                                let _e2437 = k_1;
                                                                k_1 = (_e2437 + 1i);
                                                            }
                                                        }
                                                        let _e2491 = base;
                                                        let _e2492 = acc;
                                                        let _e2496 = wblur;
                                                        base = mix(_e2491, (_e2492 / vec3(7f)), vec3((_e2496 * 0.92f)));
                                                        let _e2501 = base;
                                                        let _e2502 = base;
                                                        let _e2511 = wblur;
                                                        base = mix(_e2501, (vec3(dot(_e2502, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2511 * 0.22f)));
                                                    }
                                                }
                                            }
                                        }
                                        let _e2516 = submat;
                                        if (_e2516 == 1u) {
                                            {
                                                metal = 0.94f;
                                                gloss = 0.96f;
                                                reflectivity = 0.72f;
                                            }
                                        } else {
                                            let _e2522 = submat;
                                            if (_e2522 == 2u) {
                                                {
                                                    metal = 0.12f;
                                                    gloss = 0.22f;
                                                    reflectivity = 0.03f;
                                                }
                                            } else {
                                                let _e2528 = submat;
                                                let _e2531 = submat;
                                                if ((_e2528 == 3u) || (_e2531 == 13u)) {
                                                    {
                                                        metal = 0.65f;
                                                        gloss = 0.52f;
                                                        reflectivity = 0.24f;
                                                    }
                                                } else {
                                                    let _e2538 = submat;
                                                    if (_e2538 == 14u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.24f;
                                                            reflectivity = 0.06f;
                                                        }
                                                    } else {
                                                        let _e2544 = submat;
                                                        if (_e2544 == 4u) {
                                                            {
                                                                metal = 0.72f;
                                                                gloss = 0.7f;
                                                                reflectivity = 0.35f;
                                                            }
                                                        } else {
                                                            {
                                                                let _e2552 = wblur;
                                                                gloss = mix(0.8f, 0.9f, _e2552);
                                                                metal = 0.66f;
                                                                let _e2555 = kIsInstPass;
                                                                let _e2557 = frame;
                                                                let _e2563 = flags;
                                                                if ((!(_e2555) && (_e2557.rim_shader.w > 0.5f)) && ((_e2563 & kFlagInstanced) == 0u)) {
                                                                    let _e2569 = frame;
                                                                    let _e2573 = frame;
                                                                    local_99 = clamp(((0.42f * _e2569.rim_shader.y) * _e2573.rim_shader.z), 0.08f, 0.9f);
                                                                } else {
                                                                    local_99 = 0.42f;
                                                                }
                                                                let _e2582 = local_99;
                                                                reflectivity = _e2582;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e2583 = kAllowOpaqueMats;
                                    let _e2584 = kIsGlassBlend;
                                    let _e2586 = klass;
                                    if ((_e2583 || _e2584) && (_e2586 == kChrome)) {
                                        {
                                            let _e2589 = draw;
                                            wblur_1 = clamp(_e2589.params.w, 0f, 1f);
                                            let _e2596 = kAllowOpaqueMats;
                                            let _e2597 = kIsGlassBlend;
                                            if (_e2596 || _e2597) {
                                                {
                                                    let _e2599 = kIsGlassBlend;
                                                    let _e2600 = flags;
                                                    let _e2605 = wblur_1;
                                                    if ((_e2599 && ((_e2600 & kFlagHasBlurMesh) != 0u)) && (_e2605 > 0.35f)) {
                                                        {
                                                            let _e2612 = wblur_1;
                                                            alpha_2 = clamp((1f - smoothstep(0.35f, 0.85f, _e2612)), 0f, 1f);
                                                            is_fading_spoke = true;
                                                        }
                                                    }
                                                    let _e2619 = kAllowOpaqueMats;
                                                    let _e2622 = kIsInstPass;
                                                    let _e2625 = flags;
                                                    let _e2630 = wblur_1;
                                                    let _e2634 = flags;
                                                    if (((((_e2619 && !(kMobileFast)) && !(_e2622)) && ((_e2625 & kFlagHasBlurMesh) == 0u)) && (_e2630 > 0.01f)) && ((_e2634 & kFlagNoSlot0_) == 0u)) {
                                                        {
                                                            let _e2639 = v_uv0_1;
                                                            duv_2 = (_e2639 - vec2(0.5f));
                                                            let _e2644 = t0_;
                                                            acc_1 = _e2644.xyz;
                                                            let _e2647 = wblur_1;
                                                            span_1 = (_e2647 * 0.52f);
                                                            loop {
                                                                let _e2654 = k_2;
                                                                if !((_e2654 <= 3i)) {
                                                                    break;
                                                                }
                                                                {
                                                                    let _e2661 = k_2;
                                                                    if (_e2661 == 0i) {
                                                                        continue;
                                                                    }
                                                                    let _e2664 = k_2;
                                                                    let _e2666 = span_1;
                                                                    a_2 = (f32(_e2664) * (_e2666 / 3f));
                                                                    let _e2671 = a_2;
                                                                    ca_1 = cos(_e2671);
                                                                    let _e2674 = a_2;
                                                                    sa_1 = sin(_e2674);
                                                                    let _e2679 = ca_1;
                                                                    let _e2680 = duv_2;
                                                                    let _e2683 = sa_1;
                                                                    let _e2684 = duv_2;
                                                                    let _e2688 = sa_1;
                                                                    let _e2689 = duv_2;
                                                                    let _e2692 = ca_1;
                                                                    let _e2693 = duv_2;
                                                                    ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2679 * _e2680.x) - (_e2683 * _e2684.y)), ((_e2688 * _e2689.x) + (_e2692 * _e2693.y))));
                                                                    let _e2700 = acc_1;
                                                                    let _e2701 = ruv_1;
                                                                    let _e2702 = textureSample(slot0_tex, slot0_smp, _e2701);
                                                                    acc_1 = (_e2700 + _e2702.xyz);
                                                                }
                                                                continuing {
                                                                    let _e2658 = k_2;
                                                                    k_2 = (_e2658 + 1i);
                                                                }
                                                            }
                                                            let _e2705 = base;
                                                            let _e2706 = acc_1;
                                                            let _e2710 = wblur_1;
                                                            base = mix(_e2705, (_e2706 / vec3(7f)), vec3((_e2710 * 0.88f)));
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2715 = submat;
                                            if (_e2715 == 24u) {
                                                {
                                                    let _e2718 = flags;
                                                    if ((_e2718 & kFlagSlot1_) != 0u) {
                                                        let _e2722 = t1_;
                                                        local_100 = (_e2722.xyz * 0.55f);
                                                    } else {
                                                        local_100 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                    }
                                                    let _e2731 = local_100;
                                                    base = _e2731;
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
                                        let _e2738 = kAllowOpaqueMats;
                                        let _e2739 = klass;
                                        if (_e2738 && (_e2739 == kWorld)) {
                                            {
                                                let _e2742 = draw_tint;
                                                base = _e2742.xyz;
                                                reflectivity = 0.02f;
                                                gloss = 0.05f;
                                            }
                                        } else {
                                            let _e2746 = kAllowOpaqueMats;
                                            let _e2747 = klass;
                                            if (_e2746 && (_e2747 == kCarbon)) {
                                                {
                                                    let _e2750 = t0_;
                                                    let _e2752 = flags;
                                                    if ((_e2752 & kFlagSlot1_) != 0u) {
                                                        let _e2756 = t1_;
                                                        local_101 = _e2756.xyz;
                                                    } else {
                                                        local_101 = vec3(1f);
                                                    }
                                                    let _e2761 = local_101;
                                                    base = (_e2750.xyz * _e2761);
                                                    is_clearcoat = true;
                                                    coat_uses_smooth_normal = true;
                                                    paint_metallic = 0.12f;
                                                    paint_scale = 0.85f;
                                                    reflectivity = 0.06f;
                                                    gloss = 0.88f;
                                                }
                                            } else {
                                                let _e2769 = kAllowOpaqueMats;
                                                let _e2770 = klass;
                                                if (_e2769 && (_e2770 == kOpaque)) {
                                                    {
                                                        let _e2773 = flags;
                                                        if ((_e2773 & kFlagGrille) != 0u) {
                                                            {
                                                                gloss = 0.25f;
                                                                reflectivity = 0.04f;
                                                            }
                                                        } else {
                                                            let _e2779 = flags;
                                                            if ((_e2779 & kFlagFlat) != 0u) {
                                                                {
                                                                    gloss = 0.15f;
                                                                    reflectivity = 0.03f;
                                                                }
                                                            } else {
                                                                let _e2785 = submat;
                                                                if (_e2785 == 18u) {
                                                                    {
                                                                        let _e2788 = flags;
                                                                        if ((_e2788 & kFlagNoSlot0_) == 0u) {
                                                                            let _e2794 = t0_;
                                                                            local_102 = mix(vec3(0.35f), clamp(_e2794.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                        } else {
                                                                            local_102 = vec3(1f);
                                                                        }
                                                                        let _e2807 = local_102;
                                                                        ao = _e2807;
                                                                        let _e2809 = flags;
                                                                        if ((_e2809 & kFlagSlot1_) != 0u) {
                                                                            let _e2817 = t1_;
                                                                            local_103 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e2817.xyz * 0.35f), vec3(0.7f));
                                                                        } else {
                                                                            local_103 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                        }
                                                                        let _e2829 = local_103;
                                                                        uc = _e2829;
                                                                        let _e2831 = uc;
                                                                        let _e2832 = ao;
                                                                        base = (_e2831 * _e2832);
                                                                        gloss = 0.1f;
                                                                        reflectivity = 0.02f;
                                                                    }
                                                                } else {
                                                                    let _e2836 = flags;
                                                                    if ((_e2836 & kFlagNoSlot0_) != 0u) {
                                                                        {
                                                                            base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                            gloss = 0.15f;
                                                                            reflectivity = 0.025f;
                                                                        }
                                                                    } else {
                                                                        let _e2846 = t0_;
                                                                        let _e2850 = n_geom;
                                                                        if ((_e2846.w < 0.1f) && (_e2850.y < -0.45f)) {
                                                                            {
                                                                                let _e2862 = t0_;
                                                                                base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e2862.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e2875 = kAllowOpaqueMats;
            let _e2876 = klass;
            let _e2878 = klass;
            let _e2881 = klass;
            let _e2884 = klass;
            let _e2887 = klass;
            let _e2889 = flags;
            if (_e2875 && (((((_e2876 == kPaint) || (_e2878 == kOpaque)) || (_e2881 == kCarbon)) || (_e2884 == kRim)) || ((_e2887 == kLamp) && ((_e2889 & kFlagDamageMap) != 0u)))) {
                {
                    let _e2896 = kIsInstPass;
                    let _e2897 = flags;
                    inst_dd = (_e2896 || ((_e2897 & kFlagInstanced) != 0u));
                    let _e2903 = frame;
                    dmg_zones_v = _e2903.damage_zones;
                    let _e2906 = frame;
                    dmg_scratch_v = _e2906.damage_dirt.w;
                    let _e2910 = frame;
                    body_dirt_v = _e2910.damage_dirt.x;
                    let _e2914 = inst_dd;
                    if _e2914 {
                        {
                            let _e2915 = v_instance_1;
                            let _e2917 = global.car_instances[_e2915];
                            zbits = u32(round(max(_e2917.pad.y, 0f)));
                            let _e2925 = zbits;
                            let _e2929 = zbits;
                            let _e2935 = zbits;
                            let _e2941 = zbits;
                            dmg_zones_v = (vec4<f32>(f32((_e2925 & 63u)), f32(((_e2929 >> 6u) & 63u)), f32(((_e2935 >> 12u) & 63u)), f32(((_e2941 >> 18u) & 63u))) * 0.015873017f);
                            let _e2952 = v_instance_1;
                            let _e2954 = global.car_instances[_e2952];
                            dmg_scratch_v = clamp(_e2954.pad.z, 0f, 1f);
                            let _e2960 = v_instance_1;
                            let _e2962 = global.car_instances[_e2960];
                            dbits = u32(round(max(_e2962.pad.w, 0f)));
                            let _e2970 = dbits;
                            body_dirt_v = (f32((_e2970 & 255u)) * 0.003921569f);
                        }
                    }
                    let _e2980 = v_local_pos_1;
                    let _e2984 = dmg_zones_v;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e2980.z)) * _e2984.x);
                    let _e2990 = v_local_pos_1;
                    let _e2993 = dmg_zones_v;
                    z_rear = (smoothstep(0.65f, 1.95f, _e2990.z) * _e2993.y);
                    let _e2999 = v_local_pos_1;
                    let _e3003 = dmg_zones_v;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e2999.x)) * _e3003.z);
                    let _e3009 = v_local_pos_1;
                    let _e3012 = dmg_zones_v;
                    x_right = (smoothstep(0.5f, 0.95f, _e3009.x) * _e3012.w);
                    let _e3016 = z_front;
                    let _e3017 = z_rear;
                    let _e3019 = x_left;
                    let _e3020 = x_right;
                    local_dmg = clamp(max(max(_e3016, _e3017), max(_e3019, _e3020)), 0f, 1f);
                    let _e3027 = local_dmg;
                    let _e3030 = dmg_scratch_v;
                    if ((_e3027 > 0.02f) && (_e3030 > 0.01f)) {
                        {
                            let _e3034 = local_dmg;
                            let _e3035 = dmg_scratch_v;
                            dmg_amt = clamp((_e3034 * _e3035), 0f, 1f);
                            let _e3041 = kIsPlayerDrive;
                            let _e3043 = inst_dd;
                            if ((kMobileFast || _e3041) || _e3043) {
                                local_104 = 0.55f;
                            } else {
                                let _e3048 = v_local_pos_1;
                                let _e3052 = v_local_pos_1;
                                let _e3057 = v_local_pos_1;
                                let _e3062 = fbm(vec2<f32>(((_e3048.z * 7.5f) + (_e3052.x * 3f)), (_e3057.y * 22f)));
                                local_104 = smoothstep(0.48f, 0.84f, _e3062);
                            }
                            let _e3065 = local_104;
                            streak = _e3065;
                            let _e3074 = flags;
                            if ((_e3074 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3078 = v_uv0_1;
                                    let _e3079 = textureSample(damage_map_tex, damage_map_smp, _e3078);
                                    dm = _e3079;
                                    let _e3081 = dm;
                                    let _e3083 = t0_;
                                    alpha_delta = clamp((_e3081.w - _e3083.w), 0f, 1f);
                                    let _e3092 = dm;
                                    let _e3094 = t0_;
                                    let _e3100 = t0_;
                                    let _e3102 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3092.xyz - _e3094.xyz))) * step(0.95f, min(_e3100.w, _e3102.w)));
                                    let _e3108 = alpha_delta;
                                    let _e3109 = opaque_delta;
                                    tex_dmg = max(_e3108, _e3109);
                                    let _e3112 = tex_dmg;
                                    let _e3115 = dmg_amt;
                                    let _e3120 = dmg_amt;
                                    scratch_mask = clamp(((_e3112 * smoothstep(0.02f, 0.55f, _e3115)) * (0.45f + (0.55f * _e3120))), 0f, 0.92f);
                                    let _e3127 = dm;
                                    dm_safe = min(_e3127.xyz, vec3(0.36f));
                                    let _e3143 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3143)));
                                    let _e3148 = dm_safe;
                                    let _e3149 = bare_metal;
                                    let _e3152 = tex_dmg;
                                    dmg_col = mix(_e3148, _e3149, vec3((smoothstep(0.5f, 0.9f, _e3152) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3158 = v_uv0_1;
                                    let _e3161 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3158 * 4f));
                                    dp_4 = _e3161.xyz;
                                    let _e3164 = streak;
                                    let _e3165 = dmg_amt;
                                    scratch_mask = clamp(((_e3164 * _e3165) * 0.65f), 0f, 0.65f);
                                    let _e3176 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3176, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3183 = base;
                            let _e3184 = dmg_col;
                            let _e3185 = scratch_mask;
                            base = mix(_e3183, _e3184, vec3(_e3185));
                            let _e3188 = gloss;
                            let _e3190 = scratch_mask;
                            gloss = mix(_e3188, 0.14f, (_e3190 * 0.85f));
                            let _e3194 = metal;
                            let _e3198 = scratch_mask;
                            metal = mix(_e3194, 0.45f, smoothstep(0.5f, 0.88f, _e3198));
                            let _e3201 = coat_mask;
                            let _e3203 = scratch_mask;
                            coat_mask = (_e3201 * (1f - (_e3203 * 0.92f)));
                        }
                    }
                    let _e3208 = body_dirt_v;
                    if (_e3208 > 0.01f) {
                        {
                            let _e3214 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3214.y));
                            let _e3219 = v_local_pos_1;
                            let _e3223 = v_local_pos_1;
                            let _e3227 = v_local_pos_1;
                            dirt_uv = ((_e3219.xz * 0.75f) + vec2<f32>((_e3223.y * 0.9f), (_e3227.y * 0.6f)));
                            let _e3234 = dirt_uv;
                            let _e3237 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3234 * 2.5f));
                            dpat = _e3237;
                            let _e3239 = inst_dd;
                            let _e3241 = frame;
                            has_car_dirt = (!(_e3239) && ((u32((max(_e3241.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u));
                            let _e3259 = has_car_dirt;
                            let _e3260 = flags;
                            let _e3265 = klass;
                            if ((_e3259 && ((_e3260 & kFlagNoSlot0_) == 0u)) && (_e3265 != kRim)) {
                                {
                                    let _e3268 = v_uv0_1;
                                    let _e3269 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3268);
                                    dmsk = _e3269;
                                    let _e3271 = dmsk;
                                    let _e3273 = dmsk;
                                    let _e3275 = dmsk;
                                    m_1 = clamp(max(_e3271.x, max(_e3273.y, _e3275.w)), 0.05f, 1f);
                                    let _e3282 = body_dirt_v;
                                    let _e3285 = low_mask;
                                    let _e3288 = m_1;
                                    dirt = clamp(((_e3282 * mix(0.45f, 1.05f, _e3285)) * _e3288), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3293 = dirt_uv;
                                    let _e3296 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3293 * 1.2f));
                                    dmsk_1 = _e3296;
                                    let _e3298 = dmsk_1;
                                    let _e3300 = dmsk_1;
                                    m_1 = clamp(max(_e3298.x, _e3300.w), 0.15f, 1f);
                                    let _e3306 = body_dirt_v;
                                    let _e3307 = low_mask;
                                    let _e3313 = m_1;
                                    dirt = clamp(((_e3306 * ((_e3307 * 0.85f) + 0.2f)) * _e3313), 0f, 0.88f);
                                }
                            }
                            let _e3322 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3322.xyz * 0.45f), vec3(0.65f));
                            let _e3330 = base;
                            let _e3331 = mud_col;
                            let _e3332 = dirt;
                            base = mix(_e3330, _e3331, vec3(_e3332));
                            let _e3335 = gloss;
                            let _e3337 = dirt;
                            gloss = mix(_e3335, 0.08f, (_e3337 * 0.92f));
                            let _e3341 = metal;
                            let _e3343 = dirt;
                            metal = mix(_e3341, 0f, (_e3343 * 0.95f));
                            let _e3347 = coat_mask;
                            let _e3349 = dirt;
                            coat_mask = (_e3347 * (1f - (_e3349 * 0.95f)));
                        }
                    }
                }
            }
            let _e3356 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3356);
            let _e3359 = klass;
            let _e3361 = klass;
            let _e3364 = klass;
            let _e3366 = submat;
            if (((_e3359 == kInterior) || (_e3361 == kGauge)) || ((_e3364 == kChrome) && (_e3366 == 24u))) {
                let _e3371 = occlusion;
                occlusion = (_e3371 * 0.72f);
            }
            let _e3374 = frame;
            key = normalize(_e3374.key_light.xyz);
            let _e3379 = view;
            let _e3380 = key;
            h_6 = normalize((_e3379 + _e3380));
            let _e3384 = n_6;
            let _e3385 = h_6;
            nh_3 = max(dot(_e3384, _e3385), 0f);
            let _e3390 = n_6;
            let _e3391 = key;
            ndl = max(dot(_e3390, _e3391), 0f);
            let _e3410 = occlusion;
            occ_refl = _e3410;
            let _e3417 = frame;
            if (kDriveMode || (_e3417.drive.w > 0.5f)) {
                {
                    let _e3423 = frame;
                    let _e3426 = frame;
                    if (dot(_e3423.drive.xyz, _e3426.drive.xyz) > 0.000001f) {
                        let _e3432 = frame;
                        local_105 = normalize(_e3432.drive.xyz);
                    } else {
                        local_105 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e3441 = local_105;
                    up_3 = _e3441;
                    let _e3442 = frame;
                    if (_e3442.car_sun_color.w >= 0f) {
                        let _e3447 = frame;
                        local_107 = _e3447.car_sun_color.xyz;
                    } else {
                        let _e3450 = frame;
                        if (_e3450.sun_color.w >= 0f) {
                            let _e3455 = frame;
                            local_106 = (_e3455.sun_color.xyz * 0.48f);
                        } else {
                            local_106 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3471 = local_106;
                        local_107 = _e3471;
                    }
                    let _e3473 = local_107;
                    sun_col_1 = _e3473;
                    let _e3475 = frame;
                    if (_e3475.sun_color.w >= 0f) {
                        let _e3480 = frame;
                        local_108 = _e3480.car_light_top.xyz;
                    } else {
                        local_108 = kSkyColour;
                    }
                    let _e3484 = local_108;
                    sky_col = _e3484;
                    let _e3486 = frame;
                    if (_e3486.sun_color.w >= 0f) {
                        let _e3491 = frame;
                        local_109 = _e3491.car_light_bot.xyz;
                    } else {
                        local_109 = kGroundColour;
                    }
                    let _e3495 = local_109;
                    gnd_col_1 = _e3495;
                    let _e3497 = gnd_col_1;
                    if (dot(_e3497, vec3(1f)) < 0.02f) {
                        {
                            let _e3503 = frame;
                            if (_e3503.sun_color.w >= 0f) {
                                let _e3508 = frame;
                                local_110 = _e3508.ground_color.xyz;
                            } else {
                                local_110 = kGroundColour;
                            }
                            let _e3512 = local_110;
                            world_gnd = _e3512;
                            let _e3514 = world_gnd;
                            let _e3517 = sky_col;
                            gnd_col_1 = max((_e3514 * 0.45f), (_e3517 * 0.16f));
                        }
                    }
                    let _e3521 = frame;
                    if (_e3521.sun_color.w >= 0f) {
                        let _e3526 = frame;
                        local_111 = clamp(_e3526.sun_color.w, 0f, 1f);
                    } else {
                        let _e3532 = frame;
                        local_111 = clamp(_e3532.shadow.z, 0f, 1f);
                    }
                    let _e3539 = local_111;
                    shadow_scale = _e3539;
                    let _e3541 = shadow_scale;
                    let _e3544 = ndl;
                    if ((_e3541 > 0.001f) && (_e3544 > 0f)) {
                        let _e3548 = v_position_1;
                        let _e3549 = n_geom;
                        let _e3550 = drive_shadow(_e3548, _e3549);
                        local_112 = _e3550;
                    } else {
                        local_112 = 1f;
                    }
                    let _e3553 = local_112;
                    raw_lit = _e3553;
                    let _e3557 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3557);
                    let _e3562 = raw_lit;
                    let _e3563 = term_w;
                    let _e3565 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3562, _e3563), _e3565);
                    let _e3567 = frame;
                    if (_e3567.sun_color.w >= 0f) {
                        let _e3572 = frame;
                        local_113 = max(_e3572.car_light_top.w, 0.01f);
                    } else {
                        local_113 = 1f;
                    }
                    let _e3579 = local_113;
                    ibl_amb = _e3579;
                    let _e3582 = lit_2;
                    let _e3584 = shadow_scale;
                    let _e3586 = shadow_ambient_tint(((1f - _e3582) * _e3584));
                    sh_amb_tint = _e3586;
                    let _e3588 = sun_col_1;
                    let _e3589 = ndl;
                    let _e3591 = lit_2;
                    let _e3595 = occlusion;
                    let _e3598 = gnd_col_1;
                    let _e3599 = sky_col;
                    let _e3602 = n_6;
                    let _e3603 = up_3;
                    let _e3609 = ibl_amb;
                    let _e3611 = occlusion;
                    let _e3613 = sh_amb_tint;
                    diffuse_light = ((((_e3588 * _e3589) * _e3591) * mix(0.6f, 1f, _e3595)) + (((mix(_e3598, _e3599, vec3((0.5f + (0.5f * dot(_e3602, _e3603))))) * _e3609) * _e3611) * _e3613));
                    if kMobileFast {
                        local_114 = 6i;
                    } else {
                        local_114 = 24i;
                    }
                    let _e3619 = local_114;
                    hl_cap = _e3619;
                    let _e3621 = headlights;
                    let _e3627 = hl_cap;
                    hl_count = min(i32((_e3621.count_night.x + 0.5f)), _e3627);
                    let _e3630 = headlights;
                    hl_night = _e3630.count_night.y;
                    let _e3634 = hl_count;
                    let _e3637 = hl_night;
                    if ((_e3634 > 0i) && (_e3637 > 0.004f)) {
                        {
                            loop {
                                let _e3646 = i_3;
                                let _e3647 = hl_count;
                                if !((_e3646 < _e3647)) {
                                    break;
                                }
                                {
                                    let _e3653 = i_3;
                                    let _e3656 = headlights.beams[_e3653];
                                    origin = _e3656.origin_range.xyz;
                                    let _e3660 = i_3;
                                    let _e3663 = headlights.beams[_e3660];
                                    range = _e3663.origin_range.w;
                                    let _e3667 = v_position_1;
                                    let _e3668 = origin;
                                    to_p = (_e3667 - _e3668);
                                    let _e3671 = to_p;
                                    let _e3672 = to_p;
                                    d2_1 = dot(_e3671, _e3672);
                                    let _e3675 = d2_1;
                                    let _e3676 = range;
                                    let _e3677 = range;
                                    let _e3680 = d2_1;
                                    if ((_e3675 >= (_e3676 * _e3677)) || (_e3680 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3684 = i_3;
                                    let _e3687 = headlights.beams[_e3684];
                                    bdir = _e3687.dir_power.xyz;
                                    let _e3691 = to_p;
                                    let _e3692 = bdir;
                                    if (dot(_e3691, _e3692) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3696 = i_3;
                                    let _e3699 = headlights.beams[_e3696];
                                    let _e3701 = v_position_1;
                                    c_8 = (_e3699.proj * vec4<f32>(_e3701.x, _e3701.y, _e3701.z, 1f));
                                    let _e3709 = c_8;
                                    if (_e3709.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3713 = c_8;
                                    let _e3715 = c_8;
                                    buv = (((_e3713.xy / vec2(_e3715.w)) * 0.5f) + vec2(0.5f));
                                    let _e3725 = buv;
                                    let _e3729 = buv;
                                    let _e3734 = buv;
                                    let _e3739 = buv;
                                    if ((((_e3725.x <= 0f) || (_e3729.x >= 1f)) || (_e3734.y <= 0f)) || (_e3739.y >= 1f)) {
                                        continue;
                                    }
                                    let _e3744 = buv;
                                    let _e3745 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3744);
                                    ck = _e3745;
                                    let _e3747 = ck;
                                    let _e3749 = ck;
                                    let _e3752 = ck;
                                    let _e3755 = ck;
                                    pattern = (max(max(_e3747.x, _e3749.y), _e3752.z) * max(_e3755.w, 0.25f));
                                    let _e3761 = d2_1;
                                    dist = sqrt(_e3761);
                                    let _e3765 = dist;
                                    let _e3766 = range;
                                    att = pow(clamp(f32((1f - (_e3765 / _e3766))), 0f, 1f), 1.45f);
                                    let _e3778 = buv;
                                    let _e3785 = buv;
                                    let _e3793 = buv;
                                    let _e3801 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e3778.x)) * (1f - smoothstep(0.92f, 1f, f32(_e3785.x)))) * smoothstep(0f, 0.08f, f32(_e3793.y))) * (1f - smoothstep(0.92f, 1f, f32(_e3801.y))));
                                    let _e3808 = n_6;
                                    let _e3809 = to_p;
                                    let _e3811 = dist;
                                    facing = max(dot(_e3808, vec3<f32>((-(_e3809) / vec3(_e3811)))), 0f);
                                    let _e3819 = hl_sum;
                                    let _e3820 = i_3;
                                    let _e3823 = headlights.beams[_e3820];
                                    let _e3826 = pattern;
                                    let _e3828 = att;
                                    let _e3830 = edge_1;
                                    let _e3832 = facing;
                                    let _e3834 = i_3;
                                    let _e3837 = headlights.beams[_e3834];
                                    hl_sum = (_e3819 + (((((_e3823.color.xyz * _e3826) * _e3828) * _e3830) * _e3832) * _e3837.dir_power.w));
                                }
                                continuing {
                                    let _e3650 = i_3;
                                    i_3 = (_e3650 + 1i);
                                }
                            }
                            let _e3842 = diffuse_light;
                            let _e3843 = hl_sum;
                            let _e3844 = hl_night;
                            diffuse_light = (_e3842 + ((_e3843 * _e3844) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_115 = 2i;
                    } else {
                        local_115 = 6i;
                    }
                    let _e3852 = local_115;
                    dyn_cap = _e3852;
                    let _e3854 = frame;
                    let _e3861 = dyn_cap;
                    dyn_count = clamp(i32((_e3854.dyn_light_meta.x + 0.5f)), 0i, _e3861);
                    let _e3864 = dyn_count;
                    if (_e3864 > 0i) {
                        {
                            let _e3872 = gloss;
                            std_pow = mix(12f, 220f, _e3872);
                            loop {
                                let _e3877 = i_4;
                                let _e3878 = dyn_count;
                                if !((_e3877 < _e3878)) {
                                    break;
                                }
                                {
                                    let _e3884 = i_4;
                                    let _e3887 = frame.dyn_light_pos[_e3884];
                                    lpos = _e3887.xyz;
                                    let _e3890 = i_4;
                                    let _e3893 = frame.dyn_light_pos[_e3890];
                                    radius_1 = max(_e3893.w, 0.5f);
                                    let _e3898 = lpos;
                                    let _e3899 = v_position_1;
                                    to_l = (_e3898 - _e3899);
                                    let _e3902 = to_l;
                                    let _e3903 = to_l;
                                    d2_2 = dot(_e3902, _e3903);
                                    let _e3906 = radius_1;
                                    let _e3907 = radius_1;
                                    r2_ = (_e3906 * _e3907);
                                    let _e3910 = d2_2;
                                    let _e3911 = r2_;
                                    let _e3913 = d2_2;
                                    if ((_e3910 >= _e3911) || (_e3913 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e3917 = d2_2;
                                    dist_1 = sqrt(_e3917);
                                    let _e3920 = to_l;
                                    let _e3921 = dist_1;
                                    L = vec3<f32>((_e3920 / vec3(_e3921)));
                                    let _e3926 = n_6;
                                    let _e3927 = L;
                                    ndl_l = max(dot(_e3926, _e3927), 0f);
                                    let _e3932 = ndl_l;
                                    if (_e3932 <= 0.001f) {
                                        continue;
                                    }
                                    let _e3935 = d2_2;
                                    let _e3936 = r2_;
                                    ratio = f32((_e3935 / _e3936));
                                    let _e3941 = ratio;
                                    let _e3942 = ratio;
                                    win = clamp((1f - (_e3941 * _e3942)), 0f, 1f);
                                    let _e3949 = win;
                                    let _e3950 = win;
                                    let _e3954 = d2_2;
                                    att_1 = ((_e3949 * _e3950) / f32((1f + (0.28f * _e3954))));
                                    let _e3960 = i_4;
                                    let _e3963 = frame.dyn_light_col[_e3960];
                                    let _e3965 = att_1;
                                    lcol = (_e3963.xyz * _e3965);
                                    let _e3968 = i_4;
                                    let _e3971 = frame.dyn_light_col[_e3968];
                                    spec_s = max(_e3971.w, 0f);
                                    let _e3976 = dyn_diff;
                                    let _e3977 = lcol;
                                    let _e3978 = ndl_l;
                                    dyn_diff = (_e3976 + (_e3977 * _e3978));
                                    if !(kMobileFast) {
                                        {
                                            let _e3982 = L;
                                            let _e3983 = view;
                                            H_l = normalize((_e3982 + _e3983));
                                            let _e3987 = n_6;
                                            let _e3988 = H_l;
                                            nh_l = max(dot(_e3987, _e3988), 0f);
                                            let _e3993 = dyn_spec_coat;
                                            let _e3994 = lcol;
                                            let _e3995 = nh_l;
                                            let _e3997 = ggx_d(_e3995, 0.09f);
                                            let _e4001 = ndl_l;
                                            let _e4003 = spec_s;
                                            dyn_spec_coat = (_e3993 + (((_e3994 * (_e3997 * 0.045f)) * _e4001) * _e4003));
                                            let _e4006 = dyn_spec_std;
                                            let _e4007 = lcol;
                                            let _e4008 = nh_l;
                                            let _e4009 = std_pow;
                                            let _e4012 = std_pow;
                                            let _e4018 = ndl_l;
                                            let _e4020 = gloss;
                                            let _e4022 = spec_s;
                                            dyn_spec_std = (_e4006 + (((((_e4007 * pow(_e4008, _e4009)) * ((_e4012 + 8f) * 0.035f)) * _e4018) * _e4020) * _e4022));
                                        }
                                    }
                                }
                                continuing {
                                    let _e3881 = i_4;
                                    i_4 = (_e3881 + 1i);
                                }
                            }
                            let _e4025 = diffuse_light;
                            let _e4026 = dyn_diff;
                            diffuse_light = (_e4025 + _e4026);
                        }
                    }
                    let _e4028 = sun_col_1;
                    direct_col = _e4028;
                    let _e4029 = klass;
                    let _e4031 = submat;
                    if ((_e4029 == kChrome) && (_e4031 != 24u)) {
                        local_116 = 0.5f;
                    } else {
                        local_116 = 0.3f;
                    }
                    let _e4038 = local_116;
                    damp = _e4038;
                    let _e4040 = occlusion;
                    let _e4041 = damp;
                    let _e4043 = lit_2;
                    occ_refl = (_e4040 * mix(_e4041, 1f, _e4043));
                }
            } else {
                {
                    let _e4046 = frame;
                    fill = normalize(_e4046.fill_light.xyz);
                    let _e4051 = n_6;
                    let _e4053 = env(_e4051, 6f);
                    let _e4054 = frame;
                    let _e4058 = occlusion;
                    let _e4060 = frame;
                    let _e4063 = ndl;
                    let _e4067 = occlusion;
                    let _e4070 = frame;
                    let _e4073 = n_6;
                    let _e4074 = fill;
                    let _e4079 = occlusion;
                    let _e4082 = frame;
                    diffuse_light = (((_e4053 * _e4054.tint_light.xyz) * _e4058) + ((((_e4060.key_light.w * _e4063) * mix(0.5f, 1f, _e4067)) + ((_e4070.fill_light.w * max(dot(_e4073, _e4074), 0f)) * _e4079)) * _e4082.tint_light.xyz));
                    let _e4087 = frame;
                    let _e4090 = frame;
                    direct_col = (_e4087.key_light.w * _e4090.tint_light.xyz);
                }
            }
            let _e4097 = flags;
            if ((kCarPassMode == 0i) && ((_e4097 & kFlagMirror) != 0u)) {
                {
                    let _e4102 = frame;
                    let _e4107 = draw;
                    let _e4113 = draw;
                    if (((_e4102.shadow_far_bias.w > 0.5f) && (_e4107.uv1_.y > 0f)) && (_e4113.uv1_.w > 0f)) {
                        {
                            let _e4123 = submat;
                            if (_e4123 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e4128 = submat;
                                if (_e4128 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e4133 = draw;
                            mir_mode = u32((max(_e4133.params.w, 0f) + 0.5f));
                            let _e4146 = mir_mode;
                            if ((_e4146 & 1u) != 0u) {
                                {
                                    let _e4151 = v_uv0_1;
                                    let _e4153 = draw;
                                    let _e4157 = draw;
                                    u_loc = clamp(((_e4151.x - _e4153.uv1_.x) * _e4157.uv1_.y), 0f, 1f);
                                    let _e4164 = mir_mode;
                                    if ((_e4164 & 2u) != 0u) {
                                        let _e4170 = u_loc;
                                        u_loc = (1f - _e4170);
                                    }
                                    let _e4172 = v_uv0_1;
                                    let _e4174 = draw;
                                    let _e4178 = draw;
                                    v_loc = clamp(((_e4172.y - _e4174.uv1_.z) * _e4178.uv1_.w), 0f, 1f);
                                    let _e4185 = mir_mode;
                                    if ((_e4185 & 4u) != 0u) {
                                        let _e4191 = v_loc;
                                        v_loc = (1f - _e4191);
                                    }
                                }
                            } else {
                                {
                                    let _e4193 = v_position_1;
                                    let _e4195 = draw;
                                    let _e4199 = draw;
                                    u_loc = clamp(((_e4193.x - _e4195.uv1_.x) * _e4199.uv1_.y), 0f, 1f);
                                    let _e4207 = v_position_1;
                                    let _e4209 = draw;
                                    let _e4213 = draw;
                                    v_loc = clamp((1f - ((_e4207.y - _e4209.uv1_.z) * _e4213.uv1_.w)), 0f, 1f);
                                }
                            }
                            let _e4221 = u_lo_3;
                            let _e4222 = u_hi_3;
                            let _e4224 = u_loc;
                            let _e4227 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4221, _e4222, (1f - _e4224)), clamp(_e4227, 0.01f, 0.99f));
                            let _e4233 = muv_3;
                            let _e4234 = textureSample(mirror_map_tex, mirror_map_smp, _e4233);
                            colour_2 = (_e4234.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4238 = r;
                            let _e4240 = env(_e4238, 0.25f);
                            colour_2 = (_e4240 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4244 = kAllowOpaqueMats;
                let _e4245 = is_clearcoat;
                if (_e4244 && _e4245) {
                    {
                        let _e4247 = coat_uses_smooth_normal;
                        if _e4247 {
                            let _e4248 = n_smooth;
                            local_117 = _e4248;
                        } else {
                            let _e4249 = n_6;
                            local_117 = _e4249;
                        }
                        let _e4251 = local_117;
                        n_coat = _e4251;
                        let _e4255 = kIsInstPass;
                        let _e4258 = coat_uses_smooth_normal;
                        let _e4261 = frame;
                        let _e4267 = eye_dist;
                        let _e4271 = coat_mask;
                        if ((((((kEnableCarDetail && !(kEnvProbe)) && !(_e4255)) && !(_e4258)) && (_e4261.phase_b_params.x > 0.5f)) && (_e4267 < 4f)) && (_e4271 > 0.05f)) {
                            {
                                let _e4278 = eye_dist;
                                let _e4281 = coat_mask;
                                peel_fade = ((1f - smoothstep(1.8f, 4f, _e4278)) * _e4281);
                                let _e4284 = n_6;
                                an_p = abs(_e4284);
                                let _e4287 = an_p;
                                let _e4289 = an_p;
                                let _e4292 = an_p;
                                let _e4294 = an_p;
                                if ((_e4287.y >= _e4289.x) && (_e4292.y >= _e4294.z)) {
                                    let _e4298 = v_local_pos_1;
                                    local_119 = _e4298.xz;
                                } else {
                                    let _e4300 = an_p;
                                    let _e4302 = an_p;
                                    if (_e4300.x >= _e4302.z) {
                                        let _e4305 = v_local_pos_1;
                                        local_118 = _e4305.zy;
                                    } else {
                                        let _e4307 = v_local_pos_1;
                                        local_118 = _e4307.xy;
                                    }
                                    let _e4310 = local_118;
                                    local_119 = _e4310;
                                }
                                let _e4312 = local_119;
                                puv = _e4312;
                                let _e4314 = puv;
                                gp_1 = (_e4314 * 115f);
                                let _e4318 = gp_1;
                                let _e4319 = vnoise(_e4318);
                                p0_ = _e4319;
                                let _e4321 = gp_1;
                                let _e4326 = vnoise((_e4321 + vec2<f32>(0.35f, 0f)));
                                let _e4327 = p0_;
                                let _e4329 = gp_1;
                                let _e4334 = vnoise((_e4329 + vec2<f32>(0f, 0.35f)));
                                let _e4335 = p0_;
                                g_peel = vec2<f32>((_e4326 - _e4327), (_e4334 - _e4335));
                                let _e4339 = n_6;
                                let _e4340 = T_frame;
                                let _e4341 = g_peel;
                                let _e4344 = B_frame;
                                let _e4345 = g_peel;
                                let _e4350 = peel_fade;
                                n_coat = normalize((_e4339 + (((_e4340 * _e4341.x) + (_e4344 * _e4345.y)) * (0.045f * _e4350))));
                            }
                        }
                        let _e4355 = view;
                        let _e4357 = n_coat;
                        r_coat = reflect(-(_e4355), _e4357);
                        let _e4360 = n_coat;
                        let _e4361 = view;
                        nv_c = clamp(dot(_e4360, _e4361), 0f, 1f);
                        let _e4367 = n_coat;
                        let _e4368 = key;
                        nl_c = max(dot(_e4367, _e4368), 0f);
                        let _e4373 = n_coat;
                        let _e4374 = h_6;
                        nh_c = max(dot(_e4373, _e4374), 0f);
                        let _e4379 = kIsInstPass;
                        let _e4380 = flags;
                        is_inst = (_e4379 || ((_e4380 & kFlagInstanced) != 0u));
                        let _e4386 = is_inst;
                        if _e4386 {
                            local_120 = 1.55f;
                        } else {
                            let _e4388 = frame;
                            local_120 = clamp(_e4388.paint_shader_a.x, 1f, 5f);
                        }
                        let _e4395 = local_120;
                        p_fidx = _e4395;
                        let _e4397 = is_inst;
                        if _e4397 {
                            local_121 = 0.9f;
                        } else {
                            let _e4399 = frame;
                            local_121 = clamp(_e4399.paint_shader_a.y, 0f, 1.5f);
                        }
                        let _e4406 = local_121;
                        p_fscl = _e4406;
                        let _e4408 = is_inst;
                        if _e4408 {
                            local_122 = 1f;
                        } else {
                            let _e4410 = frame;
                            local_122 = clamp(_e4410.paint_shader_a.z, 0.05f, 2f);
                        }
                        let _e4417 = local_122;
                        p_cube = _e4417;
                        let _e4419 = p_fidx;
                        let _e4422 = p_fidx;
                        f0_ratio = ((_e4419 - 1f) / (_e4422 + 1f));
                        let _e4427 = f0_ratio;
                        let _e4428 = f0_ratio;
                        F0_coat = clamp((_e4427 * _e4428), 0.02f, 0.35f);
                        let _e4435 = nv_c;
                        omv_c = (1f - _e4435);
                        let _e4438 = omv_c;
                        let _e4439 = omv_c;
                        omv_c2_ = (_e4438 * _e4439);
                        let _e4443 = nl_c;
                        oml_c = (1f - _e4443);
                        let _e4446 = oml_c;
                        let _e4447 = oml_c;
                        oml_c2_ = (_e4446 * _e4447);
                        let _e4450 = F0_coat;
                        let _e4452 = F0_coat;
                        let _e4454 = p_fscl;
                        let _e4456 = omv_c2_;
                        let _e4457 = omv_c2_;
                        let _e4459 = omv_c;
                        let _e4463 = F0_coat;
                        let _e4466 = coat_mask;
                        F_coat_v = (clamp((_e4450 + (((1f - _e4452) * _e4454) * ((_e4456 * _e4457) * _e4459))), _e4463, 0.9f) * _e4466);
                        let _e4469 = F0_coat;
                        let _e4471 = F0_coat;
                        let _e4473 = p_fscl;
                        let _e4475 = oml_c2_;
                        let _e4476 = oml_c2_;
                        let _e4478 = oml_c;
                        let _e4482 = F0_coat;
                        let _e4485 = coat_mask;
                        F_coat_l = (clamp((_e4469 + (((1f - _e4471) * _e4473) * ((_e4475 * _e4476) * _e4478))), _e4482, 0.9f) * _e4485);
                        let _e4488 = frame;
                        if (kDriveMode || (_e4488.drive.w > 0.5f)) {
                            local_123 = 0.58f;
                        } else {
                            local_123 = 0.72f;
                        }
                        let _e4497 = local_123;
                        let _e4498 = p_cube;
                        coat_env_scale = (_e4497 * _e4498);
                        let _e4501 = r_coat;
                        let _e4503 = env(_e4501, 0.65f);
                        let _e4504 = frame;
                        let _e4508 = occ_refl;
                        let _e4510 = coat_env_scale;
                        coat_refl = (((_e4503 * _e4504.reflect_tint.xyz) * _e4508) * _e4510);
                        let _e4513 = nh_c;
                        let _e4515 = ggx_d(_e4513, 0.065f);
                        coat_ggx = (_e4515 * 0.022f);
                        let _e4519 = is_inst;
                        let _e4521 = frame;
                        if (!(_e4519) && (_e4521.paint_shader_a.w > 0.001f)) {
                            let _e4527 = nh_c;
                            let _e4528 = frame;
                            let _e4535 = frame;
                            local_124 = ((pow(_e4527, clamp(_e4528.paint_shader_d.z, 8f, 256f)) * _e4535.paint_shader_a.w) * 0.35f);
                        } else {
                            local_124 = 0f;
                        }
                        let _e4543 = local_124;
                        xml_spec1_ = _e4543;
                        let _e4545 = direct_col;
                        let _e4546 = coat_ggx;
                        let _e4547 = xml_spec1_;
                        let _e4550 = nl_c;
                        let _e4552 = lit_2;
                        let _e4554 = dyn_spec_coat;
                        let _e4556 = coat_mask;
                        coat_spec = (((((_e4545 * (_e4546 + _e4547)) * _e4550) * _e4552) + _e4554) * _e4556);
                        let _e4560 = F_coat_v;
                        let _e4563 = F_coat_l;
                        base_atten_direct = ((1f - _e4560) * (1f - _e4563));
                        let _e4568 = F_coat_v;
                        base_atten_ibl = (1f - _e4568);
                        let _e4571 = base;
                        let _e4572 = paint_scale;
                        let _e4574 = diffuse_light;
                        let _e4576 = base_atten_ibl;
                        basecoat = (((_e4571 * _e4572) * _e4574) * _e4576);
                        let _e4579 = paint_metallic;
                        if (_e4579 > 0.01f) {
                            {
                                let _e4582 = r;
                                let _e4584 = env(_e4582, 3.4f);
                                let _e4585 = frame;
                                let _e4589 = occ_refl;
                                let _e4591 = p_cube;
                                met_cube = (((_e4584 * _e4585.reflect_tint.xyz) * _e4589) * _e4591);
                                let _e4594 = is_inst;
                                if _e4594 {
                                    local_125 = vec4<f32>(3f, 12f, 2f, 4f);
                                } else {
                                    let _e4600 = frame;
                                    local_125 = _e4600.paint_shader_b;
                                }
                                let _e4603 = local_125;
                                ps_b = _e4603;
                                let _e4605 = ps_b;
                                s2_gain = clamp((_e4605.x / 7f), 0.25f, 2.2f);
                                let _e4614 = ps_b;
                                s2_alpha = clamp((sqrt((2f / max((_e4614.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                let _e4628 = ps_b;
                                s3_gain = clamp((_e4628.z / 6f), 0.25f, 2.2f);
                                let _e4637 = ps_b;
                                s3_alpha = clamp((sqrt((2f / max((_e4637.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                let _e4651 = nh_3;
                                let _e4652 = s2_alpha;
                                let _e4653 = ggx_d(_e4651, _e4652);
                                let _e4656 = s2_gain;
                                lobe_mid = ((_e4653 * 0.15f) * _e4656);
                                let _e4659 = nh_3;
                                let _e4660 = s3_alpha;
                                let _e4661 = ggx_d(_e4659, _e4660);
                                let _e4664 = s3_gain;
                                lobe_broad = ((_e4661 * 0.24f) * _e4664);
                                let _e4667 = base;
                                flake_tint = mix(_e4667, vec3(0.95f), vec3(0.35f));
                                let _e4674 = basecoat;
                                let _e4675 = base;
                                let _e4676 = met_cube;
                                let _e4680 = paint_metallic;
                                let _e4682 = base_atten_ibl;
                                basecoat = (_e4674 + ((((_e4675 * _e4676) * 0.36f) * _e4680) * _e4682));
                                let _e4685 = basecoat;
                                let _e4686 = base;
                                let _e4687 = direct_col;
                                let _e4689 = lobe_mid;
                                let _e4690 = lobe_broad;
                                let _e4693 = ndl;
                                let _e4695 = lit_2;
                                let _e4697 = paint_metallic;
                                let _e4699 = base_atten_direct;
                                basecoat = (_e4685 + ((((((_e4686 * _e4687) * (_e4689 + _e4690)) * _e4693) * _e4695) * _e4697) * _e4699));
                                let _e4706 = is_inst;
                                let _e4709 = flake_boost;
                                if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e4706)) && (_e4709 > 0.01f)) {
                                    {
                                        let _e4713 = v_local_pos_1;
                                        let _e4714 = n_6;
                                        let _e4715 = h_6;
                                        let _e4716 = T_frame;
                                        let _e4717 = B_frame;
                                        let _e4719 = frame;
                                        let _e4722 = eval_multiscale_flake(_e4713, _e4714, _e4715, _e4716, _e4717, 220f, _e4719.phase_b_params.x);
                                        glint = _e4722;
                                        let _e4724 = basecoat;
                                        let _e4725 = flake_tint;
                                        let _e4726 = direct_col;
                                        let _e4728 = glint;
                                        let _e4730 = flake_boost;
                                        let _e4732 = ndl;
                                        let _e4734 = lit_2;
                                        let _e4736 = paint_metallic;
                                        let _e4738 = base_atten_direct;
                                        basecoat = (_e4724 + (((((((_e4725 * _e4726) * _e4728) * _e4730) * _e4732) * _e4734) * _e4736) * _e4738));
                                    }
                                }
                            }
                        }
                        let _e4741 = basecoat;
                        let _e4742 = F_coat_v;
                        let _e4743 = coat_refl;
                        let _e4746 = coat_spec;
                        let _e4748 = emissive;
                        colour_2 = (((_e4741 + (_e4742 * _e4743)) + _e4746) + _e4748);
                    }
                } else {
                    let _e4750 = kAllowOpaqueMats;
                    let _e4751 = klass;
                    let _e4754 = submat;
                    let _e4757 = submat;
                    if ((_e4750 && (_e4751 == kRim)) && ((_e4754 == 3u) || (_e4757 == 13u))) {
                        {
                            let _e4762 = v_hub_radial_1;
                            let _e4763 = n_6;
                            let _e4764 = v_hub_radial_1;
                            let _e4765 = n_6;
                            rad_v = (_e4762 - (_e4763 * dot(_e4764, _e4765)));
                            let _e4770 = rad_v;
                            rlen = length(_e4770);
                            let _e4773 = rlen;
                            if (_e4773 > 0.0001f) {
                                let _e4776 = rad_v;
                                let _e4777 = rlen;
                                local_126 = (_e4776 / vec3(_e4777));
                            } else {
                                let _e4780 = T_frame;
                                local_126 = _e4780;
                            }
                            let _e4782 = local_126;
                            R_axis = _e4782;
                            let _e4784 = n_6;
                            let _e4785 = R_axis;
                            T_axis = normalize(cross(_e4784, _e4785));
                            let _e4789 = n_6;
                            let _e4790 = h_6;
                            let _e4791 = T_axis;
                            let _e4792 = R_axis;
                            let _e4795 = aniso_ggx_d(_e4789, _e4790, _e4791, _e4792, 0.09f, 0.45f);
                            d_aniso = _e4795;
                            let _e4799 = base;
                            let _e4802 = metal;
                            rotor_f0_ = mix(vec3(0.04f), (_e4799 * 1.15f), vec3(_e4802));
                            let _e4807 = nv;
                            omv_rot = (1f - _e4807);
                            let _e4810 = omv_rot;
                            let _e4811 = omv_rot;
                            omv_rot2_ = (_e4810 * _e4811);
                            let _e4814 = rotor_f0_;
                            let _e4817 = rotor_f0_;
                            let _e4819 = omv_rot2_;
                            let _e4820 = omv_rot2_;
                            let _e4822 = omv_rot;
                            rotor_f = (_e4814 + ((vec3(1f) - _e4817) * ((_e4819 * _e4820) * _e4822)));
                            let _e4827 = direct_col;
                            let _e4828 = rotor_f;
                            let _e4830 = d_aniso;
                            let _e4834 = ndl;
                            let _e4836 = lit_2;
                            let _e4838 = dyn_spec_std;
                            aniso_spec = (((((_e4827 * _e4828) * (_e4830 * 0.18f)) * _e4834) * _e4836) + (_e4838 * 0.45f));
                            let _e4846 = kIsInstPass;
                            if !(_e4846) {
                                {
                                    let _e4850 = flags;
                                    if ((_e4850 & kFlagInstanced) == 0u) {
                                        {
                                            let _e4854 = v_local_pos_1;
                                            disc_r = length(_e4854.yz);
                                            let _e4858 = draw;
                                            let _e4863 = draw;
                                            if ((_e4858.params.w >= 0.08f) && (_e4863.params.w <= 0.3f)) {
                                                let _e4869 = draw;
                                                local_127 = _e4869.params.w;
                                            } else {
                                                local_127 = 0.175f;
                                            }
                                            let _e4874 = local_127;
                                            rotor_r = _e4874;
                                            let _e4876 = rotor_r;
                                            let _e4879 = rotor_r;
                                            let _e4882 = disc_r;
                                            let _e4885 = rotor_r;
                                            let _e4888 = rotor_r;
                                            let _e4891 = disc_r;
                                            pad_ring = (smoothstep((_e4876 * 0.42f), (_e4879 * 0.64f), _e4882) * (1f - smoothstep((_e4885 * 0.94f), (_e4888 * 1.18f), _e4891)));
                                            let _e4896 = submat;
                                            let _e4899 = v_position_1;
                                            is_rear_rotor = ((_e4896 == 13u) || (_e4899.z > 0.15f));
                                            let _e4905 = frame;
                                            let _e4908 = frame;
                                            front_h = max(_e4905.dyn_light_meta.y, _e4908.phase_b_params.y);
                                            let _e4913 = frame;
                                            let _e4918 = frame;
                                            if ((_e4913.dyn_light_meta.y > 0.0001f) || (_e4918.dyn_light_meta.z > 0.0001f)) {
                                                let _e4924 = frame;
                                                local_128 = _e4924.dyn_light_meta.z;
                                            } else {
                                                let _e4927 = frame;
                                                local_128 = (_e4927.phase_b_params.y * 0.4286f);
                                            }
                                            let _e4933 = local_128;
                                            rear_h = _e4933;
                                            let _e4935 = is_rear_rotor;
                                            if _e4935 {
                                                let _e4936 = rear_h;
                                                local_129 = _e4936;
                                            } else {
                                                let _e4937 = front_h;
                                                local_129 = _e4937;
                                            }
                                            let _e4939 = local_129;
                                            rotor_heat = _e4939;
                                            let _e4940 = rotor_heat;
                                            let _e4941 = blackbody_rotor_rgb(_e4940);
                                            let _e4942 = pad_ring;
                                            thermal_glow = (_e4941 * _e4942);
                                        }
                                    }
                                }
                            }
                            let _e4944 = r;
                            let _e4946 = gloss;
                            let _e4950 = env(_e4944, ((1f - _e4946) * 6f));
                            let _e4951 = frame;
                            let _e4955 = occ_refl;
                            reflection = ((_e4950 * _e4951.reflect_tint.xyz) * _e4955);
                            let _e4958 = base;
                            let _e4960 = metal;
                            let _e4963 = diffuse_light;
                            let _e4965 = rotor_f;
                            let _e4966 = reflection;
                            let _e4971 = aniso_spec;
                            let _e4973 = thermal_glow;
                            let _e4975 = emissive;
                            colour_2 = ((((((_e4958 * (1f - _e4960)) * _e4963) + ((_e4965 * _e4966) * 0.85f)) + _e4971) + _e4973) + _e4975);
                        }
                    } else {
                        {
                            let _e4978 = nv;
                            omv_std = (1f - _e4978);
                            let _e4981 = omv_std;
                            let _e4982 = omv_std;
                            omv_std2_ = (_e4981 * _e4982);
                            let _e4985 = reflectivity;
                            let _e4986 = gloss;
                            let _e4987 = reflectivity;
                            let _e4989 = reflectivity;
                            let _e4991 = omv_std2_;
                            let _e4992 = omv_std2_;
                            let _e4994 = omv_std;
                            fresnel = (_e4985 + ((max(_e4986, _e4987) - _e4989) * ((_e4991 * _e4992) * _e4994)));
                            let _e4999 = fresnel;
                            let _e5001 = base;
                            let _e5004 = fresnel;
                            let _e5007 = metal;
                            specular_colour = mix(vec3(_e4999), (_e5001 * mix(0.5f, 1f, _e5004)), vec3(_e5007));
                            let _e5013 = gloss;
                            let _e5014 = gloss;
                            env_gain = mix(0.12f, 1f, (_e5013 * _e5014));
                            let _e5018 = klass;
                            if (_e5018 == kInterior) {
                                {
                                    let _e5020 = submat;
                                    if (_e5020 == 23u) {
                                        local_132 = 0f;
                                    } else {
                                        let _e5024 = submat;
                                        if (_e5024 == 19u) {
                                            local_131 = 0.18f;
                                        } else {
                                            let _e5028 = submat;
                                            if (_e5028 == 5u) {
                                                local_130 = 0.1f;
                                            } else {
                                                local_130 = 0.02f;
                                            }
                                            let _e5034 = local_130;
                                            local_131 = _e5034;
                                        }
                                        let _e5036 = local_131;
                                        local_132 = _e5036;
                                    }
                                    let _e5038 = local_132;
                                    env_gain = _e5038;
                                }
                            } else {
                                let _e5039 = klass;
                                let _e5041 = submat;
                                if ((_e5039 == kChrome) && (_e5041 == 24u)) {
                                    {
                                        env_gain = 0.3f;
                                    }
                                } else {
                                    let _e5046 = is_matte_paint;
                                    let _e5047 = kIsInstPass;
                                    let _e5050 = flags;
                                    if ((_e5046 && !(_e5047)) && ((_e5050 & kFlagInstanced) == 0u)) {
                                        {
                                            let _e5055 = frame;
                                            env_gain = clamp((_e5055.paint_shader_a.z * 0.35f), 0.04f, 0.35f);
                                        }
                                    }
                                }
                            }
                            let _e5063 = r;
                            let _e5065 = gloss;
                            let _e5069 = env(_e5063, ((1f - _e5065) * 6f));
                            let _e5070 = frame;
                            let _e5074 = occ_refl;
                            let _e5076 = env_gain;
                            reflection_1 = (((_e5069 * _e5070.reflect_tint.xyz) * _e5074) * _e5076);
                            let _e5081 = gloss;
                            spec_exp = mix(8f, 400f, _e5081);
                            let _e5084 = gloss;
                            spec_gain = _e5084;
                            let _e5086 = klass;
                            if (_e5086 == kInterior) {
                                {
                                    let _e5088 = submat;
                                    if (_e5088 == 23u) {
                                        {
                                            spec_gain = 0f;
                                        }
                                    } else {
                                        let _e5092 = submat;
                                        let _e5095 = submat;
                                        if ((_e5092 == 5u) || (_e5095 == 19u)) {
                                            {
                                                let _e5101 = gloss;
                                                spec_exp = mix(16f, 120f, _e5101);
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
                                let _e5105 = is_matte_paint;
                                let _e5106 = kIsInstPass;
                                let _e5109 = flags;
                                if ((_e5105 && !(_e5106)) && ((_e5109 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e5114 = frame;
                                        spec_exp = clamp(_e5114.paint_shader_b.y, 4f, 64f);
                                        let _e5120 = frame;
                                        spec_gain = clamp((_e5120.paint_shader_b.x * 0.14f), 0.08f, 0.48f);
                                    }
                                }
                            }
                            let _e5128 = frame;
                            if (kDriveMode || (_e5128.drive.w > 0.5f)) {
                                let _e5134 = direct_col;
                                let _e5135 = nh_3;
                                let _e5136 = spec_exp;
                                let _e5139 = spec_exp;
                                let _e5145 = ndl;
                                let _e5147 = lit_2;
                                let _e5149 = spec_gain;
                                let _e5151 = dyn_spec_std;
                                let _e5152 = klass;
                                if (_e5152 == kInterior) {
                                    let _e5154 = spec_gain;
                                    local_133 = _e5154;
                                } else {
                                    local_133 = 1f;
                                }
                                let _e5157 = local_133;
                                local_134 = (((((((_e5134 * pow(_e5135, _e5136)) * (_e5139 + 8f)) * 0.04f) * _e5145) * _e5147) * _e5149) + (_e5151 * _e5157));
                            } else {
                                let _e5160 = nh_3;
                                let _e5161 = spec_exp;
                                let _e5163 = direct_col;
                                let _e5165 = spec_gain;
                                local_134 = ((pow(_e5160, _e5161) * _e5163) * _e5165);
                            }
                            let _e5168 = local_134;
                            highlight = _e5168;
                            let _e5170 = base;
                            let _e5172 = metal;
                            let _e5175 = diffuse_light;
                            let _e5177 = specular_colour;
                            let _e5178 = reflection_1;
                            let _e5179 = highlight;
                            let _e5183 = emissive;
                            colour_2 = ((((_e5170 * (1f - _e5172)) * _e5175) + (_e5177 * (_e5178 + _e5179))) + _e5183);
                            let _e5185 = kAllowOpaqueMats;
                            let _e5186 = klass;
                            if (_e5185 && (_e5186 == kTyre)) {
                                {
                                    let _e5189 = nh_3;
                                    let _e5190 = nh_3;
                                    nh2_ = (_e5189 * _e5190);
                                    let _e5193 = nh2_;
                                    let _e5194 = nh2_;
                                    let _e5196 = nh_3;
                                    let _e5200 = ndl;
                                    let _e5202 = lit_2;
                                    rubber_spec = (((((_e5193 * _e5194) * _e5196) * 0.16f) * _e5200) * _e5202);
                                    let _e5205 = omv_std2_;
                                    let _e5206 = omv_std;
                                    rubber_rim = ((_e5205 * _e5206) * 0.06f);
                                    let _e5211 = colour_2;
                                    let _e5212 = direct_col;
                                    let _e5213 = rubber_spec;
                                    let _e5215 = n_6;
                                    let _e5217 = env(_e5215, 5f);
                                    let _e5218 = rubber_rim;
                                    let _e5220 = occlusion;
                                    colour_2 = (_e5211 + ((_e5212 * _e5213) + ((_e5217 * _e5218) * _e5220)));
                                }
                            }
                        }
                    }
                }
            }
            let _e5224 = frame;
            let _e5232 = flags;
            if ((kDriveMode || (_e5224.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e5232 & kFlagMirror) == 0u))) {
                {
                    let _e5238 = colour_2;
                    let _e5239 = eye_dist;
                    let _e5240 = view;
                    let _e5242 = up_3;
                    let _e5243 = key;
                    let _e5246 = apply_car_haze_dir(_e5238, _e5239, -(_e5240), _e5242, _e5243, 1f, false);
                    colour_2 = _e5246;
                }
            }
            let _e5247 = colour_2;
            let _e5248 = frame;
            colour_2 = (_e5247 * _e5248.options.x);
            let _e5252 = alpha_2;
            out_a = _e5252;
            let _e5257 = kAllowOpaqueMats;
            let _e5259 = klass;
            let _e5262 = flags;
            let _e5269 = flags;
            if (((((kLinearOut && kEnableSsr) && _e5257) && (_e5259 != kGlass)) && ((_e5262 & kFlagCutout) == 0u)) && ((kCarPassMode != 0i) || ((_e5269 & kFlagMirror) == 0u))) {
                {
                    let _e5275 = is_clearcoat;
                    if _e5275 {
                        {
                            let _e5277 = coat_mask;
                            out_a = clamp((0.52f * _e5277), 0f, 0.58f);
                        }
                    } else {
                        let _e5282 = klass;
                        let _e5284 = submat;
                        if ((_e5282 == kChrome) && (_e5284 != 24u)) {
                            {
                                out_a = 0.95f;
                            }
                        } else {
                            let _e5289 = klass;
                            if (_e5289 == kRim) {
                                {
                                    let _e5291 = submat;
                                    if (_e5291 == 1u) {
                                        local_136 = 0.85f;
                                    } else {
                                        let _e5295 = submat;
                                        let _e5298 = submat;
                                        if ((_e5295 == 2u) || (_e5298 == 14u)) {
                                            local_135 = 0f;
                                        } else {
                                            local_135 = 0.45f;
                                        }
                                        let _e5305 = local_135;
                                        local_136 = _e5305;
                                    }
                                    let _e5307 = local_136;
                                    out_a = _e5307;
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
            let _e5309 = colour_2;
            let _e5310 = out_rgb(_e5309);
            encoded_rgb = _e5310;
            let _e5312 = post_premul;
            if _e5312 {
                let _e5313 = encoded_rgb;
                let _e5314 = out_a;
                encoded_rgb = (_e5313 * _e5314);
            }
            let _e5316 = encoded_rgb;
            let _e5317 = out_a;
            out_color = vec4<f32>(_e5316.x, _e5316.y, _e5316.z, _e5317);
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
