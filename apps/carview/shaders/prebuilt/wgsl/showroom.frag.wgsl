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
    beams: array<HeadlightBeam, 16>,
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
    var up: vec3<f32>;
    var sun: vec3<f32>;
    var rough: f32;
    var h_5: f32;
    var local_3: f32;
    var sun_vis: f32;
    var local_4: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_5: vec3<f32>;
    var hor_col: vec3<f32>;
    var local_6: vec3<f32>;
    var zen_col: vec3<f32>;
    var local_7: vec3<f32>;
    var gnd_col: vec3<f32>;
    var sky: vec3<f32>;
    var toward: f32;
    var local_8: vec3<f32>;
    var haze_c: vec3<f32>;
    var edge: f32;

    dir_1 = dir;
    lod_2 = lod_1;
    let _e207 = frame;
    up = normalize(_e207.drive.xyz);
    let _e212 = frame;
    sun = normalize(_e212.key_light.xyz);
    let _e217 = lod_2;
    rough = (_e217 / 7f);
    let _e221 = dir_1;
    let _e222 = up;
    h_5 = dot(_e221, _e222);
    let _e225 = frame;
    if (_e225.sun_color.w >= 0f) {
        let _e233 = sun;
        let _e234 = up;
        local_3 = smoothstep(-0.08f, 0.14f, dot(_e233, _e234));
    } else {
        local_3 = 1f;
    }
    let _e239 = local_3;
    sun_vis = _e239;
    let _e241 = frame;
    if (_e241.sun_color.w >= 0f) {
        let _e246 = frame;
        local_4 = _e246.sun_color.xyz;
    } else {
        local_4 = kSunColour;
    }
    let _e250 = local_4;
    sun_col = _e250;
    let _e252 = frame;
    if (_e252.sun_color.w >= 0f) {
        let _e257 = frame;
        let _e262 = frame;
        local_5 = max((_e257.fog_color.xyz * 2f), (_e262.sky_color.xyz * 1.2f));
    } else {
        local_5 = kSkyHorizon;
    }
    let _e269 = local_5;
    hor_col = _e269;
    let _e271 = frame;
    if (_e271.sun_color.w >= 0f) {
        let _e276 = frame;
        local_6 = (_e276.sky_color.xyz * 0.75f);
    } else {
        local_6 = kSkyZenith;
    }
    let _e282 = local_6;
    zen_col = _e282;
    let _e284 = frame;
    if (_e284.sun_color.w >= 0f) {
        let _e289 = frame;
        local_7 = (_e289.ground_color.xyz * 1.6f);
    } else {
        local_7 = kDirtReflect;
    }
    let _e295 = local_7;
    gnd_col = _e295;
    let _e297 = hor_col;
    let _e298 = zen_col;
    let _e299 = h_5;
    sky = mix(_e297, _e298, vec3(pow(clamp(_e299, 0f, 1f), 0.55f)));
    let _e308 = dir_1;
    let _e309 = sun;
    toward = max(dot(_e308, _e309), 0f);
    let _e314 = frame;
    if (_e314.sun_color.w >= 0f) {
        let _e319 = frame;
        local_8 = _e319.fog_scatter.xyz;
    } else {
        local_8 = vec3<f32>(0.8f, 0.7f, 0.55f);
    }
    let _e327 = local_8;
    haze_c = _e327;
    let _e329 = sky;
    let _e330 = haze_c;
    let _e331 = toward;
    let _e335 = h_5;
    let _e343 = sun_vis;
    sky = mix(_e329, _e330, vec3((((pow(_e331, 6f) * (1f - clamp(_e335, 0f, 1f))) * 0.55f) * _e343)));
    let _e347 = sky;
    let _e348 = sun_col;
    let _e349 = toward;
    let _e352 = rough;
    let _e358 = rough;
    let _e361 = sun_vis;
    sky = (_e347 + (((_e348 * pow(_e349, mix(48f, 6f, _e352))) * mix(0.9f, 0.25f, _e358)) * _e361));
    let _e366 = rough;
    edge = mix(0.02f, 0.5f, _e366);
    let _e369 = gnd_col;
    let _e372 = h_5;
    let _e382 = sky;
    let _e383 = edge;
    let _e385 = edge;
    let _e386 = h_5;
    return mix((_e369 * (0.85f + (0.15f * clamp((-(_e372) * 3f), 0f, 1f)))), _e382, vec3(smoothstep(-(_e383), _e385, _e386)));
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
    var local_9: f32;
    var radius: f32;
    var filter_uv: vec2<f32>;
    var local_10: i32;
    var taps: i32;
    var lit: f32 = 0f;
    var wsum: f32 = 0f;
    var i_2: i32 = 0i;
    var local_11: f32;
    var local_12: f32;
    var w_1: f32;
    var local_13: array<vec2<f32>, 16> = kCarShadowDisk;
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
        local_9 = 1.85f;
    } else {
        local_9 = 1.5f;
    }
    let _e267 = local_9;
    let _e268 = cascade_scale_1;
    radius = (_e267 * _e268);
    let _e271 = texel_x;
    let _e272 = texel_y;
    let _e274 = radius;
    filter_uv = (vec2<f32>(_e271, _e272) * _e274);
    let _e277 = pcss_mode_1;
    if (_e277 > 1.5f) {
        local_10 = 16i;
    } else {
        local_10 = 12i;
    }
    let _e283 = local_10;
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
                local_12 = 1.35f;
            } else {
                let _e302 = i_2;
                if (_e302 < 12i) {
                    local_11 = 0.85f;
                } else {
                    local_11 = 1.05f;
                }
                let _e308 = local_11;
                local_12 = _e308;
            }
            let _e310 = local_12;
            w_1 = _e310;
            let _e312 = i_2;
            let _e316 = local_13[_e312];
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
    var local_14: vec3<f32>;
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
        local_14 = clamp((_e224 / vec3(_e225)), vec3(0.65f), vec3(1.35f));
    } else {
        local_14 = vec3(1f);
    }
    let _e236 = local_14;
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
    var local_15: f32;
    var inv_c: f32;
    var local_16: f32;
    var pcss_mode_2: f32;
    var sun_dir: vec3<f32>;
    var ndl_s: f32;
    var sin_t: f32;
    var bias_dir: vec3<f32>;
    var sn: vec4<f32>;
    var edge_n: f32;
    var near_ok: bool;
    var local_17: f32;
    var local_18: f32;
    var lit_n: f32;
    var sm: vec4<f32>;
    var edge_m: f32;
    var mid_ok: bool;
    var local_19: f32;
    var lit_m: f32;
    var bn: f32;
    var sf: vec4<f32>;
    var edge_f: f32;
    var lit_f: f32 = 1f;
    var local_20: f32;
    var bm: f32;
    var sf_1: vec4<f32>;
    var edge_f_1: f32;
    var lit_f_1: f32 = 1f;
    var local_21: f32;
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
        local_15 = 0.33333334f;
    } else {
        local_15 = 0.5f;
    }
    let _e228 = local_15;
    inv_c = _e228;
    if kMobileFast {
        local_16 = 0f;
    } else {
        let _e231 = frame;
        local_16 = _e231.shadow_mid_bias.z;
    }
    let _e235 = local_16;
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
    let _e277 = frame;
    let _e279 = p_9;
    let _e280 = bias_dir;
    let _e281 = frame;
    let _e285 = (_e279 + (_e280 * _e281.shadow_bias.x));
    sn = (_e277.shadow_matrix * vec4<f32>(_e285.x, _e285.y, _e285.z, 1f));
    let _e293 = sn;
    let _e296 = sn;
    edge_n = max(abs(_e293.x), abs(_e296.y));
    let _e301 = edge_n;
    let _e304 = sn;
    let _e309 = sn;
    near_ok = (((_e301 < 1f) && (_e304.z > 0f)) && (_e309.z < 1f));
    let _e315 = near_ok;
    if _e315 {
        if (kCarPassMode == 1i) {
            let _e318 = sn;
            let _e320 = inv_c;
            let _e321 = sample_cascade_pcf_fast(_e318, 0f, _e320);
            local_17 = _e321;
        } else {
            let _e322 = sn;
            let _e324 = inv_c;
            let _e325 = pcss_mode_2;
            let _e327 = sample_cascade_car(_e322, 0f, _e324, _e325, 1f);
            local_17 = _e327;
        }
        let _e329 = local_17;
        local_18 = _e329;
    } else {
        local_18 = 1f;
    }
    let _e332 = local_18;
    lit_n = _e332;
    let _e334 = three_c;
    if (kThreeCascades && _e334) {
        {
            let _e336 = near_ok;
            let _e337 = edge_n;
            if (_e336 && (_e337 < 0.8f)) {
                let _e341 = lit_n;
                return clamp(_e341, 0f, 1f);
            }
            let _e345 = frame;
            let _e347 = p_9;
            let _e348 = bias_dir;
            let _e349 = frame;
            let _e353 = (_e347 + (_e348 * _e349.shadow_mid_bias.x));
            sm = (_e345.shadow_matrix_mid * vec4<f32>(_e353.x, _e353.y, _e353.z, 1f));
            let _e361 = sm;
            let _e364 = sm;
            edge_m = max(abs(_e361.x), abs(_e364.y));
            let _e369 = edge_m;
            let _e372 = sm;
            let _e377 = sm;
            mid_ok = (((_e369 < 1f) && (_e372.z > 0f)) && (_e377.z < 1f));
            let _e383 = mid_ok;
            if _e383 {
                let _e384 = sm;
                let _e385 = inv_c;
                let _e386 = inv_c;
                let _e387 = pcss_mode_2;
                let _e389 = sample_cascade_car(_e384, _e385, _e386, _e387, 0.7f);
                local_19 = _e389;
            } else {
                local_19 = 1f;
            }
            let _e392 = local_19;
            lit_m = _e392;
            let _e394 = near_ok;
            if _e394 {
                {
                    let _e397 = edge_n;
                    bn = smoothstep(0.8f, 0.98f, _e397);
                    let _e400 = lit_n;
                    let _e401 = lit_m;
                    let _e402 = bn;
                    return clamp(mix(_e400, _e401, _e402), 0f, 1f);
                }
            }
            let _e407 = mid_ok;
            let _e408 = edge_m;
            if (_e407 && (_e408 < 0.8f)) {
                let _e412 = lit_m;
                return clamp(_e412, 0f, 1f);
            }
            let _e416 = frame;
            let _e418 = p_9;
            let _e419 = bias_dir;
            let _e420 = frame;
            let _e424 = (_e418 + (_e419 * _e420.shadow_far_bias.x));
            sf = (_e416.shadow_matrix_far * vec4<f32>(_e424.x, _e424.y, _e424.z, 1f));
            let _e432 = sf;
            let _e435 = sf;
            edge_f = max(abs(_e432.x), abs(_e435.y));
            let _e442 = edge_f;
            let _e445 = sf;
            let _e450 = sf;
            if (((_e442 < 1f) && (_e445.z > 0f)) && (_e450.z < 1f)) {
                {
                    let _e455 = sf;
                    let _e457 = inv_c;
                    let _e459 = inv_c;
                    let _e460 = sample_cascade_pcf_fast(_e455, (2f * _e457), _e459);
                    let _e464 = edge_f;
                    lit_f = mix(_e460, 1f, smoothstep(0.84f, 1f, _e464));
                }
            }
            let _e467 = mid_ok;
            if _e467 {
                let _e470 = edge_m;
                local_20 = smoothstep(0.8f, 0.98f, _e470);
            } else {
                local_20 = 1f;
            }
            let _e474 = local_20;
            bm = _e474;
            let _e476 = lit_m;
            let _e477 = lit_f;
            let _e478 = bm;
            return clamp(mix(_e476, _e477, _e478), 0f, 1f);
        }
    }
    let _e483 = frame;
    if (_e483.shadow_far_bias.y > 0.5f) {
        {
            let _e488 = near_ok;
            let _e489 = edge_n;
            if (_e488 && (_e489 < 0.78f)) {
                let _e493 = lit_n;
                return clamp(_e493, 0f, 1f);
            }
            let _e497 = frame;
            let _e499 = p_9;
            let _e500 = bias_dir;
            let _e501 = frame;
            let _e505 = (_e499 + (_e500 * _e501.shadow_far_bias.x));
            sf_1 = (_e497.shadow_matrix_far * vec4<f32>(_e505.x, _e505.y, _e505.z, 1f));
            let _e513 = sf_1;
            let _e516 = sf_1;
            edge_f_1 = max(abs(_e513.x), abs(_e516.y));
            let _e523 = edge_f_1;
            let _e526 = sf_1;
            let _e531 = sf_1;
            if (((_e523 < 1f) && (_e526.z > 0f)) && (_e531.z < 1f)) {
                {
                    let _e536 = sf_1;
                    let _e539 = sample_cascade_pcf_fast(_e536, 0.5f, 0.5f);
                    let _e543 = edge_f_1;
                    lit_f_1 = mix(_e539, 1f, smoothstep(0.82f, 1f, _e543));
                }
            }
            let _e546 = near_ok;
            if _e546 {
                let _e549 = edge_n;
                local_21 = smoothstep(0.78f, 0.98f, _e549);
            } else {
                local_21 = 1f;
            }
            let _e553 = local_21;
            blend = _e553;
            let _e555 = lit_n;
            let _e556 = lit_f_1;
            let _e557 = blend;
            return clamp(mix(_e555, _e556, _e557), 0f, 1f);
        }
    }
    let _e562 = near_ok;
    if !(_e562) {
        return 1f;
    }
    let _e565 = lit_n;
    let _e569 = edge_n;
    return clamp(mix(_e565, 1f, smoothstep(0.8f, 1f, _e569)), 0f, 1f);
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
    var local_22: vec3<f32>;
    var ap_1: vec2<f32>;
    var tri_1: f32;
    var local_23: vec3<f32>;
    var tx_1: f32;
    var seg_f: f32;
    var seg_idx: f32;
    var seg_loc: f32;
    var in_seg: f32;
    var seg_t: f32;
    var seg_h: f32;
    var ty_1: f32;
    var lit_1: bool;
    var local_24: vec3<f32>;
    var local_25: vec3<f32>;
    var seg_col: vec3<f32>;
    var pulse: f32;
    var local_26: vec3<f32>;
    var local_27: i32;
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
    var local_28: vec3<f32>;
    var gp: vec2<f32>;
    var g_box: f32;
    var local_29: vec3<f32>;
    var box_col: vec3<f32>;
    var local_30: i32;
    var raw_gear: i32;
    var local_31: i32;
    var local_32: i32;
    var gear_glyph: i32;
    var dp_3: vec2<f32>;
    var gd: f32;
    var local_33: vec3<f32>;
    var gcol: vec3<f32>;
    var fx: f32;
    var local_34: vec3<f32>;
    var px: f32;
    var bar: f32;
    var local_35: vec3<f32>;
    var local_36: vec3<f32>;
    var local_37: vec3<f32>;
    var local_38: vec3<f32>;
    var local_39: vec3<f32>;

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
                        local_22 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e490) * 1.1f);
                    } else {
                        let _e498 = tri;
                        local_22 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e498);
                    }
                    let _e501 = local_22;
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
                            local_23 = ((vec3<f32>(0.12f, 1.15f, 0.26f) * _e545) * 1.1f);
                        } else {
                            let _e553 = tri_1;
                            local_23 = (vec3<f32>(0.02f, 0.05f, 0.03f) * _e553);
                        }
                        let _e556 = local_23;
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
                                        local_25 = vec3<f32>(1.15f, 0.14f, 0.08f);
                                    } else {
                                        let _e634 = seg_t;
                                        if (_e634 > 0.68f) {
                                            local_24 = vec3<f32>(1.05f, 0.58f, 0.06f);
                                        } else {
                                            local_24 = vec3<f32>(0.24f, 0.86f, 1.08f);
                                        }
                                        let _e646 = local_24;
                                        local_25 = _e646;
                                    }
                                    let _e648 = local_25;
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
                                        local_26 = (_e675 * 0.95f);
                                    } else {
                                        local_26 = vec3<f32>(0.04f, 0.08f, 0.11f);
                                    }
                                    let _e683 = local_26;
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
        local_27 = i32(clamp(floor((_e686.cockpit_mfd_ext.y + 0.5f)), 0f, 499f));
    } else {
        let _e696 = spd_n;
        local_27 = i32(clamp(floor(((_e696 * 260f) + 0.5f)), 0f, 499f));
    }
    let _e707 = local_27;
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
                            local_28 = vec3<f32>(0.16499999f, 0.54f, 0.7125f);
                        } else {
                            local_28 = vec3<f32>(0.7125f, 0.555f, 0.27f);
                        }
                        let _e904 = local_28;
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
                local_29 = vec3<f32>(1.15f, 0.12f, 0.08f);
            } else {
                local_29 = vec3<f32>(0.85f, 0.2f, 0.08f);
            }
            let _e970 = local_29;
            box_col = _e970;
            let _e972 = col;
            let _e973 = box_col;
            let _e974 = g_box;
            col = (_e972 + ((_e973 * _e974) * 0.55f));
            let _e979 = has_live;
            if _e979 {
                let _e980 = frame;
                local_30 = i32(round(_e980.cockpit_mfd_ext.x));
            } else {
                local_30 = 0i;
            }
            let _e987 = local_30;
            raw_gear = _e987;
            let _e989 = raw_gear;
            if (_e989 < 0i) {
                local_32 = 11i;
            } else {
                let _e993 = raw_gear;
                if (_e993 == 0i) {
                    local_31 = 10i;
                } else {
                    let _e997 = raw_gear;
                    local_31 = clamp(_e997, 1i, 9i);
                }
                let _e1002 = local_31;
                local_32 = _e1002;
            }
            let _e1004 = local_32;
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
                        local_33 = vec3<f32>(1.1f, 0.82f, 0.18f);
                    } else {
                        local_33 = vec3<f32>(1.15f, 0.34f, 0.1f);
                    }
                    let _e1056 = local_33;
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
                        local_34 = vec3<f32>(0.135f, 0.585f, 0.315f);
                    } else {
                        local_34 = vec3<f32>(0.03f, 0.06f, 0.08f);
                    }
                    let _e1109 = local_34;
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
                            local_35 = vec3<f32>(0.78400004f, 0.49600002f, 0.112f);
                        } else {
                            local_35 = vec3<f32>(0.03f, 0.06f, 0.08f);
                        }
                        let _e1152 = local_35;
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
                            local_36 = vec3<f32>(1.0925f, 0.684f, 0.076f);
                        } else {
                            local_36 = vec3<f32>(0.03f, 0.04f, 0.05f);
                        }
                        let _e1189 = local_36;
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
                                local_37 = vec3<f32>(1.0925f, 0.62700003f, 0.056999996f);
                            } else {
                                local_37 = vec3<f32>(0.03f, 0.04f, 0.05f);
                            }
                            let _e1217 = local_37;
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
                                    local_38 = vec3<f32>(1.26f, 0.12599999f, 0.105f);
                                } else {
                                    local_38 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                }
                                let _e1245 = local_38;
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
                                        local_39 = vec3<f32>(0.189f, 0.60899997f, 1.4175f);
                                    } else {
                                        local_39 = vec3<f32>(0.03f, 0.04f, 0.05f);
                                    }
                                    let _e1273 = local_39;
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
    var local_40: vec3<f32>;
    var lens_tex: vec3<f32>;
    var is_red: bool;
    var is_amber: bool;
    var local_41: vec3<f32>;
    var local_42: vec3<f32>;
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
    var local_43: vec4<f32>;
    var t0_: vec4<f32>;
    var t1_: vec4<f32> = vec4(1f);
    var local_44: vec2<f32>;
    var uv1_s: vec2<f32>;
    var to_eye_car: vec3<f32>;
    var eye_dist: f32;
    var view: vec3<f32>;
    var n_geom: vec3<f32>;
    var local_45: f32;
    var flip_n: f32;
    var n_6: vec3<f32>;
    var T_frame: vec3<f32> = vec3<f32>(1f, 0f, 0f);
    var B_frame: vec3<f32> = vec3<f32>(0f, 0f, 1f);
    var local_46: vec3<f32>;
    var up_ref: vec3<f32>;
    var local_47: vec2<f32>;
    var local_48: vec2<f32>;
    var nm_uv: vec2<f32>;
    var nm_xy: vec2<f32>;
    var local_49: f32;
    var local_50: f32;
    var nm_strength: f32;
    var nz: f32;
    var r: vec3<f32>;
    var nv: f32;
    var local_51: vec3<f32>;
    var base: vec3<f32>;
    var reflectivity: f32 = 0.04f;
    var gloss: f32 = 0.3f;
    var metal: f32 = 0f;
    var alpha_2: f32 = 1f;
    var emissive: vec3<f32> = vec3(0f);
    var flake_boost: f32 = 0f;
    var is_clearcoat: bool = false;
    var coat_mask: f32 = 1f;
    var paint_metallic: f32 = 0f;
    var paint_scale: f32 = 1f;
    var glass_crack_vein: f32 = 0f;
    var paint_col: vec3<f32>;
    var use_reg: bool;
    var local_52: vec4<f32>;
    var reg_fin: vec4<f32>;
    var local_53: vec4<f32>;
    var reg_tt: vec4<f32>;
    var local_54: i32;
    var local_55: i32;
    var local_56: i32;
    var local_57: i32;
    var local_58: i32;
    var local_59: i32;
    var local_60: i32;
    var finish: i32;
    var xml_paint_scale: f32;
    var sin2_t: f32;
    var cos_t: f32;
    var tt_scale: f32;
    var tt_bias: f32;
    var tt_pow: f32;
    var fres: f32;
    var an_c: vec3<f32>;
    var local_61: vec2<f32>;
    var local_62: vec2<f32>;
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
    var local_63: vec3<f32>;
    var local_64: vec3<f32>;
    var m_scale: f32;
    var m_pow: f32;
    var m_bias: f32;
    var m_t: f32;
    var inst_flop: vec3<f32>;
    var m_t_1: f32;
    var local_65: vec3<f32>;
    var texel: vec3<f32>;
    var liv: vec4<f32>;
    var mask_a: f32;
    var is_red_1: bool;
    var is_amber_1: bool;
    var local_66: vec3<f32>;
    var lens_tex_1: vec3<f32>;
    var local_67: vec3<f32>;
    var local_68: vec3<f32>;
    var trans_1: vec3<f32>;
    var local_69: f32;
    var local_70: f32;
    var local_71: f32;
    var local_72: f32;
    var is_windshield: bool;
    var local_73: f32;
    var raw_wtint: f32;
    var local_74: f32;
    var wtint: f32;
    var local_75: f32;
    var win_dmg: f32 = 0f;
    var guv: vec2<f32>;
    var gt: vec4<f32>;
    var tempered: bool;
    var crack_rgb: f32;
    var spider_uv: vec2<f32>;
    var sp: vec3<f32>;
    var dmg_vis: f32;
    var vein: f32;
    var local_76: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_77: f32;
    var local_78: f32;
    var local_79: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_80: f32;
    var local_81: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var local_82: f32;
    var needle_emit: f32;
    var local_83: f32;
    var local_84: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_85: f32;
    var mfd_gain: f32;
    var local_86: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_87: vec3<f32>;
    var mark: vec3<f32>;
    var local_88: f32;
    var dial_emit: f32;
    var local_89: f32;
    var local_90: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_91: vec3<f32>;
    var local_92: f32;
    var mud_n: f32;
    var mud: f32;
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
    var blur_vis: f32;
    var local_99: vec4<f32>;
    var btex: vec4<f32>;
    var fade_out: f32;
    var duv_1: vec2<f32>;
    var acc: vec3<f32>;
    var span: f32;
    var k_1: i32 = -3i;
    var a_1: f32;
    var ca: f32;
    var sa: f32;
    var ruv: vec2<f32>;
    var s0_1: vec4<f32>;
    var local_100: f32;
    var wblur_1: f32;
    var blur_vis_1: f32;
    var local_101: vec4<f32>;
    var btex_1: vec4<f32>;
    var fade_out_1: f32;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_2: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_102: vec3<f32>;
    var local_103: vec3<f32>;
    var ao: vec3<f32>;
    var local_104: vec3<f32>;
    var uc: vec3<f32>;
    var z_front: f32;
    var z_rear: f32;
    var x_left: f32;
    var x_right: f32;
    var local_dmg: f32;
    var dmg_amt: f32;
    var local_105: f32;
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
    var u_loc: f32;
    var v_loc: f32;
    var muv_3: vec2<f32>;
    var is_red_2: bool;
    var is_amber_2: bool;
    var F_cov: f32;
    var cov_occ: f32;
    var cov_refl: vec3<f32>;
    var cov_spec: vec3<f32>;
    var local_117: vec3<f32>;
    var local_118: vec3<f32>;
    var lens_diff: vec3<f32>;
    var F_glass: f32;
    var glass_refl: vec3<f32>;
    var sun_glass_spec: vec3<f32>;
    var glass_spec: vec3<f32>;
    var crack_scatter: vec3<f32>;
    var local_119: f32;
    var glass_premul: f32;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_120: vec2<f32>;
    var local_121: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_122: f32;
    var p_fidx: f32;
    var local_123: f32;
    var p_fscl: f32;
    var local_124: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_125: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_126: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_127: vec4<f32>;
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
    var local_128: vec3<f32>;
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
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_129: f32;
    var rear_h: f32;
    var local_130: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var local_131: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var is_add_pass: bool;
    var local_132: f32;
    var haze_alpha: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_133: f32;
    var local_134: f32;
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
                local_40 = mix(vec3(1f), _e229.xyz, vec3(0.25f));
            } else {
                local_40 = vec3(1f);
            }
            let _e237 = local_40;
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
                local_42 = vec3<f32>(0.92f, 0.1f, 0.07f);
            } else {
                let _e269 = is_amber;
                if _e269 {
                    local_41 = vec3<f32>(0.95f, 0.54f, 0.09f);
                } else {
                    local_41 = vec3<f32>(0.88f, 0.9f, 0.93f);
                }
                let _e279 = local_41;
                local_42 = _e279;
            }
            let _e281 = local_42;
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
                local_43 = vec4<f32>(1f, 1f, 1f, 0f);
            } else {
                let _e411 = v_uv0_1;
                let _e412 = textureSample(slot0_tex, slot0_smp, _e411);
                local_43 = _e412;
            }
            let _e414 = local_43;
            t0_ = _e414;
            let _e419 = kIsGlassAdd;
            let _e421 = flags;
            if (!(_e419) && ((_e421 & kFlagSlot1_) != 0u)) {
                {
                    let _e426 = kAllowOpaqueMats;
                    let _e427 = klass;
                    if (_e426 && (_e427 == kCarbon)) {
                        let _e430 = v_uv1_1;
                        local_44 = (_e430 * 1.5f);
                    } else {
                        let _e433 = v_uv0_1;
                        local_44 = _e433;
                    }
                    let _e435 = local_44;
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
                local_45 = -1f;
            } else {
                local_45 = 1f;
            }
            let _e468 = local_45;
            flip_n = _e468;
            let _e470 = n_geom;
            let _e471 = flip_n;
            n_6 = (_e470 * _e471);
            let _e484 = kAllowOpaqueMats;
            let _e485 = flags;
            let _e489 = klass;
            let _e491 = kIsInstPass;
            let _e493 = flags;
            let _e501 = klass;
            let _e504 = klass;
            let _e506 = submat;
            let _e509 = submat;
            if (_e484 && (((((_e485 & kFlagNormalMap) != 0u) || ((_e489 == kPaint) && (kEnableCarDetail || (!(_e491) && ((_e493 & kFlagCarbonTex) != 0u))))) || (_e501 == kCarbon)) || ((_e504 == kRim) && ((_e506 == 3u) || (_e509 == 13u))))) {
                {
                    let _e516 = v_tangent_1;
                    T_frame = _e516;
                    let _e517 = v_bitangent_1;
                    B_frame = _e517;
                    let _e518 = T_frame;
                    let _e522 = B_frame;
                    if ((length(_e518) > 0.0001f) && (length(_e522) > 0.0001f)) {
                        {
                            let _e527 = T_frame;
                            let _e528 = n_6;
                            let _e529 = T_frame;
                            let _e530 = n_6;
                            T_frame = normalize((_e527 - (_e528 * dot(_e529, _e530))));
                            let _e535 = B_frame;
                            let _e536 = n_6;
                            let _e537 = B_frame;
                            let _e538 = n_6;
                            B_frame = normalize((_e535 - (_e536 * dot(_e537, _e538))));
                        }
                    } else {
                        {
                            let _e543 = n_6;
                            if (abs(_e543.y) < 0.95f) {
                                local_46 = vec3<f32>(0f, 1f, 0f);
                            } else {
                                local_46 = vec3<f32>(1f, 0f, 0f);
                            }
                            let _e557 = local_46;
                            up_ref = _e557;
                            let _e559 = up_ref;
                            let _e560 = n_6;
                            T_frame = normalize(cross(_e559, _e560));
                            let _e563 = n_6;
                            let _e564 = T_frame;
                            B_frame = cross(_e563, _e564);
                        }
                    }
                }
            }
            let _e566 = kAllowOpaqueMats;
            let _e569 = flags;
            if ((_e566 && !(kEnvProbe)) && ((_e569 & kFlagNormalMap) != 0u)) {
                {
                    let _e574 = klass;
                    if (_e574 == kCarbon) {
                        let _e576 = v_uv1_1;
                        local_48 = (_e576 * 1.5f);
                    } else {
                        let _e579 = flags;
                        if ((_e579 & kFlagNormalUv1_) != 0u) {
                            let _e583 = v_uv1_1;
                            local_47 = _e583;
                        } else {
                            let _e584 = v_uv0_1;
                            local_47 = _e584;
                        }
                        let _e586 = local_47;
                        local_48 = _e586;
                    }
                    let _e588 = local_48;
                    nm_uv = _e588;
                    let _e590 = nm_uv;
                    let _e591 = textureSample(normal_map_tex, normal_map_smp, _e590);
                    nm_xy = ((_e591.xy * 2f) - vec2(1f));
                    let _e599 = klass;
                    if (_e599 == kInterior) {
                        local_50 = 1.35f;
                    } else {
                        let _e602 = klass;
                        if (_e602 == kTyre) {
                            local_49 = 1.15f;
                        } else {
                            local_49 = 1f;
                        }
                        let _e607 = local_49;
                        local_50 = _e607;
                    }
                    let _e609 = local_50;
                    nm_strength = _e609;
                    let _e611 = nm_xy;
                    let _e612 = nm_strength;
                    nm_xy = (_e611 * _e612);
                    let _e615 = nm_xy;
                    let _e616 = nm_xy;
                    nz = sqrt(max((1f - dot(_e615, _e616)), 0.04f));
                    let _e623 = T_frame;
                    let _e624 = nm_xy;
                    let _e627 = B_frame;
                    let _e628 = nm_xy;
                    let _e632 = n_6;
                    let _e633 = nz;
                    n_6 = normalize((((_e623 * _e624.x) + (_e627 * _e628.y)) + (_e632 * _e633)));
                }
            }
            let _e637 = view;
            let _e639 = n_6;
            r = reflect(-(_e637), _e639);
            let _e642 = n_6;
            let _e643 = view;
            nv = clamp(dot(_e642, _e643), 0f, 1f);
            let _e649 = flags;
            if ((_e649 & kFlagFlat) != 0u) {
                let _e653 = draw_tint;
                local_51 = _e653.xyz;
            } else {
                let _e655 = t0_;
                local_51 = _e655.xyz;
            }
            let _e658 = local_51;
            base = _e658;
            let _e683 = kAllowOpaqueMats;
            let _e684 = flags;
            if (_e683 && ((_e684 & kFlagGrille) != 0u)) {
                {
                    let _e689 = flags;
                    let _e693 = t1_;
                    if (((_e689 & kFlagCutout) != 0u) && (_e693.w < 0.5f)) {
                        discard;
                    }
                    let _e698 = t1_;
                    base = _e698.xyz;
                }
            }
            let _e700 = kAllowOpaqueMats;
            let _e701 = klass;
            if (_e700 && (_e701 == kPaint)) {
                {
                    let _e704 = draw_tint;
                    paint_col = _e704.xyz;
                    let _e707 = kIsInstPass;
                    let _e708 = flags;
                    let _e714 = v_instance_1;
                    let _e718 = global.car_instances[_e714].lamp_rgb[0];
                    if ((_e707 || ((_e708 & kFlagInstanced) != 0u)) && (_e718.w > 0.5f)) {
                        {
                            let _e724 = v_instance_1;
                            let _e728 = global.car_instances[_e724].lamp_rgb[0];
                            paint_col = _e728.xyz;
                        }
                    }
                    let _e730 = kIsInstPass;
                    let _e732 = flags;
                    let _e737 = frame;
                    let _e745 = submat;
                    let _e749 = submat;
                    let _e753 = submat;
                    let _e758 = frame.region_finish[(_e753 - 1u)];
                    use_reg = ((((!(_e730) && (((_e732 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e737.drive.w < 0.5f)))) && (_e745 >= 1u)) && (_e749 <= 3u)) && (_e758.w > 0.5f));
                    let _e764 = use_reg;
                    if _e764 {
                        let _e765 = submat;
                        let _e770 = frame.region_finish[(_e765 - 1u)];
                        local_52 = _e770;
                    } else {
                        let _e771 = frame;
                        local_52 = _e771.paint_finish;
                    }
                    let _e774 = local_52;
                    reg_fin = _e774;
                    let _e776 = use_reg;
                    if _e776 {
                        let _e777 = submat;
                        let _e782 = frame.region_two_tone[(_e777 - 1u)];
                        local_53 = _e782;
                    } else {
                        let _e783 = frame;
                        local_53 = _e783.paint_two_tone;
                    }
                    let _e786 = local_53;
                    reg_tt = _e786;
                    let _e788 = kIsInstPass;
                    if _e788 {
                        let _e789 = draw;
                        if (_e789.params.w > 0.5f) {
                            let _e794 = draw;
                            local_55 = (i32((_e794.params.w + 0.5f)) - 1i);
                        } else {
                            let _e802 = flags;
                            if ((_e802 & kFlagMetallic) != 0u) {
                                local_54 = 1i;
                            } else {
                                local_54 = 0i;
                            }
                            let _e809 = local_54;
                            local_55 = _e809;
                        }
                        let _e811 = local_55;
                        local_60 = _e811;
                    } else {
                        let _e812 = use_reg;
                        if _e812 {
                            let _e813 = reg_fin;
                            local_59 = i32((_e813.x + 0.5f));
                        } else {
                            let _e818 = draw;
                            if (_e818.params.w > 0.5f) {
                                let _e823 = draw;
                                local_58 = (i32((_e823.params.w + 0.5f)) - 1i);
                            } else {
                                let _e831 = flags;
                                let _e836 = frame;
                                if (((_e831 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e836.drive.w < 0.5f))) {
                                    let _e843 = frame;
                                    local_57 = i32((_e843.paint_finish.x + 0.5f));
                                } else {
                                    let _e849 = flags;
                                    if ((_e849 & kFlagMetallic) != 0u) {
                                        local_56 = 1i;
                                    } else {
                                        local_56 = 0i;
                                    }
                                    let _e856 = local_56;
                                    local_57 = _e856;
                                }
                                let _e858 = local_57;
                                local_58 = _e858;
                            }
                            let _e860 = local_58;
                            local_59 = _e860;
                        }
                        let _e862 = local_59;
                        local_60 = _e862;
                    }
                    let _e864 = local_60;
                    finish = _e864;
                    let _e866 = draw_tint;
                    xml_paint_scale = clamp(_e866.w, 0.15f, 1.85f);
                    let _e872 = finish;
                    if (_e872 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e881 = finish;
                        if (_e881 == 2i) {
                            {
                                metal = 0.04f;
                                gloss = 0.22f;
                                reflectivity = 0.025f;
                            }
                        } else {
                            let _e887 = kIsInstPass;
                            let _e889 = finish;
                            if (!(_e887) && (_e889 == 3i)) {
                                {
                                    let _e894 = nv;
                                    let _e895 = nv;
                                    sin2_t = (max((1f - (_e894 * _e895)), 0f) / 2.4025f);
                                    let _e906 = sin2_t;
                                    cos_t = sqrt(max((1f - _e906), 0f));
                                    let _e912 = reg_fin;
                                    tt_scale = max(_e912.y, 0.15f);
                                    let _e917 = reg_fin;
                                    tt_bias = _e917.z;
                                    let _e920 = reg_tt;
                                    tt_pow = max(_e920.w, 1f);
                                    let _e926 = cos_t;
                                    let _e928 = tt_pow;
                                    let _e936 = tt_scale;
                                    let _e941 = tt_bias;
                                    fres = clamp(((pow((1f - _e926), clamp((_e928 * 0.25f), 0.8f, 5f)) * (1.35f + (_e936 * 2.2f))) + _e941), 0f, 1f);
                                    let _e947 = paint_col;
                                    let _e948 = reg_tt;
                                    let _e950 = fres;
                                    paint_col = mix(_e947, _e948.xyz, vec3(_e950));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e959 = finish;
                                if (_e959 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e965 = kIsInstPass;
                                    let _e967 = finish;
                                    if (!(_e965) && (_e967 == 5i)) {
                                        {
                                            let _e971 = n_6;
                                            an_c = abs(_e971);
                                            let _e974 = an_c;
                                            let _e976 = an_c;
                                            let _e979 = an_c;
                                            let _e981 = an_c;
                                            if ((_e974.y >= _e976.x) && (_e979.y >= _e981.z)) {
                                                let _e985 = v_local_pos_1;
                                                local_62 = _e985.xz;
                                            } else {
                                                let _e987 = an_c;
                                                let _e989 = an_c;
                                                if (_e987.x >= _e989.z) {
                                                    let _e992 = v_local_pos_1;
                                                    local_61 = _e992.zy;
                                                } else {
                                                    let _e994 = v_local_pos_1;
                                                    local_61 = _e994.xy;
                                                }
                                                let _e997 = local_61;
                                                local_62 = _e997;
                                            }
                                            let _e999 = local_62;
                                            cuv = _e999;
                                            let _e1001 = flags;
                                            if ((_e1001 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e1005 = cuv;
                                                    cf_uv = (_e1005 * 12f);
                                                    let _e1009 = cf_uv;
                                                    let _e1010 = textureSample(slot1_tex, slot1_smp, _e1009);
                                                    cf_diff = _e1010.xyz;
                                                    let _e1013 = cf_uv;
                                                    let _e1014 = textureSample(normal_map_tex, normal_map_smp, _e1013);
                                                    cf_nm = (((_e1014.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1025 = cf_nm;
                                                    let _e1026 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1025, _e1026)), 0.04f));
                                                    let _e1033 = T_frame;
                                                    let _e1034 = cf_nm;
                                                    let _e1037 = B_frame;
                                                    let _e1038 = cf_nm;
                                                    let _e1042 = n_6;
                                                    let _e1043 = cf_nz;
                                                    n_6 = normalize((((_e1033 * _e1034.x) + (_e1037 * _e1038.y)) + (_e1042 * _e1043)));
                                                    let _e1047 = view;
                                                    let _e1049 = n_6;
                                                    r = reflect(-(_e1047), _e1049);
                                                    let _e1051 = n_6;
                                                    let _e1052 = view;
                                                    nv = clamp(dot(_e1051, _e1052), 0f, 1f);
                                                    let _e1057 = cf_diff;
                                                    let _e1060 = paint_col;
                                                    let _e1061 = cf_diff;
                                                    paint_col = mix((_e1057 * 0.65f), ((_e1060 * _e1061) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1068 = v_local_pos_1;
                                                    let _e1072 = v_local_pos_1;
                                                    wuv = ((_e1068.xz * 55f) + (_e1072.yy * 55f));
                                                    let _e1078 = wuv;
                                                    let _e1081 = wuv;
                                                    weave = (sin(_e1078.x) * cos(_e1081.y));
                                                    let _e1086 = paint_col;
                                                    let _e1089 = paint_col;
                                                    let _e1094 = weave;
                                                    paint_col = mix((_e1086 * 0.22f), (_e1089 * 0.52f), vec3((0.5f + (0.5f * _e1094))));
                                                }
                                            }
                                            is_clearcoat = true;
                                            paint_metallic = 0.2f;
                                            paint_scale = 0.9f;
                                            gloss = 0.92f;
                                            reflectivity = 0.047f;
                                        }
                                    } else {
                                        let _e1104 = kAllowFullSpecial;
                                        let _e1105 = finish;
                                        if (_e1104 && (_e1105 == 6i)) {
                                            {
                                                let _e1109 = v_local_pos_1;
                                                let _e1113 = v_local_pos_1;
                                                let _e1117 = fbm((_e1113.xz * 6f));
                                                ring = sin((((_e1109.z * 16f) + (_e1117 * 4f)) * 3.14159f));
                                                let _e1125 = paint_col;
                                                let _e1128 = paint_col;
                                                let _e1133 = ring;
                                                paint_col = mix((_e1125 * 0.45f), (_e1128 * 1.05f), vec3((0.5f + (0.5f * _e1133))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1143 = kAllowFullSpecial;
                                            let _e1144 = finish;
                                            if (_e1143 && (_e1144 == 7i)) {
                                                {
                                                    let _e1148 = v_local_pos_1;
                                                    let _e1152 = v_local_pos_1;
                                                    let _e1158 = fbm(((_e1148.xz * 3.2f) + vec2((_e1152.y * 2.4f))));
                                                    c1_ = _e1158;
                                                    let _e1160 = v_local_pos_1;
                                                    let _e1164 = v_local_pos_1;
                                                    let _e1173 = fbm((((_e1160.xz * 5.8f) - vec2((_e1164.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1173;
                                                    let _e1175 = paint_col;
                                                    dark_c = (_e1175 * 0.3f);
                                                    let _e1179 = paint_col;
                                                    let _e1180 = reg_tt;
                                                    mid_c = mix(_e1179, _e1180.xyz, vec3(0.6f));
                                                    let _e1186 = c1_;
                                                    if (_e1186 < 0.42f) {
                                                        let _e1189 = dark_c;
                                                        local_64 = _e1189;
                                                    } else {
                                                        let _e1190 = c2_;
                                                        if (_e1190 > 0.56f) {
                                                            let _e1193 = mid_c;
                                                            local_63 = _e1193;
                                                        } else {
                                                            let _e1194 = paint_col;
                                                            local_63 = _e1194;
                                                        }
                                                        let _e1196 = local_63;
                                                        local_64 = _e1196;
                                                    }
                                                    let _e1198 = local_64;
                                                    paint_col = _e1198;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1205 = flags;
                                                    if ((_e1205 & kFlagMetallic) != 0u) {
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
                    let _e1212 = use_reg;
                    let _e1214 = finish;
                    let _e1217 = finish;
                    let _e1221 = finish;
                    if (!(_e1212) && (((_e1214 == 0i) || (_e1217 == 1i)) || (_e1221 == 2i))) {
                        {
                            let _e1226 = kIsInstPass;
                            let _e1228 = flags;
                            if (!(_e1226) && ((_e1228 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1233 = frame;
                                    m_scale = _e1233.paint_shader_d.y;
                                    let _e1237 = m_scale;
                                    if (_e1237 > 0.001f) {
                                        {
                                            let _e1240 = frame;
                                            m_pow = clamp(_e1240.paint_shader_c.w, 0.25f, 16f);
                                            let _e1247 = frame;
                                            m_bias = _e1247.paint_shader_d.x;
                                            let _e1252 = nv;
                                            let _e1254 = m_pow;
                                            let _e1256 = m_scale;
                                            let _e1258 = m_bias;
                                            m_t = clamp(((pow((1f - _e1252), _e1254) * _e1256) + _e1258), 0f, 1f);
                                            let _e1264 = paint_col;
                                            let _e1265 = frame;
                                            let _e1268 = m_t;
                                            let _e1270 = t0_;
                                            paint_col = mix(_e1264, _e1265.paint_shader_c.xyz, vec3((_e1268 * (1f - _e1270.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1276 = finish;
                                if (_e1276 == 1i) {
                                    {
                                        let _e1279 = paint_col;
                                        inst_flop = (_e1279 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1287 = nv;
                                        m_t_1 = clamp((pow((1f - _e1287), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1297 = paint_col;
                                        let _e1298 = inst_flop;
                                        let _e1299 = m_t_1;
                                        let _e1301 = t0_;
                                        paint_col = mix(_e1297, _e1298, vec3((_e1299 * (1f - _e1301.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1307 = flags;
                    if ((_e1307 & kFlagStripe) != 0u) {
                        let _e1311 = t0_;
                        let _e1313 = stripe_rgb;
                        local_65 = (_e1311.xyz * _e1313);
                    } else {
                        let _e1315 = t0_;
                        local_65 = _e1315.xyz;
                    }
                    let _e1318 = local_65;
                    texel = _e1318;
                    let _e1320 = paint_col;
                    let _e1321 = texel;
                    let _e1322 = t0_;
                    base = mix(_e1320, _e1321, vec3(_e1322.w));
                    let _e1326 = use_reg;
                    let _e1328 = draw;
                    let _e1334 = finish;
                    let _e1337 = finish;
                    let _e1341 = finish;
                    let _e1346 = xml_paint_scale;
                    if (((!(_e1326) && (_e1328.params.w <= 0.5f)) && (((_e1334 == 0i) || (_e1337 == 1i)) || (_e1341 == 2i))) && (abs((_e1346 - 1f)) > 0.01f)) {
                        {
                            let _e1353 = xml_paint_scale;
                            paint_scale = _e1353;
                        }
                    }
                    let _e1354 = paint_metallic;
                    let _e1356 = t0_;
                    paint_metallic = (_e1354 * (1f - _e1356.w));
                    let _e1360 = paint_scale;
                    let _e1362 = t0_;
                    paint_scale = mix(_e1360, 1f, _e1362.w);
                    let _e1365 = flags;
                    if ((_e1365 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1369 = t0_;
                            base = _e1369.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1373 = kIsInstPass;
                    if !(_e1373) {
                        {
                            let _e1375 = flags;
                            let _e1379 = frame;
                            if (((_e1375 & kFlagLivery) != 0u) && (_e1379.options.z > 1.5f)) {
                                {
                                    let _e1385 = v_uv0_1;
                                    let _e1386 = textureSample(livery_tex, livery_smp, _e1385);
                                    liv = _e1386;
                                    let _e1388 = liv;
                                    let _e1391 = t0_;
                                    mask_a = (_e1388.w * (1f - _e1391.w));
                                    let _e1396 = base;
                                    let _e1397 = liv;
                                    let _e1399 = mask_a;
                                    base = mix(_e1396, _e1397.xyz, vec3(_e1399));
                                    let _e1402 = paint_metallic;
                                    let _e1404 = mask_a;
                                    paint_metallic = (_e1402 * (1f - (_e1404 * 0.85f)));
                                    let _e1409 = paint_scale;
                                    let _e1411 = mask_a;
                                    paint_scale = mix(_e1409, 1f, _e1411);
                                    let _e1413 = metal;
                                    let _e1415 = mask_a;
                                    metal = mix(_e1413, 0.04f, (_e1415 * 0.85f));
                                    let _e1419 = gloss;
                                    let _e1421 = mask_a;
                                    gloss = mix(_e1419, 0.9f, (_e1421 * 0.75f));
                                }
                            } else {
                                let _e1425 = flags;
                                let _e1429 = frame;
                                if (((_e1425 & kFlagLivery) != 0u) && (_e1429.options.z > 0.5f)) {
                                    {
                                        let _e1435 = base;
                                        let _e1441 = v_uv0_1;
                                        let _e1442 = textureSample(livery_tex, livery_smp, _e1441);
                                        let _e1446 = t0_;
                                        base = mix(_e1435, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1442.x) * (1f - _e1446.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1452 = kAllowOpaqueMats;
                let _e1453 = klass;
                if (_e1452 && (_e1453 == kCaliper)) {
                    {
                        let _e1456 = draw_tint;
                        let _e1458 = t0_;
                        let _e1460 = t0_;
                        base = mix(_e1456.xyz, _e1458.xyz, vec3(_e1460.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1465 = kIsGlassAdd;
                    let _e1466 = kIsGlassBlend;
                    let _e1471 = klass;
                    if (((_e1465 || _e1466) || (kCarPassMode == 0i)) && (_e1471 == kGlass)) {
                        {
                            let _e1474 = kIsGlassAdd;
                            if _e1474 {
                                {
                                    let _e1475 = draw_tint;
                                    base = _e1475.xyz;
                                    gloss = 0.98f;
                                    alpha_2 = 1f;
                                }
                            } else {
                                let _e1479 = submat;
                                if (_e1479 == 6u) {
                                    {
                                        base = vec3<f32>(0.24f, 0.08f, 0.02f);
                                        reflectivity = 0.02f;
                                        gloss = 0.35f;
                                        alpha_2 = 0.24f;
                                    }
                                } else {
                                    let _e1489 = flags;
                                    if ((_e1489 & kFlagCover) != 0u) {
                                        {
                                            let _e1493 = draw_tint;
                                            let _e1497 = draw_tint;
                                            is_red_1 = ((_e1493.x > 0.15f) && (_e1497.y < 0.05f));
                                            let _e1503 = draw_tint;
                                            let _e1507 = draw_tint;
                                            let _e1512 = draw_tint;
                                            is_amber_1 = (((_e1503.x > 0.35f) && (_e1507.y > 0.1f)) && (_e1512.z < 0.05f));
                                            let _e1518 = submat;
                                            if (_e1518 == 7u) {
                                                {
                                                    let _e1521 = flags;
                                                    if ((_e1521 & kFlagSlot1_) != 0u) {
                                                        let _e1527 = t1_;
                                                        local_66 = mix(vec3(1f), _e1527.xyz, vec3(0.25f));
                                                    } else {
                                                        local_66 = vec3(1f);
                                                    }
                                                    let _e1535 = local_66;
                                                    lens_tex_1 = _e1535;
                                                    let _e1537 = is_red_1;
                                                    if _e1537 {
                                                        local_68 = vec3<f32>(0.92f, 0.1f, 0.07f);
                                                    } else {
                                                        let _e1542 = is_amber_1;
                                                        if _e1542 {
                                                            local_67 = vec3<f32>(0.95f, 0.54f, 0.09f);
                                                        } else {
                                                            local_67 = vec3<f32>(0.88f, 0.9f, 0.93f);
                                                        }
                                                        let _e1552 = local_67;
                                                        local_68 = _e1552;
                                                    }
                                                    let _e1554 = local_68;
                                                    trans_1 = _e1554;
                                                    let _e1556 = trans_1;
                                                    let _e1557 = lens_tex_1;
                                                    trans_1 = clamp((_e1556 * _e1557), vec3(0.03f), vec3(1f));
                                                    let _e1564 = trans_1;
                                                    out_color = vec4<f32>(_e1564.x, _e1564.y, _e1564.z, 1f);
                                                    return;
                                                }
                                            }
                                            let _e1570 = draw_tint;
                                            base = _e1570.xyz;
                                            let _e1572 = is_red_1;
                                            if _e1572 {
                                                local_70 = 0.06f;
                                            } else {
                                                let _e1574 = is_amber_1;
                                                if _e1574 {
                                                    local_69 = 0.05f;
                                                } else {
                                                    local_69 = 0.08f;
                                                }
                                                let _e1578 = local_69;
                                                local_70 = _e1578;
                                            }
                                            let _e1580 = local_70;
                                            reflectivity = _e1580;
                                            gloss = 0.98f;
                                            let _e1582 = is_red_1;
                                            if _e1582 {
                                                local_72 = 0.65f;
                                            } else {
                                                let _e1584 = is_amber_1;
                                                if _e1584 {
                                                    local_71 = 0.45f;
                                                } else {
                                                    local_71 = 0.16f;
                                                }
                                                let _e1588 = local_71;
                                                local_72 = _e1588;
                                            }
                                            let _e1590 = local_72;
                                            alpha_2 = _e1590;
                                        }
                                    } else {
                                        {
                                            let _e1591 = submat;
                                            is_windshield = (_e1591 == 20u);
                                            let _e1595 = flags;
                                            if ((_e1595 & kFlagInstanced) == 0u) {
                                                let _e1599 = frame;
                                                local_73 = clamp(_e1599.paint_finish.w, 0f, 1f);
                                            } else {
                                                local_73 = 0f;
                                            }
                                            let _e1607 = local_73;
                                            raw_wtint = _e1607;
                                            let _e1609 = is_windshield;
                                            if _e1609 {
                                                let _e1610 = raw_wtint;
                                                local_74 = (_e1610 * 0.15f);
                                            } else {
                                                let _e1613 = raw_wtint;
                                                local_74 = _e1613;
                                            }
                                            let _e1615 = local_74;
                                            wtint = _e1615;
                                            let _e1625 = wtint;
                                            base = mix(vec3<f32>(0f, 0.01f, 0.0072f), vec3<f32>(0.001f, 0.003f, 0.0025f), vec3(_e1625));
                                            reflectivity = 0.047f;
                                            gloss = 0.97f;
                                            let _e1630 = is_windshield;
                                            if _e1630 {
                                                let _e1633 = raw_wtint;
                                                local_75 = mix(0.14f, 0.22f, _e1633);
                                            } else {
                                                let _e1637 = wtint;
                                                local_75 = mix(0.29f, 0.88f, _e1637);
                                            }
                                            let _e1640 = local_75;
                                            alpha_2 = _e1640;
                                            let _e1641 = flags;
                                            if ((_e1641 & kFlagLampEmissive) != 0u) {
                                                {
                                                    let _e1645 = draw_tint;
                                                    emissive = _e1645.xyz;
                                                }
                                            }
                                            let _e1647 = flags;
                                            let _e1651 = submat;
                                            if (((_e1647 & kFlagInstanced) == 0u) && (_e1651 != 9u)) {
                                                {
                                                    let _e1657 = submat;
                                                    if (_e1657 == 20u) {
                                                        {
                                                            let _e1660 = frame;
                                                            let _e1665 = frame;
                                                            win_dmg = max(_e1660.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1665.damage_zones.x));
                                                        }
                                                    } else {
                                                        let _e1670 = submat;
                                                        if (_e1670 == 21u) {
                                                            {
                                                                let _e1675 = frame;
                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1675.damage_zones.y);
                                                            }
                                                        } else {
                                                            let _e1679 = submat;
                                                            if (_e1679 == 22u) {
                                                                {
                                                                    let _e1684 = frame;
                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1684.damage_zones.z);
                                                                }
                                                            } else {
                                                                let _e1688 = submat;
                                                                if (_e1688 == 23u) {
                                                                    {
                                                                        let _e1693 = frame;
                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1693.damage_zones.w);
                                                                    }
                                                                } else {
                                                                    let _e1697 = v_uv0_1;
                                                                    if (_e1697.x < 0.5f) {
                                                                        {
                                                                            let _e1701 = frame;
                                                                            let _e1706 = frame;
                                                                            win_dmg = max(_e1701.damage_dirt.z, smoothstep(0.25f, 0.92f, _e1706.damage_zones.x));
                                                                        }
                                                                    } else {
                                                                        let _e1711 = v_local_pos_1;
                                                                        let _e1715 = v_local_pos_1;
                                                                        if ((_e1711.z > 0.55f) && (abs(_e1715.x) < 0.65f)) {
                                                                            {
                                                                                let _e1723 = frame;
                                                                                win_dmg = smoothstep(0.22f, 0.92f, _e1723.damage_zones.y);
                                                                            }
                                                                        } else {
                                                                            let _e1727 = v_local_pos_1;
                                                                            if (_e1727.x < -0.4f) {
                                                                                {
                                                                                    let _e1734 = frame;
                                                                                    win_dmg = smoothstep(0.22f, 0.92f, _e1734.damage_zones.z);
                                                                                }
                                                                            } else {
                                                                                let _e1738 = v_local_pos_1;
                                                                                if (_e1738.x > 0.4f) {
                                                                                    {
                                                                                        let _e1744 = frame;
                                                                                        win_dmg = smoothstep(0.22f, 0.92f, _e1744.damage_zones.w);
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    let _e1748 = win_dmg;
                                                    if (_e1748 > 0.04f) {
                                                        {
                                                            let _e1751 = v_uv0_1;
                                                            guv = clamp(_e1751, vec2(0.002f), vec2(0.998f));
                                                            let _e1758 = guv;
                                                            let _e1759 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1758);
                                                            gt = _e1759;
                                                            let _e1761 = submat;
                                                            let _e1764 = submat;
                                                            let _e1768 = submat;
                                                            let _e1772 = guv;
                                                            tempered = ((((_e1761 == 21u) || (_e1764 == 22u)) || (_e1768 == 23u)) || (_e1772.x >= 0.5f));
                                                            let _e1778 = tempered;
                                                            let _e1779 = win_dmg;
                                                            let _e1783 = gt;
                                                            if ((_e1778 && (_e1779 > 0.72f)) && (_e1783.w < 0.5f)) {
                                                                {
                                                                    discard;
                                                                }
                                                            }
                                                            let _e1788 = gt;
                                                            let _e1790 = gt;
                                                            let _e1792 = gt;
                                                            crack_rgb = max(_e1788.x, max(_e1790.y, _e1792.z));
                                                            let _e1797 = tempered;
                                                            let _e1798 = win_dmg;
                                                            if (_e1797 && (_e1798 <= 0.72f)) {
                                                                {
                                                                    let _e1802 = guv;
                                                                    let _e1813 = guv;
                                                                    spider_uv = vec2<f32>(clamp((((_e1802.x - 0.5f) * 0.96f) + 0.02f), 0.004f, 0.496f), _e1813.y);
                                                                    let _e1817 = spider_uv;
                                                                    let _e1818 = textureSample(shared_glass_crack_tex, shared_glass_crack_smp, _e1817);
                                                                    sp = _e1818.xyz;
                                                                    let _e1821 = crack_rgb;
                                                                    let _e1822 = sp;
                                                                    let _e1824 = sp;
                                                                    let _e1826 = sp;
                                                                    crack_rgb = max(_e1821, max(_e1822.x, max(_e1824.y, _e1826.z)));
                                                                }
                                                            }
                                                            let _e1833 = win_dmg;
                                                            dmg_vis = smoothstep(0.04f, 0.85f, _e1833);
                                                            let _e1838 = dmg_vis;
                                                            let _e1841 = crack_rgb;
                                                            let _e1843 = dmg_vis;
                                                            vein = (smoothstep(mix(0.3f, 0.08f, _e1838), 0.6f, _e1841) * _e1843);
                                                            let _e1846 = vein;
                                                            glass_crack_vein = _e1846;
                                                            let _e1847 = base;
                                                            let _e1852 = vein;
                                                            base = mix(_e1847, vec3<f32>(0.46f, 0.54f, 0.52f), vec3((_e1852 * 0.7f)));
                                                            let _e1857 = alpha_2;
                                                            let _e1858 = vein;
                                                            alpha_2 = clamp((_e1857 + (_e1858 * 0.36f)), 0f, 0.88f);
                                                            let _e1865 = gloss;
                                                            let _e1867 = vein;
                                                            gloss = mix(_e1865, 0.3f, _e1867);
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
                        let _e1869 = kAllowOpaqueMats;
                        let _e1870 = klass;
                        if (_e1869 && (_e1870 == kLamp)) {
                            {
                                let _e1873 = flags;
                                if ((_e1873 & kFlagSlot1_) != 0u) {
                                    let _e1877 = t1_;
                                    local_76 = _e1877.xyz;
                                } else {
                                    let _e1879 = t0_;
                                    local_76 = _e1879.xyz;
                                }
                                let _e1882 = local_76;
                                base = _e1882;
                                reflectivity = 0.3f;
                                gloss = 0.85f;
                                metal = 0.5f;
                                let _e1888 = kIsInstPass;
                                let _e1890 = flags;
                                if (!(_e1888) && ((_e1890 & kFlagInstanced) == 0u)) {
                                    {
                                        let _e1895 = v_local_pos_1;
                                        is_front = (_e1895.z < 0f);
                                        let _e1900 = v_local_pos_1;
                                        is_left = (_e1900.x < 0f);
                                        let _e1905 = is_front;
                                        if _e1905 {
                                            let _e1906 = is_left;
                                            if _e1906 {
                                                let _e1907 = frame;
                                                local_77 = _e1907.damage_corners.x;
                                            } else {
                                                let _e1910 = frame;
                                                local_77 = _e1910.damage_corners.y;
                                            }
                                            let _e1914 = local_77;
                                            local_79 = _e1914;
                                        } else {
                                            let _e1915 = is_left;
                                            if _e1915 {
                                                let _e1916 = frame;
                                                local_78 = _e1916.damage_corners.z;
                                            } else {
                                                let _e1919 = frame;
                                                local_78 = _e1919.damage_corners.w;
                                            }
                                            let _e1923 = local_78;
                                            local_79 = _e1923;
                                        }
                                        let _e1925 = local_79;
                                        corner_dmg = _e1925;
                                        let _e1927 = corner_dmg;
                                        let _e1930 = frame;
                                        if ((_e1927 <= 0.001f) && (_e1930.damage_dirt.w > 0.01f)) {
                                            {
                                                let _e1938 = v_local_pos_1;
                                                let _e1942 = frame;
                                                lf = (smoothstep(0.55f, 1.75f, -(_e1938.z)) * _e1942.damage_zones.x);
                                                let _e1949 = v_local_pos_1;
                                                let _e1952 = frame;
                                                lr = (smoothstep(0.55f, 1.75f, _e1949.z) * _e1952.damage_zones.y);
                                                let _e1959 = v_local_pos_1;
                                                let _e1963 = frame;
                                                ll = (smoothstep(0.35f, 0.88f, -(_e1959.x)) * _e1963.damage_zones.z);
                                                let _e1970 = v_local_pos_1;
                                                let _e1973 = frame;
                                                lri = (smoothstep(0.35f, 0.88f, _e1970.x) * _e1973.damage_zones.w);
                                                let _e1978 = lf;
                                                let _e1979 = lr;
                                                let _e1983 = ll;
                                                let _e1984 = lri;
                                                let _e1992 = frame;
                                                corner_dmg = (clamp(((max(_e1978, _e1979) * 0.72f) + (max(_e1983, _e1984) * 0.35f)), 0f, 1f) * _e1992.damage_dirt.w);
                                            }
                                        }
                                        let _e1996 = corner_dmg;
                                        if (_e1996 >= 0.45f) {
                                            {
                                                let _e2001 = corner_dmg;
                                                shatter = smoothstep(0.45f, 0.78f, _e2001);
                                                lamp_alive = 0f;
                                                let _e2005 = base;
                                                let _e2008 = shatter;
                                                base = (_e2005 * mix(0.55f, 0.25f, _e2008));
                                                let _e2011 = gloss;
                                                let _e2014 = shatter;
                                                gloss = (_e2011 * mix(0.45f, 0.18f, _e2014));
                                            }
                                        } else {
                                            let _e2017 = corner_dmg;
                                            if (_e2017 > 0.22f) {
                                                {
                                                    let _e2024 = corner_dmg;
                                                    lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e2024));
                                                }
                                            }
                                        }
                                    }
                                }
                                let _e2027 = flags;
                                if ((_e2027 & kFlagLampEmissive) != 0u) {
                                    {
                                        let _e2031 = base;
                                        let _e2033 = base;
                                        let _e2035 = base;
                                        peak = max(_e2031.x, max(_e2033.y, _e2035.z));
                                        let _e2044 = peak;
                                        lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e2044));
                                        let _e2050 = nv;
                                        ang = (0.65f + (0.35f * pow(_e2050, 0.85f)));
                                        let _e2056 = draw_tint;
                                        let _e2058 = lens_detail;
                                        let _e2060 = ang;
                                        if kLinearOut {
                                            local_80 = 1.85f;
                                        } else {
                                            local_80 = 0.95f;
                                        }
                                        let _e2065 = local_80;
                                        let _e2067 = lamp_alive;
                                        emissive = ((((_e2056.xyz * _e2058) * _e2060) * _e2065) * _e2067);
                                    }
                                }
                            }
                        } else {
                            let _e2069 = kAllowOpaqueMats;
                            let _e2070 = klass;
                            let _e2072 = kAllowFullSpecial;
                            let _e2073 = klass;
                            if (_e2069 && ((_e2070 == kInterior) || (_e2072 && (_e2073 == kGauge)))) {
                                {
                                    let _e2078 = flags;
                                    let _e2082 = flags;
                                    let _e2087 = t1_;
                                    if ((((_e2078 & kFlagCutout) != 0u) && ((_e2082 & kFlagSlot1_) != 0u)) && (_e2087.w < 0.5f)) {
                                        discard;
                                    }
                                    let _e2092 = flags;
                                    if ((_e2092 & kFlagSlot1_) != 0u) {
                                        let _e2096 = t1_;
                                        local_81 = _e2096.xyz;
                                    } else {
                                        let _e2098 = t0_;
                                        local_81 = _e2098.xyz;
                                    }
                                    let _e2101 = local_81;
                                    base = _e2101;
                                    let _e2102 = frame;
                                    head_amt = clamp(_e2102.cockpit_mfd_ext.w, 0f, 1f);
                                    let _e2109 = frame;
                                    gauge_scale = clamp((_e2109.paint_shader_d.w / 3f), 0f, 3f);
                                    let _e2118 = kAllowFullSpecial;
                                    let _e2119 = submat;
                                    if (_e2118 && (_e2119 == 15u)) {
                                        {
                                            let _e2127 = base;
                                            base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e2127, vec3(0.25f));
                                            let _e2131 = flags;
                                            if ((_e2131 & kFlagLampEmissive) != 0u) {
                                                let _e2135 = draw_tint;
                                                let _e2137 = draw_tint;
                                                let _e2139 = draw_tint;
                                                local_82 = (max(_e2135.x, max(_e2137.y, _e2139.z)) * 0.35f);
                                            } else {
                                                let _e2145 = head_amt;
                                                let _e2146 = gauge_scale;
                                                local_82 = (_e2145 * _e2146);
                                            }
                                            let _e2149 = local_82;
                                            needle_emit = _e2149;
                                            let _e2155 = needle_emit;
                                            if kLinearOut {
                                                local_83 = 0.85f;
                                            } else {
                                                local_83 = 0.65f;
                                            }
                                            let _e2160 = local_83;
                                            emissive = ((vec3<f32>(0.95f, 0.18f, 0.04f) * _e2155) * _e2160);
                                            gloss = 0.35f;
                                        }
                                    } else {
                                        let _e2163 = kAllowFullSpecial;
                                        let _e2164 = submat;
                                        if (_e2163 && (_e2164 == 16u)) {
                                            {
                                                let _e2168 = draw;
                                                let _e2173 = draw;
                                                if ((_e2168.uv1_.y > 0.01f) && (_e2173.uv1_.w > 0.01f)) {
                                                    let _e2179 = v_local_pos_1;
                                                    let _e2181 = draw;
                                                    let _e2185 = draw;
                                                    local_84 = clamp(((_e2179.xy - _e2181.uv1_.xz) * _e2185.uv1_.yw), vec2(0f), vec2(1f));
                                                } else {
                                                    let _e2194 = v_uv0_1;
                                                    local_84 = clamp(_e2194, vec2(0f), vec2(1f));
                                                }
                                                let _e2201 = local_84;
                                                muv_2 = _e2201;
                                                let _e2203 = muv_2;
                                                let _e2204 = eval_cockpit_mfd(_e2203);
                                                mfd_lit = _e2204;
                                                let _e2210 = mfd_lit;
                                                base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2210 * 0.15f));
                                                if kLinearOut {
                                                    local_85 = 0.72f;
                                                } else {
                                                    local_85 = 0.65f;
                                                }
                                                let _e2217 = local_85;
                                                mfd_gain = _e2217;
                                                let _e2219 = mfd_lit;
                                                let _e2220 = mfd_gain;
                                                emissive = (_e2219 * _e2220);
                                                gloss = 0.88f;
                                                reflectivity = 0.06f;
                                            }
                                        } else {
                                            let _e2224 = kAllowFullSpecial;
                                            let _e2225 = submat;
                                            if (_e2224 && (_e2225 == 17u)) {
                                                {
                                                    let _e2229 = flags;
                                                    if ((_e2229 & kFlagNoSlot0_) == 0u) {
                                                        let _e2233 = t0_;
                                                        local_86 = (_e2233.xyz * 0.35f);
                                                    } else {
                                                        local_86 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                    }
                                                    let _e2242 = local_86;
                                                    dial_bg = _e2242;
                                                    let _e2244 = flags;
                                                    if ((_e2244 & kFlagSlot1_) != 0u) {
                                                        let _e2248 = t1_;
                                                        local_87 = _e2248.xyz;
                                                    } else {
                                                        local_87 = vec3(0f);
                                                    }
                                                    let _e2253 = local_87;
                                                    mark = _e2253;
                                                    let _e2255 = dial_bg;
                                                    let _e2256 = mark;
                                                    base = max(_e2255, (_e2256 * 0.58f));
                                                    let _e2260 = flags;
                                                    if ((_e2260 & kFlagLampEmissive) != 0u) {
                                                        let _e2264 = draw_tint;
                                                        let _e2266 = draw_tint;
                                                        let _e2268 = draw_tint;
                                                        local_88 = (max(_e2264.x, max(_e2266.y, _e2268.z)) * 0.38f);
                                                    } else {
                                                        let _e2274 = head_amt;
                                                        let _e2275 = gauge_scale;
                                                        local_88 = (_e2274 * _e2275);
                                                    }
                                                    let _e2278 = local_88;
                                                    dial_emit = _e2278;
                                                    let _e2280 = mark;
                                                    let _e2281 = dial_emit;
                                                    if kLinearOut {
                                                        local_89 = 1.15f;
                                                    } else {
                                                        local_89 = 0.9f;
                                                    }
                                                    let _e2286 = local_89;
                                                    emissive = ((_e2280 * _e2281) * _e2286);
                                                    gloss = 0.32f;
                                                }
                                            } else {
                                                let _e2289 = kAllowFullSpecial;
                                                let _e2291 = klass;
                                                if (!(_e2289) || (_e2291 == kInterior)) {
                                                    {
                                                        let _e2294 = flags;
                                                        if ((_e2294 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2298 = t1_;
                                                                let _e2300 = draw_tint;
                                                                base = (_e2298.xyz * _e2300.xyz);
                                                            }
                                                        } else {
                                                            {
                                                                let _e2303 = submat;
                                                                if (_e2303 == 5u) {
                                                                    local_90 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                                } else {
                                                                    local_90 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                                }
                                                                let _e2315 = local_90;
                                                                fallback_col = _e2315;
                                                                let _e2317 = fallback_col;
                                                                let _e2318 = draw_tint;
                                                                base = (_e2317 * _e2318.xyz);
                                                            }
                                                        }
                                                        let _e2321 = submat;
                                                        if (_e2321 == 5u) {
                                                            {
                                                                metal = 0.6f;
                                                                gloss = 0.65f;
                                                                reflectivity = 0.22f;
                                                            }
                                                        } else {
                                                            let _e2327 = submat;
                                                            if (_e2327 == 19u) {
                                                                {
                                                                    gloss = 0.72f;
                                                                    reflectivity = 0.06f;
                                                                }
                                                            } else {
                                                                {
                                                                    gloss = 0.22f;
                                                                }
                                                            }
                                                        }
                                                    }
                                                } else {
                                                    {
                                                        let _e2333 = flags;
                                                        if ((_e2333 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2339 = t1_;
                                                                surround_a = smoothstep(0.15f, 0.55f, _e2339.w);
                                                                let _e2345 = t1_;
                                                                let _e2347 = t1_;
                                                                let _e2355 = t1_;
                                                                let _e2361 = t1_;
                                                                mint_excess = ((smoothstep(0.04f, 0.16f, (_e2345.y - (_e2347.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2355.y)) * smoothstep(0.08f, 0.22f, _e2361.z));
                                                                let _e2366 = surround_a;
                                                                let _e2368 = mint_excess;
                                                                keep_dial = (_e2366 * (1f - (_e2368 * 0.94f)));
                                                                let _e2378 = base;
                                                                let _e2379 = keep_dial;
                                                                base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2378, vec3(_e2379));
                                                                let _e2382 = flags;
                                                                if ((_e2382 & kFlagLampEmissive) != 0u) {
                                                                    {
                                                                        let _e2386 = base;
                                                                        let _e2387 = draw_tint;
                                                                        let _e2390 = keep_dial;
                                                                        emissive = ((_e2386 * _e2387.xyz) * _e2390);
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            let _e2392 = flags;
                                                            if ((_e2392 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2396 = base;
                                                                    let _e2397 = draw_tint;
                                                                    emissive = (_e2396 * _e2397.xyz);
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
                                let _e2401 = kAllowOpaqueMats;
                                let _e2402 = klass;
                                if (_e2401 && (_e2402 == kTyre)) {
                                    {
                                        let _e2405 = flags;
                                        if ((_e2405 & kFlagSlot1_) != 0u) {
                                            let _e2409 = t1_;
                                            local_91 = _e2409.xyz;
                                        } else {
                                            local_91 = vec3(0.035f);
                                        }
                                        let _e2414 = local_91;
                                        base = _e2414;
                                        let _e2415 = kIsInstPass;
                                        let _e2417 = flags;
                                        let _e2422 = frame;
                                        if ((!(_e2415) && ((_e2417 & kFlagInstanced) == 0u)) && (_e2422.damage_dirt.y > 0.01f)) {
                                            {
                                                let _e2428 = kIsPlayerDrive;
                                                if _e2428 {
                                                    let _e2431 = v_local_pos_1;
                                                    let _e2435 = v_local_pos_1;
                                                    let _e2442 = v_local_pos_1;
                                                    local_92 = (0.5f + ((0.5f * sin(((_e2431.y * 34f) + (_e2435.z * 29f)))) * cos((_e2442.x * 23f))));
                                                } else {
                                                    let _e2449 = v_local_pos_1;
                                                    let _e2453 = v_local_pos_1;
                                                    let _e2457 = v_local_pos_1;
                                                    let _e2464 = fbm(((_e2449.yz * 18f) + vec2<f32>((_e2453.x * 14f), (-(_e2457.x) * 11f))));
                                                    local_92 = _e2464;
                                                }
                                                let _e2466 = local_92;
                                                mud_n = _e2466;
                                                let _e2468 = frame;
                                                let _e2473 = mud_n;
                                                mud = clamp((_e2468.damage_dirt.y * (0.55f + (0.65f * _e2473))), 0f, 0.88f);
                                                let _e2481 = base;
                                                let _e2486 = mud;
                                                base = mix(_e2481, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2486));
                                            }
                                        }
                                        reflectivity = 0.035f;
                                        gloss = 0.18f;
                                    }
                                } else {
                                    let _e2491 = kAllowOpaqueMats;
                                    let _e2492 = kIsGlassBlend;
                                    let _e2494 = klass;
                                    if ((_e2491 || _e2492) && (_e2494 == kRim)) {
                                        {
                                            let _e2497 = submat;
                                            if (_e2497 == 1u) {
                                                local_96 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                            } else {
                                                let _e2504 = submat;
                                                if (_e2504 == 2u) {
                                                    local_95 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                                } else {
                                                    let _e2511 = submat;
                                                    let _e2514 = submat;
                                                    if ((_e2511 == 3u) || (_e2514 == 13u)) {
                                                        local_94 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                    } else {
                                                        let _e2522 = submat;
                                                        if (_e2522 == 4u) {
                                                            local_93 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                        } else {
                                                            local_93 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                        }
                                                        let _e2534 = local_93;
                                                        local_94 = _e2534;
                                                    }
                                                    let _e2536 = local_94;
                                                    local_95 = _e2536;
                                                }
                                                let _e2538 = local_95;
                                                local_96 = _e2538;
                                            }
                                            let _e2540 = local_96;
                                            rim_default = _e2540;
                                            let _e2542 = kIsInstPass;
                                            let _e2544 = frame;
                                            let _e2550 = flags;
                                            if ((!(_e2542) && (_e2544.rim_shader.w > 0.5f)) && ((_e2550 & kFlagInstanced) == 0u)) {
                                                let _e2555 = frame;
                                                local_97 = _e2555.rim_tint_dirt.xyz;
                                            } else {
                                                local_97 = vec3(1f);
                                            }
                                            let _e2561 = local_97;
                                            rim_xml_tint = _e2561;
                                            let _e2563 = submat;
                                            let _e2566 = submat;
                                            let _e2570 = submat;
                                            if (((_e2563 == 2u) || (_e2566 == 3u)) || (_e2570 == 13u)) {
                                                let _e2574 = rim_default;
                                                local_98 = _e2574;
                                            } else {
                                                let _e2575 = rim_default;
                                                let _e2576 = draw_tint;
                                                let _e2579 = rim_xml_tint;
                                                local_98 = ((_e2575 * _e2576.xyz) * _e2579);
                                            }
                                            let _e2582 = local_98;
                                            rim_paint = _e2582;
                                            let _e2584 = draw;
                                            wblur = clamp(_e2584.params.w, 0f, 1f);
                                            let _e2591 = flags;
                                            if ((_e2591 & kFlagBlurRim) != 0u) {
                                                {
                                                    let _e2597 = wblur;
                                                    blur_vis = smoothstep(0.05f, 0.55f, _e2597);
                                                    let _e2600 = blur_vis;
                                                    if (_e2600 <= 0.004f) {
                                                        discard;
                                                    }
                                                    let _e2603 = flags;
                                                    if ((_e2603 & kFlagSlot1_) != 0u) {
                                                        let _e2607 = t1_;
                                                        local_99 = _e2607;
                                                    } else {
                                                        let _e2608 = t0_;
                                                        local_99 = _e2608;
                                                    }
                                                    let _e2610 = local_99;
                                                    btex = _e2610;
                                                    let _e2612 = rim_paint;
                                                    let _e2613 = btex;
                                                    let _e2615 = draw_tint;
                                                    let _e2618 = rim_xml_tint;
                                                    base = mix(_e2612, ((_e2613.xyz * _e2615.xyz) * _e2618), vec3(0.85f));
                                                    let _e2623 = btex;
                                                    let _e2625 = blur_vis;
                                                    alpha_2 = clamp((_e2623.w * _e2625), 0f, 1f);
                                                    let _e2630 = alpha_2;
                                                    if (_e2630 <= 0.01f) {
                                                        discard;
                                                    }
                                                }
                                            } else {
                                                let _e2633 = kAllowOpaqueMats;
                                                if _e2633 {
                                                    {
                                                        let _e2634 = flags;
                                                        let _e2638 = wblur;
                                                        if (((_e2634 & kFlagHasBlurMesh) != 0u) && (_e2638 > 0.45f)) {
                                                            {
                                                                let _e2644 = wblur;
                                                                fade_out = smoothstep(0.45f, 0.85f, _e2644);
                                                                let _e2647 = fade_out;
                                                                let _e2650 = ign_shadow();
                                                                let _e2651 = fade_out;
                                                                if ((_e2647 >= 0.99f) || (_e2650 < _e2651)) {
                                                                    discard;
                                                                }
                                                            }
                                                        }
                                                        let _e2654 = flags;
                                                        if ((_e2654 & kFlagNoSlot0_) == 0u) {
                                                            {
                                                                let _e2658 = rim_paint;
                                                                let _e2659 = t0_;
                                                                let _e2661 = t0_;
                                                                base = mix(_e2658, _e2659.xyz, vec3(_e2661.w));
                                                            }
                                                        } else {
                                                            {
                                                                let _e2665 = rim_paint;
                                                                base = _e2665;
                                                            }
                                                        }
                                                        let _e2667 = kIsInstPass;
                                                        let _e2670 = flags;
                                                        let _e2675 = wblur;
                                                        let _e2679 = flags;
                                                        if ((((!(kMobileFast) && !(_e2667)) && ((_e2670 & kFlagHasBlurMesh) == 0u)) && (_e2675 > 0.01f)) && ((_e2679 & kFlagNoSlot0_) == 0u)) {
                                                            {
                                                                let _e2684 = v_uv0_1;
                                                                duv_1 = (_e2684 - vec2(0.5f));
                                                                let _e2689 = base;
                                                                acc = _e2689;
                                                                let _e2691 = wblur;
                                                                span = (_e2691 * 0.52f);
                                                                loop {
                                                                    let _e2698 = k_1;
                                                                    if !((_e2698 <= 3i)) {
                                                                        break;
                                                                    }
                                                                    {
                                                                        let _e2705 = k_1;
                                                                        if (_e2705 == 0i) {
                                                                            continue;
                                                                        }
                                                                        let _e2708 = k_1;
                                                                        let _e2710 = span;
                                                                        a_1 = (f32(_e2708) * (_e2710 / 3f));
                                                                        let _e2715 = a_1;
                                                                        ca = cos(_e2715);
                                                                        let _e2718 = a_1;
                                                                        sa = sin(_e2718);
                                                                        let _e2723 = ca;
                                                                        let _e2724 = duv_1;
                                                                        let _e2727 = sa;
                                                                        let _e2728 = duv_1;
                                                                        let _e2732 = sa;
                                                                        let _e2733 = duv_1;
                                                                        let _e2736 = ca;
                                                                        let _e2737 = duv_1;
                                                                        ruv = (vec2(0.5f) + vec2<f32>(((_e2723 * _e2724.x) - (_e2727 * _e2728.y)), ((_e2732 * _e2733.x) + (_e2736 * _e2737.y))));
                                                                        let _e2744 = ruv;
                                                                        let _e2745 = textureSample(slot0_tex, slot0_smp, _e2744);
                                                                        s0_1 = _e2745;
                                                                        let _e2747 = acc;
                                                                        let _e2748 = rim_paint;
                                                                        let _e2749 = s0_1;
                                                                        let _e2751 = s0_1;
                                                                        acc = (_e2747 + mix(_e2748, _e2749.xyz, vec3(_e2751.w)));
                                                                    }
                                                                    continuing {
                                                                        let _e2702 = k_1;
                                                                        k_1 = (_e2702 + 1i);
                                                                    }
                                                                }
                                                                let _e2756 = base;
                                                                let _e2757 = acc;
                                                                let _e2761 = wblur;
                                                                base = mix(_e2756, (_e2757 / vec3(7f)), vec3((_e2761 * 0.92f)));
                                                                let _e2766 = base;
                                                                let _e2767 = base;
                                                                let _e2776 = wblur;
                                                                base = mix(_e2766, (vec3(dot(_e2767, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2776 * 0.22f)));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2781 = submat;
                                            if (_e2781 == 1u) {
                                                {
                                                    metal = 0.94f;
                                                    gloss = 0.96f;
                                                    reflectivity = 0.72f;
                                                }
                                            } else {
                                                let _e2787 = submat;
                                                if (_e2787 == 2u) {
                                                    {
                                                        metal = 0.12f;
                                                        gloss = 0.22f;
                                                        reflectivity = 0.03f;
                                                    }
                                                } else {
                                                    let _e2793 = submat;
                                                    let _e2796 = submat;
                                                    if ((_e2793 == 3u) || (_e2796 == 13u)) {
                                                        {
                                                            metal = 0.65f;
                                                            gloss = 0.52f;
                                                            reflectivity = 0.24f;
                                                        }
                                                    } else {
                                                        let _e2803 = submat;
                                                        if (_e2803 == 4u) {
                                                            {
                                                                metal = 0.72f;
                                                                gloss = 0.7f;
                                                                reflectivity = 0.35f;
                                                            }
                                                        } else {
                                                            {
                                                                let _e2811 = wblur;
                                                                gloss = mix(0.8f, 0.9f, _e2811);
                                                                metal = 0.66f;
                                                                let _e2814 = kIsInstPass;
                                                                let _e2816 = frame;
                                                                let _e2822 = flags;
                                                                if ((!(_e2814) && (_e2816.rim_shader.w > 0.5f)) && ((_e2822 & kFlagInstanced) == 0u)) {
                                                                    let _e2828 = frame;
                                                                    let _e2832 = frame;
                                                                    local_100 = clamp(((0.42f * _e2828.rim_shader.y) * _e2832.rim_shader.z), 0.08f, 0.9f);
                                                                } else {
                                                                    local_100 = 0.42f;
                                                                }
                                                                let _e2841 = local_100;
                                                                reflectivity = _e2841;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    } else {
                                        let _e2842 = kAllowOpaqueMats;
                                        let _e2843 = kIsGlassBlend;
                                        let _e2845 = klass;
                                        if ((_e2842 || _e2843) && (_e2845 == kChrome)) {
                                            {
                                                let _e2848 = draw;
                                                wblur_1 = clamp(_e2848.params.w, 0f, 1f);
                                                let _e2855 = flags;
                                                if ((_e2855 & kFlagBlurRim) != 0u) {
                                                    {
                                                        let _e2861 = wblur_1;
                                                        blur_vis_1 = smoothstep(0.05f, 0.55f, _e2861);
                                                        let _e2864 = blur_vis_1;
                                                        if (_e2864 <= 0.004f) {
                                                            discard;
                                                        }
                                                        let _e2867 = flags;
                                                        if ((_e2867 & kFlagSlot1_) != 0u) {
                                                            let _e2871 = t1_;
                                                            local_101 = _e2871;
                                                        } else {
                                                            let _e2872 = t0_;
                                                            local_101 = _e2872;
                                                        }
                                                        let _e2874 = local_101;
                                                        btex_1 = _e2874;
                                                        let _e2880 = btex_1;
                                                        base = mix(vec3<f32>(0.76f, 0.78f, 0.82f), _e2880.xyz, vec3(0.75f));
                                                        let _e2885 = btex_1;
                                                        let _e2887 = blur_vis_1;
                                                        alpha_2 = clamp((_e2885.w * _e2887), 0f, 1f);
                                                        let _e2892 = alpha_2;
                                                        if (_e2892 <= 0.01f) {
                                                            discard;
                                                        }
                                                    }
                                                } else {
                                                    let _e2895 = kAllowOpaqueMats;
                                                    if _e2895 {
                                                        {
                                                            let _e2896 = flags;
                                                            let _e2900 = wblur_1;
                                                            if (((_e2896 & kFlagHasBlurMesh) != 0u) && (_e2900 > 0.45f)) {
                                                                {
                                                                    let _e2906 = wblur_1;
                                                                    fade_out_1 = smoothstep(0.45f, 0.85f, _e2906);
                                                                    let _e2909 = fade_out_1;
                                                                    let _e2912 = ign_shadow();
                                                                    let _e2913 = fade_out_1;
                                                                    if ((_e2909 >= 0.99f) || (_e2912 < _e2913)) {
                                                                        discard;
                                                                    }
                                                                }
                                                            }
                                                            let _e2917 = kIsInstPass;
                                                            let _e2920 = flags;
                                                            let _e2925 = wblur_1;
                                                            let _e2929 = flags;
                                                            if ((((!(kMobileFast) && !(_e2917)) && ((_e2920 & kFlagHasBlurMesh) == 0u)) && (_e2925 > 0.01f)) && ((_e2929 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e2934 = v_uv0_1;
                                                                    duv_2 = (_e2934 - vec2(0.5f));
                                                                    let _e2939 = t0_;
                                                                    acc_1 = _e2939.xyz;
                                                                    let _e2942 = wblur_1;
                                                                    span_1 = (_e2942 * 0.52f);
                                                                    loop {
                                                                        let _e2949 = k_2;
                                                                        if !((_e2949 <= 3i)) {
                                                                            break;
                                                                        }
                                                                        {
                                                                            let _e2956 = k_2;
                                                                            if (_e2956 == 0i) {
                                                                                continue;
                                                                            }
                                                                            let _e2959 = k_2;
                                                                            let _e2961 = span_1;
                                                                            a_2 = (f32(_e2959) * (_e2961 / 3f));
                                                                            let _e2966 = a_2;
                                                                            ca_1 = cos(_e2966);
                                                                            let _e2969 = a_2;
                                                                            sa_1 = sin(_e2969);
                                                                            let _e2974 = ca_1;
                                                                            let _e2975 = duv_2;
                                                                            let _e2978 = sa_1;
                                                                            let _e2979 = duv_2;
                                                                            let _e2983 = sa_1;
                                                                            let _e2984 = duv_2;
                                                                            let _e2987 = ca_1;
                                                                            let _e2988 = duv_2;
                                                                            ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2974 * _e2975.x) - (_e2978 * _e2979.y)), ((_e2983 * _e2984.x) + (_e2987 * _e2988.y))));
                                                                            let _e2995 = acc_1;
                                                                            let _e2996 = ruv_1;
                                                                            let _e2997 = textureSample(slot0_tex, slot0_smp, _e2996);
                                                                            acc_1 = (_e2995 + _e2997.xyz);
                                                                        }
                                                                        continuing {
                                                                            let _e2953 = k_2;
                                                                            k_2 = (_e2953 + 1i);
                                                                        }
                                                                    }
                                                                    let _e3000 = base;
                                                                    let _e3001 = acc_1;
                                                                    let _e3005 = wblur_1;
                                                                    base = mix(_e3000, (_e3001 / vec3(7f)), vec3((_e3005 * 0.88f)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                gloss = 0.96f;
                                                metal = 0.92f;
                                                reflectivity = 0.8f;
                                            }
                                        } else {
                                            let _e3013 = kAllowOpaqueMats;
                                            let _e3014 = klass;
                                            if (_e3013 && (_e3014 == kWorld)) {
                                                {
                                                    let _e3017 = draw_tint;
                                                    base = _e3017.xyz;
                                                    reflectivity = 0.02f;
                                                    gloss = 0.05f;
                                                }
                                            } else {
                                                let _e3021 = kAllowOpaqueMats;
                                                let _e3022 = klass;
                                                if (_e3021 && (_e3022 == kCarbon)) {
                                                    {
                                                        let _e3025 = t0_;
                                                        let _e3027 = flags;
                                                        if ((_e3027 & kFlagSlot1_) != 0u) {
                                                            let _e3031 = t1_;
                                                            local_102 = _e3031.xyz;
                                                        } else {
                                                            local_102 = vec3(1f);
                                                        }
                                                        let _e3036 = local_102;
                                                        base = (_e3025.xyz * _e3036);
                                                        is_clearcoat = true;
                                                        paint_metallic = 0.12f;
                                                        paint_scale = 0.85f;
                                                        reflectivity = 0.06f;
                                                        gloss = 0.88f;
                                                    }
                                                } else {
                                                    let _e3043 = kAllowOpaqueMats;
                                                    let _e3044 = klass;
                                                    if (_e3043 && (_e3044 == kOpaque)) {
                                                        {
                                                            let _e3047 = flags;
                                                            let _e3051 = flags;
                                                            let _e3056 = flags;
                                                            let _e3061 = t0_;
                                                            if (((((_e3047 & kFlagCutout) != 0u) && ((_e3051 & kFlagGrille) == 0u)) && ((_e3056 & kFlagNoSlot0_) == 0u)) && (_e3061.w < 0.5f)) {
                                                                discard;
                                                            }
                                                            let _e3066 = flags;
                                                            if ((_e3066 & kFlagGrille) != 0u) {
                                                                {
                                                                    gloss = 0.25f;
                                                                    reflectivity = 0.04f;
                                                                }
                                                            } else {
                                                                let _e3072 = flags;
                                                                if ((_e3072 & kFlagFlat) != 0u) {
                                                                    {
                                                                        gloss = 0.15f;
                                                                        reflectivity = 0.03f;
                                                                    }
                                                                } else {
                                                                    let _e3078 = submat;
                                                                    if (_e3078 == 18u) {
                                                                        {
                                                                            let _e3081 = flags;
                                                                            if ((_e3081 & kFlagNoSlot0_) == 0u) {
                                                                                let _e3087 = t0_;
                                                                                local_103 = mix(vec3(0.35f), clamp(_e3087.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                            } else {
                                                                                local_103 = vec3(1f);
                                                                            }
                                                                            let _e3100 = local_103;
                                                                            ao = _e3100;
                                                                            let _e3102 = flags;
                                                                            if ((_e3102 & kFlagSlot1_) != 0u) {
                                                                                let _e3110 = t1_;
                                                                                local_104 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3110.xyz * 0.35f), vec3(0.7f));
                                                                            } else {
                                                                                local_104 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                            }
                                                                            let _e3122 = local_104;
                                                                            uc = _e3122;
                                                                            let _e3124 = uc;
                                                                            let _e3125 = ao;
                                                                            base = (_e3124 * _e3125);
                                                                            gloss = 0.1f;
                                                                            reflectivity = 0.02f;
                                                                        }
                                                                    } else {
                                                                        let _e3129 = flags;
                                                                        if ((_e3129 & kFlagNoSlot0_) != 0u) {
                                                                            {
                                                                                base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                gloss = 0.15f;
                                                                                reflectivity = 0.025f;
                                                                            }
                                                                        } else {
                                                                            let _e3139 = t0_;
                                                                            let _e3143 = n_geom;
                                                                            if ((_e3139.w < 0.1f) && (_e3143.y < -0.45f)) {
                                                                                {
                                                                                    let _e3155 = t0_;
                                                                                    base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3155.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e3173 = flags;
            let _e3178 = klass;
            let _e3180 = klass;
            let _e3183 = klass;
            let _e3186 = klass;
            let _e3189 = klass;
            let _e3191 = flags;
            if ((((kCarPassMode == 0i) || (kCarPassMode == 5i)) && ((_e3173 & kFlagInstanced) == 0u)) && (((((_e3178 == kPaint) || (_e3180 == kOpaque)) || (_e3183 == kCarbon)) || (_e3186 == kRim)) || ((_e3189 == kLamp) && ((_e3191 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3200 = v_local_pos_1;
                    let _e3204 = frame;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3200.z)) * _e3204.damage_zones.x);
                    let _e3211 = v_local_pos_1;
                    let _e3214 = frame;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3211.z) * _e3214.damage_zones.y);
                    let _e3221 = v_local_pos_1;
                    let _e3225 = frame;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3221.x)) * _e3225.damage_zones.z);
                    let _e3232 = v_local_pos_1;
                    let _e3235 = frame;
                    x_right = (smoothstep(0.5f, 0.95f, _e3232.x) * _e3235.damage_zones.w);
                    let _e3240 = z_front;
                    let _e3241 = z_rear;
                    let _e3243 = x_left;
                    let _e3244 = x_right;
                    local_dmg = clamp(max(max(_e3240, _e3241), max(_e3243, _e3244)), 0f, 1f);
                    let _e3251 = local_dmg;
                    let _e3254 = frame;
                    if ((_e3251 > 0.02f) && (_e3254.damage_dirt.w > 0.01f)) {
                        {
                            let _e3260 = local_dmg;
                            let _e3261 = frame;
                            dmg_amt = clamp((_e3260 * _e3261.damage_dirt.w), 0f, 1f);
                            let _e3269 = kIsPlayerDrive;
                            if (kMobileFast || _e3269) {
                                local_105 = 0.55f;
                            } else {
                                let _e3274 = v_local_pos_1;
                                let _e3278 = v_local_pos_1;
                                let _e3283 = v_local_pos_1;
                                let _e3288 = fbm(vec2<f32>(((_e3274.z * 7.5f) + (_e3278.x * 3f)), (_e3283.y * 22f)));
                                local_105 = smoothstep(0.48f, 0.84f, _e3288);
                            }
                            let _e3291 = local_105;
                            streak = _e3291;
                            let _e3300 = flags;
                            if ((_e3300 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3304 = v_uv0_1;
                                    let _e3305 = textureSample(damage_map_tex, damage_map_smp, _e3304);
                                    dm = _e3305;
                                    let _e3307 = dm;
                                    let _e3309 = t0_;
                                    alpha_delta = clamp((_e3307.w - _e3309.w), 0f, 1f);
                                    let _e3318 = dm;
                                    let _e3320 = t0_;
                                    let _e3326 = t0_;
                                    let _e3328 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3318.xyz - _e3320.xyz))) * step(0.95f, min(_e3326.w, _e3328.w)));
                                    let _e3334 = alpha_delta;
                                    let _e3335 = opaque_delta;
                                    tex_dmg = max(_e3334, _e3335);
                                    let _e3338 = tex_dmg;
                                    let _e3341 = dmg_amt;
                                    let _e3346 = dmg_amt;
                                    scratch_mask = clamp(((_e3338 * smoothstep(0.02f, 0.55f, _e3341)) * (0.45f + (0.55f * _e3346))), 0f, 0.92f);
                                    let _e3353 = dm;
                                    dm_safe = min(_e3353.xyz, vec3(0.36f));
                                    let _e3369 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3369)));
                                    let _e3374 = dm_safe;
                                    let _e3375 = bare_metal;
                                    let _e3378 = tex_dmg;
                                    dmg_col = mix(_e3374, _e3375, vec3((smoothstep(0.5f, 0.9f, _e3378) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3384 = v_uv0_1;
                                    let _e3387 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3384 * 4f));
                                    dp_4 = _e3387.xyz;
                                    let _e3390 = streak;
                                    let _e3391 = dmg_amt;
                                    scratch_mask = clamp(((_e3390 * _e3391) * 0.65f), 0f, 0.65f);
                                    let _e3402 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3402, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3409 = base;
                            let _e3410 = dmg_col;
                            let _e3411 = scratch_mask;
                            base = mix(_e3409, _e3410, vec3(_e3411));
                            let _e3414 = gloss;
                            let _e3416 = scratch_mask;
                            gloss = mix(_e3414, 0.14f, (_e3416 * 0.85f));
                            let _e3420 = metal;
                            let _e3424 = scratch_mask;
                            metal = mix(_e3420, 0.45f, smoothstep(0.5f, 0.88f, _e3424));
                            let _e3427 = coat_mask;
                            let _e3429 = scratch_mask;
                            coat_mask = (_e3427 * (1f - (_e3429 * 0.92f)));
                        }
                    }
                    let _e3434 = frame;
                    if (_e3434.damage_dirt.x > 0.01f) {
                        {
                            let _e3442 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3442.y));
                            let _e3447 = v_local_pos_1;
                            let _e3451 = v_local_pos_1;
                            let _e3455 = v_local_pos_1;
                            dirt_uv = ((_e3447.xz * 0.75f) + vec2<f32>((_e3451.y * 0.9f), (_e3455.y * 0.6f)));
                            let _e3462 = dirt_uv;
                            let _e3465 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3462 * 2.5f));
                            dpat = _e3465;
                            let _e3467 = frame;
                            has_car_dirt = ((u32((max(_e3467.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u);
                            let _e3484 = has_car_dirt;
                            let _e3485 = flags;
                            let _e3490 = klass;
                            if ((_e3484 && ((_e3485 & kFlagNoSlot0_) == 0u)) && (_e3490 != kRim)) {
                                {
                                    let _e3493 = v_uv0_1;
                                    let _e3494 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3493);
                                    dmsk = _e3494;
                                    let _e3496 = dmsk;
                                    let _e3498 = dmsk;
                                    let _e3500 = dmsk;
                                    m_1 = clamp(max(_e3496.x, max(_e3498.y, _e3500.w)), 0.05f, 1f);
                                    let _e3507 = frame;
                                    let _e3512 = low_mask;
                                    let _e3515 = m_1;
                                    dirt = clamp(((_e3507.damage_dirt.x * mix(0.45f, 1.05f, _e3512)) * _e3515), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3520 = dirt_uv;
                                    let _e3523 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3520 * 1.2f));
                                    dmsk_1 = _e3523;
                                    let _e3525 = dmsk_1;
                                    let _e3527 = dmsk_1;
                                    m_1 = clamp(max(_e3525.x, _e3527.w), 0.15f, 1f);
                                    let _e3533 = frame;
                                    let _e3536 = low_mask;
                                    let _e3542 = m_1;
                                    dirt = clamp(((_e3533.damage_dirt.x * ((_e3536 * 0.85f) + 0.2f)) * _e3542), 0f, 0.88f);
                                }
                            }
                            let _e3551 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3551.xyz * 0.45f), vec3(0.65f));
                            let _e3559 = base;
                            let _e3560 = mud_col;
                            let _e3561 = dirt;
                            base = mix(_e3559, _e3560, vec3(_e3561));
                            let _e3564 = gloss;
                            let _e3566 = dirt;
                            gloss = mix(_e3564, 0.08f, (_e3566 * 0.92f));
                            let _e3570 = metal;
                            let _e3572 = dirt;
                            metal = mix(_e3570, 0f, (_e3572 * 0.95f));
                            let _e3576 = coat_mask;
                            let _e3578 = dirt;
                            coat_mask = (_e3576 * (1f - (_e3578 * 0.95f)));
                        }
                    }
                }
            }
            let _e3585 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3585);
            let _e3588 = klass;
            let _e3590 = klass;
            if ((_e3588 == kInterior) || (_e3590 == kGauge)) {
                let _e3593 = occlusion;
                occlusion = (_e3593 * 0.72f);
            }
            let _e3596 = frame;
            key = normalize(_e3596.key_light.xyz);
            let _e3601 = view;
            let _e3602 = key;
            h_6 = normalize((_e3601 + _e3602));
            let _e3606 = n_6;
            let _e3607 = h_6;
            nh_3 = max(dot(_e3606, _e3607), 0f);
            let _e3612 = n_6;
            let _e3613 = key;
            ndl = max(dot(_e3612, _e3613), 0f);
            let _e3632 = occlusion;
            occ_refl = _e3632;
            let _e3639 = frame;
            if (kDriveMode || (_e3639.drive.w > 0.5f)) {
                {
                    let _e3645 = frame;
                    up_3 = normalize(_e3645.drive.xyz);
                    let _e3649 = frame;
                    if (_e3649.car_sun_color.w >= 0f) {
                        let _e3654 = frame;
                        local_107 = _e3654.car_sun_color.xyz;
                    } else {
                        let _e3657 = frame;
                        if (_e3657.sun_color.w >= 0f) {
                            let _e3662 = frame;
                            local_106 = (_e3662.sun_color.xyz * 0.48f);
                        } else {
                            local_106 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3678 = local_106;
                        local_107 = _e3678;
                    }
                    let _e3680 = local_107;
                    sun_col_1 = _e3680;
                    let _e3682 = frame;
                    if (_e3682.sun_color.w >= 0f) {
                        let _e3687 = frame;
                        local_108 = _e3687.car_light_top.xyz;
                    } else {
                        local_108 = kSkyColour;
                    }
                    let _e3691 = local_108;
                    sky_col = _e3691;
                    let _e3693 = frame;
                    if (_e3693.sun_color.w >= 0f) {
                        let _e3698 = frame;
                        local_109 = _e3698.car_light_bot.xyz;
                    } else {
                        local_109 = kGroundColour;
                    }
                    let _e3702 = local_109;
                    gnd_col_1 = _e3702;
                    let _e3704 = gnd_col_1;
                    if (dot(_e3704, vec3(1f)) < 0.02f) {
                        {
                            let _e3710 = frame;
                            if (_e3710.sun_color.w >= 0f) {
                                let _e3715 = frame;
                                local_110 = _e3715.ground_color.xyz;
                            } else {
                                local_110 = kGroundColour;
                            }
                            let _e3719 = local_110;
                            world_gnd = _e3719;
                            let _e3721 = world_gnd;
                            let _e3724 = sky_col;
                            gnd_col_1 = max((_e3721 * 0.45f), (_e3724 * 0.16f));
                        }
                    }
                    let _e3728 = frame;
                    if (_e3728.sun_color.w >= 0f) {
                        let _e3733 = frame;
                        local_111 = clamp(_e3733.sun_color.w, 0f, 1f);
                    } else {
                        let _e3739 = frame;
                        local_111 = clamp(_e3739.shadow.z, 0f, 1f);
                    }
                    let _e3746 = local_111;
                    shadow_scale = _e3746;
                    let _e3748 = shadow_scale;
                    let _e3751 = ndl;
                    if ((_e3748 > 0.001f) && (_e3751 > 0f)) {
                        let _e3755 = v_position_1;
                        let _e3756 = n_geom;
                        let _e3757 = drive_shadow(_e3755, _e3756);
                        local_112 = _e3757;
                    } else {
                        local_112 = 1f;
                    }
                    let _e3760 = local_112;
                    raw_lit = _e3760;
                    let _e3764 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3764);
                    let _e3769 = raw_lit;
                    let _e3770 = term_w;
                    let _e3772 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3769, _e3770), _e3772);
                    let _e3774 = frame;
                    if (_e3774.sun_color.w >= 0f) {
                        let _e3779 = frame;
                        local_113 = max(_e3779.car_light_top.w, 0.01f);
                    } else {
                        local_113 = 1f;
                    }
                    let _e3786 = local_113;
                    ibl_amb = _e3786;
                    let _e3789 = lit_2;
                    let _e3791 = shadow_scale;
                    let _e3793 = shadow_ambient_tint(((1f - _e3789) * _e3791));
                    sh_amb_tint = _e3793;
                    let _e3795 = sun_col_1;
                    let _e3796 = ndl;
                    let _e3798 = lit_2;
                    let _e3802 = occlusion;
                    let _e3805 = gnd_col_1;
                    let _e3806 = sky_col;
                    let _e3809 = n_6;
                    let _e3810 = up_3;
                    let _e3816 = ibl_amb;
                    let _e3818 = occlusion;
                    let _e3820 = sh_amb_tint;
                    diffuse_light = ((((_e3795 * _e3796) * _e3798) * mix(0.6f, 1f, _e3802)) + (((mix(_e3805, _e3806, vec3((0.5f + (0.5f * dot(_e3809, _e3810))))) * _e3816) * _e3818) * _e3820));
                    if kMobileFast {
                        local_114 = 6i;
                    } else {
                        local_114 = 16i;
                    }
                    let _e3826 = local_114;
                    hl_cap = _e3826;
                    let _e3828 = headlights;
                    let _e3834 = hl_cap;
                    hl_count = min(i32((_e3828.count_night.x + 0.5f)), _e3834);
                    let _e3837 = headlights;
                    hl_night = _e3837.count_night.y;
                    let _e3841 = hl_count;
                    let _e3844 = hl_night;
                    if ((_e3841 > 0i) && (_e3844 > 0.004f)) {
                        {
                            loop {
                                let _e3853 = i_3;
                                let _e3854 = hl_count;
                                if !((_e3853 < _e3854)) {
                                    break;
                                }
                                {
                                    let _e3860 = i_3;
                                    let _e3863 = headlights.beams[_e3860];
                                    origin = _e3863.origin_range.xyz;
                                    let _e3867 = i_3;
                                    let _e3870 = headlights.beams[_e3867];
                                    range = _e3870.origin_range.w;
                                    let _e3874 = v_position_1;
                                    let _e3875 = origin;
                                    to_p = (_e3874 - _e3875);
                                    let _e3878 = to_p;
                                    let _e3879 = to_p;
                                    d2_1 = dot(_e3878, _e3879);
                                    let _e3882 = d2_1;
                                    let _e3883 = range;
                                    let _e3884 = range;
                                    let _e3887 = d2_1;
                                    if ((_e3882 >= (_e3883 * _e3884)) || (_e3887 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3891 = i_3;
                                    let _e3894 = headlights.beams[_e3891];
                                    bdir = _e3894.dir_power.xyz;
                                    let _e3898 = to_p;
                                    let _e3899 = bdir;
                                    if (dot(_e3898, _e3899) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3903 = i_3;
                                    let _e3906 = headlights.beams[_e3903];
                                    let _e3908 = v_position_1;
                                    c_8 = (_e3906.proj * vec4<f32>(_e3908.x, _e3908.y, _e3908.z, 1f));
                                    let _e3916 = c_8;
                                    if (_e3916.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3920 = c_8;
                                    let _e3922 = c_8;
                                    buv = (((_e3920.xy / vec2(_e3922.w)) * 0.5f) + vec2(0.5f));
                                    let _e3932 = buv;
                                    let _e3936 = buv;
                                    let _e3941 = buv;
                                    let _e3946 = buv;
                                    if ((((_e3932.x <= 0f) || (_e3936.x >= 1f)) || (_e3941.y <= 0f)) || (_e3946.y >= 1f)) {
                                        continue;
                                    }
                                    let _e3951 = buv;
                                    let _e3952 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3951);
                                    ck = _e3952;
                                    let _e3954 = ck;
                                    let _e3956 = ck;
                                    let _e3959 = ck;
                                    let _e3962 = ck;
                                    pattern = (max(max(_e3954.x, _e3956.y), _e3959.z) * max(_e3962.w, 0.25f));
                                    let _e3968 = d2_1;
                                    dist = sqrt(_e3968);
                                    let _e3972 = dist;
                                    let _e3973 = range;
                                    att = pow(clamp(f32((1f - (_e3972 / _e3973))), 0f, 1f), 1.45f);
                                    let _e3985 = buv;
                                    let _e3992 = buv;
                                    let _e4000 = buv;
                                    let _e4008 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e3985.x)) * (1f - smoothstep(0.92f, 1f, f32(_e3992.x)))) * smoothstep(0f, 0.08f, f32(_e4000.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4008.y))));
                                    let _e4015 = n_6;
                                    let _e4016 = to_p;
                                    let _e4018 = dist;
                                    facing = max(dot(_e4015, vec3<f32>((-(_e4016) / vec3(_e4018)))), 0f);
                                    let _e4026 = hl_sum;
                                    let _e4027 = i_3;
                                    let _e4030 = headlights.beams[_e4027];
                                    let _e4033 = pattern;
                                    let _e4035 = att;
                                    let _e4037 = edge_1;
                                    let _e4039 = facing;
                                    let _e4041 = i_3;
                                    let _e4044 = headlights.beams[_e4041];
                                    hl_sum = (_e4026 + (((((_e4030.color.xyz * _e4033) * _e4035) * _e4037) * _e4039) * _e4044.dir_power.w));
                                }
                                continuing {
                                    let _e3857 = i_3;
                                    i_3 = (_e3857 + 1i);
                                }
                            }
                            let _e4049 = diffuse_light;
                            let _e4050 = hl_sum;
                            let _e4051 = hl_night;
                            diffuse_light = (_e4049 + ((_e4050 * _e4051) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_115 = 2i;
                    } else {
                        local_115 = 6i;
                    }
                    let _e4059 = local_115;
                    dyn_cap = _e4059;
                    let _e4061 = frame;
                    let _e4068 = dyn_cap;
                    dyn_count = clamp(i32((_e4061.dyn_light_meta.x + 0.5f)), 0i, _e4068);
                    let _e4071 = dyn_count;
                    if (_e4071 > 0i) {
                        {
                            let _e4079 = gloss;
                            std_pow = mix(12f, 220f, _e4079);
                            loop {
                                let _e4084 = i_4;
                                let _e4085 = dyn_count;
                                if !((_e4084 < _e4085)) {
                                    break;
                                }
                                {
                                    let _e4091 = i_4;
                                    let _e4094 = frame.dyn_light_pos[_e4091];
                                    lpos = _e4094.xyz;
                                    let _e4097 = i_4;
                                    let _e4100 = frame.dyn_light_pos[_e4097];
                                    radius_1 = max(_e4100.w, 0.5f);
                                    let _e4105 = lpos;
                                    let _e4106 = v_position_1;
                                    to_l = (_e4105 - _e4106);
                                    let _e4109 = to_l;
                                    let _e4110 = to_l;
                                    d2_2 = dot(_e4109, _e4110);
                                    let _e4113 = radius_1;
                                    let _e4114 = radius_1;
                                    r2_ = (_e4113 * _e4114);
                                    let _e4117 = d2_2;
                                    let _e4118 = r2_;
                                    let _e4120 = d2_2;
                                    if ((_e4117 >= _e4118) || (_e4120 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4124 = d2_2;
                                    dist_1 = sqrt(_e4124);
                                    let _e4127 = to_l;
                                    let _e4128 = dist_1;
                                    L = vec3<f32>((_e4127 / vec3(_e4128)));
                                    let _e4133 = n_6;
                                    let _e4134 = L;
                                    ndl_l = max(dot(_e4133, _e4134), 0f);
                                    let _e4139 = ndl_l;
                                    if (_e4139 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4142 = d2_2;
                                    let _e4143 = r2_;
                                    ratio = f32((_e4142 / _e4143));
                                    let _e4148 = ratio;
                                    let _e4149 = ratio;
                                    win = clamp((1f - (_e4148 * _e4149)), 0f, 1f);
                                    let _e4156 = win;
                                    let _e4157 = win;
                                    let _e4161 = d2_2;
                                    att_1 = ((_e4156 * _e4157) / f32((1f + (0.28f * _e4161))));
                                    let _e4167 = i_4;
                                    let _e4170 = frame.dyn_light_col[_e4167];
                                    let _e4172 = att_1;
                                    lcol = (_e4170.xyz * _e4172);
                                    let _e4175 = i_4;
                                    let _e4178 = frame.dyn_light_col[_e4175];
                                    spec_s = max(_e4178.w, 0f);
                                    let _e4183 = dyn_diff;
                                    let _e4184 = lcol;
                                    let _e4185 = ndl_l;
                                    dyn_diff = (_e4183 + (_e4184 * _e4185));
                                    if !(kMobileFast) {
                                        {
                                            let _e4189 = L;
                                            let _e4190 = view;
                                            H_l = normalize((_e4189 + _e4190));
                                            let _e4194 = n_6;
                                            let _e4195 = H_l;
                                            nh_l = max(dot(_e4194, _e4195), 0f);
                                            let _e4200 = dyn_spec_coat;
                                            let _e4201 = lcol;
                                            let _e4202 = nh_l;
                                            let _e4204 = ggx_d(_e4202, 0.09f);
                                            let _e4208 = ndl_l;
                                            let _e4210 = spec_s;
                                            dyn_spec_coat = (_e4200 + (((_e4201 * (_e4204 * 0.045f)) * _e4208) * _e4210));
                                            let _e4213 = dyn_spec_std;
                                            let _e4214 = lcol;
                                            let _e4215 = nh_l;
                                            let _e4216 = std_pow;
                                            let _e4219 = std_pow;
                                            let _e4225 = ndl_l;
                                            let _e4227 = gloss;
                                            let _e4229 = spec_s;
                                            dyn_spec_std = (_e4213 + (((((_e4214 * pow(_e4215, _e4216)) * ((_e4219 + 8f) * 0.035f)) * _e4225) * _e4227) * _e4229));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4088 = i_4;
                                    i_4 = (_e4088 + 1i);
                                }
                            }
                            let _e4232 = diffuse_light;
                            let _e4233 = dyn_diff;
                            diffuse_light = (_e4232 + _e4233);
                        }
                    }
                    let _e4235 = sun_col_1;
                    direct_col = _e4235;
                    let _e4236 = klass;
                    if (_e4236 == kChrome) {
                        local_116 = 0.5f;
                    } else {
                        local_116 = 0.35f;
                    }
                    let _e4241 = local_116;
                    damp = _e4241;
                    let _e4243 = occlusion;
                    let _e4244 = damp;
                    let _e4246 = lit_2;
                    occ_refl = (_e4243 * mix(_e4244, 1f, _e4246));
                }
            } else {
                {
                    let _e4249 = frame;
                    fill = normalize(_e4249.fill_light.xyz);
                    let _e4254 = n_6;
                    let _e4256 = env(_e4254, 6f);
                    let _e4257 = frame;
                    let _e4261 = occlusion;
                    let _e4263 = frame;
                    let _e4266 = ndl;
                    let _e4270 = occlusion;
                    let _e4273 = frame;
                    let _e4276 = n_6;
                    let _e4277 = fill;
                    let _e4282 = occlusion;
                    let _e4285 = frame;
                    diffuse_light = (((_e4256 * _e4257.tint_light.xyz) * _e4261) + ((((_e4263.key_light.w * _e4266) * mix(0.5f, 1f, _e4270)) + ((_e4273.fill_light.w * max(dot(_e4276, _e4277), 0f)) * _e4282)) * _e4285.tint_light.xyz));
                    let _e4290 = frame;
                    let _e4293 = frame;
                    direct_col = (_e4290.key_light.w * _e4293.tint_light.xyz);
                }
            }
            let _e4300 = flags;
            if ((kCarPassMode == 0i) && ((_e4300 & kFlagMirror) != 0u)) {
                {
                    let _e4305 = frame;
                    let _e4310 = draw;
                    let _e4316 = draw;
                    if (((_e4305.shadow_far_bias.w > 0.5f) && (_e4310.uv1_.y > 0f)) && (_e4316.uv1_.w > 0f)) {
                        {
                            let _e4326 = submat;
                            if (_e4326 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e4331 = submat;
                                if (_e4331 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e4336 = v_position_1;
                            let _e4338 = draw;
                            let _e4342 = draw;
                            u_loc = clamp(((_e4336.x - _e4338.uv1_.x) * _e4342.uv1_.y), 0f, 1f);
                            let _e4351 = v_position_1;
                            let _e4353 = draw;
                            let _e4357 = draw;
                            v_loc = clamp((1f - ((_e4351.y - _e4353.uv1_.z) * _e4357.uv1_.w)), 0f, 1f);
                            let _e4366 = u_lo_3;
                            let _e4367 = u_hi_3;
                            let _e4369 = u_loc;
                            let _e4372 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4366, _e4367, (1f - _e4369)), clamp(_e4372, 0.01f, 0.99f));
                            let _e4378 = muv_3;
                            let _e4379 = textureSample(mirror_map_tex, mirror_map_smp, _e4378);
                            colour_2 = (_e4379.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4383 = r;
                            let _e4385 = env(_e4383, 0.25f);
                            colour_2 = (_e4385 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4389 = kIsGlassAdd;
                let _e4390 = kIsGlassBlend;
                let _e4394 = klass;
                if (_e4389 || ((_e4390 || (kCarPassMode == 0i)) && (_e4394 == kGlass))) {
                    {
                        let _e4398 = kIsGlassAdd;
                        let _e4399 = flags;
                        let _e4403 = submat;
                        if (_e4398 || (((_e4399 & kFlagCover) != 0u) && (_e4403 == 8u))) {
                            {
                                let _e4408 = draw;
                                let _e4413 = draw;
                                is_red_2 = ((_e4408.tint.x > 0.15f) && (_e4413.tint.y < 0.05f));
                                let _e4420 = draw;
                                let _e4425 = draw;
                                let _e4431 = draw;
                                is_amber_2 = (((_e4420.tint.x > 0.35f) && (_e4425.tint.y > 0.1f)) && (_e4431.tint.z < 0.05f));
                                let _e4441 = nv;
                                F_cov = mix(0.1f, 0.4f, pow((1f - _e4441), 5f));
                                let _e4447 = occlusion;
                                let _e4450 = lit_2;
                                cov_occ = (_e4447 * mix(0.85f, 1f, _e4450));
                                let _e4454 = r;
                                let _e4456 = env(_e4454, 0f);
                                let _e4457 = frame;
                                let _e4461 = cov_occ;
                                cov_refl = ((_e4456 * _e4457.reflect_tint.xyz) * _e4461);
                                let _e4464 = direct_col;
                                let _e4465 = nh_3;
                                let _e4471 = ndl;
                                let _e4473 = lit_2;
                                let _e4475 = dyn_spec_coat;
                                cov_spec = (((((_e4464 * pow(_e4465, 128f)) * 1.4f) * _e4471) * _e4473) + (_e4475 * 0.65f));
                                let _e4480 = is_red_2;
                                if _e4480 {
                                    let _e4485 = diffuse_light;
                                    local_118 = (vec3<f32>(0.065f, 0.002f, 0.002f) * _e4485);
                                } else {
                                    let _e4487 = is_amber_2;
                                    if _e4487 {
                                        let _e4492 = diffuse_light;
                                        local_117 = (vec3<f32>(0.14f, 0.055f, 0.004f) * _e4492);
                                    } else {
                                        local_117 = vec3(0f);
                                    }
                                    let _e4497 = local_117;
                                    local_118 = _e4497;
                                }
                                let _e4499 = local_118;
                                lens_diff = _e4499;
                                let _e4501 = lens_diff;
                                let _e4502 = F_cov;
                                let _e4503 = cov_refl;
                                let _e4506 = cov_spec;
                                colour_2 = ((_e4501 + (_e4502 * _e4503)) + _e4506);
                                alpha_2 = 1f;
                            }
                        } else {
                            let _e4509 = submat;
                            if (_e4509 == 6u) {
                                {
                                    let _e4512 = base;
                                    let _e4513 = diffuse_light;
                                    colour_2 = (_e4512 * (_e4513 + vec3(0.02f)));
                                }
                            } else {
                                {
                                    let _e4521 = nv;
                                    F_glass = clamp((0.047f + (0.7f * pow((1f - _e4521), 4.35f))), 0.047f, 0.92f);
                                    let _e4531 = r;
                                    let _e4533 = env(_e4531, 0f);
                                    let _e4534 = frame;
                                    let _e4538 = occ_refl;
                                    let _e4541 = glass_crack_vein;
                                    glass_refl = (((_e4533 * _e4534.reflect_tint.xyz) * _e4538) * (1f - (_e4541 * 0.55f)));
                                    let _e4547 = direct_col;
                                    let _e4548 = nh_3;
                                    let _e4554 = ndl;
                                    let _e4556 = lit_2;
                                    let _e4559 = glass_crack_vein;
                                    sun_glass_spec = (((((_e4547 * pow(_e4548, 180f)) * 1.45f) * _e4554) * _e4556) * (1f - (_e4559 * 0.6f)));
                                    let _e4565 = sun_glass_spec;
                                    let _e4566 = dyn_spec_coat;
                                    let _e4568 = glass_crack_vein;
                                    glass_spec = (_e4565 + (_e4566 * (1f - (_e4568 * 0.5f))));
                                    let _e4579 = diffuse_light;
                                    let _e4580 = direct_col;
                                    let _e4585 = glass_crack_vein;
                                    crack_scatter = (((vec3<f32>(0.48f, 0.56f, 0.54f) * (_e4579 + (_e4580 * 0.25f))) * _e4585) * 0.42f);
                                    if kLinearOut {
                                        let _e4590 = alpha_2;
                                        local_119 = _e4590;
                                    } else {
                                        let _e4591 = alpha_2;
                                        local_119 = pow(clamp(_e4591, 0f, 1f), 2.2f);
                                    }
                                    let _e4598 = local_119;
                                    glass_premul = _e4598;
                                    let _e4600 = base;
                                    let _e4601 = diffuse_light;
                                    let _e4603 = glass_premul;
                                    let _e4605 = F_glass;
                                    let _e4606 = glass_refl;
                                    let _e4609 = glass_spec;
                                    let _e4611 = crack_scatter;
                                    let _e4613 = emissive;
                                    colour_2 = ((((((_e4600 * _e4601) * _e4603) + (_e4605 * _e4606)) + _e4609) + _e4611) + _e4613);
                                    let _e4615 = alpha_2;
                                    let _e4616 = F_glass;
                                    alpha_2 = clamp((_e4615 + (_e4616 * 0.65f)), 0f, 0.96f);
                                }
                            }
                        }
                    }
                } else {
                    let _e4623 = kAllowOpaqueMats;
                    let _e4624 = is_clearcoat;
                    if (_e4623 && _e4624) {
                        {
                            let _e4626 = n_6;
                            n_coat = _e4626;
                            let _e4630 = kIsInstPass;
                            let _e4633 = frame;
                            let _e4639 = eye_dist;
                            let _e4643 = coat_mask;
                            if (((((kEnableCarDetail && !(kEnvProbe)) && !(_e4630)) && (_e4633.phase_b_params.x > 0.5f)) && (_e4639 < 4f)) && (_e4643 > 0.05f)) {
                                {
                                    let _e4650 = eye_dist;
                                    let _e4653 = coat_mask;
                                    peel_fade = ((1f - smoothstep(1.8f, 4f, _e4650)) * _e4653);
                                    let _e4656 = n_6;
                                    an_p = abs(_e4656);
                                    let _e4659 = an_p;
                                    let _e4661 = an_p;
                                    let _e4664 = an_p;
                                    let _e4666 = an_p;
                                    if ((_e4659.y >= _e4661.x) && (_e4664.y >= _e4666.z)) {
                                        let _e4670 = v_local_pos_1;
                                        local_121 = _e4670.xz;
                                    } else {
                                        let _e4672 = an_p;
                                        let _e4674 = an_p;
                                        if (_e4672.x >= _e4674.z) {
                                            let _e4677 = v_local_pos_1;
                                            local_120 = _e4677.zy;
                                        } else {
                                            let _e4679 = v_local_pos_1;
                                            local_120 = _e4679.xy;
                                        }
                                        let _e4682 = local_120;
                                        local_121 = _e4682;
                                    }
                                    let _e4684 = local_121;
                                    puv = _e4684;
                                    let _e4686 = puv;
                                    gp_1 = (_e4686 * 115f);
                                    let _e4690 = gp_1;
                                    let _e4691 = vnoise(_e4690);
                                    p0_ = _e4691;
                                    let _e4693 = gp_1;
                                    let _e4698 = vnoise((_e4693 + vec2<f32>(0.35f, 0f)));
                                    let _e4699 = p0_;
                                    let _e4701 = gp_1;
                                    let _e4706 = vnoise((_e4701 + vec2<f32>(0f, 0.35f)));
                                    let _e4707 = p0_;
                                    g_peel = vec2<f32>((_e4698 - _e4699), (_e4706 - _e4707));
                                    let _e4711 = n_6;
                                    let _e4712 = T_frame;
                                    let _e4713 = g_peel;
                                    let _e4716 = B_frame;
                                    let _e4717 = g_peel;
                                    let _e4722 = peel_fade;
                                    n_coat = normalize((_e4711 + (((_e4712 * _e4713.x) + (_e4716 * _e4717.y)) * (0.045f * _e4722))));
                                }
                            }
                            let _e4727 = view;
                            let _e4729 = n_coat;
                            r_coat = reflect(-(_e4727), _e4729);
                            let _e4732 = n_coat;
                            let _e4733 = view;
                            nv_c = clamp(dot(_e4732, _e4733), 0f, 1f);
                            let _e4739 = n_coat;
                            let _e4740 = key;
                            nl_c = max(dot(_e4739, _e4740), 0f);
                            let _e4745 = n_coat;
                            let _e4746 = h_6;
                            nh_c = max(dot(_e4745, _e4746), 0f);
                            let _e4751 = kIsInstPass;
                            let _e4752 = flags;
                            is_inst = (_e4751 || ((_e4752 & kFlagInstanced) != 0u));
                            let _e4758 = is_inst;
                            if _e4758 {
                                local_122 = 1.55f;
                            } else {
                                let _e4760 = frame;
                                local_122 = clamp(_e4760.paint_shader_a.x, 1f, 5f);
                            }
                            let _e4767 = local_122;
                            p_fidx = _e4767;
                            let _e4769 = is_inst;
                            if _e4769 {
                                local_123 = 0.9f;
                            } else {
                                let _e4771 = frame;
                                local_123 = clamp(_e4771.paint_shader_a.y, 0f, 1.5f);
                            }
                            let _e4778 = local_123;
                            p_fscl = _e4778;
                            let _e4780 = is_inst;
                            if _e4780 {
                                local_124 = 1f;
                            } else {
                                let _e4782 = frame;
                                local_124 = clamp(_e4782.paint_shader_a.z, 0.05f, 2f);
                            }
                            let _e4789 = local_124;
                            p_cube = _e4789;
                            let _e4791 = p_fidx;
                            let _e4794 = p_fidx;
                            f0_ratio = ((_e4791 - 1f) / (_e4794 + 1f));
                            let _e4799 = f0_ratio;
                            let _e4800 = f0_ratio;
                            F0_coat = clamp((_e4799 * _e4800), 0.02f, 0.35f);
                            let _e4807 = nv_c;
                            omv_c = (1f - _e4807);
                            let _e4810 = omv_c;
                            let _e4811 = omv_c;
                            omv_c2_ = (_e4810 * _e4811);
                            let _e4815 = nl_c;
                            oml_c = (1f - _e4815);
                            let _e4818 = oml_c;
                            let _e4819 = oml_c;
                            oml_c2_ = (_e4818 * _e4819);
                            let _e4822 = F0_coat;
                            let _e4824 = F0_coat;
                            let _e4826 = p_fscl;
                            let _e4828 = omv_c2_;
                            let _e4829 = omv_c2_;
                            let _e4831 = omv_c;
                            let _e4835 = F0_coat;
                            let _e4838 = coat_mask;
                            F_coat_v = (clamp((_e4822 + (((1f - _e4824) * _e4826) * ((_e4828 * _e4829) * _e4831))), _e4835, 0.9f) * _e4838);
                            let _e4841 = F0_coat;
                            let _e4843 = F0_coat;
                            let _e4845 = p_fscl;
                            let _e4847 = oml_c2_;
                            let _e4848 = oml_c2_;
                            let _e4850 = oml_c;
                            let _e4854 = F0_coat;
                            let _e4857 = coat_mask;
                            F_coat_l = (clamp((_e4841 + (((1f - _e4843) * _e4845) * ((_e4847 * _e4848) * _e4850))), _e4854, 0.9f) * _e4857);
                            let _e4860 = frame;
                            if (kDriveMode || (_e4860.drive.w > 0.5f)) {
                                local_125 = 0.58f;
                            } else {
                                local_125 = 0.72f;
                            }
                            let _e4869 = local_125;
                            let _e4870 = p_cube;
                            coat_env_scale = (_e4869 * _e4870);
                            let _e4873 = r_coat;
                            let _e4875 = env(_e4873, 0.65f);
                            let _e4876 = frame;
                            let _e4880 = occ_refl;
                            let _e4882 = coat_env_scale;
                            coat_refl = (((_e4875 * _e4876.reflect_tint.xyz) * _e4880) * _e4882);
                            let _e4885 = nh_c;
                            let _e4887 = ggx_d(_e4885, 0.065f);
                            coat_ggx = (_e4887 * 0.022f);
                            let _e4891 = is_inst;
                            let _e4893 = frame;
                            if (!(_e4891) && (_e4893.paint_shader_a.w > 0.001f)) {
                                let _e4899 = nh_c;
                                let _e4900 = frame;
                                let _e4907 = frame;
                                local_126 = ((pow(_e4899, clamp(_e4900.paint_shader_d.z, 8f, 256f)) * _e4907.paint_shader_a.w) * 0.35f);
                            } else {
                                local_126 = 0f;
                            }
                            let _e4915 = local_126;
                            xml_spec1_ = _e4915;
                            let _e4917 = direct_col;
                            let _e4918 = coat_ggx;
                            let _e4919 = xml_spec1_;
                            let _e4922 = nl_c;
                            let _e4924 = lit_2;
                            let _e4926 = dyn_spec_coat;
                            let _e4928 = coat_mask;
                            coat_spec = (((((_e4917 * (_e4918 + _e4919)) * _e4922) * _e4924) + _e4926) * _e4928);
                            let _e4932 = F_coat_v;
                            let _e4935 = F_coat_l;
                            base_atten_direct = ((1f - _e4932) * (1f - _e4935));
                            let _e4940 = F_coat_v;
                            base_atten_ibl = (1f - _e4940);
                            let _e4943 = base;
                            let _e4944 = paint_scale;
                            let _e4946 = diffuse_light;
                            let _e4948 = base_atten_ibl;
                            basecoat = (((_e4943 * _e4944) * _e4946) * _e4948);
                            let _e4951 = paint_metallic;
                            if (_e4951 > 0.01f) {
                                {
                                    let _e4954 = r;
                                    let _e4956 = env(_e4954, 3.4f);
                                    let _e4957 = frame;
                                    let _e4961 = occ_refl;
                                    let _e4963 = p_cube;
                                    met_cube = (((_e4956 * _e4957.reflect_tint.xyz) * _e4961) * _e4963);
                                    let _e4966 = is_inst;
                                    if _e4966 {
                                        local_127 = vec4<f32>(3f, 12f, 2f, 4f);
                                    } else {
                                        let _e4972 = frame;
                                        local_127 = _e4972.paint_shader_b;
                                    }
                                    let _e4975 = local_127;
                                    ps_b = _e4975;
                                    let _e4977 = ps_b;
                                    s2_gain = clamp((_e4977.x / 7f), 0.25f, 2.2f);
                                    let _e4986 = ps_b;
                                    s2_alpha = clamp((sqrt((2f / max((_e4986.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                    let _e5000 = ps_b;
                                    s3_gain = clamp((_e5000.z / 6f), 0.25f, 2.2f);
                                    let _e5009 = ps_b;
                                    s3_alpha = clamp((sqrt((2f / max((_e5009.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                    let _e5023 = nh_3;
                                    let _e5024 = s2_alpha;
                                    let _e5025 = ggx_d(_e5023, _e5024);
                                    let _e5028 = s2_gain;
                                    lobe_mid = ((_e5025 * 0.15f) * _e5028);
                                    let _e5031 = nh_3;
                                    let _e5032 = s3_alpha;
                                    let _e5033 = ggx_d(_e5031, _e5032);
                                    let _e5036 = s3_gain;
                                    lobe_broad = ((_e5033 * 0.24f) * _e5036);
                                    let _e5039 = base;
                                    flake_tint = mix(_e5039, vec3(0.95f), vec3(0.35f));
                                    let _e5046 = basecoat;
                                    let _e5047 = base;
                                    let _e5048 = met_cube;
                                    let _e5052 = paint_metallic;
                                    let _e5054 = base_atten_ibl;
                                    basecoat = (_e5046 + ((((_e5047 * _e5048) * 0.36f) * _e5052) * _e5054));
                                    let _e5057 = basecoat;
                                    let _e5058 = base;
                                    let _e5059 = direct_col;
                                    let _e5061 = lobe_mid;
                                    let _e5062 = lobe_broad;
                                    let _e5065 = ndl;
                                    let _e5067 = lit_2;
                                    let _e5069 = paint_metallic;
                                    let _e5071 = base_atten_direct;
                                    basecoat = (_e5057 + ((((((_e5058 * _e5059) * (_e5061 + _e5062)) * _e5065) * _e5067) * _e5069) * _e5071));
                                    let _e5078 = is_inst;
                                    let _e5081 = flake_boost;
                                    if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5078)) && (_e5081 > 0.01f)) {
                                        {
                                            let _e5085 = v_local_pos_1;
                                            let _e5086 = n_6;
                                            let _e5087 = h_6;
                                            let _e5088 = T_frame;
                                            let _e5089 = B_frame;
                                            let _e5091 = frame;
                                            let _e5094 = eval_multiscale_flake(_e5085, _e5086, _e5087, _e5088, _e5089, 220f, _e5091.phase_b_params.x);
                                            glint = _e5094;
                                            let _e5096 = basecoat;
                                            let _e5097 = flake_tint;
                                            let _e5098 = direct_col;
                                            let _e5100 = glint;
                                            let _e5102 = flake_boost;
                                            let _e5104 = ndl;
                                            let _e5106 = lit_2;
                                            let _e5108 = paint_metallic;
                                            let _e5110 = base_atten_direct;
                                            basecoat = (_e5096 + (((((((_e5097 * _e5098) * _e5100) * _e5102) * _e5104) * _e5106) * _e5108) * _e5110));
                                        }
                                    }
                                }
                            }
                            let _e5113 = basecoat;
                            let _e5114 = F_coat_v;
                            let _e5115 = coat_refl;
                            let _e5118 = coat_spec;
                            let _e5120 = emissive;
                            colour_2 = (((_e5113 + (_e5114 * _e5115)) + _e5118) + _e5120);
                        }
                    } else {
                        let _e5122 = kAllowOpaqueMats;
                        let _e5123 = klass;
                        let _e5126 = submat;
                        let _e5129 = submat;
                        if ((_e5122 && (_e5123 == kRim)) && ((_e5126 == 3u) || (_e5129 == 13u))) {
                            {
                                let _e5134 = v_hub_radial_1;
                                let _e5135 = n_6;
                                let _e5136 = v_hub_radial_1;
                                let _e5137 = n_6;
                                rad_v = (_e5134 - (_e5135 * dot(_e5136, _e5137)));
                                let _e5142 = rad_v;
                                rlen = length(_e5142);
                                let _e5145 = rlen;
                                if (_e5145 > 0.0001f) {
                                    let _e5148 = rad_v;
                                    let _e5149 = rlen;
                                    local_128 = (_e5148 / vec3(_e5149));
                                } else {
                                    let _e5152 = T_frame;
                                    local_128 = _e5152;
                                }
                                let _e5154 = local_128;
                                R_axis = _e5154;
                                let _e5156 = n_6;
                                let _e5157 = R_axis;
                                T_axis = normalize(cross(_e5156, _e5157));
                                let _e5161 = n_6;
                                let _e5162 = h_6;
                                let _e5163 = T_axis;
                                let _e5164 = R_axis;
                                let _e5167 = aniso_ggx_d(_e5161, _e5162, _e5163, _e5164, 0.09f, 0.45f);
                                d_aniso = _e5167;
                                let _e5171 = base;
                                let _e5174 = metal;
                                rotor_f0_ = mix(vec3(0.04f), (_e5171 * 1.15f), vec3(_e5174));
                                let _e5179 = nv;
                                omv_rot = (1f - _e5179);
                                let _e5182 = omv_rot;
                                let _e5183 = omv_rot;
                                omv_rot2_ = (_e5182 * _e5183);
                                let _e5186 = rotor_f0_;
                                let _e5189 = rotor_f0_;
                                let _e5191 = omv_rot2_;
                                let _e5192 = omv_rot2_;
                                let _e5194 = omv_rot;
                                rotor_f = (_e5186 + ((vec3(1f) - _e5189) * ((_e5191 * _e5192) * _e5194)));
                                let _e5199 = direct_col;
                                let _e5200 = rotor_f;
                                let _e5202 = d_aniso;
                                let _e5206 = ndl;
                                let _e5208 = lit_2;
                                let _e5210 = dyn_spec_std;
                                aniso_spec = (((((_e5199 * _e5200) * (_e5202 * 0.18f)) * _e5206) * _e5208) + (_e5210 * 0.45f));
                                let _e5218 = kIsInstPass;
                                if !(_e5218) {
                                    {
                                        let _e5222 = flags;
                                        if ((_e5222 & kFlagInstanced) == 0u) {
                                            {
                                                let _e5226 = v_local_pos_1;
                                                disc_r = length(_e5226.yz);
                                                let _e5232 = disc_r;
                                                let _e5237 = disc_r;
                                                pad_ring = (smoothstep(0.065f, 0.115f, _e5232) * (1f - smoothstep(0.165f, 0.24f, _e5237)));
                                                let _e5242 = submat;
                                                let _e5245 = v_position_1;
                                                is_rear_rotor = ((_e5242 == 13u) || (_e5245.z > 0.15f));
                                                let _e5251 = frame;
                                                let _e5254 = frame;
                                                front_h = max(_e5251.dyn_light_meta.y, _e5254.phase_b_params.y);
                                                let _e5259 = frame;
                                                let _e5264 = frame;
                                                if ((_e5259.dyn_light_meta.y > 0.0001f) || (_e5264.dyn_light_meta.z > 0.0001f)) {
                                                    let _e5270 = frame;
                                                    local_129 = _e5270.dyn_light_meta.z;
                                                } else {
                                                    let _e5273 = frame;
                                                    local_129 = (_e5273.phase_b_params.y * 0.4286f);
                                                }
                                                let _e5279 = local_129;
                                                rear_h = _e5279;
                                                let _e5281 = is_rear_rotor;
                                                if _e5281 {
                                                    let _e5282 = rear_h;
                                                    local_130 = _e5282;
                                                } else {
                                                    let _e5283 = front_h;
                                                    local_130 = _e5283;
                                                }
                                                let _e5285 = local_130;
                                                rotor_heat = _e5285;
                                                let _e5286 = rotor_heat;
                                                let _e5287 = blackbody_rotor_rgb(_e5286);
                                                let _e5288 = pad_ring;
                                                thermal_glow = (_e5287 * _e5288);
                                            }
                                        }
                                    }
                                }
                                let _e5290 = r;
                                let _e5292 = gloss;
                                let _e5296 = env(_e5290, ((1f - _e5292) * 6f));
                                let _e5297 = frame;
                                let _e5301 = occ_refl;
                                reflection = ((_e5296 * _e5297.reflect_tint.xyz) * _e5301);
                                let _e5304 = base;
                                let _e5306 = metal;
                                let _e5309 = diffuse_light;
                                let _e5311 = rotor_f;
                                let _e5312 = reflection;
                                let _e5317 = aniso_spec;
                                let _e5319 = thermal_glow;
                                let _e5321 = emissive;
                                colour_2 = ((((((_e5304 * (1f - _e5306)) * _e5309) + ((_e5311 * _e5312) * 0.85f)) + _e5317) + _e5319) + _e5321);
                            }
                        } else {
                            {
                                let _e5324 = nv;
                                omv_std = (1f - _e5324);
                                let _e5327 = omv_std;
                                let _e5328 = omv_std;
                                omv_std2_ = (_e5327 * _e5328);
                                let _e5331 = reflectivity;
                                let _e5333 = reflectivity;
                                let _e5335 = omv_std2_;
                                let _e5336 = omv_std2_;
                                let _e5338 = omv_std;
                                fresnel = (_e5331 + ((1f - _e5333) * ((_e5335 * _e5336) * _e5338)));
                                let _e5343 = fresnel;
                                let _e5345 = base;
                                let _e5348 = fresnel;
                                let _e5351 = metal;
                                specular_colour = mix(vec3(_e5343), (_e5345 * mix(0.5f, 1f, _e5348)), vec3(_e5351));
                                let _e5355 = r;
                                let _e5357 = gloss;
                                let _e5361 = env(_e5355, ((1f - _e5357) * 6f));
                                let _e5362 = frame;
                                let _e5366 = occ_refl;
                                reflection_1 = ((_e5361 * _e5362.reflect_tint.xyz) * _e5366);
                                let _e5371 = gloss;
                                spec_exp = mix(8f, 400f, _e5371);
                                let _e5374 = frame;
                                if (kDriveMode || (_e5374.drive.w > 0.5f)) {
                                    let _e5380 = direct_col;
                                    let _e5381 = nh_3;
                                    let _e5382 = spec_exp;
                                    let _e5385 = spec_exp;
                                    let _e5391 = ndl;
                                    let _e5393 = lit_2;
                                    let _e5395 = gloss;
                                    let _e5397 = dyn_spec_std;
                                    local_131 = (((((((_e5380 * pow(_e5381, _e5382)) * (_e5385 + 8f)) * 0.04f) * _e5391) * _e5393) * _e5395) + _e5397);
                                } else {
                                    let _e5399 = nh_3;
                                    let _e5400 = spec_exp;
                                    let _e5402 = direct_col;
                                    let _e5404 = gloss;
                                    local_131 = ((pow(_e5399, _e5400) * _e5402) * _e5404);
                                }
                                let _e5407 = local_131;
                                highlight = _e5407;
                                let _e5409 = base;
                                let _e5411 = metal;
                                let _e5414 = diffuse_light;
                                let _e5416 = specular_colour;
                                let _e5417 = reflection_1;
                                let _e5418 = highlight;
                                let _e5422 = emissive;
                                colour_2 = ((((_e5409 * (1f - _e5411)) * _e5414) + (_e5416 * (_e5417 + _e5418))) + _e5422);
                                let _e5424 = kAllowOpaqueMats;
                                let _e5425 = klass;
                                if (_e5424 && (_e5425 == kTyre)) {
                                    {
                                        let _e5428 = nh_3;
                                        let _e5429 = nh_3;
                                        nh2_ = (_e5428 * _e5429);
                                        let _e5432 = nh2_;
                                        let _e5433 = nh2_;
                                        let _e5435 = nh_3;
                                        let _e5439 = ndl;
                                        let _e5441 = lit_2;
                                        rubber_spec = (((((_e5432 * _e5433) * _e5435) * 0.16f) * _e5439) * _e5441);
                                        let _e5444 = omv_std2_;
                                        let _e5445 = omv_std;
                                        rubber_rim = ((_e5444 * _e5445) * 0.06f);
                                        let _e5450 = colour_2;
                                        let _e5451 = direct_col;
                                        let _e5452 = rubber_spec;
                                        let _e5454 = n_6;
                                        let _e5456 = env(_e5454, 5f);
                                        let _e5457 = rubber_rim;
                                        let _e5459 = occlusion;
                                        colour_2 = (_e5450 + ((_e5451 * _e5452) + ((_e5456 * _e5457) * _e5459)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e5463 = frame;
            let _e5471 = flags;
            if ((kDriveMode || (_e5463.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e5471 & kFlagMirror) == 0u))) {
                {
                    let _e5477 = kIsGlassAdd;
                    let _e5478 = klass;
                    let _e5480 = flags;
                    let _e5485 = submat;
                    is_add_pass = (_e5477 || (((_e5478 == kGlass) && ((_e5480 & kFlagCover) != 0u)) && (_e5485 == 8u)));
                    let _e5491 = is_add_pass;
                    let _e5493 = klass;
                    if (!(_e5491) && (_e5493 == kGlass)) {
                        let _e5496 = alpha_2;
                        local_132 = _e5496;
                    } else {
                        local_132 = 1f;
                    }
                    let _e5499 = local_132;
                    haze_alpha = _e5499;
                    let _e5501 = colour_2;
                    let _e5502 = eye_dist;
                    let _e5503 = view;
                    let _e5505 = up_3;
                    let _e5506 = key;
                    let _e5507 = haze_alpha;
                    let _e5508 = is_add_pass;
                    let _e5509 = apply_car_haze_dir(_e5501, _e5502, -(_e5503), _e5505, _e5506, _e5507, _e5508);
                    colour_2 = _e5509;
                }
            }
            let _e5510 = colour_2;
            let _e5511 = frame;
            colour_2 = (_e5510 * _e5511.options.x);
            let _e5515 = alpha_2;
            out_a = _e5515;
            let _e5519 = kIsGlassAdd;
            let _e5521 = flags;
            let _e5525 = klass;
            let _e5527 = submat;
            if (!(_e5519) && (((_e5521 & kFlagBlurRim) != 0u) || ((_e5525 == kGlass) && (_e5527 == 6u)))) {
                {
                    post_premul = true;
                    let _e5534 = alpha_2;
                    out_a = _e5534;
                }
            } else {
                let _e5536 = kAllowOpaqueMats;
                let _e5538 = klass;
                let _e5543 = flags;
                if ((((kLinearOut && kEnableSsr) && _e5536) && (_e5538 != kGlass)) && ((kCarPassMode != 0i) || ((_e5543 & kFlagMirror) == 0u))) {
                    {
                        let _e5549 = is_clearcoat;
                        if _e5549 {
                            {
                                let _e5551 = coat_mask;
                                out_a = clamp((0.52f * _e5551), 0f, 0.58f);
                            }
                        } else {
                            let _e5556 = klass;
                            if (_e5556 == kChrome) {
                                {
                                    out_a = 0.95f;
                                }
                            } else {
                                let _e5559 = klass;
                                if (_e5559 == kRim) {
                                    {
                                        let _e5561 = submat;
                                        if (_e5561 == 1u) {
                                            local_134 = 0.85f;
                                        } else {
                                            let _e5565 = submat;
                                            if (_e5565 == 2u) {
                                                local_133 = 0f;
                                            } else {
                                                local_133 = 0.45f;
                                            }
                                            let _e5571 = local_133;
                                            local_134 = _e5571;
                                        }
                                        let _e5573 = local_134;
                                        out_a = _e5573;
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
            let _e5575 = colour_2;
            let _e5576 = out_rgb(_e5575);
            encoded_rgb = _e5576;
            let _e5578 = post_premul;
            if _e5578 {
                let _e5579 = encoded_rgb;
                let _e5580 = out_a;
                encoded_rgb = (_e5579 * _e5580);
            }
            let _e5582 = encoded_rgb;
            let _e5583 = out_a;
            out_color = vec4<f32>(_e5582.x, _e5582.y, _e5582.z, _e5583);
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
