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
            local_19 = _e321;
        } else {
            let _e322 = sn;
            let _e324 = inv_c;
            let _e325 = pcss_mode_2;
            let _e327 = sample_cascade_car(_e322, 0f, _e324, _e325, 1f);
            local_19 = _e327;
        }
        let _e329 = local_19;
        local_20 = _e329;
    } else {
        local_20 = 1f;
    }
    let _e332 = local_20;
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
                local_21 = _e389;
            } else {
                local_21 = 1f;
            }
            let _e392 = local_21;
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
                local_22 = smoothstep(0.8f, 0.98f, _e470);
            } else {
                local_22 = 1f;
            }
            let _e474 = local_22;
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
                local_23 = smoothstep(0.78f, 0.98f, _e549);
            } else {
                local_23 = 1f;
            }
            let _e553 = local_23;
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
    var coat_mask: f32 = 1f;
    var paint_metallic: f32 = 0f;
    var paint_scale: f32 = 1f;
    var glass_crack_vein: f32 = 0f;
    var paint_col: vec3<f32>;
    var use_reg: bool;
    var local_54: vec4<f32>;
    var reg_fin: vec4<f32>;
    var local_55: vec4<f32>;
    var reg_tt: vec4<f32>;
    var local_56: i32;
    var local_57: i32;
    var local_58: i32;
    var local_59: i32;
    var local_60: i32;
    var local_61: i32;
    var local_62: i32;
    var finish: i32;
    var xml_paint_scale: f32;
    var sin2_t: f32;
    var cos_t: f32;
    var tt_scale: f32;
    var tt_bias: f32;
    var tt_pow: f32;
    var fres: f32;
    var an_c: vec3<f32>;
    var local_63: vec2<f32>;
    var local_64: vec2<f32>;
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
    var local_65: vec3<f32>;
    var local_66: vec3<f32>;
    var m_scale: f32;
    var m_pow: f32;
    var m_bias: f32;
    var m_t: f32;
    var inst_flop: vec3<f32>;
    var m_t_1: f32;
    var local_67: vec3<f32>;
    var texel: vec3<f32>;
    var liv: vec4<f32>;
    var mask_a: f32;
    var is_red_1: bool;
    var is_amber_1: bool;
    var local_68: vec3<f32>;
    var lens_tex_1: vec3<f32>;
    var local_69: vec3<f32>;
    var local_70: vec3<f32>;
    var trans_1: vec3<f32>;
    var local_71: f32;
    var local_72: f32;
    var local_73: f32;
    var local_74: f32;
    var is_windshield: bool;
    var local_75: f32;
    var raw_wtint: f32;
    var local_76: f32;
    var wtint: f32;
    var local_77: f32;
    var win_dmg: f32 = 0f;
    var guv: vec2<f32>;
    var gt: vec4<f32>;
    var tempered: bool;
    var crack_rgb: f32;
    var spider_uv: vec2<f32>;
    var sp: vec3<f32>;
    var dmg_vis: f32;
    var vein: f32;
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
    var local_94: f32;
    var mud_n: f32;
    var mud: f32;
    var local_95: vec3<f32>;
    var local_96: vec3<f32>;
    var local_97: vec3<f32>;
    var local_98: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_99: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var local_100: vec3<f32>;
    var rim_paint: vec3<f32>;
    var wblur: f32;
    var blur_vis: f32;
    var local_101: vec4<f32>;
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
    var local_102: f32;
    var wblur_1: f32;
    var blur_vis_1: f32;
    var local_103: vec4<f32>;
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
    var local_104: vec3<f32>;
    var local_105: vec3<f32>;
    var local_106: vec3<f32>;
    var ao: vec3<f32>;
    var local_107: vec3<f32>;
    var uc: vec3<f32>;
    var z_front: f32;
    var z_rear: f32;
    var x_left: f32;
    var x_right: f32;
    var local_dmg: f32;
    var dmg_amt: f32;
    var local_108: f32;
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
    var local_109: vec3<f32>;
    var local_110: vec3<f32>;
    var local_111: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_112: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_113: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_114: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_115: f32;
    var shadow_scale: f32;
    var local_116: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_117: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var local_118: i32;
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
    var u_loc: f32;
    var v_loc: f32;
    var muv_3: vec2<f32>;
    var is_red_2: bool;
    var is_amber_2: bool;
    var F_cov: f32;
    var cov_occ: f32;
    var cov_refl: vec3<f32>;
    var cov_spec: vec3<f32>;
    var local_121: vec3<f32>;
    var local_122: vec3<f32>;
    var lens_diff: vec3<f32>;
    var F_glass: f32;
    var glass_refl: vec3<f32>;
    var sun_glass_spec: vec3<f32>;
    var glass_spec: vec3<f32>;
    var crack_scatter: vec3<f32>;
    var local_123: f32;
    var glass_premul: f32;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_124: vec2<f32>;
    var local_125: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_126: f32;
    var p_fidx: f32;
    var local_127: f32;
    var p_fscl: f32;
    var local_128: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_129: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_130: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_131: vec4<f32>;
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
    var pad_ring: f32;
    var is_rear_rotor: bool;
    var front_h: f32;
    var local_133: f32;
    var rear_h: f32;
    var local_134: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_135: f32;
    var local_136: f32;
    var local_137: f32;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var local_138: f32;
    var local_139: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var is_add_pass: bool;
    var local_140: f32;
    var haze_alpha: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_141: f32;
    var local_142: f32;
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
                                local_48 = vec3<f32>(0f, 1f, 0f);
                            } else {
                                local_48 = vec3<f32>(1f, 0f, 0f);
                            }
                            let _e557 = local_48;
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
                        local_50 = (_e576 * 1.5f);
                    } else {
                        let _e579 = flags;
                        if ((_e579 & kFlagNormalUv1_) != 0u) {
                            let _e583 = v_uv1_1;
                            local_49 = _e583;
                        } else {
                            let _e584 = v_uv0_1;
                            local_49 = _e584;
                        }
                        let _e586 = local_49;
                        local_50 = _e586;
                    }
                    let _e588 = local_50;
                    nm_uv = _e588;
                    let _e590 = nm_uv;
                    let _e591 = textureSample(normal_map_tex, normal_map_smp, _e590);
                    nm_xy = ((_e591.xy * 2f) - vec2(1f));
                    let _e599 = klass;
                    if (_e599 == kInterior) {
                        local_52 = 0.5f;
                    } else {
                        let _e602 = klass;
                        if (_e602 == kTyre) {
                            local_51 = 1.15f;
                        } else {
                            local_51 = 1f;
                        }
                        let _e607 = local_51;
                        local_52 = _e607;
                    }
                    let _e609 = local_52;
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
                local_53 = _e653.xyz;
            } else {
                let _e655 = t0_;
                local_53 = _e655.xyz;
            }
            let _e658 = local_53;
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
                        local_54 = _e770;
                    } else {
                        let _e771 = frame;
                        local_54 = _e771.paint_finish;
                    }
                    let _e774 = local_54;
                    reg_fin = _e774;
                    let _e776 = use_reg;
                    if _e776 {
                        let _e777 = submat;
                        let _e782 = frame.region_two_tone[(_e777 - 1u)];
                        local_55 = _e782;
                    } else {
                        let _e783 = frame;
                        local_55 = _e783.paint_two_tone;
                    }
                    let _e786 = local_55;
                    reg_tt = _e786;
                    let _e788 = kIsInstPass;
                    if _e788 {
                        let _e789 = draw;
                        if (_e789.params.w > 0.5f) {
                            let _e794 = draw;
                            local_57 = (i32((_e794.params.w + 0.5f)) - 1i);
                        } else {
                            let _e802 = flags;
                            if ((_e802 & kFlagMetallic) != 0u) {
                                local_56 = 1i;
                            } else {
                                local_56 = 0i;
                            }
                            let _e809 = local_56;
                            local_57 = _e809;
                        }
                        let _e811 = local_57;
                        local_62 = _e811;
                    } else {
                        let _e812 = use_reg;
                        if _e812 {
                            let _e813 = reg_fin;
                            local_61 = i32((_e813.x + 0.5f));
                        } else {
                            let _e818 = draw;
                            if (_e818.params.w > 0.5f) {
                                let _e823 = draw;
                                local_60 = (i32((_e823.params.w + 0.5f)) - 1i);
                            } else {
                                let _e831 = flags;
                                let _e836 = frame;
                                if (((_e831 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e836.drive.w < 0.5f))) {
                                    let _e843 = frame;
                                    local_59 = i32((_e843.paint_finish.x + 0.5f));
                                } else {
                                    let _e849 = flags;
                                    if ((_e849 & kFlagMetallic) != 0u) {
                                        local_58 = 1i;
                                    } else {
                                        local_58 = 0i;
                                    }
                                    let _e856 = local_58;
                                    local_59 = _e856;
                                }
                                let _e858 = local_59;
                                local_60 = _e858;
                            }
                            let _e860 = local_60;
                            local_61 = _e860;
                        }
                        let _e862 = local_61;
                        local_62 = _e862;
                    }
                    let _e864 = local_62;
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
                                                local_64 = _e985.xz;
                                            } else {
                                                let _e987 = an_c;
                                                let _e989 = an_c;
                                                if (_e987.x >= _e989.z) {
                                                    let _e992 = v_local_pos_1;
                                                    local_63 = _e992.zy;
                                                } else {
                                                    let _e994 = v_local_pos_1;
                                                    local_63 = _e994.xy;
                                                }
                                                let _e997 = local_63;
                                                local_64 = _e997;
                                            }
                                            let _e999 = local_64;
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
                                                        local_66 = _e1189;
                                                    } else {
                                                        let _e1190 = c2_;
                                                        if (_e1190 > 0.56f) {
                                                            let _e1193 = mid_c;
                                                            local_65 = _e1193;
                                                        } else {
                                                            let _e1194 = paint_col;
                                                            local_65 = _e1194;
                                                        }
                                                        let _e1196 = local_65;
                                                        local_66 = _e1196;
                                                    }
                                                    let _e1198 = local_66;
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
                        local_67 = (_e1311.xyz * _e1313);
                    } else {
                        let _e1315 = t0_;
                        local_67 = _e1315.xyz;
                    }
                    let _e1318 = local_67;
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
                                                        local_68 = mix(vec3(1f), _e1527.xyz, vec3(0.25f));
                                                    } else {
                                                        local_68 = vec3(1f);
                                                    }
                                                    let _e1535 = local_68;
                                                    lens_tex_1 = _e1535;
                                                    let _e1537 = is_red_1;
                                                    if _e1537 {
                                                        local_70 = vec3<f32>(0.92f, 0.1f, 0.07f);
                                                    } else {
                                                        let _e1542 = is_amber_1;
                                                        if _e1542 {
                                                            local_69 = vec3<f32>(0.95f, 0.54f, 0.09f);
                                                        } else {
                                                            local_69 = vec3<f32>(0.88f, 0.9f, 0.93f);
                                                        }
                                                        let _e1552 = local_69;
                                                        local_70 = _e1552;
                                                    }
                                                    let _e1554 = local_70;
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
                                                local_72 = 0.06f;
                                            } else {
                                                let _e1574 = is_amber_1;
                                                if _e1574 {
                                                    local_71 = 0.05f;
                                                } else {
                                                    local_71 = 0.08f;
                                                }
                                                let _e1578 = local_71;
                                                local_72 = _e1578;
                                            }
                                            let _e1580 = local_72;
                                            reflectivity = _e1580;
                                            gloss = 0.98f;
                                            let _e1582 = is_red_1;
                                            if _e1582 {
                                                local_74 = 0.65f;
                                            } else {
                                                let _e1584 = is_amber_1;
                                                if _e1584 {
                                                    local_73 = 0.45f;
                                                } else {
                                                    local_73 = 0.16f;
                                                }
                                                let _e1588 = local_73;
                                                local_74 = _e1588;
                                            }
                                            let _e1590 = local_74;
                                            alpha_2 = _e1590;
                                        }
                                    } else {
                                        {
                                            let _e1591 = submat;
                                            is_windshield = (_e1591 == 20u);
                                            let _e1595 = flags;
                                            if ((_e1595 & kFlagInstanced) == 0u) {
                                                let _e1599 = frame;
                                                local_75 = clamp(_e1599.paint_finish.w, 0f, 1f);
                                            } else {
                                                local_75 = 0f;
                                            }
                                            let _e1607 = local_75;
                                            raw_wtint = _e1607;
                                            let _e1609 = is_windshield;
                                            if _e1609 {
                                                let _e1610 = raw_wtint;
                                                local_76 = (_e1610 * 0.15f);
                                            } else {
                                                let _e1613 = raw_wtint;
                                                local_76 = _e1613;
                                            }
                                            let _e1615 = local_76;
                                            wtint = _e1615;
                                            let _e1625 = wtint;
                                            base = mix(vec3<f32>(0f, 0.01f, 0.0072f), vec3<f32>(0.001f, 0.003f, 0.0025f), vec3(_e1625));
                                            reflectivity = 0.047f;
                                            gloss = 0.97f;
                                            let _e1630 = is_windshield;
                                            if _e1630 {
                                                let _e1633 = raw_wtint;
                                                local_77 = mix(0.14f, 0.22f, _e1633);
                                            } else {
                                                let _e1637 = wtint;
                                                local_77 = mix(0.29f, 0.88f, _e1637);
                                            }
                                            let _e1640 = local_77;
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
                                    local_78 = _e1877.xyz;
                                } else {
                                    let _e1879 = t0_;
                                    local_78 = _e1879.xyz;
                                }
                                let _e1882 = local_78;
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
                                                local_79 = _e1907.damage_corners.x;
                                            } else {
                                                let _e1910 = frame;
                                                local_79 = _e1910.damage_corners.y;
                                            }
                                            let _e1914 = local_79;
                                            local_81 = _e1914;
                                        } else {
                                            let _e1915 = is_left;
                                            if _e1915 {
                                                let _e1916 = frame;
                                                local_80 = _e1916.damage_corners.z;
                                            } else {
                                                let _e1919 = frame;
                                                local_80 = _e1919.damage_corners.w;
                                            }
                                            let _e1923 = local_80;
                                            local_81 = _e1923;
                                        }
                                        let _e1925 = local_81;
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
                                            local_82 = 1.85f;
                                        } else {
                                            local_82 = 0.95f;
                                        }
                                        let _e2065 = local_82;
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
                                        local_83 = _e2096.xyz;
                                    } else {
                                        let _e2098 = t0_;
                                        local_83 = _e2098.xyz;
                                    }
                                    let _e2101 = local_83;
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
                                                local_84 = (max(_e2135.x, max(_e2137.y, _e2139.z)) * 0.35f);
                                            } else {
                                                let _e2145 = head_amt;
                                                let _e2146 = gauge_scale;
                                                local_84 = (_e2145 * _e2146);
                                            }
                                            let _e2149 = local_84;
                                            needle_emit = _e2149;
                                            let _e2155 = needle_emit;
                                            if kLinearOut {
                                                local_85 = 0.85f;
                                            } else {
                                                local_85 = 0.65f;
                                            }
                                            let _e2160 = local_85;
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
                                                    local_86 = clamp(((_e2179.xy - _e2181.uv1_.xz) * _e2185.uv1_.yw), vec2(0f), vec2(1f));
                                                } else {
                                                    let _e2194 = v_uv0_1;
                                                    local_86 = clamp(_e2194, vec2(0f), vec2(1f));
                                                }
                                                let _e2201 = local_86;
                                                muv_2 = _e2201;
                                                let _e2203 = muv_2;
                                                let _e2204 = eval_cockpit_mfd(_e2203);
                                                mfd_lit = _e2204;
                                                let _e2210 = mfd_lit;
                                                base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e2210 * 0.15f));
                                                if kLinearOut {
                                                    local_87 = 0.72f;
                                                } else {
                                                    local_87 = 0.65f;
                                                }
                                                let _e2217 = local_87;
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
                                                        local_88 = (_e2233.xyz * 0.35f);
                                                    } else {
                                                        local_88 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                    }
                                                    let _e2242 = local_88;
                                                    dial_bg = _e2242;
                                                    let _e2244 = flags;
                                                    if ((_e2244 & kFlagSlot1_) != 0u) {
                                                        let _e2248 = t1_;
                                                        local_89 = _e2248.xyz;
                                                    } else {
                                                        local_89 = vec3(0f);
                                                    }
                                                    let _e2253 = local_89;
                                                    mark = _e2253;
                                                    let _e2255 = dial_bg;
                                                    let _e2256 = mark;
                                                    base = max(_e2255, (_e2256 * 0.58f));
                                                    let _e2260 = flags;
                                                    if ((_e2260 & kFlagLampEmissive) != 0u) {
                                                        let _e2264 = draw_tint;
                                                        let _e2266 = draw_tint;
                                                        let _e2268 = draw_tint;
                                                        local_90 = (max(_e2264.x, max(_e2266.y, _e2268.z)) * 0.38f);
                                                    } else {
                                                        let _e2274 = head_amt;
                                                        let _e2275 = gauge_scale;
                                                        local_90 = (_e2274 * _e2275);
                                                    }
                                                    let _e2278 = local_90;
                                                    dial_emit = _e2278;
                                                    let _e2280 = mark;
                                                    let _e2281 = dial_emit;
                                                    if kLinearOut {
                                                        local_91 = 1.15f;
                                                    } else {
                                                        local_91 = 0.9f;
                                                    }
                                                    let _e2286 = local_91;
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
                                                                    local_92 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                                } else {
                                                                    local_92 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                                }
                                                                let _e2315 = local_92;
                                                                fallback_col = _e2315;
                                                                let _e2317 = fallback_col;
                                                                let _e2318 = draw_tint;
                                                                base = (_e2317 * _e2318.xyz);
                                                            }
                                                        }
                                                        let _e2321 = submat;
                                                        if (_e2321 == 5u) {
                                                            {
                                                                metal = 0.35f;
                                                                gloss = 0.4f;
                                                                reflectivity = 0.08f;
                                                            }
                                                        } else {
                                                            let _e2327 = submat;
                                                            if (_e2327 == 19u) {
                                                                {
                                                                    gloss = 0.62f;
                                                                    reflectivity = 0.05f;
                                                                }
                                                            } else {
                                                                let _e2332 = submat;
                                                                if (_e2332 == 23u) {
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
                                                        let _e2339 = flags;
                                                        if ((_e2339 & kFlagSlot1_) != 0u) {
                                                            {
                                                                let _e2345 = t1_;
                                                                surround_a = smoothstep(0.15f, 0.55f, _e2345.w);
                                                                let _e2351 = t1_;
                                                                let _e2353 = t1_;
                                                                let _e2361 = t1_;
                                                                let _e2367 = t1_;
                                                                mint_excess = ((smoothstep(0.04f, 0.16f, (_e2351.y - (_e2353.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e2361.y)) * smoothstep(0.08f, 0.22f, _e2367.z));
                                                                let _e2372 = surround_a;
                                                                let _e2374 = mint_excess;
                                                                keep_dial = (_e2372 * (1f - (_e2374 * 0.94f)));
                                                                let _e2384 = base;
                                                                let _e2385 = keep_dial;
                                                                base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e2384, vec3(_e2385));
                                                                let _e2388 = flags;
                                                                if ((_e2388 & kFlagLampEmissive) != 0u) {
                                                                    {
                                                                        let _e2392 = base;
                                                                        let _e2393 = draw_tint;
                                                                        let _e2396 = keep_dial;
                                                                        emissive = ((_e2392 * _e2393.xyz) * _e2396);
                                                                    }
                                                                }
                                                            }
                                                        } else {
                                                            let _e2398 = flags;
                                                            if ((_e2398 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e2402 = base;
                                                                    let _e2403 = draw_tint;
                                                                    emissive = (_e2402 * _e2403.xyz);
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
                                let _e2407 = kAllowOpaqueMats;
                                let _e2408 = klass;
                                if (_e2407 && (_e2408 == kTyre)) {
                                    {
                                        let _e2411 = flags;
                                        if ((_e2411 & kFlagSlot1_) != 0u) {
                                            let _e2415 = t1_;
                                            local_93 = _e2415.xyz;
                                        } else {
                                            local_93 = vec3(0.035f);
                                        }
                                        let _e2420 = local_93;
                                        base = _e2420;
                                        let _e2421 = kIsInstPass;
                                        let _e2423 = flags;
                                        let _e2428 = frame;
                                        if ((!(_e2421) && ((_e2423 & kFlagInstanced) == 0u)) && (_e2428.damage_dirt.y > 0.01f)) {
                                            {
                                                let _e2434 = kIsPlayerDrive;
                                                if _e2434 {
                                                    let _e2437 = v_local_pos_1;
                                                    let _e2441 = v_local_pos_1;
                                                    let _e2448 = v_local_pos_1;
                                                    local_94 = (0.5f + ((0.5f * sin(((_e2437.y * 34f) + (_e2441.z * 29f)))) * cos((_e2448.x * 23f))));
                                                } else {
                                                    let _e2455 = v_local_pos_1;
                                                    let _e2459 = v_local_pos_1;
                                                    let _e2463 = v_local_pos_1;
                                                    let _e2470 = fbm(((_e2455.yz * 18f) + vec2<f32>((_e2459.x * 14f), (-(_e2463.x) * 11f))));
                                                    local_94 = _e2470;
                                                }
                                                let _e2472 = local_94;
                                                mud_n = _e2472;
                                                let _e2474 = frame;
                                                let _e2479 = mud_n;
                                                mud = clamp((_e2474.damage_dirt.y * (0.55f + (0.65f * _e2479))), 0f, 0.88f);
                                                let _e2487 = base;
                                                let _e2492 = mud;
                                                base = mix(_e2487, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2492));
                                            }
                                        }
                                        reflectivity = 0.035f;
                                        gloss = 0.18f;
                                    }
                                } else {
                                    let _e2497 = kAllowOpaqueMats;
                                    let _e2498 = kIsGlassBlend;
                                    let _e2500 = klass;
                                    if ((_e2497 || _e2498) && (_e2500 == kRim)) {
                                        {
                                            let _e2503 = submat;
                                            if (_e2503 == 1u) {
                                                local_98 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                            } else {
                                                let _e2510 = submat;
                                                if (_e2510 == 2u) {
                                                    local_97 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                                } else {
                                                    let _e2517 = submat;
                                                    let _e2520 = submat;
                                                    if ((_e2517 == 3u) || (_e2520 == 13u)) {
                                                        local_96 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                    } else {
                                                        let _e2528 = submat;
                                                        if (_e2528 == 4u) {
                                                            local_95 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                        } else {
                                                            local_95 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                        }
                                                        let _e2540 = local_95;
                                                        local_96 = _e2540;
                                                    }
                                                    let _e2542 = local_96;
                                                    local_97 = _e2542;
                                                }
                                                let _e2544 = local_97;
                                                local_98 = _e2544;
                                            }
                                            let _e2546 = local_98;
                                            rim_default = _e2546;
                                            let _e2548 = kIsInstPass;
                                            let _e2550 = frame;
                                            let _e2556 = flags;
                                            if ((!(_e2548) && (_e2550.rim_shader.w > 0.5f)) && ((_e2556 & kFlagInstanced) == 0u)) {
                                                let _e2561 = frame;
                                                local_99 = _e2561.rim_tint_dirt.xyz;
                                            } else {
                                                local_99 = vec3(1f);
                                            }
                                            let _e2567 = local_99;
                                            rim_xml_tint = _e2567;
                                            let _e2569 = submat;
                                            let _e2572 = submat;
                                            let _e2576 = submat;
                                            if (((_e2569 == 2u) || (_e2572 == 3u)) || (_e2576 == 13u)) {
                                                let _e2580 = rim_default;
                                                local_100 = _e2580;
                                            } else {
                                                let _e2581 = rim_default;
                                                let _e2582 = draw_tint;
                                                let _e2585 = rim_xml_tint;
                                                local_100 = ((_e2581 * _e2582.xyz) * _e2585);
                                            }
                                            let _e2588 = local_100;
                                            rim_paint = _e2588;
                                            let _e2590 = draw;
                                            wblur = clamp(_e2590.params.w, 0f, 1f);
                                            let _e2597 = flags;
                                            if ((_e2597 & kFlagBlurRim) != 0u) {
                                                {
                                                    let _e2603 = wblur;
                                                    blur_vis = smoothstep(0.05f, 0.55f, _e2603);
                                                    let _e2606 = blur_vis;
                                                    if (_e2606 <= 0.004f) {
                                                        discard;
                                                    }
                                                    let _e2609 = flags;
                                                    if ((_e2609 & kFlagSlot1_) != 0u) {
                                                        let _e2613 = t1_;
                                                        local_101 = _e2613;
                                                    } else {
                                                        let _e2614 = t0_;
                                                        local_101 = _e2614;
                                                    }
                                                    let _e2616 = local_101;
                                                    btex = _e2616;
                                                    let _e2618 = rim_paint;
                                                    let _e2619 = btex;
                                                    let _e2621 = draw_tint;
                                                    let _e2624 = rim_xml_tint;
                                                    base = mix(_e2618, ((_e2619.xyz * _e2621.xyz) * _e2624), vec3(0.85f));
                                                    let _e2629 = btex;
                                                    let _e2631 = blur_vis;
                                                    alpha_2 = clamp((_e2629.w * _e2631), 0f, 1f);
                                                    let _e2636 = alpha_2;
                                                    if (_e2636 <= 0.01f) {
                                                        discard;
                                                    }
                                                }
                                            } else {
                                                let _e2639 = kAllowOpaqueMats;
                                                if _e2639 {
                                                    {
                                                        let _e2640 = flags;
                                                        let _e2644 = wblur;
                                                        if (((_e2640 & kFlagHasBlurMesh) != 0u) && (_e2644 > 0.45f)) {
                                                            {
                                                                let _e2650 = wblur;
                                                                fade_out = smoothstep(0.45f, 0.85f, _e2650);
                                                                let _e2653 = fade_out;
                                                                let _e2656 = ign_shadow();
                                                                let _e2657 = fade_out;
                                                                if ((_e2653 >= 0.99f) || (_e2656 < _e2657)) {
                                                                    discard;
                                                                }
                                                            }
                                                        }
                                                        let _e2660 = flags;
                                                        if ((_e2660 & kFlagNoSlot0_) == 0u) {
                                                            {
                                                                let _e2664 = rim_paint;
                                                                let _e2665 = t0_;
                                                                let _e2667 = t0_;
                                                                base = mix(_e2664, _e2665.xyz, vec3(_e2667.w));
                                                            }
                                                        } else {
                                                            {
                                                                let _e2671 = rim_paint;
                                                                base = _e2671;
                                                            }
                                                        }
                                                        let _e2673 = kIsInstPass;
                                                        let _e2676 = flags;
                                                        let _e2681 = wblur;
                                                        let _e2685 = flags;
                                                        if ((((!(kMobileFast) && !(_e2673)) && ((_e2676 & kFlagHasBlurMesh) == 0u)) && (_e2681 > 0.01f)) && ((_e2685 & kFlagNoSlot0_) == 0u)) {
                                                            {
                                                                let _e2690 = v_uv0_1;
                                                                duv_1 = (_e2690 - vec2(0.5f));
                                                                let _e2695 = base;
                                                                acc = _e2695;
                                                                let _e2697 = wblur;
                                                                span = (_e2697 * 0.52f);
                                                                loop {
                                                                    let _e2704 = k_1;
                                                                    if !((_e2704 <= 3i)) {
                                                                        break;
                                                                    }
                                                                    {
                                                                        let _e2711 = k_1;
                                                                        if (_e2711 == 0i) {
                                                                            continue;
                                                                        }
                                                                        let _e2714 = k_1;
                                                                        let _e2716 = span;
                                                                        a_1 = (f32(_e2714) * (_e2716 / 3f));
                                                                        let _e2721 = a_1;
                                                                        ca = cos(_e2721);
                                                                        let _e2724 = a_1;
                                                                        sa = sin(_e2724);
                                                                        let _e2729 = ca;
                                                                        let _e2730 = duv_1;
                                                                        let _e2733 = sa;
                                                                        let _e2734 = duv_1;
                                                                        let _e2738 = sa;
                                                                        let _e2739 = duv_1;
                                                                        let _e2742 = ca;
                                                                        let _e2743 = duv_1;
                                                                        ruv = (vec2(0.5f) + vec2<f32>(((_e2729 * _e2730.x) - (_e2733 * _e2734.y)), ((_e2738 * _e2739.x) + (_e2742 * _e2743.y))));
                                                                        let _e2750 = ruv;
                                                                        let _e2751 = textureSample(slot0_tex, slot0_smp, _e2750);
                                                                        s0_1 = _e2751;
                                                                        let _e2753 = acc;
                                                                        let _e2754 = rim_paint;
                                                                        let _e2755 = s0_1;
                                                                        let _e2757 = s0_1;
                                                                        acc = (_e2753 + mix(_e2754, _e2755.xyz, vec3(_e2757.w)));
                                                                    }
                                                                    continuing {
                                                                        let _e2708 = k_1;
                                                                        k_1 = (_e2708 + 1i);
                                                                    }
                                                                }
                                                                let _e2762 = base;
                                                                let _e2763 = acc;
                                                                let _e2767 = wblur;
                                                                base = mix(_e2762, (_e2763 / vec3(7f)), vec3((_e2767 * 0.92f)));
                                                                let _e2772 = base;
                                                                let _e2773 = base;
                                                                let _e2782 = wblur;
                                                                base = mix(_e2772, (vec3(dot(_e2773, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2782 * 0.22f)));
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2787 = submat;
                                            if (_e2787 == 1u) {
                                                {
                                                    metal = 0.94f;
                                                    gloss = 0.96f;
                                                    reflectivity = 0.72f;
                                                }
                                            } else {
                                                let _e2793 = submat;
                                                if (_e2793 == 2u) {
                                                    {
                                                        metal = 0.12f;
                                                        gloss = 0.22f;
                                                        reflectivity = 0.03f;
                                                    }
                                                } else {
                                                    let _e2799 = submat;
                                                    let _e2802 = submat;
                                                    if ((_e2799 == 3u) || (_e2802 == 13u)) {
                                                        {
                                                            metal = 0.65f;
                                                            gloss = 0.52f;
                                                            reflectivity = 0.24f;
                                                        }
                                                    } else {
                                                        let _e2809 = submat;
                                                        if (_e2809 == 4u) {
                                                            {
                                                                metal = 0.72f;
                                                                gloss = 0.7f;
                                                                reflectivity = 0.35f;
                                                            }
                                                        } else {
                                                            {
                                                                let _e2817 = wblur;
                                                                gloss = mix(0.8f, 0.9f, _e2817);
                                                                metal = 0.66f;
                                                                let _e2820 = kIsInstPass;
                                                                let _e2822 = frame;
                                                                let _e2828 = flags;
                                                                if ((!(_e2820) && (_e2822.rim_shader.w > 0.5f)) && ((_e2828 & kFlagInstanced) == 0u)) {
                                                                    let _e2834 = frame;
                                                                    let _e2838 = frame;
                                                                    local_102 = clamp(((0.42f * _e2834.rim_shader.y) * _e2838.rim_shader.z), 0.08f, 0.9f);
                                                                } else {
                                                                    local_102 = 0.42f;
                                                                }
                                                                let _e2847 = local_102;
                                                                reflectivity = _e2847;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    } else {
                                        let _e2848 = kAllowOpaqueMats;
                                        let _e2849 = kIsGlassBlend;
                                        let _e2851 = klass;
                                        if ((_e2848 || _e2849) && (_e2851 == kChrome)) {
                                            {
                                                let _e2854 = draw;
                                                wblur_1 = clamp(_e2854.params.w, 0f, 1f);
                                                let _e2861 = flags;
                                                if ((_e2861 & kFlagBlurRim) != 0u) {
                                                    {
                                                        let _e2867 = wblur_1;
                                                        blur_vis_1 = smoothstep(0.05f, 0.55f, _e2867);
                                                        let _e2870 = blur_vis_1;
                                                        if (_e2870 <= 0.004f) {
                                                            discard;
                                                        }
                                                        let _e2873 = flags;
                                                        if ((_e2873 & kFlagSlot1_) != 0u) {
                                                            let _e2877 = t1_;
                                                            local_103 = _e2877;
                                                        } else {
                                                            let _e2878 = t0_;
                                                            local_103 = _e2878;
                                                        }
                                                        let _e2880 = local_103;
                                                        btex_1 = _e2880;
                                                        let _e2886 = btex_1;
                                                        base = mix(vec3<f32>(0.76f, 0.78f, 0.82f), _e2886.xyz, vec3(0.75f));
                                                        let _e2891 = btex_1;
                                                        let _e2893 = blur_vis_1;
                                                        alpha_2 = clamp((_e2891.w * _e2893), 0f, 1f);
                                                        let _e2898 = alpha_2;
                                                        if (_e2898 <= 0.01f) {
                                                            discard;
                                                        }
                                                    }
                                                } else {
                                                    let _e2901 = kAllowOpaqueMats;
                                                    if _e2901 {
                                                        {
                                                            let _e2902 = flags;
                                                            let _e2906 = wblur_1;
                                                            if (((_e2902 & kFlagHasBlurMesh) != 0u) && (_e2906 > 0.45f)) {
                                                                {
                                                                    let _e2912 = wblur_1;
                                                                    fade_out_1 = smoothstep(0.45f, 0.85f, _e2912);
                                                                    let _e2915 = fade_out_1;
                                                                    let _e2918 = ign_shadow();
                                                                    let _e2919 = fade_out_1;
                                                                    if ((_e2915 >= 0.99f) || (_e2918 < _e2919)) {
                                                                        discard;
                                                                    }
                                                                }
                                                            }
                                                            let _e2923 = kIsInstPass;
                                                            let _e2926 = flags;
                                                            let _e2931 = wblur_1;
                                                            let _e2935 = flags;
                                                            if ((((!(kMobileFast) && !(_e2923)) && ((_e2926 & kFlagHasBlurMesh) == 0u)) && (_e2931 > 0.01f)) && ((_e2935 & kFlagNoSlot0_) == 0u)) {
                                                                {
                                                                    let _e2940 = v_uv0_1;
                                                                    duv_2 = (_e2940 - vec2(0.5f));
                                                                    let _e2945 = t0_;
                                                                    acc_1 = _e2945.xyz;
                                                                    let _e2948 = wblur_1;
                                                                    span_1 = (_e2948 * 0.52f);
                                                                    loop {
                                                                        let _e2955 = k_2;
                                                                        if !((_e2955 <= 3i)) {
                                                                            break;
                                                                        }
                                                                        {
                                                                            let _e2962 = k_2;
                                                                            if (_e2962 == 0i) {
                                                                                continue;
                                                                            }
                                                                            let _e2965 = k_2;
                                                                            let _e2967 = span_1;
                                                                            a_2 = (f32(_e2965) * (_e2967 / 3f));
                                                                            let _e2972 = a_2;
                                                                            ca_1 = cos(_e2972);
                                                                            let _e2975 = a_2;
                                                                            sa_1 = sin(_e2975);
                                                                            let _e2980 = ca_1;
                                                                            let _e2981 = duv_2;
                                                                            let _e2984 = sa_1;
                                                                            let _e2985 = duv_2;
                                                                            let _e2989 = sa_1;
                                                                            let _e2990 = duv_2;
                                                                            let _e2993 = ca_1;
                                                                            let _e2994 = duv_2;
                                                                            ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2980 * _e2981.x) - (_e2984 * _e2985.y)), ((_e2989 * _e2990.x) + (_e2993 * _e2994.y))));
                                                                            let _e3001 = acc_1;
                                                                            let _e3002 = ruv_1;
                                                                            let _e3003 = textureSample(slot0_tex, slot0_smp, _e3002);
                                                                            acc_1 = (_e3001 + _e3003.xyz);
                                                                        }
                                                                        continuing {
                                                                            let _e2959 = k_2;
                                                                            k_2 = (_e2959 + 1i);
                                                                        }
                                                                    }
                                                                    let _e3006 = base;
                                                                    let _e3007 = acc_1;
                                                                    let _e3011 = wblur_1;
                                                                    base = mix(_e3006, (_e3007 / vec3(7f)), vec3((_e3011 * 0.88f)));
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                let _e3016 = submat;
                                                if (_e3016 == 24u) {
                                                    {
                                                        let _e3019 = flags;
                                                        if ((_e3019 & kFlagSlot1_) != 0u) {
                                                            let _e3023 = t1_;
                                                            local_104 = (_e3023.xyz * 0.55f);
                                                        } else {
                                                            local_104 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                        }
                                                        let _e3032 = local_104;
                                                        base = _e3032;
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
                                            let _e3039 = kAllowOpaqueMats;
                                            let _e3040 = klass;
                                            if (_e3039 && (_e3040 == kWorld)) {
                                                {
                                                    let _e3043 = draw_tint;
                                                    base = _e3043.xyz;
                                                    reflectivity = 0.02f;
                                                    gloss = 0.05f;
                                                }
                                            } else {
                                                let _e3047 = kAllowOpaqueMats;
                                                let _e3048 = klass;
                                                if (_e3047 && (_e3048 == kCarbon)) {
                                                    {
                                                        let _e3051 = t0_;
                                                        let _e3053 = flags;
                                                        if ((_e3053 & kFlagSlot1_) != 0u) {
                                                            let _e3057 = t1_;
                                                            local_105 = _e3057.xyz;
                                                        } else {
                                                            local_105 = vec3(1f);
                                                        }
                                                        let _e3062 = local_105;
                                                        base = (_e3051.xyz * _e3062);
                                                        is_clearcoat = true;
                                                        paint_metallic = 0.12f;
                                                        paint_scale = 0.85f;
                                                        reflectivity = 0.06f;
                                                        gloss = 0.88f;
                                                    }
                                                } else {
                                                    let _e3069 = kAllowOpaqueMats;
                                                    let _e3070 = klass;
                                                    if (_e3069 && (_e3070 == kOpaque)) {
                                                        {
                                                            let _e3073 = flags;
                                                            let _e3077 = flags;
                                                            let _e3082 = flags;
                                                            let _e3087 = t0_;
                                                            if (((((_e3073 & kFlagCutout) != 0u) && ((_e3077 & kFlagGrille) == 0u)) && ((_e3082 & kFlagNoSlot0_) == 0u)) && (_e3087.w < 0.5f)) {
                                                                discard;
                                                            }
                                                            let _e3092 = flags;
                                                            if ((_e3092 & kFlagGrille) != 0u) {
                                                                {
                                                                    gloss = 0.25f;
                                                                    reflectivity = 0.04f;
                                                                }
                                                            } else {
                                                                let _e3098 = flags;
                                                                if ((_e3098 & kFlagFlat) != 0u) {
                                                                    {
                                                                        gloss = 0.15f;
                                                                        reflectivity = 0.03f;
                                                                    }
                                                                } else {
                                                                    let _e3104 = submat;
                                                                    if (_e3104 == 18u) {
                                                                        {
                                                                            let _e3107 = flags;
                                                                            if ((_e3107 & kFlagNoSlot0_) == 0u) {
                                                                                let _e3113 = t0_;
                                                                                local_106 = mix(vec3(0.35f), clamp(_e3113.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                            } else {
                                                                                local_106 = vec3(1f);
                                                                            }
                                                                            let _e3126 = local_106;
                                                                            ao = _e3126;
                                                                            let _e3128 = flags;
                                                                            if ((_e3128 & kFlagSlot1_) != 0u) {
                                                                                let _e3136 = t1_;
                                                                                local_107 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e3136.xyz * 0.35f), vec3(0.7f));
                                                                            } else {
                                                                                local_107 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                            }
                                                                            let _e3148 = local_107;
                                                                            uc = _e3148;
                                                                            let _e3150 = uc;
                                                                            let _e3151 = ao;
                                                                            base = (_e3150 * _e3151);
                                                                            gloss = 0.1f;
                                                                            reflectivity = 0.02f;
                                                                        }
                                                                    } else {
                                                                        let _e3155 = flags;
                                                                        if ((_e3155 & kFlagNoSlot0_) != 0u) {
                                                                            {
                                                                                base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                                gloss = 0.15f;
                                                                                reflectivity = 0.025f;
                                                                            }
                                                                        } else {
                                                                            let _e3165 = t0_;
                                                                            let _e3169 = n_geom;
                                                                            if ((_e3165.w < 0.1f) && (_e3169.y < -0.45f)) {
                                                                                {
                                                                                    let _e3181 = t0_;
                                                                                    base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e3181.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e3199 = flags;
            let _e3204 = klass;
            let _e3206 = klass;
            let _e3209 = klass;
            let _e3212 = klass;
            let _e3215 = klass;
            let _e3217 = flags;
            if ((((kCarPassMode == 0i) || (kCarPassMode == 5i)) && ((_e3199 & kFlagInstanced) == 0u)) && (((((_e3204 == kPaint) || (_e3206 == kOpaque)) || (_e3209 == kCarbon)) || (_e3212 == kRim)) || ((_e3215 == kLamp) && ((_e3217 & kFlagDamageMap) != 0u)))) {
                {
                    let _e3226 = v_local_pos_1;
                    let _e3230 = frame;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e3226.z)) * _e3230.damage_zones.x);
                    let _e3237 = v_local_pos_1;
                    let _e3240 = frame;
                    z_rear = (smoothstep(0.65f, 1.95f, _e3237.z) * _e3240.damage_zones.y);
                    let _e3247 = v_local_pos_1;
                    let _e3251 = frame;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e3247.x)) * _e3251.damage_zones.z);
                    let _e3258 = v_local_pos_1;
                    let _e3261 = frame;
                    x_right = (smoothstep(0.5f, 0.95f, _e3258.x) * _e3261.damage_zones.w);
                    let _e3266 = z_front;
                    let _e3267 = z_rear;
                    let _e3269 = x_left;
                    let _e3270 = x_right;
                    local_dmg = clamp(max(max(_e3266, _e3267), max(_e3269, _e3270)), 0f, 1f);
                    let _e3277 = local_dmg;
                    let _e3280 = frame;
                    if ((_e3277 > 0.02f) && (_e3280.damage_dirt.w > 0.01f)) {
                        {
                            let _e3286 = local_dmg;
                            let _e3287 = frame;
                            dmg_amt = clamp((_e3286 * _e3287.damage_dirt.w), 0f, 1f);
                            let _e3295 = kIsPlayerDrive;
                            if (kMobileFast || _e3295) {
                                local_108 = 0.55f;
                            } else {
                                let _e3300 = v_local_pos_1;
                                let _e3304 = v_local_pos_1;
                                let _e3309 = v_local_pos_1;
                                let _e3314 = fbm(vec2<f32>(((_e3300.z * 7.5f) + (_e3304.x * 3f)), (_e3309.y * 22f)));
                                local_108 = smoothstep(0.48f, 0.84f, _e3314);
                            }
                            let _e3317 = local_108;
                            streak = _e3317;
                            let _e3326 = flags;
                            if ((_e3326 & kFlagDamageMap) != 0u) {
                                {
                                    let _e3330 = v_uv0_1;
                                    let _e3331 = textureSample(damage_map_tex, damage_map_smp, _e3330);
                                    dm = _e3331;
                                    let _e3333 = dm;
                                    let _e3335 = t0_;
                                    alpha_delta = clamp((_e3333.w - _e3335.w), 0f, 1f);
                                    let _e3344 = dm;
                                    let _e3346 = t0_;
                                    let _e3352 = t0_;
                                    let _e3354 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e3344.xyz - _e3346.xyz))) * step(0.95f, min(_e3352.w, _e3354.w)));
                                    let _e3360 = alpha_delta;
                                    let _e3361 = opaque_delta;
                                    tex_dmg = max(_e3360, _e3361);
                                    let _e3364 = tex_dmg;
                                    let _e3367 = dmg_amt;
                                    let _e3372 = dmg_amt;
                                    scratch_mask = clamp(((_e3364 * smoothstep(0.02f, 0.55f, _e3367)) * (0.45f + (0.55f * _e3372))), 0f, 0.92f);
                                    let _e3379 = dm;
                                    dm_safe = min(_e3379.xyz, vec3(0.36f));
                                    let _e3395 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e3395)));
                                    let _e3400 = dm_safe;
                                    let _e3401 = bare_metal;
                                    let _e3404 = tex_dmg;
                                    dmg_col = mix(_e3400, _e3401, vec3((smoothstep(0.5f, 0.9f, _e3404) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e3410 = v_uv0_1;
                                    let _e3413 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3410 * 4f));
                                    dp_4 = _e3413.xyz;
                                    let _e3416 = streak;
                                    let _e3417 = dmg_amt;
                                    scratch_mask = clamp(((_e3416 * _e3417) * 0.65f), 0f, 0.65f);
                                    let _e3428 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e3428, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e3435 = base;
                            let _e3436 = dmg_col;
                            let _e3437 = scratch_mask;
                            base = mix(_e3435, _e3436, vec3(_e3437));
                            let _e3440 = gloss;
                            let _e3442 = scratch_mask;
                            gloss = mix(_e3440, 0.14f, (_e3442 * 0.85f));
                            let _e3446 = metal;
                            let _e3450 = scratch_mask;
                            metal = mix(_e3446, 0.45f, smoothstep(0.5f, 0.88f, _e3450));
                            let _e3453 = coat_mask;
                            let _e3455 = scratch_mask;
                            coat_mask = (_e3453 * (1f - (_e3455 * 0.92f)));
                        }
                    }
                    let _e3460 = frame;
                    if (_e3460.damage_dirt.x > 0.01f) {
                        {
                            let _e3468 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e3468.y));
                            let _e3473 = v_local_pos_1;
                            let _e3477 = v_local_pos_1;
                            let _e3481 = v_local_pos_1;
                            dirt_uv = ((_e3473.xz * 0.75f) + vec2<f32>((_e3477.y * 0.9f), (_e3481.y * 0.6f)));
                            let _e3488 = dirt_uv;
                            let _e3491 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e3488 * 2.5f));
                            dpat = _e3491;
                            let _e3493 = frame;
                            has_car_dirt = ((u32((max(_e3493.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u);
                            let _e3510 = has_car_dirt;
                            let _e3511 = flags;
                            let _e3516 = klass;
                            if ((_e3510 && ((_e3511 & kFlagNoSlot0_) == 0u)) && (_e3516 != kRim)) {
                                {
                                    let _e3519 = v_uv0_1;
                                    let _e3520 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e3519);
                                    dmsk = _e3520;
                                    let _e3522 = dmsk;
                                    let _e3524 = dmsk;
                                    let _e3526 = dmsk;
                                    m_1 = clamp(max(_e3522.x, max(_e3524.y, _e3526.w)), 0.05f, 1f);
                                    let _e3533 = frame;
                                    let _e3538 = low_mask;
                                    let _e3541 = m_1;
                                    dirt = clamp(((_e3533.damage_dirt.x * mix(0.45f, 1.05f, _e3538)) * _e3541), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e3546 = dirt_uv;
                                    let _e3549 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e3546 * 1.2f));
                                    dmsk_1 = _e3549;
                                    let _e3551 = dmsk_1;
                                    let _e3553 = dmsk_1;
                                    m_1 = clamp(max(_e3551.x, _e3553.w), 0.15f, 1f);
                                    let _e3559 = frame;
                                    let _e3562 = low_mask;
                                    let _e3568 = m_1;
                                    dirt = clamp(((_e3559.damage_dirt.x * ((_e3562 * 0.85f) + 0.2f)) * _e3568), 0f, 0.88f);
                                }
                            }
                            let _e3577 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3577.xyz * 0.45f), vec3(0.65f));
                            let _e3585 = base;
                            let _e3586 = mud_col;
                            let _e3587 = dirt;
                            base = mix(_e3585, _e3586, vec3(_e3587));
                            let _e3590 = gloss;
                            let _e3592 = dirt;
                            gloss = mix(_e3590, 0.08f, (_e3592 * 0.92f));
                            let _e3596 = metal;
                            let _e3598 = dirt;
                            metal = mix(_e3596, 0f, (_e3598 * 0.95f));
                            let _e3602 = coat_mask;
                            let _e3604 = dirt;
                            coat_mask = (_e3602 * (1f - (_e3604 * 0.95f)));
                        }
                    }
                }
            }
            let _e3611 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3611);
            let _e3614 = klass;
            let _e3616 = klass;
            let _e3619 = klass;
            let _e3621 = submat;
            if (((_e3614 == kInterior) || (_e3616 == kGauge)) || ((_e3619 == kChrome) && (_e3621 == 24u))) {
                let _e3626 = occlusion;
                occlusion = (_e3626 * 0.72f);
            }
            let _e3629 = frame;
            key = normalize(_e3629.key_light.xyz);
            let _e3634 = view;
            let _e3635 = key;
            h_6 = normalize((_e3634 + _e3635));
            let _e3639 = n_6;
            let _e3640 = h_6;
            nh_3 = max(dot(_e3639, _e3640), 0f);
            let _e3645 = n_6;
            let _e3646 = key;
            ndl = max(dot(_e3645, _e3646), 0f);
            let _e3665 = occlusion;
            occ_refl = _e3665;
            let _e3672 = frame;
            if (kDriveMode || (_e3672.drive.w > 0.5f)) {
                {
                    let _e3678 = frame;
                    let _e3681 = frame;
                    if (dot(_e3678.drive.xyz, _e3681.drive.xyz) > 0.000001f) {
                        let _e3687 = frame;
                        local_109 = normalize(_e3687.drive.xyz);
                    } else {
                        local_109 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e3696 = local_109;
                    up_3 = _e3696;
                    let _e3697 = frame;
                    if (_e3697.car_sun_color.w >= 0f) {
                        let _e3702 = frame;
                        local_111 = _e3702.car_sun_color.xyz;
                    } else {
                        let _e3705 = frame;
                        if (_e3705.sun_color.w >= 0f) {
                            let _e3710 = frame;
                            local_110 = (_e3710.sun_color.xyz * 0.48f);
                        } else {
                            local_110 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3726 = local_110;
                        local_111 = _e3726;
                    }
                    let _e3728 = local_111;
                    sun_col_1 = _e3728;
                    let _e3730 = frame;
                    if (_e3730.sun_color.w >= 0f) {
                        let _e3735 = frame;
                        local_112 = _e3735.car_light_top.xyz;
                    } else {
                        local_112 = kSkyColour;
                    }
                    let _e3739 = local_112;
                    sky_col = _e3739;
                    let _e3741 = frame;
                    if (_e3741.sun_color.w >= 0f) {
                        let _e3746 = frame;
                        local_113 = _e3746.car_light_bot.xyz;
                    } else {
                        local_113 = kGroundColour;
                    }
                    let _e3750 = local_113;
                    gnd_col_1 = _e3750;
                    let _e3752 = gnd_col_1;
                    if (dot(_e3752, vec3(1f)) < 0.02f) {
                        {
                            let _e3758 = frame;
                            if (_e3758.sun_color.w >= 0f) {
                                let _e3763 = frame;
                                local_114 = _e3763.ground_color.xyz;
                            } else {
                                local_114 = kGroundColour;
                            }
                            let _e3767 = local_114;
                            world_gnd = _e3767;
                            let _e3769 = world_gnd;
                            let _e3772 = sky_col;
                            gnd_col_1 = max((_e3769 * 0.45f), (_e3772 * 0.16f));
                        }
                    }
                    let _e3776 = frame;
                    if (_e3776.sun_color.w >= 0f) {
                        let _e3781 = frame;
                        local_115 = clamp(_e3781.sun_color.w, 0f, 1f);
                    } else {
                        let _e3787 = frame;
                        local_115 = clamp(_e3787.shadow.z, 0f, 1f);
                    }
                    let _e3794 = local_115;
                    shadow_scale = _e3794;
                    let _e3796 = shadow_scale;
                    let _e3799 = ndl;
                    if ((_e3796 > 0.001f) && (_e3799 > 0f)) {
                        let _e3803 = v_position_1;
                        let _e3804 = n_geom;
                        let _e3805 = drive_shadow(_e3803, _e3804);
                        local_116 = _e3805;
                    } else {
                        local_116 = 1f;
                    }
                    let _e3808 = local_116;
                    raw_lit = _e3808;
                    let _e3812 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3812);
                    let _e3817 = raw_lit;
                    let _e3818 = term_w;
                    let _e3820 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3817, _e3818), _e3820);
                    let _e3822 = frame;
                    if (_e3822.sun_color.w >= 0f) {
                        let _e3827 = frame;
                        local_117 = max(_e3827.car_light_top.w, 0.01f);
                    } else {
                        local_117 = 1f;
                    }
                    let _e3834 = local_117;
                    ibl_amb = _e3834;
                    let _e3837 = lit_2;
                    let _e3839 = shadow_scale;
                    let _e3841 = shadow_ambient_tint(((1f - _e3837) * _e3839));
                    sh_amb_tint = _e3841;
                    let _e3843 = sun_col_1;
                    let _e3844 = ndl;
                    let _e3846 = lit_2;
                    let _e3850 = occlusion;
                    let _e3853 = gnd_col_1;
                    let _e3854 = sky_col;
                    let _e3857 = n_6;
                    let _e3858 = up_3;
                    let _e3864 = ibl_amb;
                    let _e3866 = occlusion;
                    let _e3868 = sh_amb_tint;
                    diffuse_light = ((((_e3843 * _e3844) * _e3846) * mix(0.6f, 1f, _e3850)) + (((mix(_e3853, _e3854, vec3((0.5f + (0.5f * dot(_e3857, _e3858))))) * _e3864) * _e3866) * _e3868));
                    if kMobileFast {
                        local_118 = 6i;
                    } else {
                        local_118 = 16i;
                    }
                    let _e3874 = local_118;
                    hl_cap = _e3874;
                    let _e3876 = headlights;
                    let _e3882 = hl_cap;
                    hl_count = min(i32((_e3876.count_night.x + 0.5f)), _e3882);
                    let _e3885 = headlights;
                    hl_night = _e3885.count_night.y;
                    let _e3889 = hl_count;
                    let _e3892 = hl_night;
                    if ((_e3889 > 0i) && (_e3892 > 0.004f)) {
                        {
                            loop {
                                let _e3901 = i_3;
                                let _e3902 = hl_count;
                                if !((_e3901 < _e3902)) {
                                    break;
                                }
                                {
                                    let _e3908 = i_3;
                                    let _e3911 = headlights.beams[_e3908];
                                    origin = _e3911.origin_range.xyz;
                                    let _e3915 = i_3;
                                    let _e3918 = headlights.beams[_e3915];
                                    range = _e3918.origin_range.w;
                                    let _e3922 = v_position_1;
                                    let _e3923 = origin;
                                    to_p = (_e3922 - _e3923);
                                    let _e3926 = to_p;
                                    let _e3927 = to_p;
                                    d2_1 = dot(_e3926, _e3927);
                                    let _e3930 = d2_1;
                                    let _e3931 = range;
                                    let _e3932 = range;
                                    let _e3935 = d2_1;
                                    if ((_e3930 >= (_e3931 * _e3932)) || (_e3935 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3939 = i_3;
                                    let _e3942 = headlights.beams[_e3939];
                                    bdir = _e3942.dir_power.xyz;
                                    let _e3946 = to_p;
                                    let _e3947 = bdir;
                                    if (dot(_e3946, _e3947) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3951 = i_3;
                                    let _e3954 = headlights.beams[_e3951];
                                    let _e3956 = v_position_1;
                                    c_8 = (_e3954.proj * vec4<f32>(_e3956.x, _e3956.y, _e3956.z, 1f));
                                    let _e3964 = c_8;
                                    if (_e3964.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3968 = c_8;
                                    let _e3970 = c_8;
                                    buv = (((_e3968.xy / vec2(_e3970.w)) * 0.5f) + vec2(0.5f));
                                    let _e3980 = buv;
                                    let _e3984 = buv;
                                    let _e3989 = buv;
                                    let _e3994 = buv;
                                    if ((((_e3980.x <= 0f) || (_e3984.x >= 1f)) || (_e3989.y <= 0f)) || (_e3994.y >= 1f)) {
                                        continue;
                                    }
                                    let _e3999 = buv;
                                    let _e4000 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3999);
                                    ck = _e4000;
                                    let _e4002 = ck;
                                    let _e4004 = ck;
                                    let _e4007 = ck;
                                    let _e4010 = ck;
                                    pattern = (max(max(_e4002.x, _e4004.y), _e4007.z) * max(_e4010.w, 0.25f));
                                    let _e4016 = d2_1;
                                    dist = sqrt(_e4016);
                                    let _e4020 = dist;
                                    let _e4021 = range;
                                    att = pow(clamp(f32((1f - (_e4020 / _e4021))), 0f, 1f), 1.45f);
                                    let _e4033 = buv;
                                    let _e4040 = buv;
                                    let _e4048 = buv;
                                    let _e4056 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e4033.x)) * (1f - smoothstep(0.92f, 1f, f32(_e4040.x)))) * smoothstep(0f, 0.08f, f32(_e4048.y))) * (1f - smoothstep(0.92f, 1f, f32(_e4056.y))));
                                    let _e4063 = n_6;
                                    let _e4064 = to_p;
                                    let _e4066 = dist;
                                    facing = max(dot(_e4063, vec3<f32>((-(_e4064) / vec3(_e4066)))), 0f);
                                    let _e4074 = hl_sum;
                                    let _e4075 = i_3;
                                    let _e4078 = headlights.beams[_e4075];
                                    let _e4081 = pattern;
                                    let _e4083 = att;
                                    let _e4085 = edge_1;
                                    let _e4087 = facing;
                                    let _e4089 = i_3;
                                    let _e4092 = headlights.beams[_e4089];
                                    hl_sum = (_e4074 + (((((_e4078.color.xyz * _e4081) * _e4083) * _e4085) * _e4087) * _e4092.dir_power.w));
                                }
                                continuing {
                                    let _e3905 = i_3;
                                    i_3 = (_e3905 + 1i);
                                }
                            }
                            let _e4097 = diffuse_light;
                            let _e4098 = hl_sum;
                            let _e4099 = hl_night;
                            diffuse_light = (_e4097 + ((_e4098 * _e4099) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_119 = 2i;
                    } else {
                        local_119 = 6i;
                    }
                    let _e4107 = local_119;
                    dyn_cap = _e4107;
                    let _e4109 = frame;
                    let _e4116 = dyn_cap;
                    dyn_count = clamp(i32((_e4109.dyn_light_meta.x + 0.5f)), 0i, _e4116);
                    let _e4119 = dyn_count;
                    if (_e4119 > 0i) {
                        {
                            let _e4127 = gloss;
                            std_pow = mix(12f, 220f, _e4127);
                            loop {
                                let _e4132 = i_4;
                                let _e4133 = dyn_count;
                                if !((_e4132 < _e4133)) {
                                    break;
                                }
                                {
                                    let _e4139 = i_4;
                                    let _e4142 = frame.dyn_light_pos[_e4139];
                                    lpos = _e4142.xyz;
                                    let _e4145 = i_4;
                                    let _e4148 = frame.dyn_light_pos[_e4145];
                                    radius_1 = max(_e4148.w, 0.5f);
                                    let _e4153 = lpos;
                                    let _e4154 = v_position_1;
                                    to_l = (_e4153 - _e4154);
                                    let _e4157 = to_l;
                                    let _e4158 = to_l;
                                    d2_2 = dot(_e4157, _e4158);
                                    let _e4161 = radius_1;
                                    let _e4162 = radius_1;
                                    r2_ = (_e4161 * _e4162);
                                    let _e4165 = d2_2;
                                    let _e4166 = r2_;
                                    let _e4168 = d2_2;
                                    if ((_e4165 >= _e4166) || (_e4168 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e4172 = d2_2;
                                    dist_1 = sqrt(_e4172);
                                    let _e4175 = to_l;
                                    let _e4176 = dist_1;
                                    L = vec3<f32>((_e4175 / vec3(_e4176)));
                                    let _e4181 = n_6;
                                    let _e4182 = L;
                                    ndl_l = max(dot(_e4181, _e4182), 0f);
                                    let _e4187 = ndl_l;
                                    if (_e4187 <= 0.001f) {
                                        continue;
                                    }
                                    let _e4190 = d2_2;
                                    let _e4191 = r2_;
                                    ratio = f32((_e4190 / _e4191));
                                    let _e4196 = ratio;
                                    let _e4197 = ratio;
                                    win = clamp((1f - (_e4196 * _e4197)), 0f, 1f);
                                    let _e4204 = win;
                                    let _e4205 = win;
                                    let _e4209 = d2_2;
                                    att_1 = ((_e4204 * _e4205) / f32((1f + (0.28f * _e4209))));
                                    let _e4215 = i_4;
                                    let _e4218 = frame.dyn_light_col[_e4215];
                                    let _e4220 = att_1;
                                    lcol = (_e4218.xyz * _e4220);
                                    let _e4223 = i_4;
                                    let _e4226 = frame.dyn_light_col[_e4223];
                                    spec_s = max(_e4226.w, 0f);
                                    let _e4231 = dyn_diff;
                                    let _e4232 = lcol;
                                    let _e4233 = ndl_l;
                                    dyn_diff = (_e4231 + (_e4232 * _e4233));
                                    if !(kMobileFast) {
                                        {
                                            let _e4237 = L;
                                            let _e4238 = view;
                                            H_l = normalize((_e4237 + _e4238));
                                            let _e4242 = n_6;
                                            let _e4243 = H_l;
                                            nh_l = max(dot(_e4242, _e4243), 0f);
                                            let _e4248 = dyn_spec_coat;
                                            let _e4249 = lcol;
                                            let _e4250 = nh_l;
                                            let _e4252 = ggx_d(_e4250, 0.09f);
                                            let _e4256 = ndl_l;
                                            let _e4258 = spec_s;
                                            dyn_spec_coat = (_e4248 + (((_e4249 * (_e4252 * 0.045f)) * _e4256) * _e4258));
                                            let _e4261 = dyn_spec_std;
                                            let _e4262 = lcol;
                                            let _e4263 = nh_l;
                                            let _e4264 = std_pow;
                                            let _e4267 = std_pow;
                                            let _e4273 = ndl_l;
                                            let _e4275 = gloss;
                                            let _e4277 = spec_s;
                                            dyn_spec_std = (_e4261 + (((((_e4262 * pow(_e4263, _e4264)) * ((_e4267 + 8f) * 0.035f)) * _e4273) * _e4275) * _e4277));
                                        }
                                    }
                                }
                                continuing {
                                    let _e4136 = i_4;
                                    i_4 = (_e4136 + 1i);
                                }
                            }
                            let _e4280 = diffuse_light;
                            let _e4281 = dyn_diff;
                            diffuse_light = (_e4280 + _e4281);
                        }
                    }
                    let _e4283 = sun_col_1;
                    direct_col = _e4283;
                    let _e4284 = klass;
                    let _e4286 = submat;
                    if ((_e4284 == kChrome) && (_e4286 != 24u)) {
                        local_120 = 0.5f;
                    } else {
                        local_120 = 0.3f;
                    }
                    let _e4293 = local_120;
                    damp = _e4293;
                    let _e4295 = occlusion;
                    let _e4296 = damp;
                    let _e4298 = lit_2;
                    occ_refl = (_e4295 * mix(_e4296, 1f, _e4298));
                }
            } else {
                {
                    let _e4301 = frame;
                    fill = normalize(_e4301.fill_light.xyz);
                    let _e4306 = n_6;
                    let _e4308 = env(_e4306, 6f);
                    let _e4309 = frame;
                    let _e4313 = occlusion;
                    let _e4315 = frame;
                    let _e4318 = ndl;
                    let _e4322 = occlusion;
                    let _e4325 = frame;
                    let _e4328 = n_6;
                    let _e4329 = fill;
                    let _e4334 = occlusion;
                    let _e4337 = frame;
                    diffuse_light = (((_e4308 * _e4309.tint_light.xyz) * _e4313) + ((((_e4315.key_light.w * _e4318) * mix(0.5f, 1f, _e4322)) + ((_e4325.fill_light.w * max(dot(_e4328, _e4329), 0f)) * _e4334)) * _e4337.tint_light.xyz));
                    let _e4342 = frame;
                    let _e4345 = frame;
                    direct_col = (_e4342.key_light.w * _e4345.tint_light.xyz);
                }
            }
            let _e4352 = flags;
            if ((kCarPassMode == 0i) && ((_e4352 & kFlagMirror) != 0u)) {
                {
                    let _e4357 = frame;
                    let _e4362 = draw;
                    let _e4368 = draw;
                    if (((_e4357.shadow_far_bias.w > 0.5f) && (_e4362.uv1_.y > 0f)) && (_e4368.uv1_.w > 0f)) {
                        {
                            let _e4378 = submat;
                            if (_e4378 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e4383 = submat;
                                if (_e4383 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e4388 = v_position_1;
                            let _e4390 = draw;
                            let _e4394 = draw;
                            u_loc = clamp(((_e4388.x - _e4390.uv1_.x) * _e4394.uv1_.y), 0f, 1f);
                            let _e4403 = v_position_1;
                            let _e4405 = draw;
                            let _e4409 = draw;
                            v_loc = clamp((1f - ((_e4403.y - _e4405.uv1_.z) * _e4409.uv1_.w)), 0f, 1f);
                            let _e4418 = u_lo_3;
                            let _e4419 = u_hi_3;
                            let _e4421 = u_loc;
                            let _e4424 = v_loc;
                            muv_3 = vec2<f32>(mix(_e4418, _e4419, (1f - _e4421)), clamp(_e4424, 0.01f, 0.99f));
                            let _e4430 = muv_3;
                            let _e4431 = textureSample(mirror_map_tex, mirror_map_smp, _e4430);
                            colour_2 = (_e4431.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e4435 = r;
                            let _e4437 = env(_e4435, 0.25f);
                            colour_2 = (_e4437 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e4441 = kIsGlassAdd;
                let _e4442 = kIsGlassBlend;
                let _e4446 = klass;
                if (_e4441 || ((_e4442 || (kCarPassMode == 0i)) && (_e4446 == kGlass))) {
                    {
                        let _e4450 = kIsGlassAdd;
                        let _e4451 = flags;
                        let _e4455 = submat;
                        if (_e4450 || (((_e4451 & kFlagCover) != 0u) && (_e4455 == 8u))) {
                            {
                                let _e4460 = draw;
                                let _e4465 = draw;
                                is_red_2 = ((_e4460.tint.x > 0.15f) && (_e4465.tint.y < 0.05f));
                                let _e4472 = draw;
                                let _e4477 = draw;
                                let _e4483 = draw;
                                is_amber_2 = (((_e4472.tint.x > 0.35f) && (_e4477.tint.y > 0.1f)) && (_e4483.tint.z < 0.05f));
                                let _e4493 = nv;
                                F_cov = mix(0.1f, 0.4f, pow((1f - _e4493), 5f));
                                let _e4499 = occlusion;
                                let _e4502 = lit_2;
                                cov_occ = (_e4499 * mix(0.85f, 1f, _e4502));
                                let _e4506 = r;
                                let _e4508 = env(_e4506, 0f);
                                let _e4509 = frame;
                                let _e4513 = cov_occ;
                                cov_refl = ((_e4508 * _e4509.reflect_tint.xyz) * _e4513);
                                let _e4516 = direct_col;
                                let _e4517 = nh_3;
                                let _e4523 = ndl;
                                let _e4525 = lit_2;
                                let _e4527 = dyn_spec_coat;
                                cov_spec = (((((_e4516 * pow(_e4517, 128f)) * 1.4f) * _e4523) * _e4525) + (_e4527 * 0.65f));
                                let _e4532 = is_red_2;
                                if _e4532 {
                                    let _e4537 = diffuse_light;
                                    local_122 = (vec3<f32>(0.065f, 0.002f, 0.002f) * _e4537);
                                } else {
                                    let _e4539 = is_amber_2;
                                    if _e4539 {
                                        let _e4544 = diffuse_light;
                                        local_121 = (vec3<f32>(0.14f, 0.055f, 0.004f) * _e4544);
                                    } else {
                                        local_121 = vec3(0f);
                                    }
                                    let _e4549 = local_121;
                                    local_122 = _e4549;
                                }
                                let _e4551 = local_122;
                                lens_diff = _e4551;
                                let _e4553 = lens_diff;
                                let _e4554 = F_cov;
                                let _e4555 = cov_refl;
                                let _e4558 = cov_spec;
                                colour_2 = ((_e4553 + (_e4554 * _e4555)) + _e4558);
                                alpha_2 = 1f;
                            }
                        } else {
                            let _e4561 = submat;
                            if (_e4561 == 6u) {
                                {
                                    let _e4564 = base;
                                    let _e4565 = diffuse_light;
                                    colour_2 = (_e4564 * (_e4565 + vec3(0.02f)));
                                }
                            } else {
                                {
                                    let _e4573 = nv;
                                    F_glass = clamp((0.047f + (0.7f * pow((1f - _e4573), 4.35f))), 0.047f, 0.92f);
                                    let _e4583 = r;
                                    let _e4585 = env(_e4583, 0f);
                                    let _e4586 = frame;
                                    let _e4590 = occ_refl;
                                    let _e4593 = glass_crack_vein;
                                    glass_refl = (((_e4585 * _e4586.reflect_tint.xyz) * _e4590) * (1f - (_e4593 * 0.55f)));
                                    let _e4599 = direct_col;
                                    let _e4600 = nh_3;
                                    let _e4606 = ndl;
                                    let _e4608 = lit_2;
                                    let _e4611 = glass_crack_vein;
                                    sun_glass_spec = (((((_e4599 * pow(_e4600, 180f)) * 1.45f) * _e4606) * _e4608) * (1f - (_e4611 * 0.6f)));
                                    let _e4617 = sun_glass_spec;
                                    let _e4618 = dyn_spec_coat;
                                    let _e4620 = glass_crack_vein;
                                    glass_spec = (_e4617 + (_e4618 * (1f - (_e4620 * 0.5f))));
                                    let _e4631 = diffuse_light;
                                    let _e4632 = direct_col;
                                    let _e4637 = glass_crack_vein;
                                    crack_scatter = (((vec3<f32>(0.48f, 0.56f, 0.54f) * (_e4631 + (_e4632 * 0.25f))) * _e4637) * 0.42f);
                                    if kLinearOut {
                                        let _e4642 = alpha_2;
                                        local_123 = _e4642;
                                    } else {
                                        let _e4643 = alpha_2;
                                        local_123 = pow(clamp(_e4643, 0f, 1f), 2.2f);
                                    }
                                    let _e4650 = local_123;
                                    glass_premul = _e4650;
                                    let _e4652 = base;
                                    let _e4653 = diffuse_light;
                                    let _e4655 = glass_premul;
                                    let _e4657 = F_glass;
                                    let _e4658 = glass_refl;
                                    let _e4661 = glass_spec;
                                    let _e4663 = crack_scatter;
                                    let _e4665 = emissive;
                                    colour_2 = ((((((_e4652 * _e4653) * _e4655) + (_e4657 * _e4658)) + _e4661) + _e4663) + _e4665);
                                    let _e4667 = alpha_2;
                                    let _e4668 = F_glass;
                                    alpha_2 = clamp((_e4667 + (_e4668 * 0.65f)), 0f, 0.96f);
                                }
                            }
                        }
                    }
                } else {
                    let _e4675 = kAllowOpaqueMats;
                    let _e4676 = is_clearcoat;
                    if (_e4675 && _e4676) {
                        {
                            let _e4678 = n_6;
                            n_coat = _e4678;
                            let _e4682 = kIsInstPass;
                            let _e4685 = frame;
                            let _e4691 = eye_dist;
                            let _e4695 = coat_mask;
                            if (((((kEnableCarDetail && !(kEnvProbe)) && !(_e4682)) && (_e4685.phase_b_params.x > 0.5f)) && (_e4691 < 4f)) && (_e4695 > 0.05f)) {
                                {
                                    let _e4702 = eye_dist;
                                    let _e4705 = coat_mask;
                                    peel_fade = ((1f - smoothstep(1.8f, 4f, _e4702)) * _e4705);
                                    let _e4708 = n_6;
                                    an_p = abs(_e4708);
                                    let _e4711 = an_p;
                                    let _e4713 = an_p;
                                    let _e4716 = an_p;
                                    let _e4718 = an_p;
                                    if ((_e4711.y >= _e4713.x) && (_e4716.y >= _e4718.z)) {
                                        let _e4722 = v_local_pos_1;
                                        local_125 = _e4722.xz;
                                    } else {
                                        let _e4724 = an_p;
                                        let _e4726 = an_p;
                                        if (_e4724.x >= _e4726.z) {
                                            let _e4729 = v_local_pos_1;
                                            local_124 = _e4729.zy;
                                        } else {
                                            let _e4731 = v_local_pos_1;
                                            local_124 = _e4731.xy;
                                        }
                                        let _e4734 = local_124;
                                        local_125 = _e4734;
                                    }
                                    let _e4736 = local_125;
                                    puv = _e4736;
                                    let _e4738 = puv;
                                    gp_1 = (_e4738 * 115f);
                                    let _e4742 = gp_1;
                                    let _e4743 = vnoise(_e4742);
                                    p0_ = _e4743;
                                    let _e4745 = gp_1;
                                    let _e4750 = vnoise((_e4745 + vec2<f32>(0.35f, 0f)));
                                    let _e4751 = p0_;
                                    let _e4753 = gp_1;
                                    let _e4758 = vnoise((_e4753 + vec2<f32>(0f, 0.35f)));
                                    let _e4759 = p0_;
                                    g_peel = vec2<f32>((_e4750 - _e4751), (_e4758 - _e4759));
                                    let _e4763 = n_6;
                                    let _e4764 = T_frame;
                                    let _e4765 = g_peel;
                                    let _e4768 = B_frame;
                                    let _e4769 = g_peel;
                                    let _e4774 = peel_fade;
                                    n_coat = normalize((_e4763 + (((_e4764 * _e4765.x) + (_e4768 * _e4769.y)) * (0.045f * _e4774))));
                                }
                            }
                            let _e4779 = view;
                            let _e4781 = n_coat;
                            r_coat = reflect(-(_e4779), _e4781);
                            let _e4784 = n_coat;
                            let _e4785 = view;
                            nv_c = clamp(dot(_e4784, _e4785), 0f, 1f);
                            let _e4791 = n_coat;
                            let _e4792 = key;
                            nl_c = max(dot(_e4791, _e4792), 0f);
                            let _e4797 = n_coat;
                            let _e4798 = h_6;
                            nh_c = max(dot(_e4797, _e4798), 0f);
                            let _e4803 = kIsInstPass;
                            let _e4804 = flags;
                            is_inst = (_e4803 || ((_e4804 & kFlagInstanced) != 0u));
                            let _e4810 = is_inst;
                            if _e4810 {
                                local_126 = 1.55f;
                            } else {
                                let _e4812 = frame;
                                local_126 = clamp(_e4812.paint_shader_a.x, 1f, 5f);
                            }
                            let _e4819 = local_126;
                            p_fidx = _e4819;
                            let _e4821 = is_inst;
                            if _e4821 {
                                local_127 = 0.9f;
                            } else {
                                let _e4823 = frame;
                                local_127 = clamp(_e4823.paint_shader_a.y, 0f, 1.5f);
                            }
                            let _e4830 = local_127;
                            p_fscl = _e4830;
                            let _e4832 = is_inst;
                            if _e4832 {
                                local_128 = 1f;
                            } else {
                                let _e4834 = frame;
                                local_128 = clamp(_e4834.paint_shader_a.z, 0.05f, 2f);
                            }
                            let _e4841 = local_128;
                            p_cube = _e4841;
                            let _e4843 = p_fidx;
                            let _e4846 = p_fidx;
                            f0_ratio = ((_e4843 - 1f) / (_e4846 + 1f));
                            let _e4851 = f0_ratio;
                            let _e4852 = f0_ratio;
                            F0_coat = clamp((_e4851 * _e4852), 0.02f, 0.35f);
                            let _e4859 = nv_c;
                            omv_c = (1f - _e4859);
                            let _e4862 = omv_c;
                            let _e4863 = omv_c;
                            omv_c2_ = (_e4862 * _e4863);
                            let _e4867 = nl_c;
                            oml_c = (1f - _e4867);
                            let _e4870 = oml_c;
                            let _e4871 = oml_c;
                            oml_c2_ = (_e4870 * _e4871);
                            let _e4874 = F0_coat;
                            let _e4876 = F0_coat;
                            let _e4878 = p_fscl;
                            let _e4880 = omv_c2_;
                            let _e4881 = omv_c2_;
                            let _e4883 = omv_c;
                            let _e4887 = F0_coat;
                            let _e4890 = coat_mask;
                            F_coat_v = (clamp((_e4874 + (((1f - _e4876) * _e4878) * ((_e4880 * _e4881) * _e4883))), _e4887, 0.9f) * _e4890);
                            let _e4893 = F0_coat;
                            let _e4895 = F0_coat;
                            let _e4897 = p_fscl;
                            let _e4899 = oml_c2_;
                            let _e4900 = oml_c2_;
                            let _e4902 = oml_c;
                            let _e4906 = F0_coat;
                            let _e4909 = coat_mask;
                            F_coat_l = (clamp((_e4893 + (((1f - _e4895) * _e4897) * ((_e4899 * _e4900) * _e4902))), _e4906, 0.9f) * _e4909);
                            let _e4912 = frame;
                            if (kDriveMode || (_e4912.drive.w > 0.5f)) {
                                local_129 = 0.58f;
                            } else {
                                local_129 = 0.72f;
                            }
                            let _e4921 = local_129;
                            let _e4922 = p_cube;
                            coat_env_scale = (_e4921 * _e4922);
                            let _e4925 = r_coat;
                            let _e4927 = env(_e4925, 0.65f);
                            let _e4928 = frame;
                            let _e4932 = occ_refl;
                            let _e4934 = coat_env_scale;
                            coat_refl = (((_e4927 * _e4928.reflect_tint.xyz) * _e4932) * _e4934);
                            let _e4937 = nh_c;
                            let _e4939 = ggx_d(_e4937, 0.065f);
                            coat_ggx = (_e4939 * 0.022f);
                            let _e4943 = is_inst;
                            let _e4945 = frame;
                            if (!(_e4943) && (_e4945.paint_shader_a.w > 0.001f)) {
                                let _e4951 = nh_c;
                                let _e4952 = frame;
                                let _e4959 = frame;
                                local_130 = ((pow(_e4951, clamp(_e4952.paint_shader_d.z, 8f, 256f)) * _e4959.paint_shader_a.w) * 0.35f);
                            } else {
                                local_130 = 0f;
                            }
                            let _e4967 = local_130;
                            xml_spec1_ = _e4967;
                            let _e4969 = direct_col;
                            let _e4970 = coat_ggx;
                            let _e4971 = xml_spec1_;
                            let _e4974 = nl_c;
                            let _e4976 = lit_2;
                            let _e4978 = dyn_spec_coat;
                            let _e4980 = coat_mask;
                            coat_spec = (((((_e4969 * (_e4970 + _e4971)) * _e4974) * _e4976) + _e4978) * _e4980);
                            let _e4984 = F_coat_v;
                            let _e4987 = F_coat_l;
                            base_atten_direct = ((1f - _e4984) * (1f - _e4987));
                            let _e4992 = F_coat_v;
                            base_atten_ibl = (1f - _e4992);
                            let _e4995 = base;
                            let _e4996 = paint_scale;
                            let _e4998 = diffuse_light;
                            let _e5000 = base_atten_ibl;
                            basecoat = (((_e4995 * _e4996) * _e4998) * _e5000);
                            let _e5003 = paint_metallic;
                            if (_e5003 > 0.01f) {
                                {
                                    let _e5006 = r;
                                    let _e5008 = env(_e5006, 3.4f);
                                    let _e5009 = frame;
                                    let _e5013 = occ_refl;
                                    let _e5015 = p_cube;
                                    met_cube = (((_e5008 * _e5009.reflect_tint.xyz) * _e5013) * _e5015);
                                    let _e5018 = is_inst;
                                    if _e5018 {
                                        local_131 = vec4<f32>(3f, 12f, 2f, 4f);
                                    } else {
                                        let _e5024 = frame;
                                        local_131 = _e5024.paint_shader_b;
                                    }
                                    let _e5027 = local_131;
                                    ps_b = _e5027;
                                    let _e5029 = ps_b;
                                    s2_gain = clamp((_e5029.x / 7f), 0.25f, 2.2f);
                                    let _e5038 = ps_b;
                                    s2_alpha = clamp((sqrt((2f / max((_e5038.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                    let _e5052 = ps_b;
                                    s3_gain = clamp((_e5052.z / 6f), 0.25f, 2.2f);
                                    let _e5061 = ps_b;
                                    s3_alpha = clamp((sqrt((2f / max((_e5061.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                    let _e5075 = nh_3;
                                    let _e5076 = s2_alpha;
                                    let _e5077 = ggx_d(_e5075, _e5076);
                                    let _e5080 = s2_gain;
                                    lobe_mid = ((_e5077 * 0.15f) * _e5080);
                                    let _e5083 = nh_3;
                                    let _e5084 = s3_alpha;
                                    let _e5085 = ggx_d(_e5083, _e5084);
                                    let _e5088 = s3_gain;
                                    lobe_broad = ((_e5085 * 0.24f) * _e5088);
                                    let _e5091 = base;
                                    flake_tint = mix(_e5091, vec3(0.95f), vec3(0.35f));
                                    let _e5098 = basecoat;
                                    let _e5099 = base;
                                    let _e5100 = met_cube;
                                    let _e5104 = paint_metallic;
                                    let _e5106 = base_atten_ibl;
                                    basecoat = (_e5098 + ((((_e5099 * _e5100) * 0.36f) * _e5104) * _e5106));
                                    let _e5109 = basecoat;
                                    let _e5110 = base;
                                    let _e5111 = direct_col;
                                    let _e5113 = lobe_mid;
                                    let _e5114 = lobe_broad;
                                    let _e5117 = ndl;
                                    let _e5119 = lit_2;
                                    let _e5121 = paint_metallic;
                                    let _e5123 = base_atten_direct;
                                    basecoat = (_e5109 + ((((((_e5110 * _e5111) * (_e5113 + _e5114)) * _e5117) * _e5119) * _e5121) * _e5123));
                                    let _e5130 = is_inst;
                                    let _e5133 = flake_boost;
                                    if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e5130)) && (_e5133 > 0.01f)) {
                                        {
                                            let _e5137 = v_local_pos_1;
                                            let _e5138 = n_6;
                                            let _e5139 = h_6;
                                            let _e5140 = T_frame;
                                            let _e5141 = B_frame;
                                            let _e5143 = frame;
                                            let _e5146 = eval_multiscale_flake(_e5137, _e5138, _e5139, _e5140, _e5141, 220f, _e5143.phase_b_params.x);
                                            glint = _e5146;
                                            let _e5148 = basecoat;
                                            let _e5149 = flake_tint;
                                            let _e5150 = direct_col;
                                            let _e5152 = glint;
                                            let _e5154 = flake_boost;
                                            let _e5156 = ndl;
                                            let _e5158 = lit_2;
                                            let _e5160 = paint_metallic;
                                            let _e5162 = base_atten_direct;
                                            basecoat = (_e5148 + (((((((_e5149 * _e5150) * _e5152) * _e5154) * _e5156) * _e5158) * _e5160) * _e5162));
                                        }
                                    }
                                }
                            }
                            let _e5165 = basecoat;
                            let _e5166 = F_coat_v;
                            let _e5167 = coat_refl;
                            let _e5170 = coat_spec;
                            let _e5172 = emissive;
                            colour_2 = (((_e5165 + (_e5166 * _e5167)) + _e5170) + _e5172);
                        }
                    } else {
                        let _e5174 = kAllowOpaqueMats;
                        let _e5175 = klass;
                        let _e5178 = submat;
                        let _e5181 = submat;
                        if ((_e5174 && (_e5175 == kRim)) && ((_e5178 == 3u) || (_e5181 == 13u))) {
                            {
                                let _e5186 = v_hub_radial_1;
                                let _e5187 = n_6;
                                let _e5188 = v_hub_radial_1;
                                let _e5189 = n_6;
                                rad_v = (_e5186 - (_e5187 * dot(_e5188, _e5189)));
                                let _e5194 = rad_v;
                                rlen = length(_e5194);
                                let _e5197 = rlen;
                                if (_e5197 > 0.0001f) {
                                    let _e5200 = rad_v;
                                    let _e5201 = rlen;
                                    local_132 = (_e5200 / vec3(_e5201));
                                } else {
                                    let _e5204 = T_frame;
                                    local_132 = _e5204;
                                }
                                let _e5206 = local_132;
                                R_axis = _e5206;
                                let _e5208 = n_6;
                                let _e5209 = R_axis;
                                T_axis = normalize(cross(_e5208, _e5209));
                                let _e5213 = n_6;
                                let _e5214 = h_6;
                                let _e5215 = T_axis;
                                let _e5216 = R_axis;
                                let _e5219 = aniso_ggx_d(_e5213, _e5214, _e5215, _e5216, 0.09f, 0.45f);
                                d_aniso = _e5219;
                                let _e5223 = base;
                                let _e5226 = metal;
                                rotor_f0_ = mix(vec3(0.04f), (_e5223 * 1.15f), vec3(_e5226));
                                let _e5231 = nv;
                                omv_rot = (1f - _e5231);
                                let _e5234 = omv_rot;
                                let _e5235 = omv_rot;
                                omv_rot2_ = (_e5234 * _e5235);
                                let _e5238 = rotor_f0_;
                                let _e5241 = rotor_f0_;
                                let _e5243 = omv_rot2_;
                                let _e5244 = omv_rot2_;
                                let _e5246 = omv_rot;
                                rotor_f = (_e5238 + ((vec3(1f) - _e5241) * ((_e5243 * _e5244) * _e5246)));
                                let _e5251 = direct_col;
                                let _e5252 = rotor_f;
                                let _e5254 = d_aniso;
                                let _e5258 = ndl;
                                let _e5260 = lit_2;
                                let _e5262 = dyn_spec_std;
                                aniso_spec = (((((_e5251 * _e5252) * (_e5254 * 0.18f)) * _e5258) * _e5260) + (_e5262 * 0.45f));
                                let _e5270 = kIsInstPass;
                                if !(_e5270) {
                                    {
                                        let _e5274 = flags;
                                        if ((_e5274 & kFlagInstanced) == 0u) {
                                            {
                                                let _e5278 = v_local_pos_1;
                                                disc_r = length(_e5278.yz);
                                                let _e5284 = disc_r;
                                                let _e5289 = disc_r;
                                                pad_ring = (smoothstep(0.065f, 0.115f, _e5284) * (1f - smoothstep(0.165f, 0.24f, _e5289)));
                                                let _e5294 = submat;
                                                let _e5297 = v_position_1;
                                                is_rear_rotor = ((_e5294 == 13u) || (_e5297.z > 0.15f));
                                                let _e5303 = frame;
                                                let _e5306 = frame;
                                                front_h = max(_e5303.dyn_light_meta.y, _e5306.phase_b_params.y);
                                                let _e5311 = frame;
                                                let _e5316 = frame;
                                                if ((_e5311.dyn_light_meta.y > 0.0001f) || (_e5316.dyn_light_meta.z > 0.0001f)) {
                                                    let _e5322 = frame;
                                                    local_133 = _e5322.dyn_light_meta.z;
                                                } else {
                                                    let _e5325 = frame;
                                                    local_133 = (_e5325.phase_b_params.y * 0.4286f);
                                                }
                                                let _e5331 = local_133;
                                                rear_h = _e5331;
                                                let _e5333 = is_rear_rotor;
                                                if _e5333 {
                                                    let _e5334 = rear_h;
                                                    local_134 = _e5334;
                                                } else {
                                                    let _e5335 = front_h;
                                                    local_134 = _e5335;
                                                }
                                                let _e5337 = local_134;
                                                rotor_heat = _e5337;
                                                let _e5338 = rotor_heat;
                                                let _e5339 = blackbody_rotor_rgb(_e5338);
                                                let _e5340 = pad_ring;
                                                thermal_glow = (_e5339 * _e5340);
                                            }
                                        }
                                    }
                                }
                                let _e5342 = r;
                                let _e5344 = gloss;
                                let _e5348 = env(_e5342, ((1f - _e5344) * 6f));
                                let _e5349 = frame;
                                let _e5353 = occ_refl;
                                reflection = ((_e5348 * _e5349.reflect_tint.xyz) * _e5353);
                                let _e5356 = base;
                                let _e5358 = metal;
                                let _e5361 = diffuse_light;
                                let _e5363 = rotor_f;
                                let _e5364 = reflection;
                                let _e5369 = aniso_spec;
                                let _e5371 = thermal_glow;
                                let _e5373 = emissive;
                                colour_2 = ((((((_e5356 * (1f - _e5358)) * _e5361) + ((_e5363 * _e5364) * 0.85f)) + _e5369) + _e5371) + _e5373);
                            }
                        } else {
                            {
                                let _e5376 = nv;
                                omv_std = (1f - _e5376);
                                let _e5379 = omv_std;
                                let _e5380 = omv_std;
                                omv_std2_ = (_e5379 * _e5380);
                                let _e5383 = reflectivity;
                                let _e5384 = gloss;
                                let _e5385 = reflectivity;
                                let _e5387 = reflectivity;
                                let _e5389 = omv_std2_;
                                let _e5390 = omv_std2_;
                                let _e5392 = omv_std;
                                fresnel = (_e5383 + ((max(_e5384, _e5385) - _e5387) * ((_e5389 * _e5390) * _e5392)));
                                let _e5397 = fresnel;
                                let _e5399 = base;
                                let _e5402 = fresnel;
                                let _e5405 = metal;
                                specular_colour = mix(vec3(_e5397), (_e5399 * mix(0.5f, 1f, _e5402)), vec3(_e5405));
                                let _e5411 = gloss;
                                let _e5412 = gloss;
                                env_gain = mix(0.12f, 1f, (_e5411 * _e5412));
                                let _e5416 = klass;
                                if (_e5416 == kInterior) {
                                    {
                                        let _e5418 = submat;
                                        if (_e5418 == 23u) {
                                            local_137 = 0f;
                                        } else {
                                            let _e5422 = submat;
                                            if (_e5422 == 19u) {
                                                local_136 = 0.18f;
                                            } else {
                                                let _e5426 = submat;
                                                if (_e5426 == 5u) {
                                                    local_135 = 0.1f;
                                                } else {
                                                    local_135 = 0.02f;
                                                }
                                                let _e5432 = local_135;
                                                local_136 = _e5432;
                                            }
                                            let _e5434 = local_136;
                                            local_137 = _e5434;
                                        }
                                        let _e5436 = local_137;
                                        env_gain = _e5436;
                                    }
                                } else {
                                    let _e5437 = klass;
                                    let _e5439 = submat;
                                    if ((_e5437 == kChrome) && (_e5439 == 24u)) {
                                        {
                                            env_gain = 0.3f;
                                        }
                                    }
                                }
                                let _e5444 = r;
                                let _e5446 = gloss;
                                let _e5450 = env(_e5444, ((1f - _e5446) * 6f));
                                let _e5451 = frame;
                                let _e5455 = occ_refl;
                                let _e5457 = env_gain;
                                reflection_1 = (((_e5450 * _e5451.reflect_tint.xyz) * _e5455) * _e5457);
                                let _e5462 = gloss;
                                spec_exp = mix(8f, 400f, _e5462);
                                let _e5465 = gloss;
                                spec_gain = _e5465;
                                let _e5467 = klass;
                                if (_e5467 == kInterior) {
                                    {
                                        let _e5469 = submat;
                                        if (_e5469 == 23u) {
                                            {
                                                spec_gain = 0f;
                                            }
                                        } else {
                                            let _e5473 = submat;
                                            let _e5476 = submat;
                                            if ((_e5473 == 5u) || (_e5476 == 19u)) {
                                                {
                                                    let _e5482 = gloss;
                                                    spec_exp = mix(16f, 120f, _e5482);
                                                }
                                            } else {
                                                {
                                                    spec_exp = 10f;
                                                    spec_gain = 0.16f;
                                                }
                                            }
                                        }
                                    }
                                }
                                let _e5486 = frame;
                                if (kDriveMode || (_e5486.drive.w > 0.5f)) {
                                    let _e5492 = direct_col;
                                    let _e5493 = nh_3;
                                    let _e5494 = spec_exp;
                                    let _e5497 = spec_exp;
                                    let _e5503 = ndl;
                                    let _e5505 = lit_2;
                                    let _e5507 = spec_gain;
                                    let _e5509 = dyn_spec_std;
                                    let _e5510 = klass;
                                    if (_e5510 == kInterior) {
                                        let _e5512 = spec_gain;
                                        local_138 = _e5512;
                                    } else {
                                        local_138 = 1f;
                                    }
                                    let _e5515 = local_138;
                                    local_139 = (((((((_e5492 * pow(_e5493, _e5494)) * (_e5497 + 8f)) * 0.04f) * _e5503) * _e5505) * _e5507) + (_e5509 * _e5515));
                                } else {
                                    let _e5518 = nh_3;
                                    let _e5519 = spec_exp;
                                    let _e5521 = direct_col;
                                    let _e5523 = spec_gain;
                                    local_139 = ((pow(_e5518, _e5519) * _e5521) * _e5523);
                                }
                                let _e5526 = local_139;
                                highlight = _e5526;
                                let _e5528 = base;
                                let _e5530 = metal;
                                let _e5533 = diffuse_light;
                                let _e5535 = specular_colour;
                                let _e5536 = reflection_1;
                                let _e5537 = highlight;
                                let _e5541 = emissive;
                                colour_2 = ((((_e5528 * (1f - _e5530)) * _e5533) + (_e5535 * (_e5536 + _e5537))) + _e5541);
                                let _e5543 = kAllowOpaqueMats;
                                let _e5544 = klass;
                                if (_e5543 && (_e5544 == kTyre)) {
                                    {
                                        let _e5547 = nh_3;
                                        let _e5548 = nh_3;
                                        nh2_ = (_e5547 * _e5548);
                                        let _e5551 = nh2_;
                                        let _e5552 = nh2_;
                                        let _e5554 = nh_3;
                                        let _e5558 = ndl;
                                        let _e5560 = lit_2;
                                        rubber_spec = (((((_e5551 * _e5552) * _e5554) * 0.16f) * _e5558) * _e5560);
                                        let _e5563 = omv_std2_;
                                        let _e5564 = omv_std;
                                        rubber_rim = ((_e5563 * _e5564) * 0.06f);
                                        let _e5569 = colour_2;
                                        let _e5570 = direct_col;
                                        let _e5571 = rubber_spec;
                                        let _e5573 = n_6;
                                        let _e5575 = env(_e5573, 5f);
                                        let _e5576 = rubber_rim;
                                        let _e5578 = occlusion;
                                        colour_2 = (_e5569 + ((_e5570 * _e5571) + ((_e5575 * _e5576) * _e5578)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            let _e5582 = frame;
            let _e5590 = flags;
            if ((kDriveMode || (_e5582.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e5590 & kFlagMirror) == 0u))) {
                {
                    let _e5596 = kIsGlassAdd;
                    let _e5597 = klass;
                    let _e5599 = flags;
                    let _e5604 = submat;
                    is_add_pass = (_e5596 || (((_e5597 == kGlass) && ((_e5599 & kFlagCover) != 0u)) && (_e5604 == 8u)));
                    let _e5610 = is_add_pass;
                    let _e5612 = klass;
                    if (!(_e5610) && (_e5612 == kGlass)) {
                        let _e5615 = alpha_2;
                        local_140 = _e5615;
                    } else {
                        local_140 = 1f;
                    }
                    let _e5618 = local_140;
                    haze_alpha = _e5618;
                    let _e5620 = colour_2;
                    let _e5621 = eye_dist;
                    let _e5622 = view;
                    let _e5624 = up_3;
                    let _e5625 = key;
                    let _e5626 = haze_alpha;
                    let _e5627 = is_add_pass;
                    let _e5628 = apply_car_haze_dir(_e5620, _e5621, -(_e5622), _e5624, _e5625, _e5626, _e5627);
                    colour_2 = _e5628;
                }
            }
            let _e5629 = colour_2;
            let _e5630 = frame;
            colour_2 = (_e5629 * _e5630.options.x);
            let _e5634 = alpha_2;
            out_a = _e5634;
            let _e5638 = kIsGlassAdd;
            let _e5640 = flags;
            let _e5644 = klass;
            let _e5646 = submat;
            if (!(_e5638) && (((_e5640 & kFlagBlurRim) != 0u) || ((_e5644 == kGlass) && (_e5646 == 6u)))) {
                {
                    post_premul = true;
                    let _e5653 = alpha_2;
                    out_a = _e5653;
                }
            } else {
                let _e5655 = kAllowOpaqueMats;
                let _e5657 = klass;
                let _e5662 = flags;
                if ((((kLinearOut && kEnableSsr) && _e5655) && (_e5657 != kGlass)) && ((kCarPassMode != 0i) || ((_e5662 & kFlagMirror) == 0u))) {
                    {
                        let _e5668 = is_clearcoat;
                        if _e5668 {
                            {
                                let _e5670 = coat_mask;
                                out_a = clamp((0.52f * _e5670), 0f, 0.58f);
                            }
                        } else {
                            let _e5675 = klass;
                            let _e5677 = submat;
                            if ((_e5675 == kChrome) && (_e5677 != 24u)) {
                                {
                                    out_a = 0.95f;
                                }
                            } else {
                                let _e5682 = klass;
                                if (_e5682 == kRim) {
                                    {
                                        let _e5684 = submat;
                                        if (_e5684 == 1u) {
                                            local_142 = 0.85f;
                                        } else {
                                            let _e5688 = submat;
                                            if (_e5688 == 2u) {
                                                local_141 = 0f;
                                            } else {
                                                local_141 = 0.45f;
                                            }
                                            let _e5694 = local_141;
                                            local_142 = _e5694;
                                        }
                                        let _e5696 = local_142;
                                        out_a = _e5696;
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
            let _e5698 = colour_2;
            let _e5699 = out_rgb(_e5698);
            encoded_rgb = _e5699;
            let _e5701 = post_premul;
            if _e5701 {
                let _e5702 = encoded_rgb;
                let _e5703 = out_a;
                encoded_rgb = (_e5702 * _e5703);
            }
            let _e5705 = encoded_rgb;
            let _e5706 = out_a;
            out_color = vec4<f32>(_e5705.x, _e5705.y, _e5705.z, _e5706);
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
